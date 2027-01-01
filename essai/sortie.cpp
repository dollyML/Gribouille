// Les sorties du son : sans argument, leur liste ; avec un numéro, celle-là devient la sortie choisie, comme quand on branche un casque.
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>

#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <initializer_list>

// Ce que fait le panneau « Son » de Windows, qui n'est pas documenté.
struct Policy : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE a() = 0;
    virtual HRESULT STDMETHODCALLTYPE b() = 0;
    virtual HRESULT STDMETHODCALLTYPE c() = 0;
    virtual HRESULT STDMETHODCALLTYPE d() = 0;
    virtual HRESULT STDMETHODCALLTYPE e() = 0;
    virtual HRESULT STDMETHODCALLTYPE f() = 0;
    virtual HRESULT STDMETHODCALLTYPE g() = 0;
    virtual HRESULT STDMETHODCALLTYPE h() = 0;
    virtual HRESULT STDMETHODCALLTYPE i() = 0;
    virtual HRESULT STDMETHODCALLTYPE j() = 0;
    virtual HRESULT STDMETHODCALLTYPE SetDefaultEndpoint(PCWSTR id, ERole role) = 0;
};
constexpr CLSID kPolicy{0x870af99c, 0x171d, 0x4f9e, {0xaf, 0x0d, 0xe6, 0x3d, 0xf4, 0x0c, 0x2b, 0xc9}};
constexpr IID kPolicyId{0xf8679f50, 0x850a, 0x41cf, {0x9c, 0x72, 0x43, 0x0f, 0x29, 0x02, 0x90, 0xc8}};

int main(int argc, char** argv) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* devices = nullptr;
    IMMDeviceCollection* all = nullptr;
    IMMDevice* chosen = nullptr;
    LPWSTR current = nullptr;
    UINT count = 0;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&devices)))) return printf("pas de son\n"), 1;
    if (SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &chosen))) chosen->GetId(&current);
    devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &all);
    all->GetCount(&count);
    const int wanted = argc > 1 ? atoi(argv[1]) : -1;
    for (UINT n = 0; n < count; ++n) {
        IMMDevice* device = nullptr;
        IPropertyStore* store = nullptr;
        LPWSTR id = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);
        all->Item(n, &device), device->GetId(&id), device->OpenPropertyStore(STGM_READ, &store);
        store->GetValue(PKEY_Device_FriendlyName, &name);
        printf("%u %ls%s\n", n, name.pwszVal ? name.pwszVal : L"?", current && !wcscmp(id, current) ? " (choisie)" : "");
        if (int(n) != wanted) continue;
        Policy* policy = nullptr;
        HRESULT got = CoCreateInstance(kPolicy, nullptr, CLSCTX_ALL, kPolicyId, reinterpret_cast<void**>(&policy));
        if (SUCCEEDED(got))
            for (const ERole role : {eConsole, eMultimedia, eCommunications}) got = policy->SetDefaultEndpoint(id, role);
        printf("choisie : %lx\n", (unsigned long)got);
    }
    return 0;
}
