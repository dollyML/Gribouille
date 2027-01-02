#include <algorithm>
#include <cstdio>
#include <string>

#include "chores.h"
#include "disk.h"
#include "pet.h"
#include "sheets.h"
#include "text.h"

// Ses outils de tous les jours : le micro, la pipette, le clavier qu'on nettoie, ta journée, la batterie.
namespace {

constexpr int kCleaningMs = 30000;
constexpr int kAway = 300;  // plus de cinq minutes sans toucher à rien : on n'est plus devant

void dropper(grib::Pen& pen) {
    pen.at(0, 0, 0.75f, 1, 1, [&] {
        pen.draw(grib::roundRect(-2.4f, -1, 4.8f, 10, 2), grib::inked(grib::rgb(0xd6f1ff), 0, 1.8f));
        pen.draw(grib::poly({{-1.6f, 5}, {1.6f, 5}, {1.4f, 8}, {-1.4f, 8}}), grib::flat(grib::rgb(0xff8fa3)));
        pen.draw(grib::roundRect(-5, -3, 10, 3.4f, 1.5f), grib::inked(grib::kInk, 0, 1));
        pen.draw(grib::roundRect(-3.2f, -11, 6.4f, 8, 3.2f), grib::inked(grib::rgb(0xff8fa3), 0.1f, 1.8f));
    });
}
void keys(grib::Pen& pen) {
    pen.draw(grib::roundRect(-11, -6.5f, 22, 13.5f, 2.5f), grib::inked(grib::rgb(0xe6e3ef), 0.08f, 2));
    for (const float y : {-3.f, 0.5f})
        for (int i = 0; i < 5; ++i) pen.line({{-7.4f + float(i) * 3.7f, y}, {-7.3f + float(i) * 3.7f, y}}, grib::kInk, 2.1f);
    pen.line({{-4.5f, 4}, {4.5f, 4}}, grib::kInk, 2.1f);
}
void hours(grib::Pen& pen) {
    constexpr grib::Color kFills[] = {grib::rgb(0xa9d8ff), grib::rgb(0xffe27a), grib::rgb(0xffb3c0)};
    constexpr float kTall[] = {16, 11, 6};
    for (int i = 0; i < 3; ++i) pen.draw(grib::roundRect(-10 + float(i) * 7, 9 - kTall[i], 5.6f, kTall[i], 1.4f), grib::inked(kFills[i], 0.08f, 1.9f));
}
void cell(grib::Pen& pen) {
    pen.draw(grib::roundRect(-10.5f, -5.5f, 19, 11.5f, 2.5f), grib::inked(grib::kPaper, 0, 2)), pen.line({{10.6f, -1.5f}, {10.6f, 2}}, grib::kInk, 2.8f);
    pen.draw(grib::roundRect(-8, -3, 9, 6.5f, 1.2f), grib::flat(grib::rgb(0x8fdca6)));
}

int today() {
    SYSTEMTIME time;
    GetLocalTime(&time);
    return time.wYear * 10000 + time.wMonth * 100 + time.wDay;
}

}  // namespace

void Pet::openTools() {
    const bool charged = battery::read().has_value();
    const int share = charged ? 2 : 3;
    Sheet sheet{{title(say(L"Mes outils", L"My tools")), drawn(say(L"Pipette", L"Colors"), dropper, [this] { pickColor(); }, share), drawn(say(L"Clavier", L"Keyboard"), keys, [this] { openKeyboard(); }, share),
                 drawn(say(L"Journée", L"Your day"), hours, [this] { openDay(0); }, share)},
                kPageWidth};
    if (charged) sheet.items.push_back(drawn(say(L"Batterie", L"Battery"), cell, [this] { openBattery(); }, share));
    sheet.items.push_back(backTo(&Pet::openHelp));
    open(std::move(sheet));
}

// ————— Le micro —————

void Pet::toggleMic() {
    bubble_.hide();
    if (muted_) {
        mic::restore();
        muted_ = false;
        return speak(say(L"Micro rouvert : on t’entend !", L"Mic back on: they can hear you!"), kTalkMs, true);
    }
    if (!mic::there()) return speak(say(L"Je ne trouve pas de micro ici.", L"I can’t find a microphone here."), kTalkMs, true);
    if (!mic::cut()) return speak(mic::there() ? say(L"Ton micro est déjà coupé.", L"Your mic is already muted.") : say(L"Je n’ai pas réussi.", L"I couldn’t do it."), kTalkMs, true);
    muted_ = true;
    brain_.ask(Ask::Hush);
    speak(say(L"Chut ! Plus personne ne t’entend.", L"Shh! Nobody can hear you now."), kTalkMs, true);
}

// ————— La pipette —————

