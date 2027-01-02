#pragma once
#include <windows.h>

#include <optional>
#include <string>
#include <vector>

// Les gros travaux se font à part, dans une copie du programme qui s'arrête dès qu'elle a fini : sa mémoire revient à Windows,
// et le compagnon reste léger et fluide. Elle écrit sa réponse dans un tuyau, en UTF-8.
class Helper {
public:
    Helper() = default;
    ~Helper() { stop(); }
    Helper(const Helper&) = delete;
    Helper& operator=(const Helper&) = delete;

    enum class Work { None, Read, Lighten, Biggest, Twins, Sort, Undo, Discard, Empty };
    bool start(Work work, const std::vector<std::wstring>& arguments = {});
    void stop();
    Work working() const { return work_; }

    struct Answer {
        Work work = Work::None;
        bool ok = false;
        std::string text;
    };
    std::optional<Answer> poll();  // souvent ; une réponse, une seule fois

    // L'autre côté : si le programme est lancé pour travailler, il fait son travail et renvoie son code de sortie.
    static std::optional<int> serve(const std::vector<std::wstring>& arguments);

private:
    Work work_ = Work::None;
    HANDLE process_ = nullptr, pipe_ = nullptr, job_ = nullptr;
    std::string text_;
};
