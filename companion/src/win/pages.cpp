#include <windows.h>

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

#include "../core/gift.h"
#include "../core/outfit.h"
#include "atelier.h"
#include "chores.h"
#include "pet.h"
#include "shelf.h"
#include "text.h"
#include "weather.h"

// Les pages de son menu. Chacune est une feuille : une liste d'éléments, de haut en bas.
using grib::Ask;
using grib::Hold;
using Kind = Entry::Kind;
using Icon = Entry::Icon;

namespace {

constexpr int kQuestionMs = 45000;    // sans réponse, la question du démarrage vaut « non »
constexpr int kTipMs = 9000;
constexpr int kWelcomeMs = 120000;    // la mascotte laisse le temps de lire
constexpr int kTalkMs = 2800;
constexpr int kPageWidth = 290;
#ifndef GRIBOUILLE_MINUTE
#define GRIBOUILLE_MINUTE 60000  // les essais comptent plus vite
#endif
constexpr std::int64_t kMinute = GRIBOUILLE_MINUTE;
constexpr grib::Color kRose = grib::rgb(0xffb3c0), kYellow = grib::rgb(0xffe27a);

std::int64_t now() { return std::int64_t(GetTickCount64()); }

Entry title(std::wstring text) {
    Entry item;
    item.kind = Kind::Title;
    item.text = std::move(text);
    return item;
}
Entry words(std::wstring text, bool soft = false) {
    Entry item;
    item.text = std::move(text);
    item.on = soft;
    return item;
}
Entry button(std::wstring text, Icon icon, std::function<void()> action, int share = 1) {
    Entry item;
    item.kind = Kind::Button;
    item.text = std::move(text);
    item.icon = icon;
    item.action = std::move(action);
    item.share = share;
    return item;
}
Entry tile(std::wstring text, Icon icon, std::function<void()> action, int share = 3) {
    Entry item = button(std::move(text), icon, std::move(action), share);
    item.kind = Kind::Tile;
    return item;
}
Entry tile(std::wstring text, Hold what, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::Thing, std::move(action), share);
    item.thing = what;
    return item;
}
Entry drawn(std::wstring text, std::function<void(grib::Pen&)> art, std::function<void()> action, int share = 3) {
    Entry item = tile(std::move(text), Icon::None, std::move(action), share);
    item.art = std::move(art);
    return item;
}
using Art = std::function<void(grib::Pen&)>;
// Son animal dans un carré de 24 sur 24 : en entier, ou de près, à tant d'unités de ses yeux.
Art portrait(grib::Species species, const grib::Dress& dress, int stage) {
    const int shown = std::max(stage, 1);
    const float size = std::min(0.6f, 22.5f / grib::critterHeight(species, dress, shown));
    return [=](grib::Pen& pen) { pen.at(0, 11.5f, 0, size, size, [&] { grib::drawCritter(pen, species, dress, shown); }); };
}
Art closeUp(grib::Species species, const grib::Dress& dress, float above) {
    const float middle = grib::critterFace(species, 2) + above, size = 0.54f;
    return [=](grib::Pen& pen) { pen.at(0, middle * size, 0, size, size, [&] { grib::drawCritter(pen, species, dress, 2); }); };
}
// Ce que chaque page de la garde-robe change.
Art drawingOf(grib::Slot slot, int what, int tint) {
    return [=](grib::Pen& pen) {
        using grib::flat, grib::inked, grib::rgb;
        switch (slot) {
            case grib::Slot::Coat:
                pen.draw(grib::circle(-4.5f, 3, 5.6f), inked(rgb(0xffa3c7), 0.12f, 1.8f)), pen.draw(grib::circle(4.5f, 3, 5.6f), inked(rgb(0x93d2ff), 0.12f, 1.8f));
                pen.draw(grib::circle(0, -4.5f, 5.6f), inked(rgb(0xffdb5c), 0.12f, 1.8f));
                break;
            case grib::Slot::Pattern: {
                const grib::Path fur = grib::blob({{0, -9.5f}, {9, -6}, {10, 3}, {4, 9}, {-5, 9}, {-10, 2}, {-8, -7}});
                pen.draw(fur, inked(rgb(0xfff3df), 0, 1.8f));
                pen.inside(fur, [&] { for (const grib::Pt p : {grib::Pt{-5, -4}, grib::Pt{4, -6}, grib::Pt{0, 2}, grib::Pt{7, 3}, grib::Pt{-6, 6}, grib::Pt{4, 9}}) pen.draw(grib::circle(p.x, p.y, 2.2f), flat(rgb(0xb5723b))); });
                pen.draw(fur, grib::line(grib::kInk, 1.8f));
                break;
            }
            case grib::Slot::Hat:
                // Le nœud et la fleur se portent sur le côté : ici, on les remet au milieu.
                pen.at(what == 1 ? -6.5f : what == 2 ? -7.2f : 0, 12, 0, 0.72f, 0.72f, [&] { grib::drawPetHat(pen, what ? what : 4, tint, 2.2f, 0, 0, 0); });
                break;
            case grib::Slot::Glasses: pen.at(0, 0, 0, 0.72f, 0.72f, [&] { grib::drawPetGlasses(pen, what ? what : 1, tint, 2.2f, 0, 7.6f); }); break;
            case grib::Slot::Neck: pen.at(0, -4, 0, 0.95f, 0.95f, [&] { grib::drawPetNeck(pen, what ? what : 1, tint, 1.9f, 0); }); break;
            case grib::Slot::Back:
                pen.draw(grib::blob({{-4, -8}, {4, -8}, {11, -4}, {9, 2}, {6, 0}, {6, 9}, {-6, 9}, {-6, 0}, {-9, 2}, {-11, -4}}), inked(tint ? grib::tintOf(tint) : rgb(0xff8a3d), 0.12f, 1.9f));
                pen.line({{-3.5f, -8}, {0, -5.5f}, {3.5f, -8}}, grib::kInk, 1.7f), pen.line({{-5.5f, 6}, {5.5f, 6}}, grib::kPaper, 1.8f);
                break;
        }
    };
}
// Lui, debout, dans un carré de 24 sur 24.
Art dressedIn(const grib::Look& look) {
    return [=](grib::Pen& pen) { pen.at(0, 11, 0, 0.145f, 0.145f, [&] { grib::drawFigure(pen, look, grib::standing(), 0); }); };
}
void loupe(grib::Pen& pen) {
    pen.line({{3, 3}, {9, 9}}, grib::kInk, 5.5f), pen.line({{5, 5}, {9, 9}}, grib::rgb(0xb9824f), 2.6f);
    pen.draw(grib::circle(-2.5f, -2.5f, 7), {grib::rgb(0xd6f1ff), grib::kInk, 2.2f});
    pen.line({{-6, -3.5f}, {-3.5f, -6}}, grib::kPaper, 2);
}
void screen(grib::Pen& pen) {
    pen.line({{0, 5}, {0, 9}}, grib::kInk, 3), pen.line({{-5, 9.5f}, {5, 9.5f}}, grib::kInk, 2.4f);
    pen.draw(grib::roundRect(-10.5f, -9, 21, 14.5f, 2.5f), grib::inked(grib::rgb(0xa9d8ff), 0.1f, 2));
    pen.draw(grib::heart(0, -2, 3.6f), grib::flat(grib::rgb(0xff8fa3)));
}
Entry cell(Art art, std::function<void()> action, bool on, bool locked) {
    Entry item;
    item.kind = Kind::Cell;
    item.art = std::move(art);
    item.action = std::move(action);
    item.share = 4;
    item.on = on, item.locked = locked;
    return item;
}
Entry check(std::wstring text, bool on, std::function<void()> action) {
    Entry item;
    item.kind = Kind::Check;
    item.text = std::move(text);
    item.on = on;
    item.action = std::move(action);
    return item;
}
Entry hearts(const grib::Memory& memory) {
    Entry item;
    item.kind = Kind::Hearts;
    const int level = memory.level();
    const float from = grib::kLevelAt[level - 1];
    item.value = level == grib::kLevels ? 5.f : float(level) + (memory.friendship - from) / (grib::kLevelAt[level] - from);
    return item;
}

std::wstring titleOf(HWND window) {
    wchar_t name[64] = {};
    if (window) GetWindowTextW(window, name, 64);
    return name;
}

}  // namespace

// La mascotte qui garde la place, tant qu'on n'a pas choisi de compagnon.
void Pet::welcome() {
    Entry choose = button(say(L"Choisir mon compagnon", L"Choose my companion"), Icon::None, [this] { openAtelier(); });
    choose.fill = kYellow;
    open({{words(atelier::available() ? say(L"Bienvenue ! Fais ton compagnon dans l’atelier, et il prendra ma place ici.", L"Welcome! Make your companion in the workshop, and they will take my place here.")
                                     : say(L"Bienvenue ! Choisis ton compagnon sur mon site, et il prendra ma place ici.", L"Welcome! Choose your companion on my website, and they will take my place here.")), choose}, kPageWidth}, kWelcomeMs);
}

void Pet::askAutostart() {
    const auto answered = [this](bool yes) {
        bubble_.hide();
        if (yes && !settings_.setAutostart(true)) return toggleAutostart();
        speak(say(L"Clique sur moi avec le bouton droit !", L"Right-click me!"),
              kTipMs);
    };
    Entry no = button(say(L"Non", L"No"), Icon::None, [=] { answered(false); }, 2);
    Entry yes = button(say(L"Oui", L"Yes"), Icon::None, [=] { answered(true); }, 2);
    no.fill = kYellow;  // « non » par défaut
    open({{title(text::widen(manifest_.name)),
           words(say(L"Je reviens quand tu allumes l’ordinateur ?", L"Should I come back when you turn on the computer?")), no, yes},
          250},
         kQuestionMs);
}

