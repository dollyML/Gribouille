#pragma once
#include <windows.h>

#include <functional>
#include <string>

#include "sprites.h"

// Une bulle dessinée par le site (bonjour, question, menu), posée au-dessus du compagnon.
// L'image « nom » est affichée ; « nom:bouton » la remplace quand la souris est sur ce bouton.
class Bubble {
public:
    Bubble(HINSTANCE instance, const core::Manifest& manifest, const core::Payload& payload, const Decoder& decoder);
    ~Bubble();

    // `focus` : la bulle prend le clavier et se ferme quand on clique ailleurs.
    void show(const std::string& panel, bool focus, const RECT& pet, const RECT& screen, int dpi);
    void hide();
    void follow(const RECT& pet, const RECT& screen);
    bool visible() const { return !panel_.empty(); }
    const std::string& panel() const { return panel_; }

    std::function<void(const std::string& button)> onClick;

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);
    void render();
    const core::Button* buttonAt(LPARAM position) const;

    HWND window_ = nullptr;
    const core::Manifest& manifest_;
    const core::Payload& payload_;
    const Decoder& decoder_;
    std::string panel_, hot_, pressed_;
    Canvas canvas_;
    int x_ = 0, y_ = 0, dpi_ = 96;
    bool focus_ = false;
};
