#include "tidy.h"

#include <algorithm>

#include "senses.h"

namespace {

constexpr float kGlideMs = 420;
constexpr ULONGLONG kSettleMs = 700;  // le temps laissé à une application lente pour prendre sa dernière taille

core::Box workArea() {
    RECT r{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0);
    return {int(r.left), int(r.top), int(r.right), int(r.bottom)};
}

bool same(const core::Box& a, const core::Box& b) { return std::abs(a.left - b.left) < 2 && std::abs(a.top - b.top) < 2 && std::abs(a.right - b.right) < 2 && std::abs(a.bottom - b.bottom) < 2; }

// Windows compte aussi l'ombre invisible autour des fenêtres : on la rajoute pour que les bords qu'on voit tombent juste.
// Sans attendre l'application : même figée, elle ne nous fige pas.
bool put(HWND window, const core::Box& box) {
    RECT whole{};
    core::Box seen;
    if (!GetWindowRect(window, &whole) || !senses::boxOf(window, seen)) return false;
    const int left = box.left + int(whole.left) - seen.left, top = box.top + int(whole.top) - seen.top, right = box.right + int(whole.right) - seen.right, bottom = box.bottom + int(whole.bottom) - seen.bottom;
    return SetWindowPos(window, nullptr, left, top, right - left, bottom - top, SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS) != 0;
}

// Agrandie, une fenêtre ne bouge pas : elle redevient ordinaire à la même place, sans qu'on voie de saut.
void release(HWND window, const core::Box& box) {
    if (!IsZoomed(window)) return;
    WINDOWPLACEMENT place{};
    place.length = sizeof place;
    if (!GetWindowPlacement(window, &place)) return;
    const core::Box area = workArea();
    MONITORINFO monitor{};
    monitor.cbSize = sizeof monitor;
    GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor);
    const LONG x = monitor.rcWork.left - monitor.rcMonitor.left, y = monitor.rcWork.top - monitor.rcMonitor.top;  // ces positions ne comptent pas la barre des tâches
    place.showCmd = SW_SHOWNOACTIVATE, place.flags = WPF_ASYNCWINDOWPLACEMENT;
    place.rcNormalPosition = {std::max(box.left, area.left) - x, std::max(box.top, area.top) - y, std::min(box.right, area.right) - x, std::min(box.bottom, area.bottom) - y};
    SetWindowPlacement(window, &place);
}

}  // namespace

std::vector<HWND> Tidy::movable() {
    std::vector<HWND> found;
    const HMONITOR main = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
    for (const core::Pane& pane : senses::openWindows()) {
        const HWND window = HWND(std::intptr_t(pane.id));
        const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
        if (!(style & WS_THICKFRAME) || GetWindow(window, GW_OWNER) || !IsWindowEnabled(window) || IsHungAppWindow(window) || GetWindowTextLengthW(window) == 0) continue;
        if (GetWindowLongPtrW(window, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE) || MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST) != main) continue;
        // Une application lancée en administrateur ne se laisse pas toucher : on l'ignore.
        if (!SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS)) continue;
        found.push_back(window);
    }
    return found;
}

void Tidy::arrange(int count, int dpi) {
    std::vector<HWND> windows = movable();
    if (count < 2 || int(windows.size()) < count) return;
    windows.resize(std::size_t(count));
    std::vector<core::Box> boxes;
    std::vector<Before> before;
    for (const HWND window : windows) {
        Before one;
        one.window = window, one.placement.length = sizeof one.placement;
        if (!senses::boxOf(window, one.box) || !GetWindowPlacement(window, &one.placement)) return;
        boxes.push_back(one.box), before.push_back(one);
    }
    const std::vector<core::Box> places = core::places(workArea(), count, MulDiv(8, dpi, 96));
    const std::vector<std::size_t> seats = core::seats(boxes, places);
    if (seats.empty()) return;
    std::vector<Trip> trips;
    for (std::size_t i = 0; i < windows.size(); ++i) {
        release(windows[i], boxes[i]);
        trips.push_back({windows[i], boxes[i], places[seats[i]], boxes[i]});
    }
    before_ = std::move(before);
    start(std::move(trips));
}

bool Tidy::restorable() const {
    return std::any_of(before_.begin(), before_.end(), [](const Before& one) { return IsWindow(one.window) && !IsIconic(one.window); });
}

void Tidy::restore() {
    std::vector<Trip> trips;
    for (const Before& one : before_) {
        core::Box box;
        if (!senses::boxOf(one.window, box)) continue;
        if (one.placement.showCmd == SW_SHOWMAXIMIZED) {
            // Agrandie comme avant, et son bouton « Restaurer » lui rend son ancienne taille.
            WINDOWPLACEMENT place = one.placement;
            place.flags = WPF_ASYNCWINDOWPLACEMENT;
            SetWindowPlacement(one.window, &place);
            continue;
        }
        release(one.window, box);
        trips.push_back({one.window, box, one.box, box});
    }
    before_.clear();
    start(std::move(trips));
}

void Tidy::start(std::vector<Trip> trips) {
    trips_ = std::move(trips), since_ = GetTickCount64();
    BOOL animated = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animated, 0);
    if (!animated) since_ -= ULONGLONG(kGlideMs);  // les animations sont coupées dans Windows : elles y vont d'un coup
}

void Tidy::step() {
    if (trips_.empty()) return;
    const ULONGLONG passed = GetTickCount64() - since_;
    const float t = float(passed) / kGlideMs;
    bool done = true;
    for (Trip& trip : trips_) {
        core::Box now;
        if (trip.settled || !senses::boxOf(trip.window, now)) continue;  // fermée ou réduite entre-temps
        if (IsZoomed(trip.window)) {
            // Elle n'a pas fini de redevenir ordinaire, ou on vient de l'agrandir à la main.
            if (same(trip.sent, trip.from) && passed < ULONGLONG(kGlideMs) + kSettleMs) done = false;
            continue;
        }
        if (t >= 1 && now.left == trip.to.left && now.top == trip.to.top && now.right == trip.to.right && now.bottom == trip.to.bottom) {
            trip.settled = true;
            continue;
        }
        if (passed > ULONGLONG(kGlideMs) + kSettleMs) {
            // Elle refuse d'être si petite : qu'elle reste au moins dans l'écran.
            if (const core::Box kept = core::keptInside(now, workArea()); !same(now, kept)) put(trip.window, kept);
            trip.settled = true;
            continue;
        }
        done = false;
        // Une application lente n'a pas encore fait l'image d'avant : inutile de lui en demander une autre.
        if (t < 1 && !same(trip.sent, trip.from) && !same(now, trip.sent)) continue;
        const core::Box next = core::glide(trip.from, trip.to, t);
        if (same(next, trip.sent) && t < 1) continue;
        if (trip.last) continue;  // sa vraie place est déjà demandée
        if (put(trip.window, next)) trip.sent = next, trip.last = t >= 1;
        else trip.settled = true;
    }
    if (done) trips_.clear();
}
