#include "ears.h"

#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <mmreg.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "../../../engine/beat.h"
#include "../core/senses.h"
#include "com.h"
#include "senses.h"
#include "settings.h"

// Le niveau du son, de 0 à 1. Absent des en-têtes de MinGW, et hors de l'espace anonyme, comme dans startup.cpp :
// sans cela, le compilateur croit que personne ne le fournit et remplace l'appel par une erreur.
namespace abi {
struct Meter : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float* peak) = 0;
};
}  // namespace abi

namespace {

using abi::Meter;
constexpr IID kMeter{0xC02216F6, 0x8C67, 0x4B5B, {0x9D, 0x00, 0xD0, 0x08, 0xE7, 0x3E, 0x00, 0x64}};

constexpr float kSilence = 0.004f;
constexpr int kListenMs = 20, kCheckMs = 250, kCallsMs = 500;

// Ce qui sort des haut-parleurs, tant qu'il y a du son. Fermé, Windows peut se reposer.
class Loopback {
public:
    explicit Loopback(IMMDevice& device) {
        if (FAILED(device.Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client_))) || FAILED(client_->GetMixFormat(&format_)) ||
            FAILED(client_->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 2'000'000, 0, format_, nullptr)) ||
            FAILED(client_->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&capture_))) || FAILED(client_->Start()))
            return;
        // Le format étendu cache le vrai dans le premier nombre de son identifiant.
        const bool extended = format_->wFormatTag == WAVE_FORMAT_EXTENSIBLE;
        const DWORD kind = extended ? reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(format_)->SubFormat.Data1 : format_->wFormatTag;
        bytes_ = format_->wBitsPerSample / 8;
        float_ = kind == WAVE_FORMAT_IEEE_FLOAT && bytes_ == 4;
        ready_ = format_->nChannels > 0 && (float_ || bytes_ == 2 || bytes_ == 3 || bytes_ == 4);
    }
    ~Loopback() {
        if (ready_) client_->Stop();
        if (format_) CoTaskMemFree(format_);
    }
    Loopback(const Loopback&) = delete;
    Loopback& operator=(const Loopback&) = delete;
    bool ready() const { return ready_; }

    // Faux si la sortie a disparu : un casque débranché, par exemple.
    bool read(grib::BeatTracker& tracker, bool ignored) {
        for (UINT32 waiting = 0;;) {
            if (FAILED(capture_->GetNextPacketSize(&waiting))) return false;
            if (!waiting) return true;
            BYTE* data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            UINT64 when = 0;
            if (FAILED(capture_->GetBuffer(&data, &frames, &flags, nullptr, &when))) return false;
            mono_.resize(frames);
            for (UINT32 i = 0; i < frames; ++i) mono_[i] = flags & AUDCLNT_BUFFERFLAGS_SILENT ? 0.f : sample(data + std::size_t(i) * format_->nBlockAlign);
            capture_->ReleaseBuffer(frames);
            // L'heure donnée par Windows est celle du premier échantillon.
            const int rate = int(format_->nSamplesPerSec);
            if (!ignored) tracker.feed(mono_.data(), mono_.size(), rate, double(when) / 1e7 + double(frames) / rate);
        }
    }

private:
    float sample(const BYTE* frame) const {
        const int channels = std::min<int>(format_->nChannels, 2);
        float sum = 0;
        for (int c = 0; c < channels; ++c) {
            const BYTE* at = frame + c * bytes_;
            if (float_) sum += *reinterpret_cast<const float*>(at);
            else if (bytes_ == 2) sum += float(*reinterpret_cast<const std::int16_t*>(at)) / 32768;
            else {
                std::int32_t value = 0;
                for (int b = 0; b < bytes_; ++b) value |= std::int32_t(std::uint32_t(at[b]) << (8 * (4 - bytes_ + b)));
                sum += float(value) / 2147483648.f;
            }
        }
        return sum / float(channels);
    }

    Com<IAudioClient> client_;
    Com<IAudioCaptureClient> capture_;
    WAVEFORMATEX* format_ = nullptr;
    int bytes_ = 0;
    bool float_ = false, ready_ = false;
    std::vector<float> mono_;
};