// Pour le changer, ou en faire un autre.
void Pet::openAtelier() {
    bubble_.hide(false);  // l'autre fenêtre prend le clavier
    if (!atelier::open(file_.empty() ? std::string() : manifest_.id)) atelier::openSite();
}

std::function<void()> Pet::asking(Ask what) {
    return [this, what] {
        bubble_.hide();
        brain_.ask(what);
    };
}

// Il entend du son pour la première fois : il demande avant de chercher le rythme.
void Pet::askDance() {
    askedDance_ = true;
    shared::countDanceQuestion();
    const auto answered = [this](bool yes) {
        shared::setDance(dance_ = yes ? shared::Dance::Yes : shared::Dance::No);
        bubble_.hide();
        if (yes) brain_.ask(Ask::Dance);
    };
    open({{title(say(L"Il y a du son !", L"I hear something!")),
           words(say(L"Je peux danser en rythme quand tu mets de la musique ? Je suis le rythme, je n’enregistre rien.",
                     L"Can I dance along when you play music? I follow the beat, I never record anything.")),
           button(say(L"Non", L"No"), Icon::None, [=] { answered(false); }, 2), button(say(L"Oui", L"Yes"), Icon::None, [=] { answered(true); }, 2)},
          250},
         kQuestionMs);
}

Entry Pet::backTo(void (Pet::*page)()) {
    return button(say(L"Retour", L"Back"), Icon::Back, [this, page] { (this->*page)(); });
}

// Quatre gros dessins : tout ce qu'on fait tous les jours. Le reste est derrière « Plus ».
void Pet::openMenu() {
    Entry bye = button(say(L"Au revoir", L"Goodbye"), Icon::Wave, [this] {
        bubble_.hide();
        brain_.leave();
    }, 2);
    bye.fill = kRose;
    if (guest_) {
        bye.share = 1;
        return open({{title(L"Gribouille"), button(say(L"Choisir mon compagnon", L"Choose my companion"), Icon::Plus, [this] { openAtelier(); }), bye}, kPageWidth});
    }
    const grib::Mood mood = brain_.mood();
    Sheet sheet{{title(text::widen(manifest_.name)), hearts(brain_.memory())}, kPageWidth};
    auto& items = sheet.items;
    if (mood == grib::Mood::Angry) items.push_back(words(say(L"Fâché… Un câlin ?", L"Upset… How about a hug?"), true));
    if (mood == grib::Mood::Sad) items.push_back(words(say(L"Un peu triste… Un câlin ?", L"A bit sad… How about a hug?"), true));
    Entry missions = button(std::wstring(say(L"Missions ", L"Missions ")) + std::to_wstring(brain_.memory().doneToday()) + L"/" + std::to_wstring(grib::kMissions), Icon::Star, [this] { openMissions(); }, 2);
    Entry help = button(say(L"Ton PC", L"Your PC"), Icon::None, [this] { openHelp(); }, 2);
    help.art = screen;
    help.on = bedtime_.on() || awakeUntil_;
    missions.on = brain_.memory().doneToday() == grib::kMissions;
    // Un voisin est assis à côté : ils peuvent faire quelque chose ensemble.
    if (const grib::Neighbour* mate = brain_.company(false)) {
        Entry both = button(say(L"Avec ", L"With ") + titleOf(windowOf(mate->note.who)), Icon::Pair, [this] { openMate(); });
        both.fill = kYellow;
        items.push_back(both);
    }
    items.push_back(missions);
    items.push_back(help);
    items.push_back(tile(say(L"Câlin", L"Hug"), Icon::Heart, asking(Ask::Hug), 2));
    items.push_back(tile(say(L"Manger", L"Eat"), Hold::Cookie, [this] { openSnacks(); }, 2));
    items.push_back(tile(say(L"Jouer", L"Play"), Hold::Ball, [this] { openGames(); }, 2));
    items.push_back(brain_.asleep() ? tile(say(L"Réveiller", L"Wake up"), Icon::Sun, asking(Ask::Wake), 2) : tile(say(L"Dodo", L"Nap"), Icon::Moon, asking(Ask::Nap), 2));
    items.push_back(button(say(L"Plus", L"More"), Icon::Dots, [this] { openMore(); }, 2));
    items.push_back(bye);
    open(std::move(sheet));
}

void Pet::openMore() {
    static constexpr const wchar_t* kNatures[][2] = {{L"Timide", L"Shy"}, {L"Énergique", L"Lively"}, {L"Paresseux", L"Lazy"}, {L"Dramatique", L"Dramatic"}};
    Sheet sheet{{title(text::widen(manifest_.name)), words(kNatures[int(nature_)][manifest_.french ? 0 : 1], true),
                 [this] {
                     const grib::Critter& pet = brain_.critter();
                     return drawn(say(L"Son animal", L"Their pet"), pet ? portrait(pet.species(), pet.dress(), pet.stage()) : portrait(grib::Species::Cat, grib::natural(grib::Species::Cat), 2), [this] { openPet(); }, 2);
                 }(),
                 tile(say(L"Étudier", L"Study"), Icon::Clock, [this] { openStudy(); }, 2),
                 tile(say(L"Bravo !", L"Well done!"), Icon::Star, asking(Ask::Compliment)), tile(say(L"Consoler", L"Comfort"), Icon::Drop, asking(Ask::Console)),
                 tile(say(L"Gronder", L"Scold"), Icon::Bolt, asking(Ask::Scold)), tile(say(L"Amitié", L"Friends"), Icon::Gift, [this] { openFriendship(); }),
                 tile(say(L"Réglages", L"Settings"), Icon::Gear, [this] { openSettings(); }), file_.empty() ? tile(say(L"Un autre", L"Another"), Icon::Plus, [this] { openAtelier(); }) : drawn(say(L"Ses tenues", L"Outfits"), dressedIn(look_), [this] { openOutfits(0); })},
                kPageWidth};
    if (!file_.empty()) {
        Entry offer = button(say(L"L’offrir", L"Give them"), Icon::Gift, [this] { openOffer(); }, 2);
        offer.fill = kYellow;
        const std::wstring count = std::to_wstring(gifts_);
        sheet.items.insert(sheet.items.begin() + 2, {offer, button(say(L"Cadeaux : ", L"Gifts: ") + count, Icon::Heart, [this] { openGifts(); }, 2)});
    }
    if (brain_.pose().blanket > 0.4f)
        sheet.items.push_back(button(say(L"Retirer sa couverture", L"Pull off the blanket"), Icon::Blanket, asking(Ask::Blanket)));
    sheet.items.push_back(backTo(&Pet::openMenu));
    open(std::move(sheet));
}

void Pet::openSnacks() {
    const auto feed = [this](grib::Snack snack) {
        return [this, snack] {
            bubble_.hide();
            brain_.feed(snack);
        };
    };
    open({{title(say(L"Miam ?", L"Hungry?")), words(say(L"Trouve son préféré !", L"Find their favourite!"), true),
           tile(say(L"Cookie", L"Cookie"), Hold::Cookie, feed(grib::Snack::Cookie)), tile(say(L"Café", L"Coffee"), Hold::Mug, feed(grib::Snack::Coffee)),
           tile(say(L"Pomme", L"Apple"), Hold::Apple, feed(grib::Snack::Apple)), tile(say(L"Pastèque", L"Melon"), Hold::Melon, feed(grib::Snack::Melon)),
           tile(say(L"Glace", L"Ice cream"), Hold::IceCream, feed(grib::Snack::IceCream)), tile(say(L"Sucette", L"Lollipop"), Hold::Candy, feed(grib::Snack::Candy)),
           backTo(&Pet::openMenu)},
          kPageWidth});
}

void Pet::openGames() {
    const int level = brain_.memory().level();
    // Les gestes qui viennent avec l'amitié restent visibles, avec un cadenas.
    const auto earned = [&](const wchar_t* name, Icon icon, Ask what, int needed) { return level >= needed ? tile(name, icon, asking(what)) : tile(name, Icon::Lock, nullptr); };
    static constexpr Ask kSurprises[] = {Ask::Ball, Ask::Dance, Ask::Juggle, Ask::Draw, Ask::Music, Ask::HighFive, Ask::Flip};
    const Ask surprise = kSurprises[GetTickCount() / 16 % (level >= 4 ? 7 : level >= 2 ? 6 : 5)];
    Sheet sheet{{title(say(L"On joue ?", L"Shall we play?")), button(brain_.perch() ? say(L"Descendre", L"Come down") : say(L"Grimper", L"Climb"), Icon::Window, climbs_ ? asking(Ask::Climb) : [this] { openSenses(); }, 2),
                 button(L"Album", Icon::Gift, [this] { openAlbum(0); }, 2), button(say(L"Avec un copain", L"With a friend"), Icon::Pair, [this] { openMate(); }), tile(say(L"Ballon", L"Ball"), Hold::Ball, asking(Ask::Ball)),
                 tile(say(L"Danser", L"Dance"), Icon::Note, asking(Ask::Dance)), tile(say(L"Jongler", L"Juggle"), Icon::Loop, asking(Ask::Juggle)),
                 tile(say(L"Lire", L"Read"), Hold::Book, asking(Ask::Read)), tile(say(L"Dessiner", L"Draw"), Hold::Pad, asking(Ask::Draw)),
                 tile(say(L"Surprise", L"Surprise"), Icon::Gift, asking(surprise)), tile(say(L"Saluer", L"Wave"), Icon::Wave, asking(Ask::Hello)),
                 earned(say(L"Tope là", L"High five"), Icon::Hand, Ask::HighFive, 2), earned(say(L"Salto", L"Backflip"), Icon::Star, Ask::Flip, 4)},
                kPageWidth};
    if (level < 4) sheet.items.push_back(words(say(L"L’amitié ouvre les cadenas.", L"Friendship opens the locks."), true));
    Entry music = button(say(L"Musique", L"Music"), Icon::Thing, [this] { openMusic(); });
    music.thing = Hold::Guitar;
    sheet.items.push_back(music);
    sheet.items.push_back(backTo(&Pet::openMenu));
    open(std::move(sheet));
}

