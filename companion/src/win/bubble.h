#pragma once
#include <windows.h>

#include <functional>
#include <string>

#include "menu.h"

// La bulle posée au-dessus du compagnon, ou à côté de lui : ce qu'il dit, ou une page du menu.
class Bubble {
public:
    Bubble(HINSTANCE instance, Letters& letters);
    ~Bubble();
    Bubble(const Bubble&) = delete;
    Bubble& operator=(const Bubble&) = delete;

    // `focus` : la bulle prend le clavier et se ferme quand on clique ailleurs.
    // Faux s'il s'est tu pour ne pas parler par-dessus un voisin.
    bool show(Sheet sheet, bool focus, const core::Him& him, const core::Box& area, int dpi);
    // `giveBack` : le clavier retourne à la fenêtre d'avant, et on continue d'écrire sans recliquer dedans.
    void hide(bool giveBack = true);
    // `area` : l'écran, jusqu'à la barre des tâches. Une page du menu ne bouge plus une fois ouverte.
    void follow(const core::Him& him, const core::Box& area);
    // Elle apparaît en montant un peu, et s'efface en douceur.
    bool moving() const { return shown_ ? rise_ < 1 : rise_ > 0; }
    void animate();
    bool visible() const { return shown_; }
    bool pressed() const { return pressed_ >= 0; }
    bool speaking() const { return shown_ && layout_.sheet().isSpeech; }
    const std::wstring& typed() const { return typed_; }
    void type(std::wstring text) { typed_ = std::move(text); }  // avant d'ouvrir une page avec un champ

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);
    void render();
    void run(int index);
    void giveBack();
    bool hasField() const;
    bool overNeighbour() const;

    HWND window_ = nullptr, front_ = nullptr;  // la nôtre, et celle où l'on était avant d'ouvrir le menu
    Letters& letters_;
    Layout layout_;
    Canvas canvas_;
    std::wstring typed_;
    int hot_ = -1, pressed_ = -1;
    POINT pressedAt_{};
    core::Spot spot_;
    int dpi_ = 96;
    bool shown_ = false, focus_ = false;
    float rise_ = 0;  // de 0, invisible, à 1, en place
    ULONGLONG moved_ = 0;
    void present() const;
};