std::wstring nameOf(IMMDevice& device) {
    LPWSTR id = nullptr;
    const std::wstring name = SUCCEEDED(device.GetId(&id)) && id ? id : L"";
    CoTaskMemFree(id);
    return name;
}

float peakOf(IMMDevice& device) {
    Com<Meter> meter;
    float peak = 0;
    if (FAILED(device.Activate(kMeter, CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&meter)))) return 0;
    meter->GetPeakValue(&peak);
    return peak;
}

template <typename Each>
void sessionsOf(IMMDevice& device, bool quietToo, Each&& each) {
    Com<IAudioSessionManager2> manager;
    Com<IAudioSessionEnumerator> list;
    int count = 0;
    if (FAILED(device.Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&manager))) ||
        FAILED(manager->GetSessionEnumerator(&list)) || FAILED(list->GetCount(&count)))
        return;
    for (int i = 0; i < count; ++i) {
        Com<IAudioSessionControl> control;
        Com<IAudioSessionControl2> more;
        AudioSessionState state = AudioSessionStateInactive;
        DWORD process = 0;
        if (FAILED(list->GetSession(i, &control)) || FAILED(control->GetState(&state)) || (!quietToo && state != AudioSessionStateActive) ||
            FAILED(control->QueryInterface(__uuidof(IAudioSessionControl2), reinterpret_cast<void**>(&more))) || more->IsSystemSoundsSession() == S_OK || FAILED(more->GetProcessId(&process)) ||
            process == GetCurrentProcessId())
            continue;
        each(*control.p, process);
    }
}

// Passe en revue les programmes qui se servent d'un micro, ou d'une sortie, en ce moment.
template <typename Each>
void sessions(IMMDeviceEnumerator& devices, EDataFlow flow, Each&& each, bool quietToo = false) {
    Com<IMMDeviceCollection> all;
    UINT count = 0;
    if (FAILED(devices.EnumAudioEndpoints(flow, DEVICE_STATE_ACTIVE, &all)) || FAILED(all->GetCount(&count))) return;
    for (UINT i = 0; i < count; ++i) {
        Com<IMMDevice> device;
        if (SUCCEEDED(all->Item(i, &device))) sessionsOf(*device.p, quietToo, each);
    }
}

// Le volume de chaque programme, comme dans le mélangeur de Windows, qui s'en souvient d'un jour à l'autre :
// ce qu'il baisse est donc noté d'abord, pour être remonté même si l'ordinateur s'éteint au milieu.
constexpr float kHushed = 0.35f;
constexpr std::size_t kMostMissing = 8000;  // en lettres : une application jamais revenue finit par s'oublier

std::wstring nameOf(IAudioSessionControl& control) {
    Com<IAudioSessionControl2> more;
    LPWSTR id = nullptr;
    if (FAILED(control.QueryInterface(__uuidof(IAudioSessionControl2), reinterpret_cast<void**>(&more))) || FAILED(more->GetSessionIdentifier(&id)) || !id) return {};
    const std::wstring name = id;
    CoTaskMemFree(id);
    return name;
}

