#pragma once
#include <windows.h>

#include <functional>
#include <string>

#include "menu.h"

// La bulle posée au-dessus du compagnon : ce qu'il dit, ou une page du menu.
class Bubble {
public:
    Bubble(HINSTANCE instance, Letters& letters);
    ~Bubble();
    Bubble(const Bubble&) = delete;
    Bubble& operator=(const Bubble&) = delete;

    // `focus` : la bulle prend le clavier et se ferme quand on clique ailleurs.
    void show(Sheet sheet, bool focus, POINT above, const RECT& screen, int dpi);
    void hide();
    // `above` : le point au-dessus de sa tête. Une page du menu ne bouge plus une fois ouverte.
    void follow(POINT above, const RECT& screen);
    // Elle apparaît en montant un peu, et s'efface en douceur.
    bool moving() const { return shown_ ? rise_ < 1 : rise_ > 0; }
    void animate();
    bool visible() const { return shown_; }
    bool speaking() const { return shown_ && layout_.sheet().isSpeech; }
    const std::wstring& typed() const { return typed_; }
    void type(std::wstring text) { typed_ = std::move(text); }  // avant d'ouvrir une page avec un champ

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);
    void render();
    void run(int index);
    bool hasField() const;

    HWND window_ = nullptr;
    Letters& letters_;
    Layout layout_;
    Canvas canvas_;
    std::wstring typed_;
    int hot_ = -1, pressed_ = -1;
    int x_ = 0, y_ = 0, tail_ = 0;
    bool shown_ = false, focus_ = false;
    float rise_ = 0;  // de 0, invisible, à 1, en place
    ULONGLONG moved_ = 0;
    void present() const;
};
