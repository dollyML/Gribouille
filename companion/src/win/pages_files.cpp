#include <algorithm>
#include <iterator>
#include <utility>

#include "disk.h"
#include "pet.h"
#include "sheets.h"
#include "text.h"

// Il aide avec les fichiers : sa poche, lire ou alléger une image, ranger, faire de la place.
// Ce qui est long se fait à part (helper.h), et il revient avec la réponse.
namespace {

using Work = Helper::Work;
constexpr std::size_t kPerPage = 5, kWords = 220;
constexpr int kLongMs = 60000;  // une réponse attend qu'on la lise
constexpr unsigned long long kShownWaste = 1 << 20;

void bin(grib::Pen& pen) {
    pen.draw(grib::poly({{-7, -5}, {7, -5}, {5.5f, 9.5f}, {-5.5f, 9.5f}}), grib::inked(grib::rgb(0xbfe3ff), 0.1f, 2));
    pen.line({{-9.5f, -5.5f}, {9.5f, -5.5f}}, grib::kInk, 2.4f), pen.line({{-2.5f, -8.5f}, {2.5f, -8.5f}}, grib::kInk, 2.4f);
    pen.line({{-2.2f, -1}, {-1.6f, 6}}, grib::kInk, 1.6f), pen.line({{2.2f, -1}, {1.6f, 6}}, grib::kInk, 1.6f);
}
void letters(grib::Pen& pen) {
    pen.draw(grib::roundRect(-8, -10, 16, 20, 2), grib::inked(grib::kPaper, 0.1f, 2));
    for (const float y : {-5.f, -1.f, 3.f}) pen.line({{-4.5f, y}, {4.5f, y}}, grib::kInk, 1.7f);
    pen.line({{-4.5f, 7}, {1, 7}}, grib::kInk, 1.7f);
}
void feather(grib::Pen& pen) {
    pen.draw(grib::blob({{-7, 6}, {-5, -3}, {3, -9}, {8, -9}, {7, -3}, {1, 4}}), grib::inked(grib::rgb(0xb6ecc4), 0.1f, 2));
    pen.line({{-9.5f, 9.5f}, {4, -5}}, grib::kInk, 1.8f);
}

std::wstring fileName(const std::wstring& path) {
    const std::size_t slash = path.find_last_of(L'\\');
    return slash == std::wstring::npos || slash + 1 == path.size() ? path : path.substr(slash + 1);
}
std::wstring folderOf(const std::wstring& path) {
    const std::size_t slash = path.find_last_of(L'\\');
    return slash == std::wstring::npos ? L"" : fileName(path.substr(0, slash));
}

// Un fichier, sur un bouton.
Entry filed(std::wstring name, std::function<void()> action) {
    Entry item = button(std::move(name), Icon::None, std::move(action));
    item.art = letters;
    return item;
}

}  // namespace

void drawFolder(grib::Pen& pen) {
    pen.draw(grib::blob({{-10, -7}, {-3, -7}, {-1, -4.5f}, {10, -4.5f}, {10, 8}, {-10, 8}}), grib::inked(grib::rgb(0xffd166), 0.1f, 2));
    pen.line({{-9, -1}, {9, -1}}, grib::kInk, 1.6f);
}
void drawPocket(grib::Pen& pen) {
    pen.draw(grib::roundRect(-5.5f, -11, 11, 12, 1.5f), grib::inked(grib::kPaper, 0, 1.8f));
    pen.line({{-2.5f, -7.5f}, {2.5f, -7.5f}}, grib::kInk, 1.5f);
    pen.draw(grib::poly({{-9, -4.5f}, {9, -4.5f}, {9, 6}, {0, 10.5f}, {-9, 6}}), grib::inked(grib::rgb(0x8fb8ff), 0.1f, 2));
    pen.line({{-6, -1.2f}, {6, -1.2f}}, grib::kInk, 1.4f);
}

std::wstring Pet::nameIn(const std::wstring& path, std::size_t most) const { return text::widen(core::shortName(text::narrow(fileName(path)), most)); }

std::wstring Pet::weigh(unsigned long long bytes) const {
    std::wstring text = text::widen(core::weight(bytes, manifest_.french));
    std::replace(text.begin(), text.end(), L' ', L'\u00a0');  // « 3 Mo » ne se coupe pas
    return text;
}

// ————— Ce qu'on lui donne —————

