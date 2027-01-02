// Écoute l'ordinateur avec les oreilles de l'application, et écrit ce qu'elle entend.
#include <windows.h>
#include <mmsystem.h>
#include <initguid.h>
#include <mmdeviceapi.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "../companion/src/win/com.h"
#include "../companion/src/win/ears.h"

struct Meter : IUnknown { virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float* peak) = 0; };
constexpr IID kMeter{0xC02216F6, 0x8C67, 0x4B5B, {0x9D, 0x00, 0xD0, 0x08, 0xE7, 0x3E, 0x00, 0x64}};
double seconds() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f); return double(t.QuadPart) / double(f.QuadPart); }

// Où il est tombé, s'il tombe.
LONG CALLBACK fallen(EXCEPTION_POINTERS* what) {
    const DWORD code = what->ExceptionRecord->ExceptionCode;
    if (code < 0xC0000000) return EXCEPTION_CONTINUE_SEARCH;
    char* base = reinterpret_cast<char*>(GetModuleHandleW(nullptr));
    printf("ERREUR %lx à %p (programme %p) lecture/écriture %llx à %llx\n", code, what->ExceptionRecord->ExceptionAddress, base, what->ExceptionRecord->ExceptionInformation[0], what->ExceptionRecord->ExceptionInformation[1]);
    void* frames[40];
    const int count = CaptureStackBackTrace(0, 40, frames, nullptr);
    for (int i = 0; i < count; ++i) {
        HMODULE module = nullptr;
        char name[300] = "";
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(frames[i]), &module);
        GetModuleFileNameA(module, name, 300);
        printf("  %s + %llx\n", name, (unsigned long long)(static_cast<char*>(frames[i]) - reinterpret_cast<char*>(module)));
    }
    fflush(stdout);
    ExitProcess(3);
}

#include <string>
namespace shared { std::wstring lowered() { return {}; } void setLowered(const std::wstring&) {} }
int main(int argc, char** argv) {
    AddVectoredExceptionHandler(1, fallen);
    setvbuf(stdout, nullptr, _IONBF, 0);
    const double length = argc > 1 ? atof(argv[1]) : 30;
    timeBeginPeriod(1);
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Ears ears;
    ears.allow(true, true, true, true);
    Com<IMMDeviceEnumerator> devices;
    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&devices));
    Com<IMMDevice> device;
    Com<Meter> meter;
    const bool there = SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &device));
    if (there) device->Activate(kMeter, CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&meter));
    printf("sortie %s, niveau %s\n", there ? "oui" : "NON", meter.p ? "oui" : "NON");
    const double start = seconds();
    double next = 0, last = 0, musicAt = -1, soundAt = -1, ringAt = -1, talkAt = -1;
    float before = 0, loudest = 0;
    std::vector<double> errors;
    for (double t = 0; t < length; t = seconds() - start) {
        float peak = 0;
        if (meter.p) meter->GetPeakValue(&peak);
        loudest = std::max(loudest, peak);
        // Le début d'un coup, tel qu'il sort des haut-parleurs : il doit tomber sur un temps.
        if (peak > 0.45f && before < 0.45f && t - last > 0.2) {
            last = t;
            if (ears.music()) errors.push_back(std::remainder(ears.beat(seconds()), 1.0) * ears.tempo() * 1000);
        }
        before = peak;
        if (musicAt < 0 && ears.music()) musicAt = t;
        if (soundAt < 0 && ears.sound()) soundAt = t;
        if (ringAt < 0 && ears.ringing()) ringAt = t;
        if (talkAt < 0 && ears.talking()) talkAt = t;
        if (t >= next) {
            next += 2;
            printf("%5.1f s  niveau %.2f  son %d  musique %d  %.1f battements/min  sonne %d  parle %d\n", t, loudest, ears.sound(), ears.music(), 60 / ears.tempo(), ears.ringing(), ears.talking());
            loudest = 0;
        }
        Sleep(2);
    }
    double sum = 0, worst = 0;
    for (double e : errors) sum += e, worst = std::max(worst, std::fabs(e));
    printf("BILAN  son %.1f s  musique %.1f s  sonnerie %.1f s  appel %.1f s  coups %d  décalage moyen %.0f ms, pire %.0f ms\n", soundAt, musicAt, ringAt, talkAt, int(errors.size()), errors.empty() ? 0 : sum / double(errors.size()), worst);
    for (std::size_t i = 0; i < errors.size() && i < 40; ++i) printf("%.0f ", errors[i]);
    printf("\n");
    fflush(stdout);
    ears.allow(false, false, false, false);
}
