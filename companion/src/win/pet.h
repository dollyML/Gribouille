#pragma once
#include <windows.h>

#include <string>

#include "../core/behavior.h"
#include "../core/caress.h"
#include "bubble.h"
#include "desktop.h"
#include "settings.h"
#include "sprites.h"

inline constexpr wchar_t kPetClass[] = L"GribouillePet";

// La fenêtre du compagnon : elle relie Windows (souris, écran, minuterie) à son humeur.
class Pet {
public:
    // `command` : ce que Windows lancera pour le faire revenir. `guest` : la mascotte, qui laisse sa place
    // au premier vrai compagnon.
    Pet(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder,
        const std::wstring& command, bool guest);
    ~Pet();

    // S'adressent aux compagnons des autres processus.
    static void greet(const std::string& id);
    static void sendGuestsAway();

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);

    void tick();
    void lookAtDesktop();
    void place();
    void moved(int cursorX);
    void dropped();
    void sayHello();
    void openMenu();
    void showBubble(const std::string& panel, int forMs, bool focus = false);
    void openStartupSettings();
    void bubbleClicked(const std::string& button);
    void render();
    RECT rect() const;

    HWND window_ = nullptr;
    const core::Manifest& manifest_;
    Settings settings_;
    Sprites sprites_;
    Bubble bubble_;
    core::Behavior behavior_;
    core::Caress caress_;
    Canvas canvas_;
    Desktop desktop_;

    std::wstring badge_;  // écrit sur la fenêtre pour que les autres processus la reconnaissent
    bool guest_ = false;
    int x_ = 0, y_ = 0;
    bool hidden_ = false;
    bool pressed_ = false, dragging_ = false;
    POINT pressPoint_{};
    int pressX_ = 0;
    std::int64_t nextLook_ = 0;
    std::int64_t bubbleUntil_ = 0;
    std::string shownAnim_;
    int shownFrame_ = -1;
};