void Pet::given(std::vector<std::wstring> paths) {
    if (paths.size() == 1 && core::isPicture(text::narrow(paths[0]))) return openPicture(paths[0]);
    const std::size_t kept = pocket::keep(paths);
    if (!kept) return speak(say(L"Ma poche est pleine ! Clic droit sur moi pour la vider.", L"My pocket is full! Right-click me to empty it."), 2 * kTalkMs, true);
    std::wstring said = kept == 1 ? say(L"Dans ma poche ! ", L"In my pocket! ") : std::to_wstring(kept) + say(L" fichiers dans ma poche ! ", L" files in my pocket! ");
    said += kept < paths.size() ? say(L"Les autres ne rentrent pas.", L"The others don’t fit.") : say(L"Clic droit sur moi pour reprendre.", L"Right-click me to take back.");
    speak(said, 2 * kTalkMs, true);
}

void Pet::openPicture(const std::wstring& path) {
    Entry read = drawn(say(L"Lire le texte", L"Read the text"), letters, [this, path] {
        if (hand(Work::Read, {path}, L"Je lis…", L"Reading…")) brain_.ask(Ask::Read);
    }, 2);
    Entry light = drawn(say(L"L’alléger", L"Make it lighter"), feather, [this, path] {
        if (hand(Work::Lighten, {path}, L"Je l’allège…", L"Making it lighter…")) brain_.ask(Ask::Tidy);
    }, 2);
    Entry keep = button(say(L"La garder dans ma poche", L"Keep it in my pocket"), Icon::None, [this, path] {
        bubble_.hide();
        const bool kept = pocket::keep({path}) > 0;
        speak(kept ? say(L"Dans ma poche ! Clic droit sur moi pour la reprendre.", L"In my pocket! Right-click me to take it back.") : say(L"Ma poche est pleine !", L"My pocket is full!"), 2 * kTalkMs, true);
    });
    keep.art = drawPocket;
    open({{title(say(L"Une image !", L"A picture!")), words(nameIn(path, 32), true), read, light, keep, button(say(L"Rien, merci", L"Nothing, thanks"), Icon::None, [this] { bubble_.hide(); })}, kPageWidth});
}

// ————— Sa poche —————

void Pet::openPocket() {
    const std::vector<std::wstring> all = pocket::list();
    if (all.empty())
        return open({{title(say(L"Ma poche est vide", L"My pocket is empty")), words(say(L"Glisse un fichier sur moi avec la souris, et je le garde pour toi.", L"Drag a file onto me with the mouse, and I’ll keep it for you.")), backTo(&Pet::openFiles)}, kPageWidth});
    Sheet sheet{{title(say(L"Ma poche", L"My pocket")), words(say(L"Glisse un fichier où tu veux. Ou clique dessus, puis colle avec Ctrl+V.", L"Drag a file anywhere. Or click it, then paste with Ctrl+V."), true)}, kPageWidth};
    std::vector<std::wstring> there;
    for (const std::wstring& path : all) {
        const bool here = disk::exists(path);
        Entry item = filed(here ? nameIn(path) : nameIn(path, 16) + say(L" a disparu", L" is gone"), [this, path, here] {
            if (!here) return pocket::take(path), openPocket();  // un clic l'oublie
            bubble_.hide();
            speak(pocket::copyFiles(window_, {path}) ? say(L"Copié ! Colle avec Ctrl+V.", L"Copied! Paste with Ctrl+V.") : say(L"Je n’ai pas réussi. Réessaie ?", L"I couldn’t do it. Try again?"), kTalkMs, true);
        });
        if (here) item.drag = [this, path] { carry({path}); }, there.push_back(path);
        sheet.items.push_back(item);
    }
    if (there.size() > 1) {
        Entry everything = button(say(L"Tout prendre", L"Take them all"), Icon::Hand, [this, there] {
            bubble_.hide();
            if (pocket::copyFiles(window_, there)) speak(say(L"Tout est copié ! Colle avec Ctrl+V.", L"All copied! Paste with Ctrl+V."), kTalkMs, true);
        });
        everything.drag = [this, there] { carry(there); };
        everything.fill = kYellow;
        sheet.items.push_back(everything);
    }
    sheet.items.push_back(backTo(&Pet::openFiles)), sheet.items.back().share = 2;
    sheet.items.push_back(button(say(L"Vider", L"Empty"), Icon::None, [this] {  // les fichiers, eux, restent où ils sont
        pocket::empty();
        openPocket();
    }, 2));
    open(std::move(sheet));
}

