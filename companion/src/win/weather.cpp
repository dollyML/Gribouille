#include "weather.h"

#include <winhttp.h>

#include <functional>

namespace {

struct Handle {
    HINTERNET h = nullptr;
    ~Handle() {
        if (h) WinHttpCloseHandle(h);
    }
};

std::string download(const char* host, const std::string& path) {
    constexpr std::size_t kMaxSize = 64 * 1024;
    const std::wstring wideHost(host, host + lstrlenA(host)), widePath(path.begin(), path.end());  // de l'ASCII
    const Handle session{WinHttpOpen(L"Gribouille/2", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
    if (!session.h) return {};
    WinHttpSetTimeouts(session.h, 8000, 8000, 8000, 8000);
    const Handle server{WinHttpConnect(session.h, wideHost.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0)};
    if (!server.h) return {};
    const Handle request{WinHttpOpenRequest(server.h, L"GET", widePath.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)};
    if (!request.h || !WinHttpSendRequest(request.h, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(request.h, nullptr)) return {};
    DWORD status = 0, size = sizeof status;
    WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr);
    if (status != 200) return {};
    std::string body;
    char chunk[4096];
    for (DWORD got = 0; body.size() < kMaxSize && WinHttpReadData(request.h, chunk, sizeof chunk, &got) && got;) body.append(chunk, got);
    return body;
}

struct Errand {
    HWND window;
    UINT message;
    std::function<LPARAM()> run;
};

void send(HWND window, UINT message, std::function<LPARAM()> run) {
    auto* errand = new Errand{window, message, std::move(run)};
    const HANDLE thread = CreateThread(
        nullptr, 0,
        [](void* given) -> DWORD {
            auto* e = static_cast<Errand*>(given);
            // Si le compagnon est parti entre-temps, le programme s'arrête : rien à ramasser.
            PostMessageW(e->window, e->message, 0, e->run());
            delete e;
            return 0;
        },
        errand, 0, nullptr);
    if (thread) CloseHandle(thread);
    else delete errand;
}

}  // namespace

namespace online {

void findCity(HWND window, UINT message, const std::string& typed, bool french) {
    send(window, message, [=] { return LPARAM(new std::optional(core::readCity(download(core::kCityHost, core::cityPath(typed, french))))); });
}

void askWeather(HWND window, UINT message, const std::string& latitude, const std::string& longitude) {
    send(window, message, [=] { return LPARAM(new std::optional(core::readWeather(download(core::kWeatherHost, core::weatherPath(latitude, longitude))))); });
}

}  // namespace online
