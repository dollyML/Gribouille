#pragma once
#include <windows.h>

#include <optional>
#include <string>
#include <vector>

// Ce qu'il fait avec les fichiers. Il ne regarde que les dossiers de l'utilisateur (Téléchargements, Documents, Images, Vidéos,
// Musique, Bureau), et seulement quand on le lui demande. Il ne supprime jamais rien pour de bon, sauf la corbeille, après un oui.
namespace disk {

// Les longs travaux, pour l'aide (helper.h). Vide : raté. Les réponses se lisent avec core/files.h.
std::optional<std::string> biggest();
std::optional<std::string> twins();
std::optional<std::string> sort(bool french);  // combien de fichiers rangés, puis combien de laissés
std::optional<std::string> undo();

// Ce qui attend dans les Téléchargements, sans y toucher : combien par genre (voir core::Heap).
std::vector<int> waiting();
bool undoable();

struct Room {
    unsigned long long left = 0, all = 0;
};
Room room();  // sur le disque où sont ses dossiers
struct Bin {
    unsigned long long size = 0, count = 0;
};
Bin bin();
bool emptyBin();

// Ses petits carnets, dans son dossier à lui.
std::string note(const wchar_t* name);
void note(const wchar_t* name, const std::string& text);  // vide : on l'efface

bool exists(const std::wstring& path);
unsigned long long sizeOf(const std::wstring& path);
// À la corbeille. Windows prévient si ce disque n'en a pas.
bool discard(const std::vector<std::wstring>& paths);
// Ouvre son dossier, avec lui choisi.
void show(const std::wstring& path);

}  // namespace disk
