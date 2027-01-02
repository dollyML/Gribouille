#pragma once
#include <windows.h>

#include <asyncinfo.h>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>

#include "com.h"

// Le strict nécessaire pour parler aux parties récentes de Windows : mingw n'en fournit pas les en-têtes.
// Les interfaces sont recopiées du SDK (l'ordre des fonctions compte). Elles ne sont pas dans un espace anonyme :
// ne leur voyant aucune implémentation, le compilateur y remplacerait les appels par une erreur.
namespace winrt {

inline constexpr IID kAsyncInfo{0x00000036, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

template <typename T>
struct Later : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown* handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown** handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(T* result) = 0;
};
template <typename T>
struct List : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetAt(UINT32 index, T* item) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(UINT32* size) = 0;
    virtual HRESULT STDMETHODCALLTYPE IndexOf(T item, UINT32* index, boolean* found) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMany(UINT32 start, UINT32 capacity, T* items, UINT32* actual) = 0;
};

struct Text {
    HSTRING value = nullptr;
    Text() = default;
    explicit Text(const wchar_t* text) { WindowsCreateString(text, UINT32(lstrlenW(text)), &value); }
    ~Text() { WindowsDeleteString(value); }
    Text(const Text&) = delete;
    Text& operator=(const Text&) = delete;
};

template <typename T>
bool wait(Later<T>* operation, T& result, DWORD patienceMs) {
    Com<IAsyncInfo> info;
    if (FAILED(operation->QueryInterface(kAsyncInfo, reinterpret_cast<void**>(&info)))) return false;
    AsyncStatus status = Started;
    for (const DWORD start = GetTickCount(); GetTickCount() - start < patienceMs; Sleep(5))
        if (FAILED(info->get_Status(&status)) || status != Started) break;
    return status == Completed && SUCCEEDED(operation->GetResults(&result));
}

}  // namespace winrt
