// Dit l'état des micros et le volume de chaque programme : volumes.exe <fichier>
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <audiopolicy.h>
#include <cstdio>
#include <initializer_list>
int main(int c, char** v) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    FILE* f = fopen(v[c - 1], "w");
    IMMDeviceEnumerator* e = nullptr;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&e);
    for (EDataFlow flow : {eCapture, eRender}) {
        IMMDeviceCollection* all = nullptr; UINT n = 0;
        e->EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &all); all->GetCount(&n);
        for (UINT i = 0; i < n; ++i) {
            IMMDevice* d = nullptr; all->Item(i, &d);
            if (flow == eCapture) { IAudioEndpointVolume* ev = nullptr; BOOL m = 0; d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, (void**)&ev); ev->GetMute(&m); fprintf(f, "micro %u muet=%d\n", i, m); }
            IAudioSessionManager2* m = nullptr; IAudioSessionEnumerator* l = nullptr; int k = 0;
            d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**)&m); m->GetSessionEnumerator(&l); l->GetCount(&k);
            for (int j = 0; j < k; ++j) {
                IAudioSessionControl* s = nullptr; l->GetSession(j, &s); IAudioSessionControl2* s2 = nullptr; s->QueryInterface(__uuidof(IAudioSessionControl2), (void**)&s2); ISimpleAudioVolume* sv = nullptr; s->QueryInterface(__uuidof(ISimpleAudioVolume), (void**)&sv);
                DWORD p = 0; s2->GetProcessId(&p); float vol = 0; sv->GetMasterVolume(&vol); AudioSessionState st; s->GetState(&st);
                fprintf(f, "%s pid=%lu etat=%d volume=%d\n", flow == eCapture ? "ecoute" : "son", p, int(st), int(vol * 100 + .5f));
            }
        }
    }
    fclose(f);
}