// La souris emporte un fichier : il continue de vivre pendant le trajet.
void Pet::carry(const std::vector<std::wstring>& paths) {
    if (dragging_) return;
    dragging_ = true;
    SetTimer(window_, 1, 15, nullptr);
    const bool taken = pocket::dragOut(window_, paths);
    KillTimer(window_, 1);
    dragging_ = false;
    bubble_.hide(false);
    if (!taken) return;
    for (const std::wstring& path : paths) pocket::take(path);
    speak(say(L"Et voilà !", L"There you go!"), kTalkMs, true);
}

// ————— Ranger, et faire de la place —————

void Pet::openFiles() {
    if (helper_.working() != Work::None) return openBusy();
    Sheet sheet{{title(say(L"Tes fichiers", L"Your files")), words(say(L"Glisse un fichier sur moi, et je le garde. Une image ? Je sais la lire et l’alléger.", L"Drag a file onto me, and I’ll keep it. A picture? I can read it and make it lighter."), true)}, kPageWidth};
    Entry mine = button(say(L"Ma poche", L"My pocket"), Icon::None, [this] { openPocket(); });
    mine.art = drawPocket;
    sheet.items.push_back(mine);
    Entry tidy = button(say(L"Ranger mes téléchargements", L"Tidy my downloads"), Icon::None, [this] { openSort(); });
    tidy.art = drawFolder;
    sheet.items.push_back(tidy);
    Entry space = button(say(L"Faire de la place", L"Free up space"), Icon::None, [this] { openSpace(); });
    space.art = bin;
    sheet.items.push_back(space);
    sheet.items.push_back(backTo(&Pet::openHelp));
    open(std::move(sheet));
}

void Pet::openBusy() {
    open({{title(say(L"Je travaille…", L"Working on it…")), words(say(L"Je te dis dès que j’ai fini. Tu peux continuer, je ne te ralentis pas.", L"I’ll tell you as soon as I’m done. Carry on, I won’t slow you down.")),
           button(say(L"Arrêter", L"Stop"), Icon::None, [this] {
               helper_.stop();
               openFiles();
           }, 2), button(say(L"D’accord", L"OK"), Icon::None, [this] { bubble_.hide(); }, 2)},
          kPageWidth});
}

// Donne un travail à son aide. Faux s'il en a déjà un, ou si Windows refuse.
bool Pet::hand(Work work, const std::vector<std::wstring>& arguments, const wchar_t* french, const wchar_t* english) {
    if (helper_.working() != Work::None) return openBusy(), false;
    bubble_.hide();
    answer_.reset();
    const bool started = helper_.start(work, arguments);
    speak(started ? say(french, english) : say(L"Je n’ai pas réussi. Réessaie ?", L"I couldn’t do it. Try again?"), started ? kLongMs : kTalkMs, true);
    return started;
}

void Pet::openSort() {
    const std::vector<int> waiting = disk::waiting();
    int all = 0;
    std::wstring detail;
    for (std::size_t i = 1; i < waiting.size(); ++i) {
        if (!waiting[i]) continue;
        all += waiting[i];
        detail += (detail.empty() ? L"" : L", ") + text::widen(core::heapName(core::Heap(i), manifest_.french)) + L" " + std::to_wstring(waiting[i]);
    }
    Sheet sheet{{title(say(L"Tes téléchargements", L"Your downloads"))}, kPageWidth};
    if (all) {
        sheet.items.push_back(words(detail + L"."));
        sheet.items.push_back(words(say(L"Un dossier par genre, dans Téléchargements. Rien n’est supprimé, et tu peux tout défaire.", L"One folder per kind, inside Downloads. Nothing is deleted, and you can undo it all."), true));
        Entry go = button(all == 1 ? std::wstring(say(L"Ranger ce fichier", L"Tidy this file")) : say(L"Ranger ces ", L"Tidy these ") + std::to_wstring(all) + say(L" fichiers", L" files"), Icon::None, [this] {
            if (hand(Work::Sort, {manifest_.french ? L"fr" : L"en"}, L"Je range…", L"Tidying…")) brain_.ask(Ask::Tidy);
        });
        go.art = drawFolder, go.fill = kYellow;
        sheet.items.push_back(go);
    } else {
        sheet.items.push_back(words(say(L"Tout est déjà rangé !", L"It’s all tidy already!")));
    }
    if (disk::undoable())
        sheet.items.push_back(button(say(L"Défaire le dernier rangement", L"Undo the last tidying"), Icon::Loop, [this] {
            if (hand(Work::Undo, {}, L"Je remets tout…", L"Putting it all back…")) brain_.ask(Ask::Tidy);
        }));
    sheet.items.push_back(backTo(&Pet::openFiles));
    open(std::move(sheet));
}