// Ce qu'ils peuvent faire à deux. Tout seul, il aimerait bien un copain.
void Pet::openMate() {
    const grib::Neighbour* mate = brain_.company(false);
    if (!mate) return openFriends(0);
    static constexpr const wchar_t* kBonds[][2] = {{L"Encore un peu timides", L"Still a little shy"}, {L"Bons copains", L"Good friends"}, {L"Meilleurs amis", L"Best friends"}};
    const int who = mate->note.who, bond = brain_.memory().bondWith(who);
    const auto together = [this](grib::Family family) {
        return [this, family] {
            bubble_.hide();
            brain_.invite(family);
        };
    };
    Sheet sheet{{title(say(L"Avec ", L"With ") + titleOf(windowOf(who))), words(kBonds[bond][manifest_.french ? 0 : 1], true),
                 tile(say(L"Jouer", L"Play"), Hold::Ball, together(grib::Family::Play)), tile(say(L"Musique", L"Music"), Hold::Guitar, together(grib::Family::Music)),
                 tile(say(L"Complices", L"Buddies"), Icon::Hand, together(grib::Family::Close)), tile(say(L"Gentils", L"Kind"), Icon::Heart, together(grib::Family::Kind)),
                 tile(say(L"Bêtises", L"Mischief"), Icon::Bolt, together(grib::Family::Silly)), tile(say(L"Surprise", L"Surprise"), Icon::Gift, together(grib::Family::Count)),
                 check(say(L"Jouer ensemble d’eux-mêmes", L"Play together by themselves"), mingles_, [this] {
                     shared::setMingles(mingles_ = !mingles_);
                     openMate();
                 })},
                kPageWidth};
    if (bond < grib::kBonds - 1) sheet.items.push_back(words(say(L"Plus ils jouent ensemble, plus ils ont d’idées.", L"The more they play, the more ideas they get."), true));
    sheet.items.push_back(backTo(&Pet::openMenu));
    sheet.items.back().share = 2;
    sheet.items.push_back(button(say(L"Inviter", L"Invite"), Icon::Plus, [this] { openFriends(0); }, 2));
    open(std::move(sheet));
}

// Les compagnons de cet ordinateur : ceux qu'on a faits, et ceux qu'on a reçus. Cliquer en fait venir un.
void Pet::openFriends(int page, bool removing) {
    constexpr int kPerPage = 6;
    std::vector<shelf::Friend> all = shelf::others(manifest_.id);
    std::erase_if(all, [](const shelf::Friend& one) { return seated(one.id); });
    const int pages = std::max(1, (int(all.size()) + kPerPage - 1) / kPerPage);
    page = std::min(page, pages - 1);
    Sheet sheet{{title(removing ? say(L"Supprimer qui ?", L"Delete who?") : say(L"Un copain ?", L"A friend?"))}, kPageWidth};
    if (!removing) sheet.items.push_back(words(all.empty() ? say(L"Avec un deuxième compagnon à côté, on joue, on danse et on rigole à deux !", L"With a second companion next to me, we play, dance and laugh together!")
                                                          : say(L"Qui vient jouer avec moi ?", L"Who’s coming to play with me?"), true));
    const int last = std::min(int(all.size()), (page + 1) * kPerPage), alone = (last - page * kPerPage) % 3;
    for (int i = page * kPerPage; i < last; ++i) {
        const shelf::Friend& one = all[std::size_t(i)];
        // Sa photo doit vivre aussi longtemps que son dessin.
        const auto photo = std::make_shared<Photo>();
        grib::Look look = grib::Look::parse(one.manifest.look);
        if (look.photo) {
            const auto bytes = shelf::read(one.file);
            const auto payload = core::Payload::parse(bytes);
            if (const auto png = payload ? payload->find("photo") : std::nullopt) *photo = Photo::decode(*png);
            look.picture = photo->picture(), look.photo = bool(*photo);
        }
        const Art art = [photo, drawing = dressedIn(look)](grib::Pen& pen) { drawing(pen); };
        sheet.items.push_back(drawn(text::widen(one.manifest.name), art, removing ? std::function<void()>([this, one] {
            open({{title(text::widen(one.manifest.name)), words(say(L"Le supprimer pour toujours, avec ses souvenirs ?", L"Delete them forever, with all their memories?")),
                   button(say(L"Non", L"No"), Icon::None, [this] { openFriends(0); }, 2), button(say(L"Supprimer", L"Delete"), Icon::None, [this, one] {
                       if (!seated(one.id)) shelf::forget(one);
                       openFriends(0);
                   }, 2)},
                  kPageWidth});
        }) : [this, one] {
            bubble_.hide();
            shelf::bring(one.file);
        }, i >= last - alone ? alone : 3));
    }
    if (pages > 1) sheet.items.push_back(button(page + 1 == pages ? say(L"Début", L"Start") : say(L"Suite", L"Next"), Icon::None, [this, page, pages, removing] { openFriends((page + 1) % pages, removing); }));
    if (!removing) {
        Entry make = button(all.empty() ? say(L"Lui faire un copain", L"Make them a friend") : say(L"En faire un", L"Make one"), Icon::Plus, [this] {
            bubble_.hide(false);
            if (!atelier::open()) atelier::openSite();
        }, all.empty() ? 1 : 2);
        make.fill = kYellow;
        sheet.items.push_back(make);
        if (!all.empty()) sheet.items.push_back(button(say(L"Supprimer", L"Delete"), Icon::None, [this] { openFriends(0, true); }, 2));
        sheet.items.push_back(backTo(&Pet::openMenu));
    } else sheet.items.push_back(button(say(L"Retour", L"Back"), Icon::Back, [this] { openFriends(0); }));
    open(std::move(sheet));
}

// ————— Les cadeaux —————

// L'offrir : lui, ou seulement sa tenue. On choisit un petit mot tout prêt, et on envoie le fichier soi-même.
void Pet::openOffer() {
    const auto file = [this](bool outfit) {
        return [this, outfit] {
            if (outfit || !photo_) return offer(outfit);
            // Sa tête est une photo : on le dit avant de faire le fichier.
            open({{title(say(L"Ta photo est dedans", L"Your photo is in it")), words(say(L"La personne qui reçoit ce cadeau aura la photo de son visage. Offre-le à quelqu’un que tu connais.", L"Whoever gets this gift will have the photo of this face. Give it to someone you know.")),
                   button(say(L"Annuler", L"Cancel"), Icon::None, [this] { openOffer(); }, 2), button(say(L"D’accord", L"OK"), Icon::None, [this] { offer(false); }, 2)},
                  kPageWidth});
        };
    };
    Entry note = button((manifest_.french ? L"« " : L"“") + text::widen(core::wordsOf(offerWords_, manifest_.french)) + (manifest_.french ? L" »" : L"”"), Icon::Loop, [this] {
        offerWords_ = (offerWords_ + 1) % core::kWords;
        openOffer();
    });
    const std::string outfit = core::outfitOf(manifest_.look);
    Sheet sheet{{title(say(L"Un cadeau pour un ami", L"A gift for a friend")), words(say(L"Choisis un petit mot, puis le cadeau.", L"Pick a note, then the gift."), true), note,
                 drawn(text::widen(manifest_.name), dressedIn(look_), file(false), outfit.empty() ? 1 : 2)},
                kPageWidth};
    if (!outfit.empty()) sheet.items.push_back(drawn(say(L"Sa tenue", L"Their outfit"), dressedIn(grib::Look::parse(core::wearing("skin=e9e4da;eyes=dots,2c2a35", outfit))), file(true), 2));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

void Pet::offer(bool outfit) {
    const auto bytes = shelf::read(file_);
    const auto payload = core::Payload::parse(bytes);
    const core::Gift gift{outfit, shared::here(), manifest_.name, offerWords_, outfit ? core::outfitOf(manifest_.look) : std::string()};
    std::wstring path;
    PWSTR downloads = nullptr;
    if (payload && SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads, KF_FLAG_CREATE, nullptr, &downloads))) {
        std::wstring name = (outfit ? say(L"Tenue de ", L"Outfit from ") : say(L"Cadeau ", L"Gift ")) + text::widen(manifest_.name);
        for (wchar_t& c : name)
            if (c < 32 || std::wstring_view(L"\\/:*?\"<>|.").find(c) != std::wstring_view::npos) c = L' ';
        path = std::wstring(downloads) + L"\\" + name;
        for (int i = 2; GetFileAttributesW((path + L".gribouille").c_str()) != INVALID_FILE_ATTRIBUTES; ++i) path = std::wstring(downloads) + L"\\" + name + L" (" + std::to_wstring(i) + L")";
        path += L".gribouille";
        if (!shelf::write(path, outfit ? core::Payload{}.with("gift", gift.write()) : payload->with("gift", gift.write()))) path.clear();
    }
    CoTaskMemFree(downloads);
    if (path.empty()) return open({{title(say(L"Oups !", L"Oops!")), words(say(L"Je n’ai pas réussi à faire le fichier. Il reste peut-être trop peu de place.", L"I couldn’t make the file. There may not be enough space left.")), backTo(&Pet::openMore)}, kPageWidth});
    Entry where = button(say(L"Voir le fichier", L"Show the file"), Icon::Window, [this, path] {
        bubble_.hide(false);
        if (const PIDLIST_ABSOLUTE item = ILCreateFromPathW(path.c_str())) SHOpenFolderAndSelectItems(item, 0, nullptr, 0), ILFree(item);
    });
    where.fill = kYellow;
    open({{title(say(L"Ton cadeau est prêt !", L"Your gift is ready!")),
           words(say(L"Envoie le fichier à ton ami : Discord, Messenger, courriel… Il l’ouvre avec Gribouille.", L"Send the file to your friend: Discord, Messenger, email… They open it with Gribouille.")), where,
           words(say(L"Il est dans tes Téléchargements.", L"It’s in your Downloads."), true), backTo(&Pet::openMore)},
          kPageWidth});
}

