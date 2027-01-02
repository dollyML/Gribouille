#include "picture.h"

#include <windows.h>

#include <objbase.h>
#include <objidl.h>
#include <shcore.h>
#include <wincodec.h>

#include <algorithm>
#include <vector>

#include "../core/files.h"
#include "disk.h"
#include "text.h"
#include "winrt.h"

// Lire du texte : Windows.Media.Ocr et Windows.Graphics.Imaging (voir winrt.h).
namespace abi {

struct SoftwareBitmap : IInspectable {};  // on ne fait que la passer de l'un à l'autre
struct OcrLine : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Words(IUnknown** words) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Text(HSTRING* text) = 0;
};
struct OcrResult : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Lines(winrt::List<OcrLine*>** lines) = 0;
};
struct OcrEngine : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE RecognizeAsync(SoftwareBitmap* bitmap, winrt::Later<OcrResult*>** operation) = 0;
};
struct OcrEngineStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_MaxImageDimension(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AvailableRecognizerLanguages(IUnknown** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsLanguageSupported(IUnknown* language, boolean* result) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryCreateFromLanguage(IUnknown* language, OcrEngine** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryCreateFromUserProfileLanguages(OcrEngine** result) = 0;
};
struct BitmapTransform : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_ScaledWidth(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ScaledWidth(UINT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ScaledHeight(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ScaledHeight(UINT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InterpolationMode(int* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_InterpolationMode(int value) = 0;
};
struct BitmapFrame : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetThumbnailAsync(IUnknown** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_BitmapProperties(IUnknown** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_BitmapPixelFormat(int* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_BitmapAlphaMode(int* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DpiX(double* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_DpiY(double* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PixelWidth(UINT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PixelHeight(UINT32* value) = 0;
};
struct BitmapFrameWithSoftwareBitmap : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetSoftwareBitmapAsync(winrt::Later<SoftwareBitmap*>** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSoftwareBitmapConvertedAsync(int format, int alpha, winrt::Later<SoftwareBitmap*>** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSoftwareBitmapTransformedAsync(int format, int alpha, BitmapTransform* transform, int orientation, int colors, winrt::Later<SoftwareBitmap*>** operation) = 0;
};
struct BitmapDecoderStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_BmpDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_JpegDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_PngDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_TiffDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_GifDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_JpegXRDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IcoDecoderId(GUID* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDecoderInformationEnumerator(IUnknown** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateAsync(IUnknown* stream, winrt::Later<IInspectable*>** operation) = 0;
};

}  // namespace abi

namespace picture {
namespace {

constexpr IID kOcrStatics{0x5bffa85a, 0x3384, 0x3540, {0x99, 0x40, 0x69, 0x91, 0x20, 0xd4, 0x28, 0xa8}};
constexpr IID kDecoderStatics{0x438ccb26, 0xbcef, 0x4e95, {0xba, 0xd6, 0x23, 0xa8, 0x22, 0xe5, 0x8d, 0x01}};
constexpr IID kFrame{0x72a49a1c, 0x8081, 0x438d, {0x91, 0xbc, 0x94, 0xec, 0xfc, 0x81, 0x85, 0xc6}};
constexpr IID kFrameBitmap{0xfe287c9a, 0x420c, 0x4963, {0x87, 0xad, 0x69, 0x14, 0x36, 0xe0, 0x83, 0x83}};
constexpr IID kTransform{0xae755344, 0xe268, 0x4d35, {0xad, 0xcf, 0xe9, 0x95, 0xd3, 0x1a, 0x8d, 0x34}};
constexpr IID kRandomAccess{0x905a0fe1, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
constexpr int kBgra8 = 87, kPremultiplied = 0, kFant = 3, kRespectExif = 1, kToScreenColors = 1;
constexpr DWORD kPatienceMs = 60000;

constexpr std::uint32_t kSide = 2560;  // assez pour un grand écran
constexpr double kWorthIt = 0.9;       // moins de 10 % de gagné : ça n'en vaut pas la peine

// Comment la photo a été prise : tournée, retournée. Les HEIC arrivent déjà dans le bon sens.
WICBitmapTransformOptions turnOf(IWICBitmapDecoder* decoder, IWICBitmapFrameDecode* frame) {
    constexpr GUID kHeif{0xe1e62521, 0x6787, 0x405b, {0xa3, 0x39, 0x50, 0x07, 0x15, 0xb5, 0x76, 0x3f}};
    GUID kind{};
    Com<IWICMetadataQueryReader> reader;
    if (FAILED(decoder->GetContainerFormat(&kind)) || kind == kHeif || FAILED(frame->GetMetadataQueryReader(&reader))) return WICBitmapTransformRotate0;
    PROPVARIANT value;
    PropVariantInit(&value);
    const int turn = SUCCEEDED(reader->GetMetadataByName(L"System.Photo.Orientation", &value)) && value.vt == VT_UI2 ? value.uiVal : 1;
    PropVariantClear(&value);
    switch (turn) {
        case 2: return WICBitmapTransformFlipHorizontal;
        case 3: return WICBitmapTransformRotate180;
        case 4: return WICBitmapTransformFlipVertical;
        case 5: return WICBitmapTransformOptions(WICBitmapTransformRotate270 | WICBitmapTransformFlipHorizontal);
        case 6: return WICBitmapTransformRotate90;
        case 7: return WICBitmapTransformOptions(WICBitmapTransformRotate90 | WICBitmapTransformFlipHorizontal);
        case 8: return WICBitmapTransformRotate270;
        default: return WICBitmapTransformRotate0;
    }
}

bool seeThrough(IWICBitmap* bitmap) {
    UINT width = 0, height = 0;
    bitmap->GetSize(&width, &height);
    std::vector<BYTE> line(std::size_t(width) * 4);
    for (UINT y = 0; y < height; ++y) {
        const WICRect row{0, INT(y), INT(width), 1};
        if (FAILED(bitmap->CopyPixels(&row, width * 4, UINT(line.size()), line.data()))) return true;
        for (std::size_t i = 3; i < line.size(); i += 4)
            if (line[i] != 255) return true;
    }
    return false;
}

// Sans ses couleurs d'origine, une photo d'iPhone paraîtrait terne.
void keepColors(IWICImagingFactory* factory, IWICBitmapFrameDecode* from, IWICBitmapFrameEncode* to) {
    Com<IWICColorContext> colors;
    UINT count = 0;
    WICPixelFormatGUID format{};
    if (FAILED(from->GetPixelFormat(&format)) || format == GUID_WICPixelFormat32bppCMYK || FAILED(factory->CreateColorContext(&colors)) || FAILED(from->GetColorContexts(1, &colors, &count)) || !count) return;
    to->SetColorContexts(1, &colors);
}

bool write(IWICImagingFactory* factory, IWICBitmapFrameDecode* original, IWICBitmapSource* source, bool png, bool drawing, const std::wstring& path) {
    Com<IWICStream> stream;
    Com<IWICBitmapEncoder> encoder;
    Com<IWICBitmapFrameEncode> frame;
    Com<IPropertyBag2> options;
    Com<IWICFormatConverter> converter;
    UINT width = 0, height = 0;
    WICPixelFormatGUID format = png ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat24bppBGR;
    if (FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) || FAILED(factory->CreateEncoder(png ? GUID_ContainerFormatPng : GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.p, WICBitmapEncoderNoCache)) || FAILED(encoder->CreateNewFrame(&frame, &options)))
        return false;
    if (!png) {
        PROPBAG2 names[2]{};
        VARIANT values[2];
        wchar_t quality[] = L"ImageQuality", sampling[] = L"JpegYCrCbSubsampling";
        names[0].pstrName = quality, names[1].pstrName = sampling;
        VariantInit(&values[0]), VariantInit(&values[1]);
        values[0].vt = VT_R4, values[0].fltVal = drawing ? 0.9f : 0.82f;
        // Une capture d'écran a des lettres fines et colorées : on garde toutes ses couleurs.
        values[1].vt = VT_UI1, values[1].bVal = BYTE(drawing ? WICJpegYCrCbSubsampling444 : WICJpegYCrCbSubsampling420);
        options->Write(2, names, values);
    }
    return SUCCEEDED(frame->Initialize(options.p)) && SUCCEEDED(source->GetSize(&width, &height)) && SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
           (keepColors(factory, original, frame.p), true) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
           SUCCEEDED(converter->Initialize(source, format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(frame->WriteSource(converter.p, nullptr)) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

}  // namespace

std::optional<std::string> lighten(const std::wstring& path) {
    Com<IWICImagingFactory> factory;
    Com<IWICBitmapDecoder> decoder;
    Com<IWICBitmapFrameDecode> frame;
    Com<IWICFormatConverter> converter;
    Com<IWICBitmapScaler> scaler;
    Com<IWICBitmapFlipRotator> turner;
    Com<IWICBitmap> small;
    UINT width = 0, height = 0, frames = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) || FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) ||
        FAILED(decoder->GetFrameCount(&frames)))
        return {};
    if (frames != 1) return "=";  // animée, ou à plusieurs pages : on perdrait le reste
    if (FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&width, &height)) || !width || !height) return {};
    const core::Size size = core::fitted({width, height}, kSide);
    if (FAILED(factory->CreateFormatConverter(&converter)) || FAILED(converter->Initialize(frame.p, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(factory->CreateBitmapScaler(&scaler)) ||
        FAILED(scaler->Initialize(converter.p, size.width, size.height, WICBitmapInterpolationModeFant)) || FAILED(factory->CreateBitmapFromSource(scaler.p, WICBitmapCacheOnLoad, &small)) || FAILED(factory->CreateBitmapFlipRotator(&turner)) ||
        FAILED(turner->Initialize(small.p, turnOf(decoder.p, frame.p))))
        return {};

    const bool clear = seeThrough(small.p);
    const std::size_t slash = path.rfind(L'\\') + 1;
    std::wstring name = path.substr(slash);
    name = name.substr(0, name.rfind(L'.')) + L" (mini)" + (clear ? L".png" : L".jpg");
    std::wstring copy = path.substr(0, slash) + name;
    for (int i = 2; disk::exists(copy); ++i) copy = path.substr(0, slash) + text::widen(core::numbered(text::narrow(name), i));
    GUID kind{};
    decoder->GetContainerFormat(&kind);
    const bool ok = write(factory.p, frame.p, turner.p, clear, kind == GUID_ContainerFormatPng || kind == GUID_ContainerFormatBmp, copy);
    const unsigned long long before = disk::sizeOf(path), after = disk::sizeOf(copy);
    if (!ok || double(after) > kWorthIt * double(before)) {
        DeleteFileW(copy.c_str());
        if (!ok) return {};
        return "=";
    }
    return std::to_string(before) + "\n" + std::to_string(after) + "\n" + text::narrow(copy) + "\n";
}

std::optional<std::string> read(const std::wstring& path) {
    const winrt::Text engineName(L"Windows.Media.Ocr.OcrEngine"), decoderName(L"Windows.Graphics.Imaging.BitmapDecoder"), transformName(L"Windows.Graphics.Imaging.BitmapTransform");
    Com<abi::OcrEngineStatics> engines;
    Com<abi::OcrEngine> engine;
    UINT32 most = 0;
    if (FAILED(RoGetActivationFactory(engineName.value, kOcrStatics, reinterpret_cast<void**>(&engines))) || FAILED(engines->get_MaxImageDimension(&most))) return {};
    if (FAILED(engines->TryCreateFromUserProfileLanguages(&engine)) || !engine.p) return "?";

    Com<IUnknown> stream;
    Com<abi::BitmapDecoderStatics> decoders;
    Com<winrt::Later<IInspectable*>> opening;
    Com<IInspectable> decoder, blank;
    Com<abi::BitmapFrame> frame;
    Com<abi::BitmapFrameWithSoftwareBitmap> source;
    Com<abi::BitmapTransform> transform;
    Com<winrt::Later<abi::SoftwareBitmap*>> drawing;
    Com<abi::SoftwareBitmap> bitmap;
    core::Size size;
    if (FAILED(CreateRandomAccessStreamOnFile(path.c_str(), 0, kRandomAccess, reinterpret_cast<void**>(&stream))) || FAILED(RoGetActivationFactory(decoderName.value, kDecoderStatics, reinterpret_cast<void**>(&decoders))) ||
        FAILED(decoders->CreateAsync(stream.p, &opening)) || !winrt::wait(opening.p, decoder.p, kPatienceMs) || !decoder.p || FAILED(decoder->QueryInterface(kFrame, reinterpret_cast<void**>(&frame))) ||
        FAILED(decoder->QueryInterface(kFrameBitmap, reinterpret_cast<void**>(&source))) || FAILED(frame->get_PixelWidth(&size.width)) || FAILED(frame->get_PixelHeight(&size.height)) || !size.width || !size.height ||
        FAILED(RoActivateInstance(transformName.value, &blank)) || FAILED(blank->QueryInterface(kTransform, reinterpret_cast<void**>(&transform))))
        return {};
    size = core::fitted(size, std::min<UINT32>(most, 4096));
    if (FAILED(transform->put_ScaledWidth(size.width)) || FAILED(transform->put_ScaledHeight(size.height)) || FAILED(transform->put_InterpolationMode(kFant)) ||
        FAILED(source->GetSoftwareBitmapTransformedAsync(kBgra8, kPremultiplied, transform.p, kRespectExif, kToScreenColors, &drawing)) || !winrt::wait(drawing.p, bitmap.p, kPatienceMs) || !bitmap.p)
        return {};

    Com<winrt::Later<abi::OcrResult*>> reading;
    Com<abi::OcrResult> result;
    Com<winrt::List<abi::OcrLine*>> lines;
    UINT32 count = 0;
    if (FAILED(engine->RecognizeAsync(bitmap.p, &reading)) || !winrt::wait(reading.p, result.p, kPatienceMs) || !result.p || FAILED(result->get_Lines(&lines)) || FAILED(lines->get_Size(&count))) return {};
    std::string all;
    for (UINT32 i = 0; i < count; ++i) {
        Com<abi::OcrLine> line;
        winrt::Text words;
        if (FAILED(lines->GetAt(i, &line)) || FAILED(line->get_Text(&words.value))) continue;
        UINT32 length = 0;
        const wchar_t* text = WindowsGetStringRawBuffer(words.value, &length);
        all += text::narrow({text, length}) + "\n";
    }
    return all;
}

}  // namespace picture