void lower(IMMDeviceEnumerator& devices, const std::vector<DWORD>& callers) {
    std::wstring list = shared::lowered();  // une application partie pendant l'appel d'avant y attend encore
    std::vector<std::pair<std::wstring, float>> chosen;
    const auto visit = [&](auto&& act) {
        sessions(devices, eRender, [&](IAudioSessionControl& control, DWORD process) {
            if (std::any_of(callers.begin(), callers.end(), [&](DWORD caller) { return senses::sameFamily(process, caller); }) || senses::callsFrom(process)) return;
            Com<Meter> meter;
            Com<ISimpleAudioVolume> volume;
            if (SUCCEEDED(control.QueryInterface(kMeter, reinterpret_cast<void**>(&meter))) && SUCCEEDED(control.QueryInterface(__uuidof(ISimpleAudioVolume), reinterpret_cast<void**>(&volume)))) act(control, *meter.p, *volume.p);
        });
    };
    visit([&](IAudioSessionControl& control, Meter& meter, ISimpleAudioVolume& volume) {
        float peak = 0, level = 0;
        const std::wstring name = nameOf(control);
        if (name.empty() || list.find(L"\t" + name + L"\n") != std::wstring::npos || FAILED(meter.GetPeakValue(&peak)) || peak < kSilence || FAILED(volume.GetMasterVolume(&level)) || level < 0.05f) return;
        chosen.push_back({name, level});
        list += std::to_wstring(int(level * 1000 + 0.5f)) + L"\t" + name + L"\n";
    });
    if (chosen.empty()) return;
    shared::setLowered(list);
    visit([&](IAudioSessionControl& control, Meter&, ISimpleAudioVolume& volume) {
        const std::wstring name = nameOf(control);
        for (const auto& [wanted, level] : chosen)
            if (wanted == name) volume.SetMasterVolume(level * kHushed, nullptr);
    });
}

// Chacun retrouve son volume, sauf si on y a touché entre-temps. Une application fermée pendant l'appel le retrouvera
// à son retour. Vrai s'il en manque encore.
bool raise(IMMDeviceEnumerator& devices) {
    const std::wstring list = shared::lowered();
    if (list.empty()) return false;
    std::vector<std::wstring> back;
    sessions(devices, eRender, [&](IAudioSessionControl& control, DWORD) {
        const std::wstring name = nameOf(control);
        const std::size_t at = name.empty() ? std::wstring::npos : list.find(L"\t" + name + L"\n");
        if (at == std::wstring::npos) return;
        const std::size_t from = at ? list.rfind(L'\n', at - 1) : std::wstring::npos;
        back.push_back(name);
        const float before = float(_wtoi(list.c_str() + (from == std::wstring::npos ? 0 : from + 1))) / 1000;
        Com<ISimpleAudioVolume> volume;
        float level = 0;
        if (FAILED(control.QueryInterface(__uuidof(ISimpleAudioVolume), reinterpret_cast<void**>(&volume))) || FAILED(volume->GetMasterVolume(&level)) || std::fabs(level - before * kHushed) > 0.02f) return;
        volume->SetMasterVolume(before, nullptr);
    }, true);
    std::wstring missing;
    for (std::size_t from = 0, end; (end = list.find(L'\n', from)) != std::wstring::npos && missing.size() < kMostMissing; from = end + 1) {
        const std::wstring line = list.substr(from, end - from);
        if (std::find(back.begin(), back.end(), line.substr(std::min(line.size(), line.find(L'\t') + 1))) == back.end()) missing += line + L"\n";
    }
    if (missing != list) shared::setLowered(missing);
    return !missing.empty();
}

}  // namespace

Ears::~Ears() { stop(); }

void Ears::stop() {
    if (!thread_.joinable()) return;
    quit_ = true;
    thread_.join();
    sound_ = music_ = ringing_ = talking_ = false;
}

void Ears::allow(bool sound, bool music, bool calls, bool hush) {
    wantMusic_ = music, wantCalls_ = calls, wantHush_ = hush && calls;
    if (!music) music_ = false;
    if (!calls) ringing_ = talking_ = false;
    if (!sound && !music && !calls) return stop();
    if (thread_.joinable()) return;
    quit_ = false;
    thread_ = std::thread([this] { run(); });
}

double Ears::beat(double now) const {
    const std::lock_guard<std::mutex> guard(lock_);
    return count_ + (now - at_) / double(tempo_);
}