void Pet::openSpace() {
    const disk::Room room = disk::room();
    const disk::Bin old = disk::bin();
    Sheet sheet{{title(say(L"Faire de la place", L"Free up space"))}, kPageWidth};
    if (room.all) sheet.items.push_back(words(say(L"Il te reste ", L"You have ") + weigh(room.left) + say(L" sur ", L" left out of ") + weigh(room.all) + L"."));
    sheet.items.push_back(button(say(L"Mes plus gros fichiers", L"My biggest files"), Icon::None, [this] {
        if (hand(Work::Biggest, {}, L"Je cherche les plus gros…", L"Looking for the biggest…")) brain_.ask(Ask::Inspect);
    }));
    sheet.items.back().art = drawFolder;
    sheet.items.push_back(button(say(L"Les fichiers en double", L"Duplicate files"), Icon::Pair, [this] {
        if (hand(Work::Twins, {}, L"Je compare tes fichiers. Ça peut prendre quelques minutes, je te dirai !", L"Comparing your files. It may take a few minutes, I’ll tell you!")) brain_.ask(Ask::Inspect);
    }));
    Entry empty = button(old.count ? say(L"La corbeille : ", L"The recycle bin: ") + weigh(old.size) : std::wstring(say(L"La corbeille est vide", L"The recycle bin is empty")), Icon::None, [this] { openBin(); });
    empty.art = bin;
    if (!old.count) empty.action = {};
    sheet.items.push_back(empty);
    sheet.items.push_back(backTo(&Pet::openFiles));
    open(std::move(sheet));
}

// Le seul geste qu'on ne peut pas défaire : il demande, et « non » est le plus visible.
void Pet::openBin() {
    const disk::Bin old = disk::bin();
    if (!old.count) return openSpace();
    Entry no = button(say(L"Non", L"No"), Icon::None, [this] { openSpace(); }, 2);
    no.fill = kYellow;
    open({{title(say(L"Vider la corbeille ?", L"Empty the recycle bin?")),
           words((old.count == 1 ? std::wstring(say(L"1 élément", L"1 item")) : std::to_wstring(old.count) + say(L" éléments", L" items")) + L", " + weigh(old.size) + say(L". Ils seront perdus pour toujours.", L". They will be gone forever.")),
           button(say(L"Vider", L"Empty"), Icon::None, [this] { hand(Work::Empty, {}, L"Je vide la corbeille…", L"Emptying the bin…"); }, 2), no},
          kPageWidth});
}

Entry Pet::showing(const std::wstring& path) {
    return button(say(L"Voir le fichier", L"Show the file"), Icon::Window, [this, path] {
        bubble_.hide(false);
        disk::show(path);
    });
}

// ————— Les réponses —————
// Elles arrivent toutes seules, pendant qu'on fait autre chose : elles ne prennent jamais le clavier.