// Les cadeaux reçus, et ce qu'ils ouvrent.
void Pet::openGifts() {
    Sheet sheet{{title(say(L"Cadeaux reçus : ", L"Gifts received: ") + std::to_wstring(gifts_))}, kPageWidth};
    for (int i = 0; i < grib::kThanks; ++i) {
        const grib::Thanks& one = grib::thanks(i);
        const std::wstring name = text::widen(manifest_.french ? one.fr : one.en);
        if (gifts_ < one.gifts) {
            Entry item = check(name, false, nullptr);
            item.text = std::to_wstring(one.gifts) + (one.gifts == 1 ? say(L" cadeau : ", L" gift: ") : say(L" cadeaux : ", L" gifts: ")) + name;
            item.icon = Icon::Lock;
            sheet.items.push_back(item);
        } else if (one.gifts == grib::kSurpriseGifts || one.gifts == grib::kJigGifts) {
            sheet.items.push_back(button(name, one.gifts == grib::kJigGifts ? Icon::Note : Icon::Gift, asking(one.gifts == grib::kJigGifts ? Ask::Jig : Ask::Unwrap)));
        } else {
            const int number = one.gifts == grib::kBowGifts ? 9 : one.gifts == grib::kBoxGifts ? 10 : 11;
            const bool on = brain_.memory().outfit == number;
            sheet.items.push_back(check(name, on, [this, number, on] {
                brain_.wearOutfit(on ? 0 : number);
                remember();
                openGifts();
            }));
        }
    }
    if (gifts_ >= grib::kJigGifts) sheet.items.push_back(button(say(L"Papier cadeau pour son animal", L"Gift wrap for their pet"), Icon::Star, [this] { openChoice(grib::Slot::Coat); }));
    sheet.items.push_back(words(say(L"Un ami t’offre un compagnon ou une tenue ? Ouvre son fichier, et il compte ici.", L"Did a friend give you a companion or an outfit? Open their file and it counts here."), true));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

void Pet::openMusic() {
    static constexpr const wchar_t* kNames[][2] = {{L"Guitare", L"Guitar"}, {L"Piano", L"Piano"}, {L"Tambours", L"Drums"}, {L"Flûte", L"Flute"}, {L"Violon", L"Violin"}, {L"Trompette", L"Trumpet"}};
    Sheet sheet{{title(say(L"Son instrument", L"Their instrument"))}, kPageWidth};
    for (int i = 0; i < grib::kInstruments; ++i) {
        Entry item = tile(say(kNames[i][0], kNames[i][1]), Hold(int(Hold::Guitar) + i), [this, i] {
            bubble_.hide();
            brain_.perform(grib::Instrument(i));
            remember();
        });
        item.on = brain_.memory().instrument == i;
        sheet.items.push_back(item);
    }
    sheet.items.push_back(check(say(L"En jouer de temps en temps", L"Play now and then"), concerts_, [this] {
        shared::setConcerts(concerts_ = !concerts_);
        openMusic();
    }));
    sheet.items.push_back(check(say(L"Avec le son, tout doux", L"With sound, softly"), sound_, [this] {
        shared::setSound(sound_ = !sound_);
        if (sound_) brain_.ask(Ask::Music);  // on l'entend tout de suite
        openMusic();
    }));
    sheet.items.push_back(backTo(&Pet::openGames));
    open(std::move(sheet));
}

void Pet::openFriendship() {
    const grib::Memory& memory = brain_.memory();
    const int level = memory.level();
    static constexpr const wchar_t* kGifts[][2] = {{L"Nœud papillon", L"Bow tie"}, {L"Lunettes étoiles", L"Star glasses"}, {L"Cape", L"Cape"}, {L"Couronne", L"Crown"}};
    Sheet sheet{{title(say(L"Notre amitié", L"Our friendship")), hearts(memory),
                 words(level == grib::kLevels ? say(L"Meilleurs amis pour la vie !", L"Best friends forever!")
                                              : say(L"Un cœur de plus, un cadeau de plus.", L"One more heart, one more gift."),
                       true)},
                kPageWidth};
    for (int i = 0; i < 4; ++i) {
        const int gift = i + 2;
        const bool on = memory.gift == gift;
        Entry item = check(say(kGifts[i][0], kGifts[i][1]), on, nullptr);
        if (level >= gift)
            item.action = [this, gift, on] {
                brain_.wearGift(on ? 0 : gift);
                remember();
                openFriendship();
            };
        else item.icon = Icon::Lock;
        sheet.items.push_back(item);
    }
    if (memory.treasures > 0)
        sheet.items.push_back(words(std::wstring(say(L"Trésors trouvés : ", L"Treasures found: ")) + std::to_wstring(memory.treasures), true));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

// ————— Missions et album —————

void Pet::openMissions() {
    const grib::Memory& memory = brain_.memory();
    Sheet sheet{{title(say(L"Missions du jour", L"Today’s missions"))}, kPageWidth};
    for (int i = 0; i < grib::kMissions; ++i) {
        const grib::Goal goal = memory.mission[i];
        const int steps = grib::stepsOf(goal);
        std::wstring name = text::widen(grib::missionText(goal, memory.missionDay, manifest_.french));
        if (steps > 1 && !memory.done(i)) name += L" (" + std::to_wstring(memory.progress[i]) + L"/" + std::to_wstring(steps) + L")";
        sheet.items.push_back(check(name, memory.done(i), [this, goal] { doMission(goal); }));
    }
    int next = 0;
    while (next < grib::kRewards && grib::reward(next).stars <= memory.stars) ++next;
    std::wstring line = (memory.stars == 1 ? std::wstring(say(L"1 étoile.\n", L"1 star.\n")) : std::to_wstring(memory.stars) + say(L" étoiles.\n", L" stars.\n"));
    if (next < grib::kRewards) line += say(L"Prochaine surprise dans ", L"Next surprise in ") + std::to_wstring(grib::reward(next).stars - memory.stars) + L".";
    else line += say(L"L’album est complet !", L"The album is complete!");
    sheet.items.push_back(words(line, true));
    sheet.items.push_back(backTo(&Pet::openMenu));
    sheet.items.back().share = 2;
    Entry album = button(L"Album", Icon::Gift, [this] { openAlbum(0); }, 2);
    album.fill = kYellow;
    sheet.items.push_back(album);
    open(std::move(sheet));
}

// Cliquer une mission la commence, ou explique comment faire.
void Pet::doMission(grib::Goal goal) {
    using grib::Goal;
    const auto tip = [this](const wchar_t* french, const wchar_t* english) { speak(say(french, english), 2 * kTalkMs, true); };
    switch (goal) {
        case Goal::Hug: return asking(Ask::Hug)();
        case Goal::Snack: case Goal::Favourite: return openSnacks();
        case Goal::Dance: return asking(Ask::Dance)();
        case Goal::Compliment: return asking(Ask::Compliment)();
        case Goal::Draw: return asking(Ask::Draw)();
        case Goal::Nap: return asking(Ask::Nap)();
        case Goal::Ball: return asking(Ask::Ball)();
        case Goal::Juggle: return asking(Ask::Juggle)();
        case Goal::Read: return asking(Ask::Read)();
        case Goal::Climb: return asking(Ask::Climb)();
        case Goal::Concert: return openMusic();
        case Goal::HighFive: return asking(Ask::HighFive)();
        case Goal::Flip: return asking(Ask::Flip)();
        case Goal::Care: case Goal::PetPlay: return openPet();
        case Goal::PetDress: return openWardrobe();
        case Goal::Wear: case Goal::Rare: return openAlbum(0);
        case Goal::Study: return openStudy();
        case Goal::Stroke: return tip(L"Passe la souris sur moi, à gauche, à droite !", L"Move the mouse over me, left and right!");
        case Goal::Throw: return tip(L"Attrape-moi avec la souris, et lance-moi !", L"Grab me with the mouse and throw me!");
        case Goal::Ride: return tip(L"Attrape-moi, et pose-moi en haut d’une fenêtre !", L"Grab me and set me down on top of a window!");
        case Goal::MakeUp: return tip(L"Clique trois fois sur moi… puis fais-moi un câlin.", L"Click me three times… then give me a hug.");
        case Goal::Listen: return tip(L"Mets de la musique, je danse avec toi !", L"Play some music, I’ll dance with you!");
        default: return tip(L"Laisse-moi seul quelques minutes, je vais chercher !", L"Leave me alone for a few minutes, I’ll go and look!");
    }
}

// Ce que les étoiles ont ouvert, et ce qui vient ensuite : la prochaine surprise se montre, les autres restent secrètes.
void Pet::openAlbum(int page) {
    constexpr int kPerPage = 9, kLast = (grib::kRewards - 1) / kPerPage;
    const grib::Memory& memory = brain_.memory();
    Sheet sheet{{title(std::wstring(say(L"Album : ", L"Album: ")) + std::to_wstring(memory.stars) + (memory.stars == 1 ? say(L" étoile", L" star") : say(L" étoiles", L" stars")))}, kPageWidth};
    bool next = page == 0 || grib::reward(page * kPerPage - 1).stars <= memory.stars;
    for (int i = page * kPerPage; i < std::min(grib::kRewards, (page + 1) * kPerPage); ++i) {
        const grib::Reward& one = grib::reward(i);
        const bool locked = memory.stars < one.stars;
        if (locked && !std::exchange(next, false)) {
            sheet.items.push_back(tile(std::to_wstring(one.stars) + say(L" étoiles", L" stars"), Icon::Lock, nullptr));
            continue;
        }
        Entry item = surprise(one, page);
        if (locked) item.locked = true, item.on = false, item.text = std::to_wstring(one.stars) + say(L" étoiles", L" stars"), item.action = [this] { openMissions(); };
        sheet.items.push_back(item);
    }
    sheet.items.push_back(words(say(L"Trois missions par jour,\nune étoile chacune.", L"Three missions a day,\none star each."), true));
    sheet.items.push_back(backTo(&Pet::openMissions));
    sheet.items.back().share = 2;
    sheet.items.push_back(button(page == kLast ? say(L"Début", L"Start") : say(L"Suite", L"Next"), Icon::None, [this, page] { openAlbum(page == kLast ? 0 : page + 1); }, 2));
    open(std::move(sheet));
}

// Une case de l'album : on y voit la surprise, et cliquer l'essaie.
Entry Pet::surprise(const grib::Reward& one, int page) {
    const std::wstring name = text::widen(manifest_.french ? one.fr : one.en);
    switch (one.prize) {
        case grib::Prize::Pet: {
            constexpr grib::Species kShown[] = {grib::Species::Cat, grib::Species::Dog, grib::Species::Rabbit, grib::Species::Fox, grib::Species::Owl, grib::Species::Dragon};
            const auto shown = kShown[std::min(one.what, int(std::size(kShown))) - 1];
            return drawn(name, portrait(shown, grib::natural(shown), 2), [this] { openPetChoice(); });
        }
        case grib::Prize::Dress: {
            const grib::Slot slot = grib::Slot(one.what / 100);
            grib::Dress dress;
            dress.what[int(slot)] = std::uint8_t(one.what % 100);
            return drawn(name, portrait(brain_.critter() ? brain_.critter().species() : grib::Species::Cat, dress, 2), [this, slot] { openChoice(slot); });
        }
        case grib::Prize::Outfit: {
            const int number = one.what;
            const bool on = brain_.memory().outfit == number;
            Entry item = drawn(name, [this, number](grib::Pen& pen) {
                const grib::Look worn = grib::dressed(look_, grib::outfit(number));
                pen.at(0, number == 3 || number == 8 ? 6.f : 3.f, 0, 0.32f, 0.32f, [&] { grib::drawHeadOnly(pen, worn, grib::sitting()); });
            }, [this, number, on, page] {
                brain_.wearOutfit(on ? 0 : number);
                remember();
                openAlbum(page);
            });
            item.on = on;
            return item;
        }
        default: {
            const Ask what = Ask(one.what);
            if (what == Ask::Magic) return tile(name, Hold::Wand, asking(what));
            return tile(name, what == Ask::Bubbles ? Icon::Bubbles : what == Ask::Moonwalk ? Icon::Note : what == Ask::Spin ? Icon::Loop : Icon::Star, asking(what));
        }
    }
}

// ————— Ses tenues —————

Entry Pet::seasons(std::function<void()> again) {
    return check(say(L"S’habiller selon le jour", L"Dress for the day"), seasonal_, [this, again = std::move(again)] {
        shared::setSeasonal(seasonal_ = !seasonal_);
        again();
    });
}

// Sa garde-robe, la même que dans l'atelier. Cliquer une tenue la lui met.
void Pet::openOutfits(int page) {
    constexpr int kPerPage = 9;
    const std::vector<std::string> outfits = shelf::outfits();
    const int pages = std::max(1, (int(outfits.size()) + kPerPage - 1) / kPerPage);
    const std::string worn = core::outfitOf(manifest_.look);
    Sheet sheet{{title(say(L"Ses tenues", L"Their outfits"))}, kPageWidth};
    if (outfits.empty()) sheet.items.push_back(words(say(L"Son armoire est vide. Dans l’atelier, chaque tenue que tu lui mets est gardée ici.", L"The wardrobe is empty. In the workshop, every outfit you put on is kept here."), true));
    for (int i = page * kPerPage; i < std::min(int(outfits.size()), (page + 1) * kPerPage); ++i) {
        const std::string& outfit = outfits[std::size_t(i)];
        grib::Look look = grib::Look::parse(core::wearing(manifest_.look, outfit));
        look.picture = look_.picture, look.photo = look_.photo;
        Entry item = cell(dressedIn(look), [this, outfit] { wear(outfit); }, outfit == worn, false);
        item.share = 3;
        sheet.items.push_back(item);
    }
    if (!outfits.empty()) sheet.items.insert(sheet.items.begin() + 1, seasons([this, page] { openOutfits(page); }));
    if (pages > 1) sheet.items.push_back(button(page + 1 == pages ? say(L"Début", L"Start") : say(L"Suite", L"Next"), Icon::None, [this, page, pages] { openOutfits((page + 1) % pages); }));
    Entry more = button(say(L"Atelier", L"Workshop"), Icon::Plus, [this] { openAtelier(); }, 2);
    more.fill = kYellow;
    sheet.items.push_back(backTo(&Pet::openMore));
    sheet.items.back().share = 2;
    sheet.items.push_back(more);
    open(std::move(sheet));
}

// ————— Son animal —————

std::wstring Pet::petName(grib::Species species) const {
    const std::wstring given = settings_.petName(int(species));
    if (!given.empty()) return given;
    std::wstring kind = text::widen(grib::speciesName(species, manifest_.french));
    if (!kind.empty()) kind[0] = wchar_t(towlower(kind[0]));
    const bool she = species == grib::Species::Turtle || species == grib::Species::Unicorn;
    return say(she ? L"Sa " : L"Son ", L"Their ") + kind;
}

void Pet::openPet() {
    const grib::Critter& pet = brain_.critter();
    if (!pet) return openPetChoice();
    std::wstring growth = say(L"Il a fini de grandir.", L"It’s all grown up.");
    if (pet.stage() + 1 < grib::kStages) {
        const int left = std::max(1, int(std::ceil(grib::kGrownAt[pet.stage() + 1] - brain_.memory().petOf(pet.species()).care)));
        growth = manifest_.french ? L"Encore " + std::to_wstring(left) + (left == 1 ? L" soin et il grandit." : L" soins et il grandit.") : std::to_wstring(left) + (left == 1 ? L" more bit of care and it grows." : L" more bits of care and it grows.");
    }
    // La page reste ouverte : on voit l'animal réagir juste en dessous.
    const auto doing = [this](Ask what) {
        return [this, what] {
            brain_.ask(what);
            openPet();
        };
    };
    Sheet sheet{{title(petName(pet.species())), words(growth, true), tile(say(L"Caresser", L"Stroke"), Icon::Heart, doing(Ask::PetLove)), tile(say(L"Nourrir", L"Feed"), Hold::Cookie, doing(Ask::PetFeed)),
                 tile(say(L"Jouer", L"Play"), Hold::Ball, doing(Ask::PetPlay)),
                 pet.stage() > 0 ? tile(say(L"Son tour", L"Its trick"), Icon::Star, doing(Ask::PetTrick)) : tile(say(L"Son tour", L"Its trick"), Icon::Lock, nullptr),
                 drawn(say(L"L’habiller", L"Dress it"), portrait(pet.species(), pet.dress(), pet.stage()), [this] { openWardrobe(); }),
                 tile(say(L"Son nom", L"Its name"), Hold::Pad, [this] { bubble_.type(settings_.petName(int(brain_.memory().pet))), openPetName(); })},
                kPageWidth};
    sheet.items.push_back(button(say(L"Un autre animal", L"Another pet"), Icon::Loop, [this] { openPetChoice(); }));
    sheet.items.push_back(backTo(&Pet::openMore));
    open(std::move(sheet));
}

void Pet::openPetChoice() {
    const grib::Memory& memory = brain_.memory();
    const bool free = memory.mayAdopt();
    Sheet sheet{{title(memory.adopted ? say(L"Ses animaux", L"Their pets") : say(L"Son animal", L"Their pet"))}, kPageWidth};
    int next = 0;
    while (next < grib::kRewards && (grib::reward(next).prize != grib::Prize::Pet || grib::reward(next).stars <= memory.stars)) ++next;
    std::wstring line = memory.adopted ? say(L"Tu peux en choisir un de plus !", L"You can choose one more!") : say(L"Choisis-en un !", L"Choose one!");
    if (!free) {
        if (next == grib::kRewards) line = say(L"Ils vivent tous avec lui, un à la fois.", L"They all live here, one at a time.");
        else {
            const int left = grib::reward(next).stars - memory.stars;
            line = (memory.adopted ? std::wstring(say(L"Un de plus dans ", L"One more in ")) : std::wstring(say(L"Un animal à adopter dans ", L"A pet to adopt in "))) + std::to_wstring(left) +
                   (left == 1 ? say(L" étoile.", L" star.") : say(L" étoiles.", L" stars."));
        }
    }
    sheet.items.push_back(words(line, true));
    for (int i = 1; i <= grib::kSpecies; ++i) {
        const auto species = grib::Species(i);
        const bool mine = memory.has(species);
        const std::wstring given = mine ? settings_.petName(i) : L"";
        Entry item = drawn(given.empty() ? text::widen(grib::speciesName(species, manifest_.french)) : given, portrait(species, mine ? memory.petOf(species).dress : grib::natural(species), 2), nullptr, 4);
        item.locked = !mine && !free;
        item.on = memory.pet == species;
        // Ceux qui attendent une étoile montrent le chemin : les missions.
        item.action = item.locked ? std::function<void()>([this] { openMissions(); }) : [this, species, i] {
            brain_.adopt(species);
            remember();
            lookAtDesktop();
            if (!settings_.petName(i).empty()) return openPet();
            bubble_.type({});
            openPetName();
        };
        sheet.items.push_back(item);
    }
    sheet.items.push_back(memory.pet == grib::Species::None ? backTo(&Pet::openMore) : backTo(&Pet::openPet));
    open(std::move(sheet));
}

void Pet::openPetName() {
    Entry field;
    field.kind = Kind::Field;
    field.text = say(L"Écris son nom", L"Type its name");
    Entry ok = button(say(L"D’accord", L"OK"), Icon::None, [this] {
        std::wstring name = bubble_.typed().substr(0, 16);
        while (!name.empty() && name.back() == L' ') name.pop_back();
        while (!name.empty() && name.front() == L' ') name.erase(0, 1);
        if (!name.empty()) settings_.setPetName(int(brain_.memory().pet), name);
        openPet();
    }, 2);
    ok.fill = kYellow;
    const auto idea = [this] {
        static constexpr const wchar_t* kIdeas[] = {L"Moka", L"Biscuit", L"Pixel", L"Nougat", L"Caramel", L"Pistache", L"Zigzag", L"Bulle", L"Tofu", L"Mochi", L"Noisette", L"Flocon", L"Pépin", L"Réglisse", L"Cannelle",
                                                    L"Olive", L"Patate", L"Ziggy", L"Praline", L"Mango", L"Plume", L"Cookie", L"Pépite", L"Confetti"};
        bubble_.type(kIdeas[++turn_ % std::size(kIdeas)]);
        openPetName();
    };
    open({{title(say(L"Comment s’appelle-t-il ?", L"What’s its name?")), field, button(say(L"Une idée", L"An idea"), Icon::Star, idea, 2), ok,
           button(say(L"Plus tard", L"Later"), Icon::Back, [this] { openPet(); })},
          kPageWidth});
}

// Sa garde-robe : six endroits à changer, et le résultat en grand.
void Pet::openWardrobe() {
    const grib::Critter& pet = brain_.critter();
    if (!pet) return openPetChoice();
    const grib::Dress& worn = pet.dress();
    Entry picture;
    picture.kind = Kind::Picture;
    picture.art = portrait(pet.species(), worn, 2);
    Sheet sheet{{title(petName(pet.species())), picture}, kPageWidth};
    static constexpr const wchar_t* kNames[][2] = {{L"Couleur", L"Colour"}, {L"Motif", L"Pattern"}, {L"Chapeau", L"Hat"}, {L"Lunettes", L"Glasses"}, {L"Cou", L"Collar"}, {L"Habit", L"Outfit"}};
    for (int i = 0; i < grib::kSlots; ++i) {
        const auto slot = grib::Slot(i);
        sheet.items.push_back(drawn(say(kNames[i][0], kNames[i][1]), drawingOf(slot, worn.what[i], worn.tint[i]), [this, slot] { openChoice(slot); }));
    }
    sheet.items.push_back(backTo(&Pet::openPet));
    sheet.items.back().share = 2;
    Entry surprise = button(say(L"Surprise !", L"Surprise!"), Icon::Gift, [this] {
        brain_.surprisePet();
        remember();
        openWardrobe();
    }, 2);
    surprise.fill = kYellow;
    sheet.items.push_back(surprise);
    open(std::move(sheet));
}

// Chaque case montre son animal avec la chose ; les ronds dessous changent la couleur de tout.
void Pet::openChoice(grib::Slot slot, const std::wstring& note) {
    const grib::Critter& pet = brain_.critter();
    if (!pet) return openPetChoice();
    const int at = int(slot), worn = pet.dress().what[at], tint = pet.dress().tint[at];
    static constexpr const wchar_t* kTitles[][2] = {{L"Sa couleur", L"Its colour"}, {L"Son motif", L"Its pattern"}, {L"Son chapeau", L"Its hat"}, {L"Ses lunettes", L"Its glasses"}, {L"Son cou", L"Its collar"}, {L"Son habit", L"Its outfit"}};
    Sheet sheet{{title(say(kTitles[at][0], kTitles[at][1])), words(note.empty() ? text::widen(grib::choiceName(slot, worn, manifest_.french)) : note, true)}, kPageWidth};
    const auto put = [this, slot](int what, int color) {
        return [this, slot, what, color] {
            brain_.dressPet(slot, what, color);
            remember();
            openChoice(slot);
        };
    };
    for (int i = 0; i < grib::kChoices[at]; ++i) {
        grib::Dress tried = pet.dress();
        tried.what[at] = std::uint8_t(i);
        const bool locked = !brain_.mayWear(slot, i);
        const Art art = slot == grib::Slot::Hat ? closeUp(pet.species(), tried, 9) : slot == grib::Slot::Glasses ? closeUp(pet.species(), tried, 1) : slot == grib::Slot::Neck ? closeUp(pet.species(), tried, -11) : portrait(pet.species(), tried, 2);
        sheet.items.push_back(cell(art, locked ? std::function<void()>([this, slot, i] {
            const std::wstring name = text::widen(grib::choiceName(slot, i, manifest_.french)), stars = std::to_wstring(grib::starsFor(slot, i));
            if (slot == grib::Slot::Coat && i == grib::kWrapped) return openChoice(slot, name + say(L" : à gagner avec 20 cadeaux d’amis", L": yours with 20 gifts from friends"));
            openChoice(slot, name + (manifest_.french ? L" : à gagner avec " + stars + L" étoiles" : L": yours with " + stars + L" stars"));
        }) : put(i, tint), i == worn, locked));
    }
    if (slot != grib::Slot::Coat)
        for (int i = 0; i < grib::kTints; ++i) {
            Entry dot;
            dot.kind = Kind::Dot;
            dot.share = grib::kTints;
            dot.fill = grib::tintOf(i);
            dot.on = i == tint;
            dot.action = put(worn, i);
            if (i == 0) dot.art = [](grib::Pen& pen) {  // la couleur d'origine
                constexpr grib::Color kParts[] = {grib::rgb(0xff9fa6), grib::rgb(0xfff09a), grib::rgb(0xa0cdff)};
                for (int k = 0; k < 3; ++k) pen.at(0, 0, float(k) * 2.0944f, 1, 1, [&] { pen.draw(grib::poly({{0, 0}, {0, -26}, {23, 13}}), grib::flat(kParts[k])); });
            };
            sheet.items.push_back(dot);
        }
    sheet.items.push_back(backTo(&Pet::openWardrobe));
    open(std::move(sheet));
}

// ————— Étudier ensemble —————

void Pet::openStudy() {
    if (studyEnd_) {
        const int left = int((studyEnd_ - now() + 59999) / 60000);
        return open({{title(say(L"On étudie !", L"We’re studying!")), words(manifest_.french ? L"Encore " + std::to_wstring(left) + L" min." : std::to_wstring(left) + L" min left."),
                      button(say(L"Arrêter", L"Stop"), Icon::None, [this] {
                          studyEnd_ = 0;
                          openStudy();
                      }),
                      backTo(&Pet::openMore)},
                     kPageWidth});
    }
    const auto lasting = [this](int minutes) {
        return button(std::to_wstring(minutes) + L" min", Icon::None, [this, minutes] {
            studyEnd_ = now() + std::int64_t(minutes) * 60000;
            asking(Ask::Study)();
        }, 3);
    };
    open({{title(say(L"Étudier ensemble", L"Study together")),
           words(say(L"Je travaille en silence à côté de toi, et je te félicite à la fin.", L"I’ll work quietly next to you, and cheer for you at the end."), true), lasting(15), lasting(25), lasting(50),
           backTo(&Pet::openMore)},
          kPageWidth});
}

// ————— Il aide l'ordinateur —————

std::wstring Pet::lasting(std::int64_t left) const {
    const int minutes = int((left + 59999) / 60000);
    return minutes < 60 ? std::to_wstring(minutes) + L" min" : std::to_wstring(minutes / 60) + L" h" + (minutes % 60 ? (minutes % 60 < 10 ? L" 0" : L" ") + std::to_wstring(minutes % 60) : L"");
}

void Pet::openHelp() {
    before_ = chores::running(), beforeAt_ = now();  // un premier relevé, pour voir ensuite qui travaille
    Entry sleepy = tile(say(L"Mettre en veille", L"Put to sleep"), Icon::Moon, [this] { openSleep(); }, 2), awake = tile(say(L"Rester éveillé", L"Stay awake"), Hold::Mug, [this] { openAwake(); }, 2);
    sleepy.on = bedtime_.on(), awake.on = awakeUntil_ != 0;
    Entry look = button(say(L"Qu’est-ce qui le ralentit ?", L"What slows it down?"), Icon::None, [this] { openScan(); });
    look.art = loupe;
    look.fill = kYellow;
    Entry tidy = button(say(L"Ranger mes fenêtres", L"Tidy my windows"), Icon::Window, [this] { openWindows(); });
    open({{title(say(L"Ton PC", L"Your PC")), look, sleepy, awake, tidy, backTo(&Pet::openMenu)}, kPageWidth});
}

void Pet::openWindows() {
    const int count = int(Tidy::movable().size());
    const auto shaped = [&](int many, const wchar_t* name) {
        Entry item = tile(name, Icon::None, [this, many] {
            bubble_.hide();
            brain_.ask(Ask::Tidy);
            tidy_.arrange(many, desktop_.dpi);
        });
        item.art = [many](grib::Pen& pen) {
            const std::vector<core::Box> places = core::places({0, 0, 240, 176}, many, 14);
            constexpr grib::Color kFills[] = {grib::rgb(0xa9d8ff), grib::rgb(0xffe27a), grib::rgb(0xffb3c0), grib::rgb(0xb6ecc4)};
            for (std::size_t i = 0; i < places.size(); ++i) {
                const core::Box& b = places[i];
                pen.draw(grib::roundRect(float(b.left) / 10 - 12, float(b.top) / 10 - 9, float(b.right - b.left) / 10, float(b.bottom - b.top) / 10, 1.6f), grib::inked(kFills[i], 0, 1.6f));
            }
        };
        if (count < many) item.action = {};  // pas assez de fenêtres pour ce dessin
        return item;
    };
    Sheet sheet{{title(say(L"Mes fenêtres", L"My windows")),
                 words(count < 2 ? say(L"Ouvre au moins deux fenêtres, et je les range !", L"Open at least two windows, and I’ll tidy them!") : say(L"Celle de devant prend la plus grande place.", L"The front one gets the biggest spot."), true),
                 shaped(2, say(L"Deux", L"Two")), shaped(3, say(L"Trois", L"Three")), shaped(4, say(L"Quatre", L"Four"))},
                kPageWidth};
    if (tidy_.restorable()) {
        Entry undo = button(say(L"Comme avant", L"Put them back"), Icon::Loop, [this] {
            bubble_.hide();
            brain_.ask(Ask::Tidy);
            tidy_.restore();
        });
        undo.fill = kYellow;
        sheet.items.push_back(undo);
    }
    sheet.items.push_back(backTo(&Pet::openHelp));
    open(std::move(sheet));
}

void Pet::openSleep() {
    if (bedtime_.on())
        return open({{title(say(L"Mise en veille", L"Going to sleep")), words(say(L"Dans ", L"In ") + lasting(bedtime_.left(now())) + say(L", ton PC s’endort.", L", your PC goes to sleep.")),
                      button(say(L"Annuler", L"Cancel"), Icon::None, [this] {
                          bedtime_.cancel();
                          openSleep();
                      }),
                      backTo(&Pet::openHelp)},
                     kPageWidth});
    const auto after = [this](int minutes) {
        return button(lasting(std::int64_t(minutes) * 60000), Icon::None, [this, minutes] {
            stopAwake();
            bedtime_.set(now(), minutes * kMinute);
            bubble_.hide();
            speak(say(L"D’accord, dodo dans ", L"OK, sleep in ") + lasting(std::int64_t(minutes) * 60000) + say(L" !", L"!"), kTalkMs, true);
        }, 2);
    };
    open({{title(say(L"Mettre en veille", L"Put to sleep")), words(say(L"Rien ne se ferme. Je te préviens une minute avant, et tu peux encore dire non.", L"Nothing gets closed. I’ll warn you one minute before, and you can still say no."), true), after(15), after(30), after(60), after(120),
           backTo(&Pet::openHelp)},
          kPageWidth});
}

void Pet::openAwake() {
    if (awakeUntil_)
        return open({{title(say(L"On reste éveillés !", L"We’re staying awake!")), words(say(L"Encore ", L"For ") + lasting(awakeUntil_ - now()) + say(L".", L" more.")),
                      button(say(L"Arrêter", L"Stop"), Icon::None, [this] {
                          stopAwake();
                          openAwake();
                      }),
                      backTo(&Pet::openHelp)},
                     kPageWidth});
    const auto during = [this](int hours) {
        return button(lasting(std::int64_t(hours) * 3600000), Icon::None, [this, hours] {
            bedtime_.cancel();
            awakeUntil_ = now() + hours * 60 * kMinute;
            chores::stayAwake(true);
            bubble_.hide();
            speak(say(L"Je veille sur ton PC !", L"I’ll keep your PC awake!"), kTalkMs, true);
        }, 3);
    };
    open({{title(say(L"Rester éveillé", L"Stay awake")),
           words(say(L"Ton PC ne s’endort pas tout seul : pratique pour un long téléchargement. Laisse ton portable ouvert et branché.", L"Your PC won’t fall asleep on its own: handy for a long download. Keep your laptop open and plugged in."), true), during(1), during(3), during(8),
           backTo(&Pet::openHelp)},
          kPageWidth});
}

void Pet::stopAwake() {
    if (awakeUntil_) awakeUntil_ = 0, chores::stayAwake(false);
}

// À chaque battement, même caché derrière un film : c'est justement là qu'on s'endort.
void Pet::watchOver() {
    const std::int64_t time = now();
    if (awakeUntil_ && time >= awakeUntil_) stopAwake(), speak(say(L"J’ai fini de veiller !", L"I’m done keeping watch!"), kTalkMs, true);
    switch (bedtime_.step(time)) {
        case core::Bedtime::Step::Nothing: break;
        case core::Bedtime::Step::Warn: {
            lookAtDesktop();  // il revient devant le film
            brain_.ask(Ask::Nap);
            Entry no = button(say(L"Annuler", L"Cancel"), Icon::None, [this] {
                bedtime_.cancel();
                bubble_.hide();
                if (brain_.asleep()) brain_.ask(Ask::Wake);
            }, 2);
            no.fill = kYellow;
            open({{title(say(L"Dodo dans une minute", L"Sleep in one minute")), words(say(L"Je mets ton PC en veille. Rien ne se ferme.", L"I’m putting your PC to sleep. Nothing gets closed.")), no,
                   button(say(L"15 min de plus", L"15 more min"), Icon::None, [this] {
                       bedtime_.set(now(), 15 * kMinute);
                       bubble_.hide();
                   }, 2)},
                  kPageWidth},
                 int(core::Bedtime::kWarning));
            break;
        }
        case core::Bedtime::Step::Sleep:
            bubble_.hide(false);
            remember(true);
            chores::sleep(window_);
            nextLook_ = 0;
            break;
    }
    if (!closing_.path.empty() && time >= nextClose_) followClosing();
}

void Pet::openScan() {
    const std::vector<core::Running> list = chores::running();
    const double lasted = double(now() - beforeAt_) * 10000;  // dans l'unité de Windows
    const bool timed = !before_.empty() && lasted > 3e6;
    const std::vector<core::Hog> all = chores::hogs(list, timed ? before_ : std::vector<core::Running>());
    const int used = chores::memoryUsed();
    std::wstring state = say(L"Mémoire utilisée : ", L"Memory in use: ") + std::to_wstring(used) + L" %. ";
    state += used < 75 ? say(L"Tout va bien !", L"All good!") : used < 90 ? say(L"Ça commence à être serré.", L"It’s getting tight.") : say(L"C’est presque plein !", L"It’s almost full!");
    Sheet sheet{{title(say(L"J’ai regardé !", L"I had a look!")), words(state)}, kPageWidth};
    SYSTEM_INFO machine;
    GetSystemInfo(&machine);
    const auto busiest = std::max_element(all.begin(), all.end(), [](const core::Hog& a, const core::Hog& b) { return a.work < b.work; });
    // Un quart de tout le processeur à elle seule : c'est elle qu'on entend souffler.
    if (timed && busiest != all.end() && double(busiest->work) > 0.25 * lasted * machine.dwNumberOfProcessors) {
        Entry busy = button(chores::nameOf(busiest->path) + say(L" travaille très fort", L" is working hard"), Icon::Bolt, [this, path = busiest->path] { openHog(path); });
        busy.fill = kYellow;
        sheet.items.push_back(busy);
    }
    for (std::size_t i = 0; i < std::min<std::size_t>(all.size(), 5); ++i)
        sheet.items.push_back(button(chores::nameOf(all[i].path) + L" : " + text::widen(core::weight(all[i].memory, manifest_.french)), Icon::None, [this, path = all[i].path] { openHog(path); }));
    sheet.items.push_back(words(say(L"Clique sur une application pour la fermer. Rien n’est gardé ni envoyé.", L"Click an app to close it. Nothing is kept or sent."), true));
    sheet.items.push_back(backTo(&Pet::openHelp));
    open(std::move(sheet));
    if (brain_.habit() != grib::Habit::Inspect) brain_.ask(Ask::Inspect);
}

// Une application de la liste. Entre-temps, elle a pu changer, ou partir.
void Pet::openHog(const std::string& path) {
    const std::vector<core::Hog> all = chores::hogs(chores::running(), {});
    const auto hog = std::find_if(all.begin(), all.end(), [&](const core::Hog& one) { return one.path == path; });
    if (hog == all.end()) return openScan();
    const std::size_t windows = chores::windowsOf(hog->ids).size();
    Sheet sheet{{title(chores::nameOf(path)), words(say(L"Mémoire : ", L"Memory: ") + text::widen(core::weight(hog->memory, manifest_.french)))}, kPageWidth};
    if (windows) {
        sheet.items.push_back(words(windows > 1 ? manifest_.french ? L"Je ferme ses " + std::to_wstring(windows) + L" fenêtres, comme avec le X. Si on te demande d’enregistrer, réponds." : L"I’ll close its " + std::to_wstring(windows) + L" windows, just like the X. If it asks to save, answer it."
                                                : std::wstring(say(L"Je la ferme comme avec le X. Si on te demande d’enregistrer, réponds.", L"I’ll close it just like the X. If it asks to save, answer it.")), true));
        Entry keep = button(say(L"Laisser", L"Keep"), Icon::None, [this] { openScan(); }, 2);
        keep.fill = kYellow;
        sheet.items.push_back(button(say(L"Fermer", L"Close"), Icon::None, [this, path] { closeHog(path); }, 2));
        sheet.items.push_back(keep);
    } else {
        sheet.items.push_back(words(say(L"Elle travaille sans fenêtre : je préfère ne pas y toucher.", L"It works without a window, so I’d rather leave it alone."), true));
        sheet.items.push_back(backTo(&Pet::openScan));
    }
    open(std::move(sheet));
}

void Pet::closeHog(const std::string& path) {
    bubble_.hide(false);  // sa question d'enregistrer prendra le clavier
    for (const core::Hog& hog : chores::hogs(chores::running(), {}))
        if (hog.path == path) {
            if (!chores::close(chores::windowsOf(hog.ids))) return speak(say(L"Windows ne me laisse pas la fermer.", L"Windows won’t let me close it."), kTipMs / 2, true);
            closing_ = hog, closeBy_ = now() + 6000, nextClose_ = now() + 500;
        }
}

// Il ne dit « fermé » que quand c'est vrai.
void Pet::followClosing() {
    nextClose_ = now() + 500;
    const std::vector<core::Hog> all = chores::hogs(chores::running(), {});
    const auto still = std::find_if(all.begin(), all.end(), [&](const core::Hog& one) { return one.path == closing_.path; });
    const bool late = now() >= closeBy_;
    if (still != all.end() && !late) return;
    const std::wstring name = chores::nameOf(closing_.path);
    closing_ = {};
    if (still == all.end()) return speak(say(L"Voilà, c’est fermé !", L"There, it’s closed!"), kTalkMs, true);
    if (!chores::windowsOf(still->ids).empty()) return speak(name + say(L" attend peut-être ta réponse.", L" may be waiting for your answer."), kTipMs / 2, true);
    speak(say(L"Sa fenêtre est fermée, mais ", L"Its window is closed, but ") + name + say(L" continue en arrière-plan.", L" keeps running in the background."), kTipMs / 2, true);
}

// Son ordinateur souffle : il propose de regarder, sans ouvrir de page devant ce qu'on fait.
void Pet::offerScan() {
    before_ = chores::running(), beforeAt_ = now();
    offerUntil_ = now() + 60000;
    load_.told();
    speak(say(L"Ton PC rame ? Clic droit sur moi, je regarde pourquoi !", L"Is your PC slow? Right-click me, I’ll see why!"), 2 * kTalkMs);
}

// ————— Ce qu'il remarque —————

void Pet::openSenses() {
    const auto toggled = [this](void (*store)(bool), bool on) {
        return [this, store, on] {
            store(!on);
            lookAtDesktop();
            openSenses();
        };
    };
    open({{title(say(L"Ce qu’il remarque", L"What they notice")),
           check(say(L"Mes fenêtres, pour grimper", L"My windows, to climb"), climbs_, toggled(shared::setClimbs, climbs_)),
           check(say(L"Ma musique, pour danser", L"My music, to dance"), dance_ == shared::Dance::Yes, [this] {
               shared::setDance(dance_ == shared::Dance::Yes ? shared::Dance::No : shared::Dance::Yes);
               lookAtDesktop();
               openSenses();
           }),
           check(say(L"Mon appli, pour faire pareil", L"My app, to do the same"), likeYou_, toggled(shared::setLikeYou, likeYou_)),
           check(say(L"Mes appels, pour m’avertir", L"My calls, to let me know"), calls_, toggled(shared::setCalls, calls_)),
           words(say(L"Rien n’est gardé ni envoyé : tout reste sur ton ordinateur.", L"Nothing is kept or sent: it all stays on your computer."), true), backTo(&Pet::openSettings)},
          kPageWidth});
}

// Faux : l'utilisateur a un jour désactivé Gribouille dans Windows, et lui seul peut revenir dessus.
void Pet::toggleAutostart() {
    if (settings_.setAutostart(!settings_.autostart())) return openSettings();
    bubble_.hide(false);
    ShellExecuteW(nullptr, L"open", L"ms-settings:startupapps", nullptr, nullptr, SW_SHOWNORMAL);
}

void Pet::openSettings() {
    const auto sized = [this](const wchar_t* name, int size) {
        Entry item = button(name, Icon::None, [this, size] {
            shared::setSize(size);
            lookAtDesktop();
            render();
            openSettings();
        }, 3);
        item.on = size == size_;
        return item;
    };
    const core::City city = shared::city();
    std::wstring weather = say(L"Suivre la météo de ma ville", L"Follow my city’s weather");
    if (!city.name.empty()) {
        weather = text::widen(city.name);
        if (report_.ageMinutes >= 0) weather += say(L" : ", L": ") + std::to_wstring(int(std::lround(report_.weather.celsius))) + L" °C";
    }
    open({{title(say(L"Réglages", L"Settings")), button(say(L"Ce qu’il remarque", L"What they notice"), Icon::Window, [this] { openSenses(); }),
           visitor_ ? words(say(L"En visite jusqu’à son au revoir.", L"Visiting until they say goodbye."), true) : check(say(L"Revenir avec Windows", L"Come back with Windows"), settings_.autostart(), [this] { toggleAutostart(); }),
           seasons([this] { openSettings(); }),
           words(say(L"Sa taille", L"Size")), sized(say(L"Petit", L"Small"), 0), sized(say(L"Moyen", L"Medium"), 1), sized(say(L"Grand", L"Large"), 2),
           check(weather, !city.name.empty(), [this, on = !city.name.empty()] {
               if (!on) return openCity({});
               shared::forgetCity();
               report_ = {};
               openSettings();
           }),
           words(city.name.empty() ? say(L"Sans ville, il n’utilise jamais Internet.", L"Without a city, they never use the internet.")
                                   : say(L"Météo d’Open-Meteo.com. Décoche pour oublier ta ville.", L"Weather by Open-Meteo.com. Untick to forget your city."),
                 true),
           backTo(&Pet::openMore)},
          kPageWidth});
    settingsOpen_ = true;
}

void Pet::openCity(const std::wstring& note) {
    Entry field;
    field.kind = Kind::Field;
    field.text = say(L"Écris le nom de ta ville", L"Type your city’s name");
    const auto search = [this] {
        if (bubble_.typed().find_first_not_of(L' ') == std::wstring::npos || searching_) return;
        searching_ = true;
        online::findCity(window_, kCityFound, text::narrow(bubble_.typed()), manifest_.french);
        openCity(say(L"Je cherche…", L"Searching…"));
    };
    Entry ok = button(say(L"D’accord", L"OK"), Icon::None, search, 2);
    ok.fill = kYellow;
    open({{title(say(L"Ta ville", L"Your city")), field,
           words(!note.empty() ? note
                               : say(L"Elle sera envoyée à Open-Meteo, un service météo gratuit. Rien d’autre ne part.",
                                     L"It will be sent to Open-Meteo, a free weather service. Nothing else is sent."),
                 true),
           ok, button(say(L"Annuler", L"Cancel"), Icon::None, [this] { openSettings(); }, 2)},
          kPageWidth});
}

void Pet::cityFound(LPARAM answer) {
    searching_ = false;
    const auto city = online::take<core::City>(answer);
    // La page a été fermée entre-temps : l'utilisateur a changé d'avis, on n'enregistre rien.
    if (!bubble_.visible() || bubble_.speaking()) return;
    if (!city)
        return openCity(say(L"Je ne trouve pas cette ville. Vérifie son nom et ta connexion Internet.", L"I can’t find that city. Check its name and your internet connection."));
    const std::wstring found = text::widen(city->name + (city->country.empty() ? "" : ", " + city->country));
    Entry yes = button(say(L"Oui, c’est là", L"Yes, that’s it"), Icon::None, [this, city = *city] {
        shared::setCity(city);
        nextAsk_ = 0;
        followWeather();
        openSettings();
    }, 2);
    yes.fill = kYellow;
    open({{title(say(L"C’est bien ici ?", L"Is this the place?")), words(found), yes,
           button(say(L"Non", L"No"), Icon::None, [this] { openCity(say(L"Essaie avec le nom complet de la ville.", L"Try the city’s full name.")); }, 2)},
          kPageWidth});
}
