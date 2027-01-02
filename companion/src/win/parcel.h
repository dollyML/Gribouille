#pragma once
#include <windows.h>

#include <optional>

#include "../../../engine/parcel.h"
#include "../core/gift.h"
#include "bubble.h"
#include "desktop.h"
#include "photo.h"

// Le cadeau d'un ami, posé à côté des compagnons tant qu'on ne l'a pas ouvert.
class Parcel {
public:
    enum class Choice {
        Later,  // rien pour l'instant : le fichier reste où il est
        Stay,   // le compagnon habite ici
        Visit,  // il reste jusqu'à son au revoir
        Done,   // la tenue est rangée, il n'y a plus rien à faire
    };
    Parcel(HINSTANCE instance, const core::Gift& gift, const core::Payload& payload, bool french);
    ~Parcel();
    Parcel(const Parcel&) = delete;
    Parcel& operator=(const Parcel&) = delete;

    int tick();
    Choice choice() const { return choice_; }

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);
    const wchar_t* say(const wchar_t* french, const wchar_t* english) const { return french_ ? french : english; }
    void become(grib::Box stage);
    void render();
    void show(Sheet sheet, bool focus);
    void invite();
    void reveal();
    void finish(Choice choice);
    void keepOutfit(bool wearIt);

    core::Gift gift_;
    std::optional<core::Manifest> manifest_;
    bool french_ = true;
    HWND window_ = nullptr;
    Letters letters_;
    Bubble bubble_;
    Photo photo_;
    grib::Look look_;
    std::wstring wearer_, wearerName_;  // le compagnon d'ici à qui la tenue irait
    grib::Raster raster_;
    Canvas canvas_;
    Desktop desktop_;
    float scale_ = 1;
    int x_ = 0;  // le milieu de la boîte, en pixels
    grib::Box stage_ = grib::Box::Falling;
    double since_ = 0;
    std::int64_t nextLook_ = 0;
    int count_ = -1;  // combien de cadeaux, si celui-ci vient de compter
    bool mine_ = false;
    Choice choice_ = Choice::Later;
};