void Ears::run() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return;
    {
        Com<IMMDeviceEnumerator> devices;
        CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&devices));
        grib::BeatTracker tracker;
        core::Bell bell;
        std::unique_ptr<Loopback> loopback;
        std::wstring output;  // la sortie écoutée
        bool hushed = false, missing = wantHush_ && devices.p && raise(*devices.p);  // resté d'une fois d'avant
        ULONGLONG nextRaise = 0, nextCheck = 0, nextCalls = 0, lastSound = 0, soundSince = 0;
        while (!quit_ && devices.p) {
            const ULONGLONG time = GetTickCount64();
            if (time >= nextCheck) {
                // Un simple coup d'œil au niveau du son : il n'ouvre rien tant que tout est silencieux.
                nextCheck = time + kCheckMs;
                Com<IMMDevice> device;
                const bool there = SUCCEEDED(devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &device));
                if (there && !ignored_ && peakOf(*device.p) > kSilence) {
                    if (!soundSince || time - lastSound > 3000) soundSince = time;
                    lastSound = time;
                }
                // Pendant un appel, ce qui sort des haut-parleurs ne le regarde pas.
                const bool silent = talking_ || ringing_ || !lastSound || time - lastSound > 4000;
                if (silent) soundSince = 0;
                sound_ = soundSince && time - soundSince > 15000;
                if (!wantMusic_ || silent) {
                    loopback.reset(), tracker.reset();
                    music_ = false;
                } else if (const std::wstring name = there ? nameOf(*device.p) : output; there && (!loopback || name != output)) {
                    // Un casque vient d'être branché ? La musique est passée de ce côté, et lui aussi.
                    loopback = std::make_unique<Loopback>(*device.p);
                    output = name, tracker.reset();
                    if (!loopback->ready()) loopback.reset(), nextCheck = time + 5000;
                }
            }
            if (loopback) {
                if (!loopback->read(tracker, ignored_)) loopback.reset(), tracker.reset();
                LARGE_INTEGER ticks, each;
                QueryPerformanceCounter(&ticks), QueryPerformanceFrequency(&each);
                const double now = double(ticks.QuadPart) / double(each.QuadPart);
                const std::lock_guard<std::mutex> guard(lock_);
                count_ = tracker.beat(now), at_ = now, tempo_ = tracker.tempo(), music_ = tracker.music() && wantMusic_;
            }
            if (wantCalls_ && time >= nextCalls) {
                nextCalls = time + (bell.ringing() ? kCheckMs : kCallsMs);
                // Quelqu'un parle déjà ? On regarde seulement quel programme tient le micro, jamais ce qu'il entend.
                bool talking = false, loud = false;
                std::vector<DWORD> callers;
                sessions(*devices.p, eCapture, [&](IAudioSessionControl&, DWORD process) {
                    const core::Program kind = core::programOf(senses::pathOf(process));
                    if (kind != core::Program::Call && kind != core::Program::Browser && !senses::callsFrom(process)) return;
                    talking = true;
                    callers.push_back(process);
                });
                const DWORD front = senses::frontProcess();
                sessions(*devices.p, eRender, [&](IAudioSessionControl& control, DWORD process) {
                    if (loud || !senses::callsFrom(process) || senses::sameFamily(process, front)) return;
                    Com<Meter> meter;
                    float peak = 0;
                    if (SUCCEEDED(control.QueryInterface(kMeter, reinterpret_cast<void**>(&meter)))) meter->GetPeakValue(&peak);
                    loud = peak > kSilence;
                });
                bell.hear(double(time) / 1000, loud, talking);
                talking_ = talking, ringing_ = bell.ringing();
                // À chaque fois : une musique a des silences, et une autre peut commencer au milieu de l'appel.
                if (talking && wantHush_) {
                    hushed = true, lower(*devices.p, callers);
                } else if (hushed) {
                    hushed = false, missing = raise(*devices.p);
                } else if (missing && time >= nextRaise) {
                    nextRaise = time + 5000, missing = raise(*devices.p);
                }
            }
            Sleep(loopback ? kListenMs : kCheckMs);
        }
        if (hushed && devices.p) raise(*devices.p);
    }
    CoUninitialize();
}
