#pragma once
#include <windows.h>

#include <optional>
#include <string>
#include <vector>

// Ses outils de tous les jours : le micro, la batterie, la pipette, et le clavier qu'on nettoie.

// Tous les micros d'un coup. Ceux que l'utilisateur avait déjà coupés le restent quand on les rouvre.
namespace mic {
bool there();   // cet ordinateur en a un
bool off();     // c'est lui qui les a coupés
bool cut();     // faux si aucun n'a obéi
void restore();
// De temps en temps : un casque vient d'arriver, il se tait aussi ; on a rouvert le micro dans Windows, il n'insiste pas.
void watch();
}  // namespace mic

namespace battery {
struct State {
    int percent = 0;
    bool charging = false;
    int minutes = -1;  // ce qu'il reste ; -1 : Windows ne sait pas encore
    int health = -1;   // ce qu'elle garde de sa force d'origine, en % ; -1 : inconnu
    int cycles = 0;    // 0 : inconnu
};
std::optional<State> read();  // vide : pas de batterie
}  // namespace battery

// Une loupe suit la souris et montre la couleur dessous. Le clic suivant la choisit, et n'atteint rien d'autre.
class Dropper {
public:
    explicit Dropper(HINSTANCE instance) : instance_(instance) {}
    ~Dropper() { stop(); }
    Dropper(const Dropper&) = delete;
    Dropper& operator=(const Dropper&) = delete;
    bool start();
    void stop();
    bool on() const { return window_ != nullptr; }
    void step();  // à chaque image
    // La couleur choisie, une seule fois. `stop()` l'oublie.
    std::optional<COLORREF> taken();

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    void paint(HDC) const;
    HINSTANCE instance_;
    HWND window_ = nullptr;
    COLORREF color_ = 0;
    ULONGLONG until_ = 0;
};

// Le clavier ne répond plus, le temps d'un coup de chiffon. La souris marche toujours.
namespace keyboard {
bool lock();
void unlock();
}  // namespace keyboard
