#include "atelier.h"

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincrypt.h>

#include <WebView2.h>
#include <appmodel.h>

#include <cstring>
#include <cwchar>
#include <functional>
#include <string_view>
#include <utility>
#include <vector>

#include "../core/manifest.h"
#include "../core/outfit.h"
#include "../core/payload.h"
#include "com.h"
#include "shelf.h"
#include "text.h"

namespace atelier {
namespace {

constexpr wchar_t kClass[] = L"AtelierGribouille";
constexpr wchar_t kHost[] = L"gribouille.example";  // « .example » n'existe pour personne : rien ne part sur Internet
constexpr wchar_t kHome[] = L"https://gribouille.example/";
constexpr wchar_t kSite[] = L"https://dollyml.github.io/Gribouille/";
constexpr int kWidth = 1120, kHeight = 800;  // en pixels logiques

std::wstring program() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
    return path;
}
std::wstring beside(const wchar_t* name) {
    const std::wstring path = program();
    return path.substr(0, path.rfind(L'\\') + 1) + name;
}

bool start(const std::wstring& arguments) {
    const std::wstring exe = program();
    std::wstring command = L"\"" + exe + L"\" " + arguments;
    STARTUPINFOW info{};
    info.cb = sizeof info;
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &info, &process)) return false;
    AllowSetForegroundWindow(process.dwProcessId);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

// Ce que le navigateur range pour lui. Dans le dossier du paquet, que Windows efface avec l'application.
std::wstring browserFolder() {
    PWSTR local = nullptr;
    std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) path = local;
    CoTaskMemFree(local);
    wchar_t family[128]{};
    UINT32 length = UINT32(std::size(family));
    if (GetCurrentPackageFamilyName(&length, family) == ERROR_SUCCESS) path += std::wstring(L"\\Packages\\") + family + L"\\LocalCache\\Local";
    return path + L"\\Gribouille\\Atelier";
}

std::wstring toBase64(core::Bytes bytes) {
    DWORD size = 0;
    constexpr DWORD kPlain = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    if (bytes.empty() || !CryptBinaryToStringW(bytes.data(), DWORD(bytes.size()), kPlain, nullptr, &size)) return {};
    std::wstring text(size, L'\0');
    CryptBinaryToStringW(bytes.data(), DWORD(bytes.size()), kPlain, text.data(), &size);
    text.resize(size);
    return text;
}
std::vector<std::uint8_t> fromBase64(const std::wstring& text) {
    DWORD size = 0;
    if (!CryptStringToBinaryW(text.c_str(), DWORD(text.size()), CRYPT_STRING_BASE64, nullptr, &size, nullptr, nullptr)) return {};
    std::vector<std::uint8_t> bytes(size);
    if (!CryptStringToBinaryW(text.c_str(), DWORD(text.size()), CRYPT_STRING_BASE64, bytes.data(), &size, nullptr, nullptr)) return {};
    return bytes;
}

// Une réponse attendue par WebView2, écrite comme une simple fonction.
template <typename Interface, typename... Arguments>
class Answer final : public Interface {
public:
    Answer(const IID& id, std::function<HRESULT(Arguments...)> then) : id_(id), then_(std::move(then)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
        if (id != IID_IUnknown && id != id_) return *out = nullptr, E_NOINTERFACE;
        *out = static_cast<Interface*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++count_; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG left = --count_;
        if (!left) delete this;
        return left;
    }
    HRESULT STDMETHODCALLTYPE Invoke(Arguments... arguments) override { return then_(arguments...); }

private:
    ~Answer() = default;
    ULONG count_ = 0;
    const IID id_;
    std::function<HRESULT(Arguments...)> then_;
};

using Created = Answer<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, HRESULT, ICoreWebView2Environment*>;
using Ready = Answer<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, HRESULT, ICoreWebView2Controller*>;
using Heard = Answer<ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*>;
using Leaving = Answer<ICoreWebView2NavigationStartingEventHandler, ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs*>;
using Opening = Answer<ICoreWebView2NewWindowRequestedEventHandler, ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs*>;

std::wstring take(PWSTR text) {
    std::wstring copy = text ? text : L"";
    CoTaskMemFree(text);
    return copy;
}

