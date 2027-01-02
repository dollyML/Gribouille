#include "pocket.h"

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>

#include "../core/files.h"
#include "com.h"
#include "disk.h"
#include "text.h"

namespace pocket {
namespace {

std::wstring home() {
    PWSTR path = nullptr;
    std::wstring found;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_DONT_VERIFY, nullptr, &path))) found = std::wstring(path) + L"\\Gribouille";
    CoTaskMemFree(path);
    if (!found.empty()) CreateDirectoryW(found.c_str(), nullptr);
    return found.empty() ? found : found + L"\\poche.txt";
}

void store(const std::vector<std::wstring>& paths) {
    std::string text;
    for (const std::wstring& path : paths) text += text::narrow(path) + "\n";
    const HANDLE file = CreateFileW(home().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(file, text.data(), DWORD(text.size()), &written, nullptr);
    CloseHandle(file);
}

bool same(const std::wstring& a, const std::wstring& b) { return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL; }

std::vector<std::wstring> filesIn(IDataObject* data) {
    FORMATETC wanted{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    STGMEDIUM medium{};
    std::vector<std::wstring> paths;
    if (FAILED(data->GetData(&wanted, &medium))) return paths;
    const auto drop = static_cast<HDROP>(medium.hGlobal);
    for (UINT i = 0, count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0); i < count; ++i) {
        std::wstring path(DragQueryFileW(drop, i, nullptr, 0) + 1, L'\0');
        path.resize(DragQueryFileW(drop, i, path.data(), UINT(path.size())));
        if (!path.empty()) paths.push_back(std::move(path));
    }
    ReleaseStgMedium(&medium);
    return paths;
}

bool give(HWND window, UINT format, const void* bytes, std::size_t size) {
    const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory) return false;
    CopyMemory(GlobalLock(memory), bytes, size);
    GlobalUnlock(memory);
    // Un autre programme le tient parfois un instant.
    bool open = false;
    for (int i = 0; i < 10 && !open; ++i, open ? void() : Sleep(20)) open = OpenClipboard(window) != 0;
    const bool ok = open && EmptyClipboard() && SetClipboardData(format, memory);
    if (open) CloseClipboard();
    if (!ok) GlobalFree(memory);
    return ok;
}

// La souris lâchée dépose, Échap annule.
class Hand final : public IDropSource {
public:
    virtual ~Hand() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** object) override {
        if (id != IID_IUnknown && id != IID_IDropSource) return *object = nullptr, E_NOINTERFACE;
        return *object = static_cast<IDropSource*>(this), S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }  // il ne vit que le temps du trajet
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL escaped, DWORD keys) override { return escaped ? DRAGDROP_S_CANCEL : keys & MK_LBUTTON ? S_OK : DRAGDROP_S_DROP; }
    HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD) override { return DRAGDROP_S_USEDEFAULTCURSORS; }
};

}  // namespace