void Pet::pickColor() {
    bubble_.hide();
    if (dropper_.start()) speak(say(L"Clique sur la couleur que tu veux ! Échap pour arrêter.", L"Click the color you want! Esc to stop."), 2 * kTalkMs, true);
}

void Pet::openColor(COLORREF color) {
    const int r = GetRValue(color), g = GetGValue(color), b = GetBValue(color);
    wchar_t hex[16];
    wsprintfW(hex, L"#%02X%02X%02X", r, g, b);
    const std::wstring first = hex, second = L"rgb(" + std::to_wstring(r) + L", " + std::to_wstring(g) + L", " + std::to_wstring(b) + L")";
    const bool copied = pocket::copyText(window_, first);
    const auto code = [this](const std::wstring& text) {
        return button(text, Icon::None, [this, text] {
            bubble_.hide();
            if (pocket::copyText(window_, text)) speak(say(L"Copié ! Colle avec Ctrl+V.", L"Copied! Paste with Ctrl+V."), kTalkMs, true);
        });
    };
    Entry sample;
    sample.kind = Kind::Picture;
    sample.art = [r, g, b](grib::Pen& pen) { pen.draw(grib::circle(0, 0, 9.5f), grib::inked(grib::rgb(std::uint32_t(r << 16 | g << 8 | b)), 0, 1.4f)); };
    open({{title(say(L"La voilà !", L"Here it is!")), sample, words(copied ? say(L"Le premier code est déjà copié.", L"The first code is already copied.") : say(L"Clique pour copier.", L"Click to copy."), true), code(first), code(second),
           button(say(L"Une autre", L"Another"), Icon::None, [this] { pickColor(); }, 2), button(say(L"Fermer", L"Close"), Icon::None, [this] { bubble_.hide(); }, 2)},
          kPageWidth},
         60000);
}

// ————— Le clavier —————

void Pet::openKeyboard() {
    Entry go = button(say(L"Bloquer le clavier", L"Lock the keyboard"), Icon::None, [this] {
        if (!keyboard::lock()) return speak(say(L"Windows ne veut pas.", L"Windows won’t let me."), kTalkMs, true);
        cleanBy_ = now() + kCleaningMs, cleanShown_ = 0;
        brain_.ask(Ask::Wipe);
    });
    go.fill = kYellow;
    open({{title(say(L"Nettoyer le clavier", L"Clean the keyboard")), words(say(L"Pendant 30 secondes, tes touches n’écrivent plus rien. La souris marche toujours.", L"For 30 seconds, your keys won’t type anything. The mouse still works."), true), go, backTo(&Pet::openTools)}, kPageWidth});
}

// À chaque battement : le compte à rebours, et le clavier revient quoi qu'il arrive.
void Pet::followCleaning() {
    const int left = int((cleanBy_ - now() + 999) / 1000);
    const auto finish = [this] {
        keyboard::unlock();
        cleanBy_ = 0;
        bubble_.hide(false);
        speak(say(L"Tout propre ! Ton clavier remarche.", L"All clean! Your keyboard works again."), kTalkMs, true);
    };
    if (left <= 0) return finish();
    if (left == cleanShown_ || bubble_.pressed()) return;  // un clic commencé va jusqu'au bout
    cleanShown_ = left;
    Entry stop = button(say(L"C’est propre !", L"It’s clean!"), Icon::None, finish);
    stop.fill = kYellow;
    open({{title(say(L"Vas-y, frotte !", L"Go on, scrub!")), words(say(L"Encore ", L"") + std::to_wstring(left) + (left > 1 ? say(L" secondes", L" seconds left") : say(L" seconde", L" second left"))), stop}, kPageWidth}, 5000);
}

// ————— Ta journée —————

// Chaque seconde, le premier compagnon arrivé note l'application de devant. Seulement si on l'a demandé.
void Pet::countDay(DWORD front, int seconds) {
    if (!dayOn_ || !first_ || front == GetCurrentProcessId()) return;
    LASTINPUTINFO input{sizeof input, 0};
    if (GetLastInputInfo(&input) && int((GetTickCount() - input.dwTime) / 1000) > kAway) return;
    const std::string path = senses::pathOf(front);
    if (path.empty()) return;
    if (days_.empty()) days_ = core::Days::read(disk::note(L"journee.txt"));
    days_.add(today(), path, seconds);
    if (now() < nextDays_) return;
    nextDays_ = now() + 60000;
    keepDays();
}

// Effacée depuis la page d'un voisin, elle ne revient pas.
void Pet::keepDays() {
    if (first_ && !days_.empty() && shared::day()) disk::note(L"journee.txt", days_.write());
}