PWSTR give(const wchar_t* text) {
    const std::size_t size = (std::wcslen(text) + 1) * sizeof(wchar_t);
    auto* copy = static_cast<PWSTR>(CoTaskMemAlloc(size));
    if (copy) std::memcpy(copy, text, size);
    return copy;
}

// L'atelier n'a pas besoin d'Internet : le navigateur qui le montre ne va rien y chercher de lui-même.
class Options final : public ICoreWebView2EnvironmentOptions {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
        if (id != IID_IUnknown && id != IID_ICoreWebView2EnvironmentOptions) return *out = nullptr, E_NOINTERFACE;
        *out = this;
        return S_OK;
    }
    // Il vit sur la pile de celui qui ouvre la fenêtre, plus longtemps que l'appel.
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE get_AdditionalBrowserArguments(LPWSTR* value) override {
        *value = give(L"--disable-background-networking --disable-component-update --disable-domain-reliability --disable-sync");
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_Language(LPWSTR* value) override { return *value = nullptr, S_OK; }
    HRESULT STDMETHODCALLTYPE get_TargetCompatibleBrowserVersion(LPWSTR* value) override { return *value = give(L"100.0.1185.39"), S_OK; }
    HRESULT STDMETHODCALLTYPE get_AllowSingleSignOnUsingOSPrimaryAccount(BOOL* value) override { return *value = FALSE, S_OK; }
    HRESULT STDMETHODCALLTYPE put_AdditionalBrowserArguments(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE put_Language(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE put_TargetCompatibleBrowserVersion(LPCWSTR) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE put_AllowSingleSignOnUsingOSPrimaryAccount(BOOL) override { return E_NOTIMPL; }
};

class Workshop {
public:
    explicit Workshop(const std::string& id) : id_(id) {}
    ~Workshop() {
        if (controller_.p) controller_->Close();
    }

    bool open(HINSTANCE instance) {
        WNDCLASSW kind{};
        kind.lpfnWndProc = proc;
        kind.hInstance = instance;
        kind.lpszClassName = kClass;
        kind.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        kind.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
        kind.hbrBackground = HBRUSH(GetStockObject(WHITE_BRUSH));
        RegisterClassW(&kind);

        // Au milieu de l'écran où est la souris, sans jamais dépasser.
        POINT mouse{};
        GetCursorPos(&mouse);
        MONITORINFO screen{};
        screen.cbSize = sizeof screen;
        GetMonitorInfoW(MonitorFromPoint(mouse, MONITOR_DEFAULTTOPRIMARY), &screen);
        const RECT& work = screen.rcWork;
        window_ = CreateWindowExW(0, kClass, L"Gribouille", WS_OVERLAPPEDWINDOW, work.left, work.top, 400, 300, nullptr, nullptr, instance, this);
        if (!window_) return false;
        const int dpi = int(GetDpiForWindow(window_));
        const int width = std::min<int>(MulDiv(kWidth, dpi, 96), work.right - work.left - 40), height = std::min<int>(MulDiv(kHeight, dpi, 96), work.bottom - work.top - 40);
        SetWindowPos(window_, nullptr, (work.left + work.right - width) / 2, (work.top + work.bottom - height) / 2, width, height, SWP_NOZORDER);

        using Create = HRESULT(STDAPICALLTYPE*)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions*, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
        const HMODULE loader = LoadLibraryExW(beside(L"WebView2Loader.dll").c_str(), nullptr, 0);
        const auto create = loader ? reinterpret_cast<Create>(reinterpret_cast<void*>(GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions"))) : nullptr;
        if (!create) return false;
        auto* created = new Created(IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, [this](HRESULT result, ICoreWebView2Environment* environment) {
            if (FAILED(result) || !window_) return giveUp();
            return environment->CreateCoreWebView2Controller(window_, new Ready(IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, [this](HRESULT done, ICoreWebView2Controller* controller) {
                return FAILED(done) || !window_ ? giveUp() : show(controller);
            }));
        });
        created->AddRef();
        const HRESULT asked = create(nullptr, browserFolder().c_str(), &options_, created);
        created->Release();
        if (FAILED(asked)) return false;
        ShowWindow(window_, SW_SHOWNORMAL);
        SetForegroundWindow(window_);
        return true;
    }

private:
    // Sans WebView2, il reste le site.
    HRESULT giveUp() {
        openSite();
        if (window_) DestroyWindow(window_);
        return S_OK;
    }

    HRESULT show(ICoreWebView2Controller* controller) {
        controller->AddRef();
        controller_.p = controller;
        Com<ICoreWebView2_3> modern;
        Com<ICoreWebView2Settings> settings;
        if (FAILED(controller->get_CoreWebView2(&web_)) || FAILED(web_->QueryInterface(IID_ICoreWebView2_3, reinterpret_cast<void**>(&modern))) ||
            FAILED(modern->SetVirtualHostNameToFolderMapping(kHost, beside(L"atelier").c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS)))
            return giveUp();
        if (SUCCEEDED(web_->get_Settings(&settings))) {
            settings->put_AreDefaultContextMenusEnabled(FALSE);
            settings->put_AreDevToolsEnabled(FALSE);
            settings->put_IsStatusBarEnabled(FALSE);
            Com<ICoreWebView2Settings3> more;
            if (SUCCEEDED(settings->QueryInterface(IID_ICoreWebView2Settings3, reinterpret_cast<void**>(&more)))) more->put_AreBrowserAcceleratorKeysEnabled(FALSE);
            Com<ICoreWebView2Settings8> safe;
            if (SUCCEEDED(settings->QueryInterface(IID_ICoreWebView2Settings8, reinterpret_cast<void**>(&safe)))) safe->put_IsReputationCheckingRequired(FALSE);
        }
        EventRegistrationToken token{};
        web_->add_WebMessageReceived(new Heard(IID_ICoreWebView2WebMessageReceivedEventHandler, [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* message) {
            PWSTR from = nullptr, said = nullptr;
            if (SUCCEEDED(message->get_Source(&from)) && take(from).starts_with(kHome) && SUCCEEDED(message->TryGetWebMessageAsString(&said))) hear(take(said));
            return S_OK;
        }), &token);
        // Cette fenêtre ne montre que l'atelier ; un lien vers le code ou le Store s'ouvre dans le navigateur.
        web_->add_NavigationStarting(new Leaving(IID_ICoreWebView2NavigationStartingEventHandler, [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* move) {
            PWSTR where = nullptr;
            if (FAILED(move->get_Uri(&where)) || !take(where).starts_with(kHome)) move->put_Cancel(TRUE);
            return S_OK;
        }), &token);
        web_->add_NewWindowRequested(new Opening(IID_ICoreWebView2NewWindowRequestedEventHandler, [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* asked) {
            asked->put_Handled(TRUE);
            PWSTR where = nullptr;
            if (FAILED(asked->get_Uri(&where))) return S_OK;
            if (const std::wstring link = take(where); link.starts_with(L"https://github.com/dollyML/") || link.starts_with(kSite)) ShellExecuteW(nullptr, L"open", link.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            return S_OK;
        }), &token);
        fit();
        controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        return web_->Navigate((std::wstring(kHome) + L"index.html").c_str());
    }

    // ————— Ce que la page demande. Son côté : web/src/app.ts —————

    void hear(const std::wstring& message) {
        const std::size_t end = message.find(L'\n');
        const std::wstring_view what = std::wstring_view(message).substr(0, end);
        const std::wstring rest = end == std::wstring::npos ? L"" : message.substr(end + 1);
        if (what == L"bonjour") {
            std::wstring answer = L"bonjour\n" + (id_.empty() ? L"" : toBase64(shelf::read(shelf::pathOf(id_)))) + L"\n";
            for (const std::string& outfit : shelf::outfits()) answer += text::widen(outfit) + L"|";
            web_->PostWebMessageAsString(answer.c_str());
        } else if (what == L"tenues") {
            shelf::setOutfits(core::readOutfits(text::narrow(rest)));
        } else if (what == L"voila") {
            web_->PostWebMessageAsString(wear(fromBase64(rest)) ? L"voila" : L"rate");
        } else if (what == L"fermer") {
            PostMessageW(window_, WM_CLOSE, 0, 0);
        }
    }

    // Range le compagnon et le fait venir. S'il est déjà assis, il se change sur place.
    bool wear(const std::vector<std::uint8_t>& file) {
        const auto payload = core::Payload::parse(file);
        const auto manifest = core::Manifest::of(payload);
        if (!manifest) return false;
        const std::wstring kept = shelf::keep(file, manifest->id);
        if (kept.empty()) return false;
        id_ = manifest->id;
        return start(L"\"" + kept + L"\"");
    }

    void fit() {
        RECT inside{};
        GetClientRect(window_, &inside);
        if (controller_.p) controller_->put_Bounds(inside);
    }

    LRESULT handle(UINT message, WPARAM w, LPARAM l) {
        switch (message) {
            case WM_SIZE:
                if (controller_.p) controller_->put_IsVisible(w != SIZE_MINIMIZED);
                fit();
                return 0;
            case WM_MOVE:
                if (controller_.p) controller_->NotifyParentWindowPositionChanged();
                return 0;
            case WM_SETFOCUS:
                if (controller_.p) controller_->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
                return 0;
            case WM_GETMINMAXINFO: {
                const int dpi = int(GetDpiForWindow(window_));
                reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {MulDiv(420, dpi, 96), MulDiv(480, dpi, 96)};
                return 0;
            }
            case WM_DPICHANGED: {
                const RECT& r = *reinterpret_cast<RECT*>(l);
                SetWindowPos(window_, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_COPYDATA: {
                // On le rouvre depuis le menu d'un autre compagnon : c'est celui-là qu'on veut changer.
                const auto& sent = *reinterpret_cast<const COPYDATASTRUCT*>(l);
                const std::string id(static_cast<const char*>(sent.lpData), sent.cbData);
                if (!id.empty() && id != id_ && web_.p) {
                    id_ = id;
                    web_->Navigate((std::wstring(kHome) + L"index.html").c_str());
                }
                return TRUE;
            }
            case WM_DESTROY:
                window_ = nullptr;
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(window_, message, w, l);
    }

    static LRESULT CALLBACK proc(HWND window, UINT message, WPARAM w, LPARAM l) {
        if (message == WM_NCCREATE) {
            auto* self = static_cast<Workshop*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            self->window_ = window;
            SetWindowLongPtrW(window, GWLP_USERDATA, LONG_PTR(self));
        }
        auto* self = reinterpret_cast<Workshop*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        return self && self->window_ ? self->handle(message, w, l) : DefWindowProcW(window, message, w, l);
    }

    Options options_;
    std::string id_;
    HWND window_ = nullptr;
    Com<ICoreWebView2Controller> controller_;
    Com<ICoreWebView2> web_;
};

}  // namespace

bool available() {
    static const bool here = GetFileAttributesW(beside(L"atelier\\index.html").c_str()) != INVALID_FILE_ATTRIBUTES;
    return here;
}

bool open(const std::string& id) { return available() && start(kCommand + (id.empty() ? L"" : L" " + text::widen(id))); }

void openSite() { ShellExecuteW(nullptr, L"open", kSite, nullptr, nullptr, SW_SHOWNORMAL); }

int run(HINSTANCE instance, const std::string& id) {
    // Une seule fenêtre : la demander encore la ramène devant.
    const HANDLE single = CreateMutexW(nullptr, FALSE, L"Local\\Gribouille-Atelier");
    if (single && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (const HWND there = FindWindowW(kClass, nullptr)) {
            COPYDATASTRUCT wanted{0, DWORD(id.size()), const_cast<char*>(id.data())};
            SendMessageTimeoutW(there, WM_COPYDATA, 0, LPARAM(&wanted), SMTO_ABORTIFHUNG, 2000, nullptr);
            if (IsIconic(there)) ShowWindow(there, SW_RESTORE);
            SetForegroundWindow(there);
        }
        return 0;
    }
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    {
        Workshop workshop(id);
        if (!workshop.open(instance)) openSite();
        else {
            MSG message;
            while (GetMessageW(&message, nullptr, 0, 0) > 0) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
    }
    CoUninitialize();
    if (single) CloseHandle(single);
    return 0;
}

}  // namespace atelier