void Pet::hear(const Helper::Answer& answer) {
    const auto done = [this] { return button(say(L"Merci !", L"Thanks!"), Icon::None, [this] { bubble_.hide(); }); };
    const std::string& text = answer.text;
    if (!answer.ok) return speak(answer.work == Work::Read || answer.work == Work::Lighten ? say(L"Je n’arrive pas à ouvrir cette image.", L"I can’t open this picture.") : say(L"Je n’ai pas réussi. Réessaie ?", L"I couldn’t do it. Try again?"), 2 * kTalkMs, true);
    int first = 0, second = 0;  // « fait, laissé »
    if (answer.work == Work::Sort || answer.work == Work::Undo) std::sscanf(text.c_str(), "%d\t%d", &first, &second);
    switch (answer.work) {
        case Work::Read: return openText(text::widen(text));
        case Work::Lighten: {
            if (text == "=") return speak(say(L"Elle est déjà légère !", L"It’s already light!"), 2 * kTalkMs, true);
            const std::size_t one = text.find('\n'), two = text.find('\n', one + 1);
            if (two == std::string::npos) return;
            const unsigned long long before = std::strtoull(text.c_str(), nullptr, 10), after = std::strtoull(text.c_str() + one + 1, nullptr, 10);
            const std::wstring copy = text::widen(std::string_view(text).substr(two + 1, text.size() - two - 2));
            Entry take = button(say(L"Copier l’image", L"Copy the picture"), Icon::Hand, [this, copy] {
                bubble_.hide();
                if (pocket::copyFiles(window_, {copy})) speak(say(L"Copiée ! Colle avec Ctrl+V.", L"Copied! Paste with Ctrl+V."), kTalkMs, true);
            });
            take.fill = kYellow, take.drag = [this, copy] { carry({copy}); };
            return open({{title(say(L"Bien plus légère !", L"Much lighter!")), words(weigh(before) + say(L" avant, ", L" before, ") + weigh(after) + say(L" maintenant.", L" now.")), words(say(L"C’est une copie, à côté de l’originale.", L"It’s a copy, next to the original."), true), take, showing(copy), done()}, kPageWidth}, kLongMs);
        }
        case Work::Biggest: return openBiggest(core::readFound(text), 0);
        case Work::Twins:
            twins_ = core::readTwins(text);
            return openTwins(0);
        case Work::Sort: {
            if (!first) return speak(say(L"Ces fichiers sont ouverts ailleurs. Ferme-les, et redemande-moi !", L"These files are open somewhere else. Close them and ask me again!"), 2 * kTalkMs, true);
            Entry undo = button(say(L"Comme avant", L"Undo"), Icon::Loop, [this] {
                if (hand(Work::Undo, {}, L"Je remets tout…", L"Putting it all back…")) brain_.ask(Ask::Tidy);
            }, 2), thanks = done();
            thanks.share = 2, thanks.fill = kYellow;
            return open({{title(say(L"C’est rangé !", L"All tidy!")), words((first == 1 ? std::wstring(say(L"1 fichier à sa place.", L"1 file in its place.")) : std::to_wstring(first) + say(L" fichiers à leur place.", L" files in their place.")) + (second ? say(L" J’ai laissé ceux qui sont ouverts.", L" I left the ones in use.") : L"")), undo, thanks}, kPageWidth}, kLongMs);
        }
        case Work::Undo:
            return speak(second ? say(L"J’en ai remis ce que j’ai pu. Les autres ont changé entre-temps.", L"I put back what I could. The others have changed since.") : say(L"Tout est comme avant !", L"Everything is back where it was!"), 2 * kTalkMs, true);
        case Work::Discard: return openTwins(twinsAt_);
        case Work::Empty: return speak(say(L"La corbeille est vide !", L"The recycle bin is empty!"), kTalkMs, true);
        default: return;
    }
}

void Pet::openText(const std::wstring& text) {
    if (text == L"?") return speak(say(L"Windows n’a pas de quoi lire dans ta langue. Ajoute-la dans Paramètres, Langue.", L"Windows can’t read your language yet. Add it in Settings, Language."), 3 * kTalkMs, true);
    const std::size_t end = text.find_last_not_of(L" \r\n");
    if (end == std::wstring::npos) return speak(say(L"Je ne vois pas de texte sur cette image.", L"I can’t see any text in this picture."), 2 * kTalkMs, true);
    std::wstring all = text.substr(0, end + 1), shown = all.substr(0, kWords);
    // Huit lignes au plus : la page reste petite, et la copie a tout.
    std::size_t cut = 0;
    for (int line = 0; line < 8 && cut != std::wstring::npos; ++line) cut = shown.find(L'\n', cut + 1);
    if (cut != std::wstring::npos) shown.resize(cut);
    if (shown.size() < all.size()) shown += L"…";
    // Dans le presse-papiers, Windows attend ses propres fins de ligne.
    std::wstring clean;
    for (const wchar_t c : all) clean += c == L'\n' ? std::wstring(L"\r\n") : std::wstring(1, c);
    Entry copy = button(say(L"Copier le texte", L"Copy the text"), Icon::Hand, [this, clean] {
        bubble_.hide();
        speak(pocket::copyText(window_, clean) ? say(L"Copié ! Colle avec Ctrl+V.", L"Copied! Paste with Ctrl+V.") : say(L"Je n’ai pas réussi. Réessaie ?", L"I couldn’t do it. Try again?"), kTalkMs, true);
    });
    copy.fill = kYellow;
    open({{title(say(L"J’ai lu !", L"I read it!")), words(shown), copy, button(say(L"Fermer", L"Close"), Icon::None, [this] { bubble_.hide(); })}, kPageWidth}, 2 * kLongMs);
}