void Pet::openDay(int date) {
    const auto toggle = [this](bool on) {
        shared::setDay(dayOn_ = on);
        openDay(0);
    };
    if (!dayOn_) {
        Entry yes = button(say(L"D’accord, compte", L"OK, count"), Icon::None, [=] { toggle(true); });
        yes.fill = kYellow;
        return open({{title(say(L"Ta journée", L"Your day")), words(say(L"Je peux compter le temps passé sur chaque application. Je retiens seulement son nom et la durée, sept jours, sur ton PC.", L"I can count the time you spend in each app. I only keep its name and the time, for seven days, on your PC.")), yes, backTo(&Pet::openTools)}, kPageWidth});
    }
    if (!first_ || days_.empty()) days_ = core::Days::read(disk::note(L"journee.txt"));
    const int shown = date ? date : today(), earlier = days_.before(shown);
    const std::vector<core::Spent> apps = days_.of(shown);
    const auto length = [](int seconds) { return text::widen(core::lasted(seconds)); };
    wchar_t day[64] = {};
    const SYSTEMTIME at{WORD(shown / 10000), WORD(shown / 100 % 100), 0, WORD(shown % 100), 0, 0, 0, 0};
    GetDateFormatEx(manifest_.french ? L"fr-FR" : L"en-US", 0, &at, L"dddd", day, 64, nullptr);
    if (day[0]) CharUpperBuffW(day, 1);
    Sheet sheet{{title(date ? std::wstring(day) : std::wstring(say(L"Ta journée", L"Your day")))}, kPageWidth};
    if (apps.empty()) sheet.items.push_back(words(say(L"Je commence à compter. Reviens plus tard !", L"I’m starting to count. Come back later!")));
    else sheet.items.push_back(words(say(L"En tout : ", L"In total: ") + length(days_.total(shown)), true));
    for (std::size_t i = 0; i < std::min<std::size_t>(apps.size(), 5); ++i) {
        Entry bar;
        bar.kind = Kind::Bar;
        bar.text = text::widen(core::shortName(text::narrow(chores::nameOf(apps[i].path)), 18)) + L"\t" + length(apps[i].seconds);
        bar.value = float(apps[i].seconds) / float(apps[0].seconds);
        sheet.items.push_back(bar);
    }
    if (earlier) sheet.items.push_back(button(say(L"Le jour d’avant", L"The day before"), Icon::None, [this, earlier] { openDay(earlier); }));
    sheet.items.push_back(backTo(&Pet::openTools)), sheet.items.back().share = 2;
    if (date) sheet.items.push_back(button(say(L"Aujourd’hui", L"Today"), Icon::None, [this] { openDay(0); }, 2));
    else sheet.items.push_back(button(say(L"Ne plus compter", L"Stop counting"), Icon::None, [this, toggle] {  // et tout oublier
        days_ = {};
        disk::note(L"journee.txt", "");
        toggle(false);
    }, 2));
    open(std::move(sheet));
}

// ————— La batterie —————

void Pet::openBattery() {
    const auto state = battery::read();
    if (!state) return openTools();
    std::wstring now = std::to_wstring(state->percent) + L"\u00a0%";
    if (state->charging) now += say(L", branchée.", L", plugged in.");
    else if (state->minutes >= 0) now += say(L", encore ", L", about ") + text::widen(core::lasted(state->minutes * 60)) + say(L" environ.", L" left.");
    else now += L".";
    Sheet sheet{{title(say(L"Ta batterie", L"Your battery")), words(now)}, kPageWidth};
    if (state->health >= 0) {
        Entry bar;
        bar.kind = Kind::Bar;
        bar.text = std::wstring(say(L"Sa force", L"Its strength")) + L"\t" + std::to_wstring(state->health) + L"\u00a0%";
        bar.value = float(state->health) / 100;
        sheet.items.push_back(bar);
        std::wstring told = state->health >= 80 ? say(L"Elle est en pleine forme !", L"It’s in great shape!") : state->health >= 60 ? say(L"Elle se fatigue un peu, c’est normal avec l’âge.", L"It’s getting a little tired, that’s normal with age.")
                                                                                                                                 : say(L"Elle est bien usée. La faire changer lui rendrait ses heures.", L"It’s quite worn. A new one would bring the hours back.");
        if (state->cycles) told += say(L" Elle a fait ", L" It has done ") + std::to_wstring(state->cycles) + say(L" recharges.", L" charges.");
        sheet.items.push_back(words(told, true));
    } else {
        sheet.items.push_back(words(say(L"Elle ne veut pas me dire son âge.", L"It won’t tell me its age."), true));
    }
    sheet.items.push_back(backTo(&Pet::openTools));
    open(std::move(sheet));
}