std::vector<std::wstring> list() {
    std::vector<std::wstring> paths;
    const HANDLE file = CreateFileW(home().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return paths;
    std::string text(std::min<DWORD>(GetFileSize(file, nullptr), 1 << 20), '\0');
    DWORD read = 0;
    if (!ReadFile(file, text.data(), DWORD(text.size()), &read, nullptr)) read = 0;
    CloseHandle(file);
    text.resize(read);
    for (std::size_t from = 0, end; (end = text.find('\n', from)) != std::string::npos && paths.size() < kRoom; from = end + 1)
        if (end > from) paths.push_back(text::widen(std::string_view(text).substr(from, end - from)));
    return paths;
}

std::size_t keep(const std::vector<std::wstring>& paths) {
    std::vector<std::wstring> all = list();
    std::size_t kept = 0;
    for (const std::wstring& path : paths) {
        const bool here = std::any_of(all.begin(), all.end(), [&](const std::wstring& one) { return same(one, path); });
        if (!here && all.size() >= kRoom) continue;
        if (!here) all.push_back(path);
        ++kept;
    }
    store(all);
    return kept;
}

void take(const std::wstring& path) {
    std::vector<std::wstring> all = list();
    std::erase_if(all, [&](const std::wstring& one) { return same(one, path); });
    store(all);
}

void empty() { DeleteFileW(home().c_str()); }

bool copyFiles(HWND window, const std::vector<std::wstring>& paths) {
    std::wstring names;
    for (const std::wstring& path : paths) names += path, names += L'\0';
    names += L'\0';
    std::vector<BYTE> bytes(sizeof(DROPFILES) + names.size() * sizeof(wchar_t));
    DROPFILES head{};
    head.pFiles = sizeof head, head.fWide = TRUE;
    CopyMemory(bytes.data(), &head, sizeof head);
    CopyMemory(bytes.data() + sizeof head, names.data(), names.size() * sizeof(wchar_t));
    return !paths.empty() && give(window, CF_HDROP, bytes.data(), bytes.size());
}

bool copyText(HWND window, const std::wstring& text) { return give(window, CF_UNICODETEXT, text.c_str(), (text.size() + 1) * sizeof(wchar_t)); }

bool dragOut(HWND window, const std::vector<std::wstring>& paths) {
    std::vector<PIDLIST_ABSOLUTE> items;
    for (const std::wstring& path : paths)
        if (const PIDLIST_ABSOLUTE item = ILCreateFromPathW(path.c_str())) items.push_back(item);
    Com<IShellFolder> parent;
    Com<IShellItemArray> all;  // ils peuvent venir de dossiers différents
    Com<IDataObject> data;
    PCUITEMID_CHILD child = nullptr;
    if (items.size() == 1 && SUCCEEDED(SHBindToParent(items[0], IID_PPV_ARGS(&parent), &child))) parent->GetUIObjectOf(window, 1, &child, IID_IDataObject, nullptr, reinterpret_cast<void**>(&data));
    else if (!items.empty() && SUCCEEDED(SHCreateShellItemArrayFromIDLists(UINT(items.size()), const_cast<LPCITEMIDLIST*>(items.data()), &all))) all->BindToHandler(nullptr, BHID_DataObject, IID_PPV_ARGS(&data));
    for (const PIDLIST_ABSOLUTE item : items) ILFree(item);
    Hand hand;
    DWORD effect = DROPEFFECT_NONE;
    return data.p && SHDoDragDrop(window, data.p, &hand, DROPEFFECT_COPY | DROPEFFECT_LINK, &effect) == DRAGDROP_S_DROP && effect != DROPEFFECT_NONE;
}

// ————— Ce qu'on dépose sur lui —————

HRESULT Basket::QueryInterface(REFIID id, void** object) {
    if (id != IID_IUnknown && id != IID_IDropTarget) return *object = nullptr, E_NOINTERFACE;
    *object = static_cast<IDropTarget*>(this);
    return S_OK;
}

DWORD Basket::effect(DWORD allowed) const { return !files_ ? DROPEFFECT_NONE : allowed & DROPEFFECT_COPY ? DROPEFFECT_COPY : allowed & DROPEFFECT_LINK; }

HRESULT Basket::DragEnter(IDataObject* data, DWORD, POINTL, DWORD* result) {
    FORMATETC wanted{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    files_ = data && data->QueryGetData(&wanted) == S_OK;
    *result = effect(*result);
    if (*result) over_();
    return S_OK;
}
HRESULT Basket::DragOver(DWORD, POINTL, DWORD* result) { return *result = effect(*result), S_OK; }
HRESULT Basket::DragLeave() { return files_ = false, S_OK; }
HRESULT Basket::Drop(IDataObject* data, DWORD, POINTL, DWORD* result) {
    *result = effect(*result);
    files_ = false;
    if (*result == DROPEFFECT_NONE || !data) return S_OK;
    std::vector<std::wstring> paths = filesIn(data);
    if (paths.empty()) *result = DROPEFFECT_NONE;
    else given_(std::move(paths));
    return S_OK;
}

}  // namespace pocket