void Pet::openBiggest(const std::vector<core::Found>& all, std::size_t from) {
    if (all.empty()) return speak(say(L"Je n’ai rien trouvé de gros !", L"I didn’t find anything big!"), 2 * kTalkMs, true);
    Sheet sheet{{title(say(L"Les plus gros", L"The biggest")), words(say(L"Clique pour voir un fichier dans son dossier. C’est toi qui décides.", L"Click to see a file in its folder. You decide."), true)}, kPageWidth};
    for (std::size_t i = from; i < std::min(all.size(), from + kPerPage); ++i) {
        const std::wstring path = text::widen(all[i].path);
        sheet.items.push_back(button(nameIn(path, 20) + L" : " + weigh(all[i].size), Icon::None, [path] { disk::show(path); }));  // la page reste là, pour le suivant
    }
    const bool more = all.size() > kPerPage;
    if (more) sheet.items.push_back(button(from ? say(L"Début", L"Start") : say(L"Suite", L"Next"), Icon::None, [this, all, from] { openBiggest(all, from ? 0 : kPerPage); }, 2));
    sheet.items.push_back(button(say(L"Fermer", L"Close"), Icon::None, [this] { bubble_.hide(); }, more ? 2 : 1));
    open(std::move(sheet), 5 * kLongMs);
}

// Un groupe à la fois : on choisit celui qu'on garde, et les autres vont à la corbeille.
void Pet::openTwins(std::size_t at) {
    twinsAt_ = at;
    if (at >= twins_.size()) {
        const bool any = !twins_.empty();
        twins_.clear();
        return speak(any ? say(L"C’est tout !", L"That’s all!") : say(L"Plus aucun double. Bravo !", L"No duplicates left. Well done!"), 2 * kTalkMs, true);
    }
    const core::Twins group = twins_[at];
    unsigned long long waste = 0;
    for (const core::Twins& one : twins_) waste += one.waste();
    std::wstring told = std::to_wstring(group.paths.size()) + say(L" fois le même fichier, ", L" times the same file, ") + weigh(group.size) + say(L" chacun. Lequel garder ?", L" each. Which one to keep?");
    Sheet sheet{{title(say(L"En double : ", L"Duplicates: ") + weigh(std::max(waste, kShownWaste))), words(told)}, kPageWidth};
    for (std::size_t i = 0; i < std::min(group.paths.size(), kPerPage); ++i) {
        const std::wstring path = text::widen(group.paths[i]);
        sheet.items.push_back(button(nameIn(path, 20) + say(L", dans ", L", in ") + text::widen(core::shortName(text::narrow(folderOf(path)), 16)), Icon::None, [this, group, i, at] {
            // Rien n'a changé depuis ? Sinon on n'y touche pas.
            const auto same = [&](const std::string& path) { return disk::sizeOf(text::widen(path)) == group.size; };
            std::vector<std::wstring> others;
            for (std::size_t j = 0; j < group.paths.size(); ++j)
                if (j != i && same(group.paths[j])) others.push_back(text::widen(group.paths[j]));
            if (!same(group.paths[i]) || others.empty()) return twins_.erase(twins_.begin() + std::ptrdiff_t(at)), openTwins(at);
            if (hand(Work::Discard, others, L"Les autres vont à la corbeille…", L"The others go to the recycle bin…")) twins_.erase(twins_.begin() + std::ptrdiff_t(at));
        }));
    }
    if (group.paths.size() > kPerPage) sheet.items.push_back(words(say(L"Et ", L"And ") + std::to_wstring(group.paths.size() - kPerPage) + say(L" autres ailleurs.", L" more elsewhere."), true));
    sheet.items.push_back(words(say(L"Les autres vont à la corbeille : tu peux les reprendre.", L"The others go to the recycle bin: you can get them back."), true));
    sheet.items.push_back(button(say(L"Passer", L"Skip"), Icon::None, [this, at] { openTwins(at + 1); }, 2));
    sheet.items.push_back(button(say(L"Fermer", L"Close"), Icon::None, [this] { twins_.clear(), bubble_.hide(); }, 2));
    open(std::move(sheet), 5 * kLongMs);
}
