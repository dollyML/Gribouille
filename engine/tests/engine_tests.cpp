// Petits tests sans dépendance : chaque CHECK raté est affiché et fait échouer le programme.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <string>

#include "../beat.h"
#include "../brain.h"
#include "../parcel.h"

using namespace grib;
using Act = Brain::Act;

static int failures = 0;
#define CHECK(condition)                                                \
    do {                                                                \
        if (!(condition)) {                                             \
            std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Un compagnon et son petit monde, où le temps passe aussi vite qu'on veut.
struct Life {
    World world;
    Brain brain;
    std::set<Act> seen;
    std::set<Say> said;
    std::function<void()> each = [] {};

    explicit Life(Nature nature = Nature::Lively, Memory memory = {}, std::uint32_t seed = 7) : brain(nature, seed, memory) {
        world.now = 1000;
        world.home = 1500;
        world.seasonal = false;
        brain.start(world);
        pass(5);
        seen.clear();
        said.clear();
    }
    void step(float dt) {
        world.now += dt;
        world.idle += dt;
        brain.update(world);
        seen.insert(brain.act());
        said.insert(brain.takeWords());
        const Pose& p = brain.pose();
        CHECK(std::isfinite(p.x + p.y + p.hip + p.lean + p.headX + p.tilt + p.sway + brain.x() + brain.height() + brain.sunk()));
        each();
    }
    // `present` : quelqu'un touche à l'ordinateur de temps en temps.
    void pass(float seconds, bool present = true, float dt = 0.04f) {
        for (float t = 0; t < seconds; t += dt) {
            if (present) world.idle = 0;
            step(dt);
        }
    }
    void tap() { brain.press(brain.x(), -40), brain.release(); }
    void stroke() {
        for (int i = 0; i < 12; ++i) brain.move(brain.x() + (i % 2 ? 25.f : -25.f), -50), pass(0.06f);
    }
    bool did(Act act) const { return seen.count(act) > 0; }
};

static void memoryTests() {
    Memory m;
    m.friendship = 46.5f, m.spirits = -0.4f, m.anger = 0.2f, m.sulking = true, m.treasures = 3, m.gift = 3, m.lastDay = 1231, m.instrument = 4;
    const Memory back = Memory::read(m.write());
    CHECK(std::fabs(back.friendship - 46.5f) < 0.11f && std::fabs(back.spirits + 0.4f) < 0.02f && back.sulking && back.treasures == 3);
    CHECK(back.gift == 3 && back.lastDay == 1231 && back.level() == 3 && back.instrument == 4);
    CHECK(Memory::read("f=10").instrument == -1 && Memory::read("i=99").instrument == -1);
    CHECK(Memory::read("").level() == 1);
    CHECK(Memory::read("f=99999999999999999999;s=;g=9;;;x").spirits == 0);
    CHECK(Memory::read("f=10;g=5").gift == 0);  // un cadeau pas encore gagné
    Memory album;
    album.missionDay = 1231, album.mission[0] = Goal::Hug, album.mission[1] = Goal::Rare, album.mission[2] = Goal::Treasure, album.progress[2] = 1, album.progress[1] = 0, album.stars = 104;
    const int cat = int(Species::Cat) - 1, dragon = int(Species::Dragon) - 1;
    album.outfit = 8, album.pet = Species::Dragon, album.adopted = 1 << cat | 1 << dragon, album.pets[cat].dress.what[0] = 11, album.pets[dragon].care = 40.5f;
    album.pets[dragon].dress.what[int(Slot::Hat)] = 11, album.pets[dragon].dress.tint[int(Slot::Hat)] = 9, album.pets[dragon].dress.what[int(Slot::Back)] = 7;
    const Memory kept = Memory::read(album.write());
    CHECK(kept.missionDay == 1231 && kept.mission[0] == Goal::Hug && kept.mission[1] == Goal::Rare && kept.mission[2] == Goal::Treasure && kept.doneToday() == 1 && kept.stars == 104);
    CHECK(kept.outfit == 8 && kept.pet == Species::Dragon && kept.has(Species::Cat) && !kept.has(Species::Hamster) && std::fabs(kept.petOf(Species::Dragon).care - 40.5f) < 0.11f);
    CHECK(kept.petOf(Species::Cat).dress == album.petOf(Species::Cat).dress && kept.petOf(Species::Dragon).dress == album.petOf(Species::Dragon).dress);
    album.adopted = (1 << kSpecies) - 1;
    CHECK(album.write().size() < 500 && Memory::read(album.write()).adopted == album.adopted);
    // Un texte abîmé ne casse rien : ni animal inconnu, ni chapeau qui n'existe pas.
    const Memory torn = Memory::read("m=999999;p=-5;w=88;k=7;c=zzzzzzzzzzzz;c=3000zzzzzzzzzzzzzzzzzz;c=5;c=");
    CHECK(torn.outfit == kOutfits && torn.pet == Species::None && torn.has(Species::Hamster) && !torn.has(Species::Dragon) && torn.pets[3].dress.what[2] < kChoices[2] && torn.pets[3].dress.tint[5] < kTints);
    CHECK(Memory::read("k=2").pet == Species::None);
}

static void moodTests() {
    Life life;
    life.tap();
    life.pass(0.3f);
    CHECK(life.brain.act() == Act::Annoyed);
    life.tap(), life.pass(0.3f), life.tap(), life.pass(2);
    CHECK(life.brain.act() == Act::Sulk && life.brain.mood() == Mood::Angry);
    life.pass(60);
    CHECK(life.brain.act() == Act::Sulk);  // il boude tant qu'on ne le console pas
    life.brain.ask(Ask::Dance);
    life.pass(0.2f);
    CHECK(life.brain.act() == Act::Sulk);
    life.stroke();
    CHECK(life.brain.act() == Act::Petted && !life.brain.memory().sulking && life.said.count(Say::Forgiven));

    Life forgets;
    for (int i = 0; i < 3; ++i) forgets.tap(), forgets.pass(0.3f);
    forgets.pass(620);
    CHECK(!forgets.brain.memory().sulking);

    Life sad;
    sad.brain.ask(Ask::Scold);
    sad.pass(1);
    CHECK(sad.brain.act() == Act::Scolded && sad.brain.mood() == Mood::Sad);
    sad.brain.ask(Ask::Console);
    sad.pass(4);
    CHECK(sad.brain.mood() != Mood::Sad);

    Life shy(Nature::Shy);
    shy.tap(), shy.pass(0.5f);
    CHECK(shy.brain.act() == Act::Shy);
    Life drama(Nature::Drama);
    for (int i = 0; i < 3; ++i) drama.tap(), drama.pass(0.3f);
    CHECK(drama.did(Act::Faint));
}

static void awayTests() {
    Life life;
    life.pass(170, false);
    CHECK(!life.brain.away());
    float far = 0;
    life.each = [&] { far = std::max(far, std::fabs(life.brain.x() - life.world.home)); };
    life.pass(200, false);
    CHECK(life.brain.away() && life.did(Act::Walk) && far > 100);
    CHECK(life.brain.x() > 0 && life.brain.x() < 2000);
    // Retour : il court vers le bord le plus proche, puis reparaît à sa place.
    while (std::fabs(life.brain.x() - life.world.home) < 200) life.pass(1, false);
    const bool left = life.brain.x() < 1000;
    life.seen.clear();
    float edge = life.brain.x(), runTime = 0;
    life.each = [&] {
        if (life.brain.act() == Act::Run) edge = life.brain.x(), runTime += 0.04f;
    };
    life.pass(7);
    CHECK(life.did(Act::Run) && (left ? edge < 0 : edge > 2000) && runTime < 2.5f);
    CHECK(life.did(Act::PopUp) && std::fabs(life.brain.x() - life.world.home) < 1 && !life.brain.away());
    // Surpris à deux pas de sa place, il n'a pas à se sauver : il la reprend à pied, exactement.
    Life close;
    close.pass(200, false);
    while (std::fabs(close.brain.x() - close.world.home) < 200) close.pass(1, false);
    while (std::fabs(close.brain.x() - close.world.home) > 20) close.pass(0.04f, false);
    close.seen.clear();
    close.pass(8);
    CHECK(!close.did(Act::Run) && !close.brain.away() && std::fabs(close.brain.x() - close.world.home) < 0.01f);

    Life night;
    night.pass(1000, false);
    CHECK(night.brain.act() == Act::Bed && night.brain.pose().blanket > 0.9f);
    night.pass(600, false);
    CHECK(night.brain.act() == Act::Bed);
}

// Couché tout au bord, son lit et l'animal au pied du lit restent entiers à l'écran.
static void bedTests() {
    const Look look = Look::parse("skin=fbdcc4;hair=spiky,3f3566;top=hoodie,ffb52e;bottom=jeans,46506b");
    for (const bool right : {true, false}) {
        Memory memory;
        memory.friendship = 2000;
        Life life(Nature::Lively, memory);
        life.world.home = right ? life.world.right - 56 : life.world.left + 50;
        life.pass(40), life.brain.ask(Ask::Nap), life.pass(12);
        CHECK(life.brain.act() == Act::Bed);
        Raster raster;
        raster.resize(300, 200);
        Pen pen(raster, {1, 0, 0, 1, 150, 180});
        drawFigure(pen, look, life.brain.pose(), 0);
        const int edge = 150 + int(right ? life.world.right - life.brain.x() : life.world.left - life.brain.x());
        std::vector<std::uint8_t> pixels(std::size_t(raster.width() * raster.height() * 4));
        raster.write(pixels.data(), false, true);
        int out = 0;
        for (int y = 0; y < raster.height(); ++y)
            for (int x = right ? edge : 0; x < (right ? raster.width() : edge); ++x) out += pixels[std::size_t(y * raster.width() + x) * 4 + 3] > 8;
        CHECK(out == 0);
    }
}

static void napTests() {
    Life life(Nature::Shy);
    bool slept = false;
    double from = 0, to = 0;
    life.each = [&] {
        if (life.brain.asleep() && !slept) slept = true, from = life.world.now;
        if (life.brain.asleep()) to = life.world.now;
    };
    life.pass(280);
    CHECK(!slept);
    life.pass(110);
    CHECK(slept && to - from > 28 && to - from < 32);
    CHECK(life.did(Act::WakeUp));
}

static void blanketTests() {
    Life life;
    life.brain.ask(Ask::Nap);
    life.pass(5);
    CHECK(life.brain.act() == Act::Bed && life.brain.pose().blanket > 0.9f);
    const float x = life.brain.x();
    life.brain.press(x, -20), life.brain.move(x + 30, -25);
    life.pass(0.2f);
    CHECK(life.brain.act() == Act::Bed);  // elle glisse, sans lâcher
    life.brain.move(x + 90, -30);
    life.brain.release();
    life.pass(0.9f);
    CHECK(life.brain.act() == Act::Annoyed && life.brain.pose().blanket < 0.5f && life.said.count(Say::Blanket));
    life.pass(3);
    CHECK(life.brain.act() == Act::Shiver);

    // Un soir d'hiver, il la reprend tout seul.
    Life winter;
    winter.world.seasonal = true, winter.world.month = 1, winter.world.day = 20, winter.world.minute = 23 * 60;
    winter.pass(60);
    CHECK(winter.brain.pose().blanket > 0.9f || winter.brain.act() != Act::Sit);
    CHECK(winter.brain.wear().hat.is("nightcap"));
}

static void physicsTests() {
    Life life;
    const auto carry = [&](float dx, float dy, int steps) {
        const float x = life.brain.x();
        life.brain.press(x, -60);
        for (int i = 1; i <= steps; ++i) life.brain.move(x + dx * float(i) / float(steps), -60 + dy * float(i) / float(steps)), life.pass(0.04f);
    };
    // Posé doucement : il s'installe là.
    carry(-300, -20, 60);
    CHECK(life.brain.act() == Act::Held);
    life.pass(0.5f);
    life.brain.release();
    life.pass(1);
    CHECK(life.brain.takeMoved() && !life.brain.takeMoved());
    CHECK(std::fabs(life.brain.x() - 1200) < 15 && life.brain.height() == 0 && !life.did(Act::Dizzy));
    life.world.home = life.brain.x();
    // Lancé : il rebondit, il a le tournis, il rouspète, puis il rentre chez lui.
    life.seen.clear();
    carry(260, -200, 6);
    life.brain.release();
    float top = 0, right = 0;
    life.each = [&] { top = std::max(top, life.brain.height()), right = std::max(right, life.brain.x()); };
    life.pass(6);
    CHECK(top > 150 && right < 2000 && life.did(Act::Air) && life.did(Act::Dizzy) && life.did(Act::Grumble));
    life.pass(40);
    CHECK(std::fabs(life.brain.x() - life.world.home) < 140);
    CHECK(!life.brain.takeMoved());
}

static void snackTests() {
    Life life;
    const float before = life.brain.memory().friendship;
    life.brain.feed(life.brain.favourite());
    life.pass(7);
    CHECK(life.said.count(Say::Favourite) || life.brain.favourite() == Snack::Coffee);
    CHECK(life.brain.memory().friendship >= before + 4);
    for (int i = 0; i < 4; ++i) life.brain.feed(Snack::Apple), life.pass(1);
    CHECK(life.did(Act::Refuse) && life.said.count(Say::Full));
}

static void friendshipTests() {
    Memory m;
    m.friendship = 14.5f, m.lastDay = 515;
    Life life(Nature::Lively, m);
    CHECK(life.brain.memory().level() == 1);
    life.brain.wearGift(2);
    CHECK(!life.brain.wear().neck);
    life.brain.ask(Ask::Hug);
    life.pass(6);
    CHECK(life.brain.memory().level() == 2 && life.said.count(Say::LevelUp) && life.did(Act::Cheer));
    life.brain.wearGift(2);
    CHECK(life.brain.wear().neck.is("bowtie"));
    life.brain.ask(Ask::HighFive);
    life.pass(1);
    life.tap();
    CHECK(life.brain.act() == Act::Cheer);
}

static void worldTests() {
    Life life;
    life.world.battery = 15;
    life.pass(40);
    CHECK(life.did(Act::Battery) && life.said.count(Say::BatteryLow));
    life.world.charging = true;
    life.pass(40);
    CHECK(life.did(Act::Relief));

    const auto hatOn = [](int month, int day, int hour, float celsius, Sky sky) {
        Life l;
        l.world.seasonal = true, l.world.month = month, l.world.day = day, l.world.minute = hour * 60, l.world.celsius = celsius, l.world.sky = sky;
        l.step(0.04f);
        return l.brain.wear();
    };
    CHECK(hatOn(1, 15, 14, 1000, Sky::Unknown).hat.is("tuque"));
    CHECK(!hatOn(1, 15, 14, 15, Sky::Cloudy).hat);  // la météo l'emporte sur la saison
    CHECK(hatOn(7, 10, 14, 1000, Sky::Unknown).glasses.is("sunglasses"));
    CHECK(!hatOn(7, 10, 23, 1000, Sky::Unknown).glasses && hatOn(7, 10, 23, 1000, Sky::Unknown).hat.is("nightcap"));
    CHECK(hatOn(5, 10, 14, 12, Sky::Rain).top.is("raincoat") && hatOn(5, 10, 14, 12, Sky::Rain).top.spare);
    CHECK(hatOn(12, 31, 23, 1000, Sky::Unknown).hat.is("party"));
    CHECK(hatOn(12, 20, 14, 1000, Sky::Unknown).hat.is("santa"));
}

// Ce qu'on lui a choisi se voit toujours : toute l'année, à toute heure, par tous les temps, et quoi qu'on fasse sur l'ordinateur.
static void chosenTests() {
    const Look chosen = Look::parse("hat=cap,e5243b;glasses=round,3f8ae0;neck=tie,1fa35a;top=tee,ff7a3d;back=wings,ffffff");
    const auto shown = [&](const Brain& brain) {
        const Look seen = dressed(chosen, brain.wear());
        return seen.hat == chosen.hat && seen.glasses == chosen.glasses && seen.neck == chosen.neck && seen.top == chosen.top && seen.back == chosen.back;
    };
    // Une journée pareille à l'autre ne compte qu'une fois : il se réveille, et s'habille pour ce jour-là.
    Life year;
    year.world.seasonal = true;
    int added = 0;
    for (int month = 1; month <= 12; ++month)
        for (int day = 1; day <= 31; ++day)
            for (const int hour : {3, 10, 15, 23})
                for (const float celsius : {-20.f, 12.f, 33.f, 1000.f})
                    for (const Sky sky : {Sky::Unknown, Sky::Clear, Sky::Rain, Sky::Snow}) {
                        World& w = year.world;
                        w.month = month, w.day = day, w.minute = hour * 60, w.celsius = celsius, w.sky = sky;
                        w.app = App((month + day + hour) % 7), w.music = day % 3 == 0, w.studying = day % 5 == 0, w.idle = 0;
                        year.step(0.04f);
                        if (year.brain.act() != Act::Magic) CHECK(shown(year.brain));
                        added += year.brain.wear().any();  // … et s'il n'a rien de choisi, il s'habille bien selon le jour
                    }
    CHECK(added > 12000);

    // Sans chapeau, c'est aussi un choix : le jour où on l'habille, il n'ajoute rien. Le lendemain, si.
    Life party;
    party.world.seasonal = true, party.world.month = 1, party.world.day = 1;
    party.step(0.04f);
    CHECK(party.brain.wear().hat.is("party"));
    party.brain.redress(chosen, Look::parse("top=hoodie,e5243b"));
    party.pass(60);
    CHECK(!party.brain.wear().any() && Memory::read(party.brain.memory().write()).dressed == 101);
    party.world.day = 15, party.step(0.04f);
    CHECK(party.brain.wear().hat.is("tuque"));

    // Une tenue de l'album ou un cadeau d'amitié le cachent, parce qu'on les lui a mis. Mais le dernier choix gagne.
    Memory rich;
    rich.stars = 1000, rich.friendship = 300;
    const Look other = Look::parse("hat=beret,3f8ae0;glasses=round,3f8ae0;neck=tie,1fa35a;top=tee,ff7a3d;back=wings,ffffff");
    for (int number = 1; number <= kOutfits; ++number) {
        Life l(Nature::Lively, rich);
        l.world.gifts = 20, l.pass(0.1f);
        l.brain.wearOutfit(number), l.pass(1);
        CHECK(!shown(l.brain));
        l.brain.redress(other, chosen);
        CHECK(l.brain.memory().outfit == (outfit(number).hat ? 0 : number) && dressed(chosen, l.brain.wear()).hat == chosen.hat);
    }
    for (int level = 2; level <= kLevels; ++level) {
        Life l(Nature::Lively, rich);
        l.brain.wearGift(level), l.pass(1);
        CHECK(l.brain.memory().gift == level && !shown(l.brain));
        l.brain.redress(Look{}, chosen);
        CHECK(l.brain.memory().gift == 0 && shown(l.brain));
    }
}

static void lifeTests() {
    // Une journée entière pour chaque caractère : il ne se bloque jamais, et il varie.
    for (int n = 0; n < 4; ++n) {
        Life life(Nature(n), {}, 11 + unsigned(n));
        for (int hour = 8; hour < 20; ++hour) {
            life.world.minute = hour * 60;
            life.pass(600, true, 0.1f);
            if (hour % 3 == 0) life.stroke();
        }
        CHECK(life.seen.size() >= 12);
        CHECK(life.did(Act::Stretch) && life.did(Act::Swing) && life.did(Act::Yawn));
        CHECK(life.brain.height() == 0 && life.brain.sunk() == 0);
    }
    Life bye;
    bye.brain.leave();
    bye.tap();
    bye.pass(3);
    CHECK(bye.brain.gone());
    // L'ordinateur sort de veille : pas de saut, pas de sieste en retard.
    Life resume;
    resume.step(8 * 3600);
    CHECK(!resume.brain.asleep() && std::fabs(resume.brain.x() - 1500) < 140);
}

static void wordTests() {
    for (int s = 1; s < int(Say::Count); ++s)
        for (const bool french : {true, false}) CHECK(!words(Say(s), french, 5).empty());
    CHECK(words(Say::None, true, 0).empty());
}

static void lookTests() {
    const Look look = Look::parse("skin=8a5a3c;hair=afro,2b2030;zzz=1;hat=;top=jersey,ff0000,00ff00;number=123;mark=star,ffffff;mark=mole;mark=scar;mark=nose");
    CHECK(look.hair.is("afro") && !look.hat && look.number == 23 && look.marked("scar") && !look.marked("nose"));
    CHECK(look.bottom && look.shoes);  // personne ne sort sans vêtements
    CHECK(Look::parse("body=cat;skin=ffffff").animal());
    CHECK(Look::parse("photo=0.5").photo);
    for (const char* odd : {"", ";;;", "=", "hair", "hair=,,,;skin=zzzzzz", "photo=99999,99999,1,1,1,1"}) Look::parse(odd);
    // Dessiner dans une toute petite case ne doit pas lire hors de l'image.
    Raster raster;
    raster.resize(9, 7);
    Pen pen(raster, {1, 0, 0, 1, 4, 6});
    Pose pose = sitting();
    for (float& fx : pose.fx) fx = 1;
    pose.blanket = 1, pose.bug = 1;
    drawFigure(pen, look, pose, 1);
}

// Une heure de vie à 60 images par seconde, dérangée sans arrêt : rien ne doit sauter d'une image à l'autre.
// Loin de sa place, même le plus paresseux trotte : moins de dix secondes de marche.
static void homeTests() {
    Life life(Nature::Lazy);
    life.world.home -= 1200;
    float walked = 0;
    life.each = [&] { walked += life.brain.act() == Act::Walk ? 0.04f : 0; };
    life.pass(60);
    CHECK(std::fabs(life.brain.x() - life.world.home) < 30);
    CHECK(walked > 3 && walked < 10);
}

static void smoothTests() {
    for (const Nature nature : {Nature::Shy, Nature::Lively, Nature::Lazy, Nature::Drama}) {
        Memory rich;
        rich.stars = 100, rich.pet = Species(3 + int(nature) % 4 * 3), rich.adopted = 1 << (int(rich.pet) - 1), rich.pets[int(rich.pet) - 1].care = 50;
        Life life(nature, rich);
        life.world.seasonal = true, life.world.month = 12, life.world.minute = 22 * 60;
        life.pass(4, true, 1 / 60.f);
        Pose last = life.brain.pose();
        float x = life.brain.x(), slide = 0;
        float hand = 0, head = 0, hips = 0, brake = 0;
        life.each = [&] {
            const Pose& p = life.brain.pose();
            for (int i = 0; i < 2; ++i) hand = std::max(hand, std::hypot(p.hands[i].x - last.hands[i].x, p.hands[i].y - last.hands[i].y));
            // Réveillé couché, sa tête a plus de chemin à faire.
            head = std::max(head, (std::fabs(p.headY - last.headY) + std::fabs(p.headX - last.headX)) * (last.lie > 0.02f ? 0.75f : 1.f));
            hips = std::max(hips, std::fabs(p.hip - last.hip));
            const float moved = life.brain.x() - x;
            if (life.brain.act() != Act::Run && life.brain.act() != Act::PopUp) brake = std::max(brake, std::fabs(moved - slide));
            x = life.brain.x(), slide = life.brain.act() == Act::PopUp ? 0 : moved, last = p;
        };
        for (int i = 0; i < 400; ++i) {
            if (i % 3 == 0) life.brain.ask(Ask(i % (int(Ask::PetTrick) + 1)));
            if (i % 7 == 0) life.brain.feed(Snack(i % 6));
            if (i % 11 == 0) life.tap();
            life.pass(i % 20 == 5 ? 4.f : 1.3f, true, 1 / 60.f);
        }
        CHECK(hand < 12 && head < 4.5f && hips < 4 && brake < 1);
        if (!(hand < 12 && head < 4.5f && hips < 4 && brake < 1)) std::printf("  %g %g %g %g\n", double(hand), double(head), double(hips), double(brake));
    }
}

static void musicTests() {
    for (int i = 0; i < kInstruments; ++i)
        for (int tune = 0; tune < kTunes; ++tune) {
            // Chaque case d'un air est une vraie note, et le son dure aussi longtemps que les gestes.
            const Instrument instrument = Instrument(i);
            const float length = lengthOf(instrument, tune);
            int notes = 0;
            for (float t = 0.01f; t < length; t += 0.02f) {
                const Beat beat = beatAt(instrument, tune, t);
                CHECK(beat.index >= 0 && beat.since >= -0.001f && beat.since <= beat.length + 0.001f && beat.height >= 0 && beat.height <= 1);
                notes = std::max(notes, beat.index + 1);
            }
            CHECK(notes >= 15 && beatAt(instrument, tune, length + 0.1f).index == -1 && beatAt(instrument, tune, -0.1f).index == -1);
            const auto sound = recorded(instrument, tune);
            const float seconds = float(sound.size()) / kSampleRate;
            CHECK(seconds > length && seconds < length + 1);
            int loudest = 0;
            double energy = 0;
            for (const int x : sound) loudest = std::max(loudest, std::abs(x)), energy += double(x) * x;
            CHECK(loudest <= 9001 && std::sqrt(energy / double(sound.size())) > 900 && std::abs(int(sound.back())) < 50);
        }

    // On lui donne un violon : il en joue tout de suite, puis toujours de celui-là.
    Life life;
    life.brain.perform(Instrument::Violin);
    life.pass(3);
    CHECK(life.brain.act() == Act::Music && life.brain.pose().hold == Hold::Violin && life.brain.song().tune >= 0 && life.said.count(Say::Concert));
    life.pass(14);
    CHECK(life.did(Act::Happy) && life.brain.song().tune < 0);
    const auto concerts = [](Life& l, float minutes) {
        int count = 0;
        bool playing = false;
        l.each = [&] {
            const bool now = l.brain.act() == Act::Music;
            count += now && !playing;
            if (now && l.brain.memory().instrument >= 0) CHECK(int(l.brain.song().instrument) == l.brain.memory().instrument);
            playing = now;
        };
        l.pass(minutes * 60);
        l.each = [] {};
        return count;
    };
    life.said.clear();
    const int often = concerts(life, 120);
    CHECK(often >= 10 && often <= 40 && !life.said.count(Say::Concert));  // de temps en temps, et sans rien dire
    for (const Nature nature : {Nature::Shy, Nature::Lazy, Nature::Drama}) {
        Life other(nature);
        const int count = concerts(other, 120);
        CHECK(count >= 5 && count <= 30);
    }
    Life silent;
    silent.world.concerts = false;
    CHECK(concerts(silent, 120) == 0);
    // Un clic l'interrompt.
    life.brain.ask(Ask::Music), life.pass(3), life.tap();
    CHECK(life.brain.song().tune < 0);
}

// Une fenêtre posée devant la barre, qu'on déplace comme à la souris.
struct Window {
    Life& life;
    Window(Life& l, float left, float right, float height, bool climbable = true) : life(l) {
        l.world.ledges = {{42, left, right, height, left, right, climbable}};
        l.pass(0.1f);
    }
    Ledge& ledge() { return life.world.ledges[0]; }
    void drag(float speed, float seconds) {
        for (float t = 0; t < seconds; t += 1 / 60.f) {
            Ledge& l = ledge();
            l.left += speed / 60, l.right += speed / 60, l.from += speed / 60, l.to += speed / 60;
            life.pass(1 / 60.f, true, 1 / 60.f);
        }
    }
    void climb() {
        life.brain.ask(Ask::Climb);
        for (int i = 0; i < 2000 && life.brain.act() != Act::Look; ++i) life.pass(0.04f);
    }
};

// Son menu est ouvert : il reste là et il écoute, il ne s'en va pas passer devant.
static void talkTests() {
    Life walker;
    walker.world.home = 700;
    while (walker.brain.act() != Act::Walk) walker.pass(0.04f);
    walker.pass(1);
    walker.world.talking = true, walker.pass(1);
    float still = walker.brain.x();
    CHECK(still > 750);
    walker.pass(60);
    CHECK(std::fabs(walker.brain.x() - still) < 0.01f && walker.brain.act() != Act::Walk);
    walker.world.talking = false, walker.pass(20);
    CHECK(std::fabs(walker.brain.x() - 700) < 31);

    Life life;
    Window window(life, 800, 1300, 620);
    window.climb();
    life.world.talking = true, life.pass(1);
    still = life.brain.x(), life.pass(300);
    CHECK(std::fabs(life.brain.x() - still) < 0.01f && life.brain.height() == 620);
    life.world.talking = false, life.pass(60);
    CHECK(life.brain.height() == 0);
}

// Son corps ou sa tête arrive en bas pile sur le temps, jamais à contretemps ni en retard.
static void danceTests() {
    for (const float tempo : {0.34f, 0.5f, 0.68f})
        for (const Act act : {Act::Dance, Act::Groove}) {
            Life life;
            life.each = [&] { life.world.beat += 1 / 60.0 / double(tempo); };
            life.world.music = true, life.world.tempo = tempo;
            if (act == Act::Dance) life.brain.ask(Ask::Dance);
            life.pass(3, true, 1 / 60.f);
            float across = 0, down = 0;
            for (int i = 0; i < 120; ++i) {
                life.pass(1 / 60.f, true, 1 / 60.f);
                const float part = float(life.world.beat - std::floor(life.world.beat)) * 6.2832f, low = act == Act::Dance ? life.brain.pose().y : life.brain.pose().headY;
                across += low * std::sin(part), down += low * std::cos(part);
            }
            const float late = std::atan2(across, down) / 6.2832f * tempo;  // en secondes
            CHECK(life.brain.act() == act && std::fabs(late) < 0.05f);
        }
}

// Près de l'horloge, il danse avec son casque sans sortir de l'écran.
static void danceRoomTests() {
    const Look look = Look::parse("skin=fbdcc4;hair=spiky,3f3566;top=hoodie,ffb52e;bottom=jeans,46506b");
    Raster raster;
    raster.resize(200, 200);
    std::vector<std::uint8_t> pixels(std::size_t(raster.width() * raster.height() * 4));
    Life life;
    life.each = [&] { life.world.beat += 0.04 / 0.5; };
    life.world.music = true, life.world.tempo = 0.5f;
    life.pass(3), life.brain.ask(Ask::Dance), life.pass(0.5f);
    int out = 0;
    for (int i = 0; i < 40; ++i) {
        life.pass(0.08f);
        CHECK(life.brain.act() == Act::Dance);
        raster.clear();
        Pen pen(raster, {1, 0, 0, 1, 100, 160});
        drawFigure(pen, look, life.brain.pose(), 0);
        raster.write(pixels.data(), false, true);
        for (int y = 0; y < raster.height(); ++y)
            for (int x = 0; x < raster.width(); ++x) out += std::fabs(float(x) + 0.5f - 100) > kDanceRoom && pixels[std::size_t(y * raster.width() + x) * 4 + 3] > 128;
    }
    CHECK(out == 0);
}

// Debout, sa tête est plus haute qu'assis : ses bulles laissent la même place à son chapeau, et ne tremblent pas quand il marche.
static void faceTests() {
    Life life;
    while (life.brain.act() != Act::Sit) life.pass(0.04f);
    life.pass(1);
    CHECK(std::fabs(life.brain.face() - 63) < 1);
    life.world.home = 700;
    while (life.brain.act() != Act::Walk) life.pass(0.04f);
    life.pass(1);
    for (int i = 0; i < 40; ++i) {
        life.pass(0.04f);
        CHECK(life.brain.act() == Act::Walk && std::fabs(life.brain.face() - 94) < 0.1f);
    }
    life.brain.ask(Ask::Dance), life.pass(1);
    for (int i = 0; i < 40; ++i) {
        life.pass(0.04f);
        CHECK(life.brain.act() == Act::Dance && std::fabs(life.brain.face() - 94) < 0.1f);
    }
    life.brain.ask(Ask::Nap), life.pass(4);
    CHECK(life.brain.asleep() && life.brain.face() == 40);
}

// On le pose sur une fenêtre à la main : ses pieds pendent souvent un peu plus bas que le bord.
static void putTests() {
    for (const float below : {-60.f, 0.f, 30.f, 70.f, 200.f}) {
        Life life;
        Window window(life, 800, 1300, 620);
        const float x = life.brain.x();
        life.brain.press(x, -60);
        for (int i = 1; i <= 40; ++i) life.brain.move(x + (1000 - x) * float(i) / 40, -60 + (below - 620) * float(i) / 40), life.pass(0.05f, true, 1 / 60.f);
        life.pass(0.6f, true, 1 / 60.f);
        CHECK(life.brain.act() == Act::Held && std::fabs(620 - life.brain.height() - below) < 12);
        life.brain.release();
        const bool near = below < 100;
        life.pass(near ? 1.5f : 3, true, 1 / 60.f);
        CHECK(life.brain.height() == (near ? 620 : 0) && life.brain.perch() == (near ? 42 : 0) && std::fabs(life.brain.x() - 1000) < 20);
    }
}

static void windowTests() {
    for (const bool side : {true, false}) {
        // Par le côté, ou d'un bond : il finit toujours assis en haut, puis redescend en parapluie et rentre.
        Life life;
        Window window(life, 800, 1300, 620, side);
        window.climb();
        CHECK(life.did(side ? Act::Climb : Act::Leap) && life.brain.height() == 620 && life.brain.perch() == 42 && life.said.count(Say::Climb));
        life.pass(200);
        CHECK(life.did(Act::Glide) && life.brain.height() == 0 && !life.brain.perch());
        life.pass(20);
        CHECK(std::fabs(life.brain.x() - 1500) < 140);
    }
    {
        // On la déplace doucement : il reste à la même place dessus. On la secoue : il glisse. On la ferme : il tombe.
        Life life;
        Window window(life, 800, 1300, 620);
        window.climb();
        const float seat = life.brain.x() - window.ledge().left;
        window.drag(150, 2);
        CHECK(std::fabs(life.brain.x() - window.ledge().left - seat) < 12 && life.brain.height() == 620);
        life.pass(22);
        window.drag(-900, 0.3f);
        CHECK(life.did(Act::Cling) && life.said.count(Say::Careful));
        life.pass(3);
        if (life.brain.perch()) {
            life.world.ledges.clear();
            life.pass(0.2f);
        }
        CHECK(life.brain.act() == Act::Air && (life.said.count(Say::WindowGone)));
        life.pass(25);
        CHECK(life.brain.height() == 0 && std::fabs(life.brain.x() - 1500) < 140);
    }
    {
        // On le pose sur une fenêtre : il y reste, et sa place sur la barre ne change pas.
        Life life;
        Window window(life, 800, 1300, 400);
        life.brain.press(life.brain.x(), -60);
        for (int i = 0; i < 30; ++i) life.brain.move(1500 - float(i) * 15, -60 - float(i) * 17), life.pass(0.05f, true, 1 / 60.f);
        life.pass(0.5f, true, 1 / 60.f);
        life.brain.release();
        life.pass(2);
        CHECK(life.brain.height() == 400 && life.brain.perch() == 42 && !life.brain.takeMoved());
        // Agrandie vers la droite, elle ne l'emporte pas.
        const float x = life.brain.x();
        for (int i = 0; i < 30; ++i) window.ledge().right += 10, window.ledge().to += 10, life.pass(1 / 60.f, true, 1 / 60.f);
        CHECK(std::fabs(life.brain.x() - x) < 60);
    }
    {
        // Rien que des fenêtres agrandies : il escalade le bord de l'écran, regarde la vue, et redescend en parapluie.
        Memory wish;
        wish.missionDay = 515, wish.mission[0] = Goal::Hug, wish.mission[1] = Goal::Climb, wish.mission[2] = Goal::Study;
        Life life(Nature::Drama, wish);
        life.world.wall = 1600;
        life.pass(0.1f);
        life.brain.ask(Ask::Climb);
        float top = 0;
        for (int i = 0; i < 600; ++i) {
            life.pass(1 / 20.f, true, 1 / 60.f);
            top = std::max(top, life.brain.height());
            CHECK(!life.brain.perch());
        }
        CHECK(life.did(Act::Climb) && life.did(Act::Glide) && life.said.count(Say::OnTop) && !life.said.count(Say::NoWindow) && top > 700 && top < 1000);
        CHECK(life.brain.height() == 0 && std::fabs(life.brain.x() - 1500) < 140 && life.brain.memory().done(1));
        // Attrapé en chemin, il lâche le bord.
        life.brain.ask(Ask::Climb);
        for (int i = 0; i < 900 && life.brain.height() < 300; ++i) life.pass(1 / 20.f, true, 1 / 60.f);
        const float x = life.brain.x(), y = -life.brain.height() - 60;
        life.brain.press(x, y);
        for (int i = 0; i < 20; ++i) life.brain.move(x - float(i) * 10, y), life.pass(0.05f, true, 1 / 60.f);
        CHECK(life.brain.act() == Act::Held);
        life.brain.release();
        life.pass(25);
        CHECK(life.brain.height() == 0 && std::fabs(life.brain.x() - 1500) < 140);
    }
    for (const float foot : {0.f, 90.f, 260.f}) {
        // Par la droite aussi, et en sautant si la fenêtre flotte au-dessus de la barre ; il finit loin des boutons.
        Life life;
        life.world.ledges = {{42, 600, 1150, 620, 600, 1300, false, true, foot}};
        life.pass(0.1f);
        life.brain.ask(Ask::Climb);
        float grip = 0, highest = 0, before = 0;
        for (int i = 0; i < 3000 && life.brain.act() != Act::Look; ++i) {
            life.pass(1 / 30.f, true, 1 / 30.f);
            if (life.brain.act() == Act::Climb) grip = std::max(grip, std::fabs(life.brain.x() - 1327));
            highest = std::max(highest, std::fabs(life.brain.height() - before)), before = life.brain.height();
        }
        CHECK(life.did(Act::Climb) && life.did(Act::Leap) && grip < 13 && highest < 60);
        CHECK(life.brain.height() == 620 && life.brain.perch() == 42 && life.brain.x() < 1150);
    }
    {
        // Trop haute pour s'y asseoir : il grimpe, regarde la vue, et redescend.
        Life life;
        life.world.ledges = {{42, 0, 0, 900, 600, 1300, false, true, 0, true}};
        life.pass(0.1f);
        life.brain.ask(Ask::Climb);
        float top = 0;
        for (int i = 0; i < 1500; ++i) life.pass(1 / 20.f, true, 1 / 60.f), top = std::max(top, life.brain.height());
        CHECK(life.did(Act::Climb) && life.did(Act::Glide) && life.said.count(Say::OnTop) && top > 800 && top < 900 && life.brain.height() == 0);
        // Fermée pendant qu'il y est accroché, elle le laisse tomber.
        life.brain.ask(Ask::Climb);
        for (int i = 0; i < 900 && life.brain.height() < 300; ++i) life.pass(1 / 20.f, true, 1 / 60.f);
        life.world.ledges.clear(), life.pass(0.1f);
        CHECK(life.brain.act() == Act::Air);
    }
    {
        // Il suit la fenêtre qu'on déplace pendant qu'il marche vers elle.
        Life life;
        Window window(life, 300, 900, 620);
        life.brain.ask(Ask::Climb);
        life.pass(1, true, 1 / 60.f), window.drag(-100, 1);
        window.drag(0, 0.1f);
        for (int i = 0; i < 2000 && life.brain.act() != Act::Look; ++i) life.pass(0.04f);
        CHECK(life.did(Act::Climb) && life.brain.height() == 620 && life.brain.perch() == 42);
    }
    for (const bool edge : {false, true}) {
        // Sans rien lui demander, il sort plusieurs fois par heure, et saute d'une fenêtre à l'autre.
        int outings = 0, hops = 0;
        for (unsigned seed = 1; seed < 9; ++seed) {
            Life life(Nature::Shy, {}, seed);
            life.world.wall = 1000;
            if (!edge) life.world.ledges = {{1, 300, 800, 400, 300, 950, true, true, 50}, {2, 900, 1300, 620, 900, 1450, true, false, 200}};
            bool up = false;
            std::int64_t last = 0;
            for (int i = 0; i < 3600; ++i) {
                life.pass(1);
                const bool now = life.brain.height() > 200;
                outings += now && !up, up = now;
                if (const auto perch = life.brain.perch(); up && perch && last && perch != last) ++hops;
                last = up ? life.brain.perch() : 0;
            }
        }
        std::printf("sorties par heure : %.1f, sauts : %.1f\n", outings / 8.0, hops / 8.0);
        CHECK(edge ? outings >= 8 * 2 && outings <= 8 * 10 : outings >= 8 * 5 && outings <= 8 * 20 && hops >= 8);
    }
    for (const bool side : {true, false})
        for (const float there : {830.f, 1040.f, 1255.f}) {
            // Un voisin y est déjà : il s'installe à côté, jamais sur ses genoux.
            Life life;
            Window window(life, 800, 1300, 620, side);
            life.world.neighbours = {{there, 620}}, life.pass(0.1f);
            const auto up = [&] { return life.brain.perch() && life.brain.height() == 620; };
            const auto apart = [&] { return !up() || life.brain.act() == Act::Walk || std::fabs(life.brain.x() - life.world.neighbours[0].x) > 85; };
            window.climb();
            CHECK(up() && apart());
            for (int i = 0; i < 20; ++i) {
                life.pass(1);
                CHECK(up() && apart());
            }
            // On en pose un autre sur lui : il se pousse.
            life.world.neighbours[0].x = life.brain.x() + 10;
            life.pass(40);
            CHECK(up() && apart());
        }
    Life none;
    none.brain.ask(Ask::Climb);
    none.pass(1);
    CHECK(none.said.count(Say::NoWindow) && none.brain.height() == 0);
    // Des fenêtres qui s'ouvrent, bougent et se ferment pendant deux heures : il ne reste jamais coincé en l'air.
    Life busy(Nature::Lively, {}, 21);
    busy.world.wall = 1500;
    unsigned dice = 1;
    for (int i = 0; i < 900; ++i) {
        dice = dice * 1103515245u + 12345u;
        const float left = float(dice >> 8 & 1023), height = 200 + float(dice >> 20 & 511);
        if (i % 5 == 0) busy.world.ledges = {{i, left, left + 400, height, left, left + 400, i % 2 == 0}, {i + 5000, 900, 1400, 300, 900, 1400, true}};
        if (i % 7 == 0) busy.brain.ask(Ask::Climb);
        if (i % 31 == 0) busy.world.ledges.clear();
        for (Ledge& l : busy.world.ledges) l.left += 6, l.right += 6, l.from += 6, l.to += 6;
        busy.pass(8, i % 13 != 0, 0.05f);
        const bool flying = busy.brain.act() == Act::Air || busy.brain.act() == Act::Leap || busy.brain.act() == Act::Glide || busy.brain.act() == Act::Climb;
        CHECK(busy.brain.height() == 0 || flying || busy.brain.perch());
    }
    CHECK(busy.did(Act::Leap) && busy.did(Act::Climb) && busy.did(Act::Glide) && busy.did(Act::Air));
}

static void likeYouTests() {
    // De la musique : il danse en mesure, et s'arrête avec elle.
    Life life;
    life.world.music = true, life.world.tempo = 0.5f;
    life.each = [&] { life.world.beat += 0.04 / 0.5; };
    life.pass(20);
    CHECK(life.did(Act::Groove) && life.said.count(Say::Groove) && life.brain.wear().hat.is("headphones"));
    life.pass(600);
    CHECK(life.did(Act::Dance) && life.did(Act::Music) && !life.did(Act::Nap));
    life.world.music = false;
    life.pass(20);
    life.seen.clear();
    life.pass(200);
    CHECK(!life.did(Act::Groove) && !life.brain.wear().hat);
    // Une note par temps quand son instrument accompagne la musique.
    for (const float tempo : {0.35f, 0.5f, 0.66f}) {
        Life band;
        band.world.music = true, band.world.tempo = tempo;
        band.each = [&] { band.world.beat += 0.04 / double(tempo); };
        band.brain.perform(Instrument::Drum);
        band.pass(5);
        const float since = band.brain.song().since;
        const double beat = band.world.beat;
        band.pass(4);
        CHECK(band.brain.song().tune < 0 || std::fabs((band.brain.song().since - since) / 0.4f - float(band.world.beat - beat)) < 0.3f);
    }

    // Une application ouverte assez longtemps : il fait pareil. Un simple coup d'œil ne compte pas.
    const struct { App app; Say say; } kApps[] = {{App::Code, Say::Code}, {App::Film, Say::Film}, {App::Game, Say::Game}, {App::Draw, Say::Paint}, {App::Write, Say::Write}, {App::Call, Say::Call}};
    for (const auto& one : kApps) {
        Life work;
        work.world.app = one.app;
        work.pass(3);
        CHECK(work.did(Act::Work) == (one.app == App::Call));  // un appel, lui, n'attend pas
        work.world.app = App::None;
        work.pass(20);
        CHECK(work.did(Act::Work) == (one.app == App::Call));
        work.world.app = one.app;
        work.pass(60);
        CHECK(work.did(Act::Work) && work.said.count(one.say));
    }
    // Occupé à jongler quand on ouvre l'application, il finit, puis il s'y met : il ne l'oublie pas.
    Life late;
    late.brain.ask(Ask::Juggle), late.world.app = App::Write, late.pass(7);
    CHECK(late.brain.act() == Act::Juggle);
    while (late.brain.act() == Act::Juggle) late.pass(0.04f);
    late.pass(1);
    CHECK(late.brain.act() == Act::Work && late.said.count(Say::Write));
    // Un appel : il saute sur place, même s'il dormait, puis se tait tant qu'on parle.
    Life call;
    call.brain.ask(Ask::Nap);
    call.pass(20);
    CHECK(call.brain.asleep());
    call.world.ringing = true;
    call.pass(2);
    CHECK(call.brain.act() == Act::Ring && call.said.count(Say::Ring) && call.brain.pose().hold == Hold::Phone);
    call.world.ringing = false, call.world.app = App::Call;
    call.pass(20);
    call.seen.clear();
    call.pass(300);
    CHECK(!call.did(Act::Ring) && !call.did(Act::Dance) && !call.did(Act::Music) && !call.did(Act::Ball));
    // Dès qu'on décroche, il fait « chut », sans attendre : même s'il sautait, dansait ou jouait de la trompette.
    for (const int before : {0, 1, 2, 3}) {
        Life loud;
        if (before == 0) loud.world.ringing = true;
        if (before == 1) loud.brain.ask(Ask::Dance);
        if (before == 2) loud.brain.perform(Instrument::Trumpet);
        if (before == 3) loud.world.music = true, loud.world.tempo = 0.5f;
        loud.pass(4);
        CHECK(loud.did(before == 0 ? Act::Ring : before == 1 ? Act::Dance : before == 2 ? Act::Music : Act::Groove));
        loud.world.ringing = false, loud.world.music = false, loud.world.app = App::Call;
        loud.pass(1.2f);
        CHECK(loud.brain.act() == Act::Work && loud.said.count(Say::Call));
        loud.seen.clear();
        loud.pass(120);
        for (const Act act : {Act::Ring, Act::Dance, Act::Music, Act::Groove, Act::Hum, Act::Juggle, Act::Ball}) CHECK(!loud.did(act));
    }
    // On étudie ensemble : livre ou ordinateur, et rien d'autre.
    Life study;
    study.world.studying = true;
    study.pass(30);
    study.seen.clear();
    study.pass(600);
    CHECK(study.did(Act::Work) && study.did(Act::Read) && !study.did(Act::Dance) && !study.did(Act::Ball) && !study.did(Act::Music));
    // « Étudier » : il s'y met tout de suite, même s'il boudait.
    for (const bool cross : {false, true})
        for (std::uint32_t seed = 1; seed < 12; ++seed) {
            Life now(Nature::Lazy, {}, seed);
            now.pass(20);
            for (int i = 0; cross && i < 3; ++i) now.brain.press(1500, -60), now.brain.release(), now.pass(0.3f);
            CHECK(now.brain.memory().sulking == cross);
            now.world.studying = true, now.brain.ask(Ask::Study), now.pass(1);
            CHECK((now.brain.act() == Act::Work || now.brain.act() == Act::Read) && now.said.count(Say::Study) && !now.brain.memory().sulking);
            // « Arrêter » : il range son ordinateur aussitôt.
            now.world.studying = false, now.pass(1);
            CHECK(now.brain.act() != Act::Work);
        }
    // La fin du travail se fête, même s'il boudait.
    for (int i = 0; i < 3; ++i) study.brain.press(1500, -60), study.brain.release(), study.pass(0.3f);
    CHECK(study.brain.memory().sulking);
    study.brain.ask(Ask::Praise), study.pass(1);
    CHECK(study.brain.act() == Act::Cheer && study.said.count(Say::StudyDone) && !study.brain.memory().sulking);
    // Un livre, un film, une conversation : on peut ne toucher à rien pendant dix minutes et être bien là.
    for (const App app : {App::None, App::Film, App::Call}) {
        Life here;
        here.world.app = app, here.world.studying = app == App::None;
        here.pass(60);
        float far = 0;
        here.each = [&] { far = std::max(far, std::fabs(here.brain.x() - 1500)); };
        here.pass(600, false);
        CHECK(far < 140);
    }
}

static void missionTests() {
    Life life;
    Memory m = life.brain.memory();
    CHECK(m.missionDay == 515 && m.mission[0] == Goal::Hug && m.mission[1] == Goal::Snack && m.mission[2] == Goal::Dance && m.doneToday() == 0 && !m.mayAdopt());
    life.brain.ask(Ask::Hug), life.pass(8);
    CHECK(life.brain.memory().stars == 1 && life.said.count(Say::Star) && life.brain.takeNews() == -1);
    life.brain.ask(Ask::Hug), life.pass(8);
    CHECK(life.brain.memory().stars == 1);  // une seule étoile par mission
    life.brain.feed(Snack::Apple), life.pass(12), life.brain.ask(Ask::Dance), life.pass(14);
    m = life.brain.memory();
    CHECK(m.stars == 3 && m.doneToday() == 3 && m.mayAdopt() && life.said.count(Say::Unlocked) && life.brain.takeNews() == 0 && life.brain.takeNews() == -1);
    // Le lendemain, trois nouvelles ; les étoiles restent.
    life.world.day = 16;
    life.pass(1);
    m = life.brain.memory();
    CHECK(m.missionDay == 516 && m.doneToday() == 0 && m.stars == 3);
    // Un mois de missions : jamais deux fois la même le même jour, ni une mission impossible.
    std::set<Goal> met;
    for (int day = 1; day <= 30; ++day) {
        life.world.month = 6, life.world.day = day, life.world.climbs = false, life.world.listens = day > 15;
        life.pass(0.2f);
        m = life.brain.memory();
        for (int i = 0; i < kMissions; ++i) {
            const Goal goal = m.mission[i];
            met.insert(goal);
            CHECK(goal != Goal::Climb && goal != Goal::Ride && goal != Goal::Care && goal != Goal::PetDress && goal != Goal::Rare && goal != Goal::Flip && (day > 15 || goal != Goal::Listen));
            CHECK(!missionText(goal, m.missionDay, true).empty() && !missionText(goal, m.missionDay, false).empty() && !m.done(i));
        }
        CHECK(m.mission[0] != m.mission[1] && m.mission[1] != m.mission[2] && m.mission[0] != m.mission[2]);
    }
    CHECK(met.size() >= 12);
    // L'album se remplit dans l'ordre, et on ne porte que ce qu'on a gagné.
    for (int i = 1; i < kRewards; ++i) CHECK(reward(i).stars > reward(i - 1).stars);
    CHECK(petsAllowed(2) == 0 && petsAllowed(3) == 1 && petsAllowed(15) == 2 && petsAllowed(99) == 5 && petsAllowed(200) == kSpecies);
    // Ce qui est à gagner pour l'animal est bien fermé, et tout le reste ouvert.
    int locked = 0;
    for (int slot = 0; slot < kSlots; ++slot)
        for (int i = 0; i < kChoices[slot]; ++i) {
            locked += starsFor(Slot(slot), i) > 0;
            CHECK(choiceName(Slot(slot), i, true)[0] && choiceName(Slot(slot), i, false)[0]);
        }
    CHECK(locked == 6 && starsFor(Slot::Hat, 11) == 21 && starsFor(Slot::Coat, 0) == 0);
    life.brain.wearOutfit(1), life.pass(1);
    CHECK(life.brain.memory().outfit == 0);
    life.brain.ask(Ask::Spin), life.pass(1);
    CHECK(!life.did(Act::Spin));
    Memory rich;
    rich.stars = 100;
    Life star(Nature::Lively, rich);
    star.world.seasonal = true, star.world.month = 12, star.world.day = 24;
    star.world.gifts = 10, star.pass(0.1f);
    for (int i = 1; i <= kOutfits; ++i) {
        star.brain.wearOutfit(i), star.pass(4);
        CHECK(star.brain.memory().outfit == i && outfit(i).any() && star.brain.wear().top.kind == outfit(i).top.kind);
    }
    for (const Ask what : {Ask::Bubbles, Ask::Moonwalk, Ask::Magic, Ask::Spin, Ask::Float}) star.brain.ask(what), star.pass(14);
    CHECK(star.did(Act::Bubbles) && star.did(Act::Moonwalk) && star.did(Act::Magic) && star.did(Act::Spin) && star.did(Act::Float));
    CHECK(std::fabs(star.brain.x() - 1500) < 140 && star.brain.height() == 0);
    // L'étude et la musique se comptent en minutes.
    Memory slow;
    slow.missionDay = 515, slow.mission[0] = Goal::Study, slow.mission[1] = Goal::Listen, slow.mission[2] = Goal::Treasure;
    Life long_(Nature::Lively, slow);
    long_.world.studying = long_.world.music = true;
    long_.pass(5 * 60 + 5);
    CHECK(long_.brain.memory().done(1) && long_.brain.memory().progress[0] == 5 && !long_.brain.memory().done(0));
    long_.pass(10 * 60 + 5);
    CHECK(long_.brain.memory().done(0) && long_.brain.memory().stars == 2);
    long_.world.studying = long_.world.music = false;
    long_.pass(700, false), long_.pass(12);
    CHECK(long_.brain.memory().done(2));
}

static void critterTests() {
    Life life;
    life.brain.adopt(Species::Cat);
    CHECK(!life.brain.critter());  // pas encore gagné
    for (int number = 1; number <= kSpecies; ++number) {
        const Species species = Species(number);
        Memory m;
        m.stars = 40;
        Life home(Nature::Lively, m);
        home.brain.adopt(species);
        home.pass(1);
        const Critter& pet = home.brain.critter();
        CHECK(pet && pet.species() == species && pet.stage() == 0 && home.said.count(Say::NewPet));
        home.pass(10);
        // Il reste toujours dans le dessin, et à côté de son maître quand rien ne bouge.
        bool rode = false, slept = false, moved = false;
        home.each = [&] {
            CHECK(std::fabs(pet.offset()) < 80 && pet.height() > -2 && pet.height() < 170);
            rode = rode || pet.riding() || pet.flying(), slept = slept || (home.brain.asleep() && pet.asleep()), moved = moved || std::fabs(pet.offset()) > 20;
        };
        // Un clic sur lui le caresse, et ne dérange pas son maître.
        home.brain.press(home.brain.x() + pet.offset(), -12), home.brain.release();
        home.pass(1);
        CHECK(pet.doing() == Critter::Do::Love && !home.did(Act::Annoyed));
        home.brain.ask(Ask::Nap), home.pass(20);
        CHECK(slept && std::fabs(pet.offset()) < 45);
        home.brain.ask(Ask::Wake), home.pass(5);
        Window window(home, 800, 1300, 400);
        window.climb();
        CHECK(rode && !pet.riding());
        home.pass(4);
        CHECK(pet.height() < 1);
        // On déplace la fenêtre : il part avec elle, il ne reste pas en arrière.
        while (home.brain.act() == Act::Walk) home.pass(1);
        home.pass(1);
        const float beside = pet.offset();
        window.drag(150, 1.5f);
        CHECK(std::fabs(pet.offset() - beside) < 14 && pet.height() < 1);
        home.world.ledges.clear();
        home.pass(20);
        // Bien soigné, il grandit deux fois et apprend des tours.
        home.brain.ask(Ask::PetTrick), home.pass(0.5f);
        CHECK(home.said.count(Say::PetLittle));
        for (int i = 0; i < 40; ++i) home.brain.ask(i % 2 ? Ask::PetFeed : Ask::PetPlay), home.pass(100);
        CHECK(pet.stage() == 2 && home.said.count(Say::PetGrew) && home.said.count(Say::PetFull) == 0);
        home.brain.ask(Ask::PetTrick), home.pass(0.5f);
        CHECK(pet.doing() == Critter::Do::BigTrick);  // le grand tour d'abord
        home.pass(5), home.brain.ask(Ask::PetTrick), home.pass(0.5f);
        CHECK(pet.doing() == Critter::Do::Trick);
        for (int i = 0; i < 4; ++i) home.brain.ask(Ask::PetFeed), home.pass(6);
        CHECK(home.said.count(Say::PetFull));
        // On l'habille avec ce qui est ouvert ; le reste attend l'album.
        home.brain.dressPet(Slot::Hat, 4, 3), home.brain.dressPet(Slot::Neck, 1, 0), home.brain.dressPet(Slot::Back, 7, 0), home.brain.dressPet(Slot::Coat, 99, 0);
        const Dress worn = home.brain.memory().petOf(species).dress;
        CHECK(worn.of(Slot::Hat) == 4 && worn.tint[int(Slot::Hat)] == 3 && worn.of(Slot::Neck) == 1 && worn.of(Slot::Back) == 0 && worn.of(Slot::Coat) == 0 && pet.dress() == worn);
        for (int i = 0; i < 40; ++i) {
            home.brain.surprisePet();
            for (int slot = 0; slot < kSlots; ++slot) CHECK(starsFor(Slot(slot), pet.dress().what[slot]) <= 40);
        }
        CHECK(critterHeight(species, worn, 2) > critterHeight(species, worn, 0) && critterHeight(species, worn, 2) < 100 && speciesName(species, true)[0]);
    }
    // Avec des voisins, chaque animal reste du côté gauche de son maître, même contre le bord de l'écran ; serré sur une fenêtre, il monte sur sa tête.
    for (const bool last : {false, true}) {
        Memory m;
        m.stars = 40;
        Life home(Nature::Lively, m);
        home.world.right = last ? 1560 : 1920;
        home.brain.adopt(Species::Cat), home.pass(3);
        home.world.neighbours = {{1367, 0}};
        if (!last) home.world.neighbours.push_back({1633, 0});
        home.pass(4);
        CHECK(home.brain.critter().offset() < -45 && !home.brain.critter().riding());
    }
    Memory squeezed;
    squeezed.stars = 40;
    Life window(Nature::Lively, squeezed);
    window.brain.adopt(Species::Cat);
    Window narrow(window, 800, 1300, 620);
    narrow.climb();
    window.world.neighbours = {{window.brain.x() + 95, 620}}, window.pass(2);
    CHECK(window.brain.height() == 620 && window.brain.critter().riding());
    // Chacun arrive avec son pelage à lui, et s'habiller compte pour la mission.
    Memory task;
    task.stars = 3, task.missionDay = 515, task.mission[0] = Goal::PetDress, task.mission[1] = Goal::Read, task.mission[2] = Goal::Treasure;
    Life look(Nature::Lively, task);
    look.brain.adopt(Species::Cat), look.pass(1);
    CHECK(look.brain.critter().dress() == natural(Species::Cat) && !look.brain.memory().done(0));
    look.brain.dressPet(Slot::Pattern, 1, 0), look.pass(1);
    CHECK(!look.brain.memory().done(0));  // rien n'a changé
    look.brain.dressPet(Slot::Hat, 1, 0), look.pass(1);
    CHECK(look.brain.memory().done(0) && look.brain.memory().stars == 4);
    // Les places viennent avec l'album : avec une seule, il garde son premier animal.
    Memory one;
    one.stars = 5;
    Life small(Nature::Lively, one);
    small.brain.adopt(Species::Hamster), small.pass(6), small.brain.adopt(Species::Dragon), small.pass(1);
    CHECK(small.brain.critter().species() == Species::Hamster && !small.brain.memory().has(Species::Dragon));
}

// Une batterie faite maison, pour vérifier qu'il trouve le tempo, et une voix qui ne doit pas le faire danser.
static void beatTests() {
    const int rate = 48000;
    for (const float bpm : {80.f, 100.f, 120.f, 138.f}) {
        BeatTracker ears;
        const float period = 60 / bpm;
        std::vector<float> block(480);
        unsigned noise = 1;
        double last = 0;
        for (int b = 0; b < 1400; ++b) {
            for (int i = 0; i < 480; ++i) {
                const double t = double(b * 480 + i) / rate, in = std::fmod(t, double(period)), half = std::fmod(t, double(period) / 2);
                noise = noise * 1664525u + 1013904223u;
                block[std::size_t(i)] = float(std::exp(-in * 18) * std::sin(2 * 3.14159 * (50 + 60 * std::exp(-in * 30)) * in) * 0.7 + std::exp(-half * 60) * (double(noise >> 16) / 65536 - 0.5) * 0.25);
            }
            last = double(b + 1) * 480 / rate;
            ears.feed(block.data(), 480, rate, last);
        }
        CHECK(ears.music() && std::fabs(ears.tempo() - period) < period * 0.03f);
        const double beat = ears.beat(last), expected = last / double(period);
        CHECK(std::fabs(std::remainder(beat - expected, 1.0)) < 0.15);
    }
    BeatTracker ears;
    std::vector<float> block(480);
    unsigned noise = 1;
    double next = 0, began = 0, length = 0.2;
    for (int b = 0; b < 3000; ++b) {
        for (int i = 0; i < 480; ++i) {
            const double t = double(b * 480 + i) / rate;
            if (t >= next) noise = noise * 1664525u + 1013904223u, began = t, length = 0.08 + double(noise >> 24) / 900, next = t + length + double(noise >> 20 & 15) / 30;
            const double k = (t - began) / length;
            block[std::size_t(i)] = k < 1 ? float(std::sin(k * 3.14159) * std::sin(2 * 3.14159 * (130 + 40 * std::sin(t * 2)) * t) * 0.4) : 0;
        }
        ears.feed(block.data(), 480, rate, double(b + 1) * 480 / rate);
        CHECK(!ears.music());
    }
}

// Ses petites habitudes : chacune se joue en entier, se laisse interrompre n'importe quand, et personne n'a les mêmes manies.
static void habitTests() {
    for (int i = 0; i < kHabits; ++i) {
        const Habit habit = Habit(i);
        Life life;
        life.brain.indulge(habit);
        life.pass(0.1f);
        CHECK(life.brain.habit() == habit);
        bool shown = false;
        life.each = [&] { shown = shown || isProp(life.brain.pose().hold); };
        life.pass(customOf(habit).least + 1);
        CHECK(life.brain.habit() != habit);
        const bool bare = habit == Habit::PushUps || habit == Habit::Yoga || habit == Habit::Cartwheel || habit == Habit::Laces || habit == Habit::Hiccups || habit == Habit::NodOff || habit == Habit::Conduct || habit == Habit::Hush;  // sa baguette vient de ses tours de magie
        CHECK(shown != bare);
        life.pass(3);
        CHECK(life.brain.act() == Act::Sit || life.brain.act() == Act::Walk || life.brain.act() == Act::Happy || life.brain.height() == 0);
        // On l'attrape, on clique dessus, on lui dit au revoir au milieu : rien ne traîne.
        for (int way = 0; way < 4; ++way) {
            Life cut;
            cut.brain.indulge(habit);
            cut.pass(customOf(habit).least * (0.25f + 0.2f * float(way)));
            if (way == 0) {
                cut.brain.press(cut.brain.x(), -40), cut.brain.move(cut.brain.x() + 60, -160), cut.pass(1);
                CHECK(cut.brain.act() == Act::Held && !isProp(cut.brain.pose().hold));
                cut.brain.release(), cut.pass(25);
                CHECK(cut.brain.height() == 0);
            } else if (way == 1) {
                cut.tap(), cut.pass(0.5f);
                CHECK(cut.brain.act() == Act::Annoyed && !isProp(cut.brain.pose().hold));
            } else if (way == 2) {
                cut.brain.leave(), cut.pass(4);
                CHECK(cut.brain.gone());
            } else {
                cut.world.ringing = true, cut.pass(1.2f);
                CHECK(cut.brain.act() == Act::Ring && cut.brain.pose().hold == Hold::Phone);
            }
        }
    }
    // Il sort sa loupe quand on lui demande, même fâché, et reprend sa place ; jamais de lui-même (voir la semaine plus bas).
    Life clue;
    clue.brain.ask(Ask::Scold), clue.brain.ask(Ask::Inspect), clue.pass(1);
    CHECK(clue.brain.habit() == Habit::Inspect && clue.brain.pose().hold == Hold::Loupe);
    clue.pass(12);
    CHECK(clue.brain.habit() != Habit::Inspect && std::fabs(clue.brain.x() - clue.world.home) < 1);
    // « Chut », et un coup de chiffon. Sa pancarte reste tant que le micro est coupé.
    clue.brain.ask(Ask::Hush), clue.world.muted = true, clue.pass(1);
    CHECK(clue.brain.habit() == Habit::Hush && clue.brain.muted());
    clue.pass(5), clue.brain.ask(Ask::Wipe), clue.pass(1);
    CHECK(clue.brain.habit() == Habit::Wipe && clue.brain.pose().hold == Hold::Cloth && clue.brain.muted());
    clue.world.muted = false, clue.pass(12);
    CHECK(clue.brain.habit() != Habit::Wipe && !clue.brain.muted());
    // Huit manies chacun, et deux compagnons n'ont pas les mêmes.
    std::set<std::string> characters;
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
        const Brain one(Nature(seed % 4), seed * 7919, {});
        std::string mine;
        for (int i = 0; i < kHabits; ++i) mine += one.fond(Habit(i)) ? '1' : '0';
        CHECK(std::count(mine.begin(), mine.end(), '1') == 8 && mine.find('1', kCommonHabits) == std::string::npos);
        characters.insert(mine);
    }
    CHECK(characters.size() == 40);
    // Une semaine de huit heures par jour : tout se voit, ses manies reviennent souvent, jamais deux fois de suite la même.
    int mine = 0, all = 0, twice = 0, wonders = 0;
    double busy = 0, total = 0;
    std::set<Habit> met;
    for (int day = 0; day < 7; ++day) {
        Life life(Nature(day % 4), {}, 100 + day);
        std::optional<Habit> before, last;
        life.each = [&] {
            const auto now = life.brain.habit();
            total += 0.1, busy += now ? 0.1 : 0;
            if (now && now != before) {
                ++all, mine += life.brain.fond(*now), wonders += *now >= Habit::Wish, met.insert(*now);
                twice += last == now;
                last = now;
            }
            before = now;
        };
        for (int hour = 8; hour < 24; hour += 2) life.world.minute = hour * 60, life.pass(3600, true, 0.1f);
    }
    std::printf("habitudes : %d en une semaine, %d manies, %d merveilles, %zu différentes, %.0f %% du temps\n", all, mine, wonders, met.size(), busy / total * 100);
    CHECK(int(met.size()) >= kCommonHabits && twice == 0 && mine > all * 0.5 && mine < all * 0.85 && wonders <= 9 && busy < total * 0.45);
}

// Deux compagnons, chacun chez lui, qui ne se parlent que par leurs notes, comme sous Windows.
struct Couple {
    Life one, two;
    double hear[2] = {0, 0};
    std::uint32_t blink = 1;
    std::map<Duo, int> played;
    int together = 0, apart = 0;  // images où ils font la même chose, et où un seul des deux le fait
    std::function<void()> each = [] {};
    explicit Couple(Memory a = {}, Memory b = {}, std::uint32_t seed = 7) : one(Nature::Lively, a, seed), two(Nature::Shy, b, seed + 11) {
        one.world.me = 1111, two.world.me = 2222;
        two.world.home = 1400;
        for (int i = 0; i < 100; ++i) step(0.04f);  // le temps de se voir
        played.clear(), together = apart = 0;
    }
    void listen(Life& me, const Life& other, double& next) {
        // Au repos, il regarde autour de lui cinq fois par seconde ; occupé avec l'autre, à chaque image.
        if (me.world.now < next && !me.brain.mate()) return;
        next = me.world.now + 0.2;
        me.world.neighbours = {{other.brain.x(), other.brain.height(), other.brain.note()}};
        // Windows l'oublie parfois, le temps d'une image.
        if (blink = blink * 1103515245 + 12345; (blink >> 16) % 50 == 0) me.world.neighbours.clear();
    }
    void step(float dt, bool present = true) {
        std::optional<Duo> before = one.brain.duo();
        two.world.now = one.world.now;
        if (present) one.world.idle = two.world.idle = 0;
        listen(one, two, hear[0]), one.step(dt);
        listen(two, one, hear[1]), two.step(dt);
        const auto a = one.brain.duo(), b = two.brain.duo();
        if (a && a == b) {
            ++together;
            const float gap = std::fabs(one.brain.x() - two.brain.x());
            CHECK(travels(*a) || std::fabs(gap - pairOf(*a).gap) < 1.5f);
        } else if (a || b) ++apart;
        if (a && a != before) ++played[*a];
        each();
    }
    void pass(float seconds, bool present = true, float dt = 0.04f) { for (float t = 0; t < seconds; t += dt) step(dt, present); }
};

static Memory friends(int who, float points) {
    Memory m;
    m.closer(who, points);
    return m;
}

static void duoTests() {
    Memory m = friends(2147483647, 46);
    m.closer(12, 13);
    const Memory back = Memory::read(m.write());
    CHECK(back.pals.size() == 2 && back.bondWith(2147483647) == 2 && back.bondWith(12) == 1 && back.bondWith(13) == 0);
    for (int i = 20; i < 50; ++i) m.closer(i, 1);
    CHECK(m.pals.size() == 12 && m.bondWith(2147483647) == 2);
    CHECK(Memory::read("j=,;j=5;j=;j=99999999999999,3;f=10").friendship == 1);

    // Seul, il ne demande rien à personne, et le dit si on insiste.
    Life alone;
    alone.world.me = 5;
    alone.brain.invite(), alone.pass(1);
    CHECK(alone.said.count(Say::MateBusy) && !alone.brain.mate());

    // Chaque famille, à la demande.
    // Chaque bouton fait quelque chose dès le premier jour, même sans fenêtre, sans musique et sans concert.
    for (int family = 0; family < int(Family::Count); ++family)
        for (int seed = 0; seed < 6; ++seed) {
            Couple couple({}, {}, 70 + seed);
            couple.one.world.concerts = couple.two.world.concerts = seed % 2;
            couple.one.brain.invite(Family(family));
            for (int i = 0; i < 600 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
            CHECK(couple.one.brain.duo() && pairOf(*couple.one.brain.duo()).family == Family(family));
            // Puis chacun reprend exactement sa place, pas à peu près.
            while (couple.one.brain.mate()) couple.step(0.04f);
            bool back[2] = {};
            for (int i = 0; i < 400; ++i) couple.step(0.04f), back[0] |= std::fabs(couple.one.brain.x() - couple.one.world.home) < 2, back[1] |= std::fabs(couple.two.brain.x() - couple.two.world.home) < 2;
            CHECK(back[0] && back[1]);
        }
    for (int family = 0; family <= int(Family::Count); ++family) {
        Couple couple(friends(2222, 50), friends(1111, 50), 7 + family);
        if (family == int(Family::Count)) couple.one.brain.invite();
        else couple.one.brain.invite(Family(family));
        for (int i = 0; i < 500 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
        CHECK(couple.one.brain.duo() && (family == int(Family::Count) || pairOf(*couple.one.brain.duo()).family == Family(family)));
        couple.pass(40);
        CHECK(couple.together > 60 && couple.apart < 12 && couple.one.brain.memory().pointsWith(2222) > 50 && couple.two.brain.memory().pointsWith(1111) > 50);
        CHECK(!couple.one.brain.mate() && !couple.two.brain.mate());
    }

    // On attrape l'un au milieu : l'autre s'arrête, réagit, et tous les deux rentrent chez eux.
    for (int way = 0; way < 6; ++way) {
        Couple couple(friends(2222, 50), friends(1111, 50), 40 + way);
        couple.one.brain.invite();
        for (int i = 0; i < 600 && !couple.two.brain.duo(); ++i) couple.step(0.04f);
        CHECK(couple.two.brain.duo().has_value());
        couple.pass(1);
        Life &cut = way % 2 ? couple.one : couple.two, &left = way % 2 ? couple.two : couple.one;
        left.said.clear();
        if (way < 2) cut.brain.press(cut.brain.x(), -40), cut.brain.move(cut.brain.x() + 40, -150), couple.pass(0.3f), cut.brain.release();
        else if (way < 4) cut.tap();
        else cut.world.app = App::Call;
        couple.pass(1);
        CHECK(!left.brain.duo() && !cut.brain.duo() && left.said.count(Say::MateGone));
        couple.pass(40);
        if (way >= 2) CHECK(std::fabs(left.brain.x() - left.world.home) < 31 || left.brain.mate() || left.brain.habit() || left.brain.act() != Act::Beckon);
    }
    // L'autre ferme son programme : plus personne en face.
    {
        Couple couple;
        couple.one.brain.invite();
        for (int i = 0; i < 600 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
        couple.one.world.neighbours.clear();
        couple.one.pass(1);
        CHECK(!couple.one.brain.duo() && !couple.one.brain.mate());
        couple.one.pass(60);
        CHECK(std::fabs(couple.one.brain.x() - couple.one.world.home) < 31);
    }
    // Ils se proposent quelque chose au même instant : un seul l'emporte, et ils jouent quand même.
    {
        Couple couple;
        couple.one.brain.invite(), couple.two.brain.invite();
        for (int i = 0; i < 600 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
        couple.pass(0.5f);
        CHECK(couple.one.brain.duo() && couple.one.brain.duo() == couple.two.brain.duo() && couple.one.brain.leads() != couple.two.brain.leads());
    }
    // L'un est triste : l'autre vient le consoler.
    {
        Memory blue;
        blue.spirits = -0.9f;
        Couple couple({}, blue);
        for (int i = 0; i < 12 && !couple.played.count(Duo::Console); ++i) couple.one.brain.invite(Family::Kind), couple.pass(20);
        CHECK(couple.played.count(Duo::Console));
    }
    // La courte échelle : le premier part des mains de l'autre et arrive en haut.
    {
        Couple couple;
        for (Life* life : {&couple.one, &couple.two}) life->world.ledges = {{1, 1200, 1700, 420, 1200, 1700, false, false, 0}};
        for (int i = 0; i < 40 && !couple.played.count(Duo::Boost); ++i) couple.one.brain.invite(Family::Silly), couple.pass(12);
        CHECK(couple.played.count(Duo::Boost));
        CHECK(couple.one.brain.height() == 420 || couple.one.did(Act::Leap));
    }
    // L'un des deux est en haut d'une fenêtre : il descend d'abord.
    for (const bool caller : {true, false}) {
        Couple couple;
        for (Life* life : {&couple.one, &couple.two}) life->world.ledges = {{1, 1100, 1500, 420, 1100, 1500, true, true, 0}};
        Life& up = caller ? couple.one : couple.two;
        up.brain.ask(Ask::Climb);
        for (int i = 0; i < 1500 && up.brain.height() < 400; ++i) couple.step(0.04f);
        CHECK(up.brain.height() > 400);
        couple.pass(4);
        couple.one.brain.invite();
        for (int i = 0; i < 700 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
        CHECK(couple.one.brain.duo() && couple.two.brain.duo());
    }
    // On travaille, et ils font comme nous : ils jouent quand même ensemble, et viennent quand on les appelle.
    for (const App app : {App::None, App::Code, App::Write, App::Draw}) {
        Couple couple;
        for (Life* life : {&couple.one, &couple.two}) life->world.app = app, life->world.minute = 27, life->world.celsius = -8;
        couple.pass(7200, true, 0.05f);
        int times = 0, came = 0;
        for (const auto& [duo, many] : couple.played) times += many;
        for (int i = 0; i < 20; ++i) {
            couple.pass(37 + 3.3f * float(i % 7), true, 0.05f);
            couple.one.brain.invite(Family::Play);
            for (int k = 0; k < 400 && !couple.one.brain.duo(); ++k) couple.step(0.05f);
            came += couple.one.brain.duo().has_value();
            couple.pass(25, true, 0.05f);
        }
        std::printf("à deux, application %d : %.1f fois par heure, %d invitations sur 20\n", int(app), times / 2.0, came);
        CHECK(times >= 14 && came >= 19);
    }
    // Deux jours de huit heures : ils deviennent meilleurs amis, et tout finit par se voir.
    Couple couple;
    for (Life* life : {&couple.one, &couple.two}) life->world.ledges = {{1, 300, 900, 420, 300, 900, true, true, 0}};
    const auto both = [&](auto&& change) { change(couple.one.world), change(couple.two.world); };
    int level[3] = {};
    for (int hour = 0; hour < 48; ++hour) {
        both([&](World& w) { w.minute = (8 + hour % 16) * 60, w.sky = hour % 7 == 3 ? Sky::Rain : Sky::Clear, w.celsius = hour % 5 == 2 ? 2.f : 18.f, w.music = hour % 9 == 4; });
        couple.pass(1200, hour % 6 != 5, 0.05f);
        ++level[couple.one.brain.memory().bondWith(2222)];
    }
    int total = 0;
    for (const auto& [duo, times] : couple.played) total += times;
    std::printf("à deux : %d activités en seize heures, %zu différentes, timides %d, copains %d, meilleurs amis %d ; ensemble %d, décalés %d\n", total, couple.played.size(), level[0], level[1], level[2], couple.together, couple.apart);
    for (int i = 0; i < kDuos; ++i) if (!couple.played.count(Duo(i)) && Duo(i) != Duo::Console) std::printf("  jamais vu : %d\n", i);
    CHECK(total > 60 && couple.played.size() >= 20 && level[1] > 0 && level[2] > 0 && couple.apart < couple.together / 50);
}

// Chaque activité à deux, coupée tôt puis tard, en attrapant l'un ou l'autre : personne ne reste figé, et chacun rentre chez lui.
static void cutTests() {
    std::map<Duo, int> cuts;
    for (int n = 0; n < 900 && cuts.size() < std::size_t(kDuos); ++n) {
        const bool blue = n % 6 == 5;
        Memory sad = friends(1111, 50);
        if (blue) sad.spirits = -0.9f;
        Couple couple(friends(2222, 50), sad, 1000 + unsigned(n) * 7);
        for (Life* life : {&couple.one, &couple.two}) {
            life->world.ledges = {{1, 1200, 1800, 420, 1200, 1800, true, true, 0}};
            life->world.sky = n % 4 == 1 ? Sky::Rain : Sky::Clear, life->world.celsius = n % 4 == 2 ? 2.f : 18.f, life->world.minute = n % 4 == 3 ? 23 * 60 : 600;
        }
        couple.step(0.04f);
        couple.one.brain.invite(Family(n % int(Family::Count)));
        for (int i = 0; i < 700 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
        const auto what = couple.one.brain.duo();
        if (!what || cuts[*what] >= 1) { if (what && cuts[*what] == 0) cuts.erase(*what); continue; }
        ++cuts[*what];
        for (const bool late : {false, true}) {
            Life &cut = late ? couple.one : couple.two, &left = late ? couple.two : couple.one;
            if (late) {
                // On recommence, n'importe laquelle de la même famille, et on coupe l'autre, plus tard.
                couple.one.brain.invite(pairOf(*what).family);
                for (int i = 0; i < 900 && !couple.one.brain.duo(); ++i) couple.step(0.04f);
                if (!couple.one.brain.duo()) continue;
            }
            couple.pass(pairOf(*what).seconds * (late ? 0.7f : 0.2f));
            if (!left.brain.duo()) continue;
            cut.brain.press(cut.brain.x(), -40), cut.brain.move(cut.brain.x() + 30, -160), couple.pass(0.5f);
            CHECK(!left.brain.duo() && !left.brain.mate() && !cut.brain.duo() && !cut.brain.mate());
            cut.brain.release();
            couple.pass(25);
            for (Life* life : {&couple.one, &couple.two}) CHECK(life->brain.mate() || life->brain.height() > 0 || std::fabs(life->brain.x() - life->world.home) < 800);
        }
    }
    if (cuts.size() != std::size_t(kDuos)) std::printf("coupées : %zu sur %d\n", cuts.size(), kDuos);
    CHECK(cuts.size() == std::size_t(kDuos));
}

// Une semaine d'affilée tout seul, à l'ordinateur huit heures par jour : toujours quelque chose de nouveau, jamais bloqué.
static void weekTests() {
    Life life(Nature::Lively, {}, 77);
    life.world.ledges = {{1, 300, 900, 420, 300, 900, true, true, 0}};
    std::set<int> seen;
    Act last = Act::Sit;
    float same = 0, longest = 0;
    int changes = 0;
    for (int day = 0; day < 7; ++day) {
        life.world.day = 4 + day;
        for (int hour = 9; hour < 17; ++hour) {
            life.world.minute = hour * 60, life.world.music = hour == 15, life.world.sky = day == 3 ? Sky::Rain : Sky::Clear;
            for (float t = 0; t < 3600; t += 0.1f) {
                life.world.idle = 0, life.step(0.1f);
                const Act act = life.brain.act();
                if (act != last) last = act, same = 0, ++changes;
                else longest = std::max(longest, same += 0.1f);
                seen.insert(int(act) * 100 + (life.brain.habit() ? int(*life.brain.habit()) : 0));
            }
        }
    }
    std::printf("une semaine seul : %d changements, %zu choses différentes, jamais plus de %.0f s la même\n", changes, seen.size(), double(longest));
    CHECK(seen.size() > 50 && longest < 400);
}

// Des souvenirs et des descriptions abîmés au hasard : il les lit sans tomber, et ce qu'il garde reste raisonnable.
static void oddTests() {
    std::uint32_t n = 9;
    const auto roll = [&] { return (n = n * 1664525 + 1013904223) >> 12; };
    Memory full = friends(77, 20);
    full.friendship = 60, full.stars = 44, full.pet = Species::Fox, full.adopted = 3;
    const std::string memory = full.write(), look = "skin=fbdcc4;eyes=big,3f7fbf;hair=spiky,3f3566;hat=band,e5243b;top=jersey,3a4a8a,ffffff;pattern=sash;number=10;photo=0.4,0.5,0.6,0.5";
    for (int i = 0; i < 20000; ++i) {
        std::string a = memory, b = look;
        for (std::string* text : {&a, &b})
            for (int k = 0; k < 1 + int(roll() % 5); ++k) {
                if (text->empty()) break;
                const std::size_t at = roll() % text->size();
                if (roll() % 3 == 0) text->erase(at, 1 + roll() % 6);
                else if (roll() % 2) (*text)[at] = char(roll() % 256);
                else text->insert(at, std::string(1 + roll() % 12, char('0' + roll() % 10)));
            }
        const Memory read = Memory::read(a);
        CHECK(read.stars >= 0 && read.pals.size() <= 12 && read.outfit <= kOutfits && std::isfinite(read.friendship) && read.level() >= 1 && read.level() <= kLevels);
        CHECK(Memory::read(read.write()).write() == read.write());
        Look::parse(b);
    }
}

// Ce qu'ouvrent les cadeaux reçus : rien avant, tout après, et jamais avec des étoiles.
static void giftTests() {
    Memory rich;
    rich.stars = 1000, rich.pet = Species::Cat, rich.adopted = 0xFFF;
    Life life(Nature::Lively, rich);
    CHECK(!life.brain.mayWear(Slot::Coat, kWrapped) && !life.brain.unlocked(Ask::Jig));
    for (int number = kAlbumOutfits + 1; number <= kOutfits; ++number) {
        life.brain.wearOutfit(number);
        CHECK(life.brain.memory().outfit == 0);
    }
    life.brain.ask(Ask::Jig), life.pass(1), life.brain.ask(Ask::Unwrap), life.pass(1);
    CHECK(!life.did(Act::Jig) && life.brain.habit() != Habit::Surprise);
    const int needed[] = {1, 5, 10};
    for (int i = 0; i < 3; ++i) {
        life.world.gifts = needed[i] - 1, life.pass(0.1f), life.brain.wearOutfit(kAlbumOutfits + 1 + i);
        CHECK(life.brain.memory().outfit == 0);
        life.world.gifts = needed[i], life.pass(0.1f), life.brain.wearOutfit(kAlbumOutfits + 1 + i);
        CHECK(life.brain.memory().outfit == kAlbumOutfits + 1 + i && life.brain.wear().hat);
    }
    life.pass(6);
    life.brain.ask(Ask::Unwrap), life.pass(1);
    CHECK(life.brain.habit() == Habit::Surprise);
    life.pass(12);
    life.world.gifts = 20, life.pass(0.1f);
    CHECK(life.brain.mayWear(Slot::Coat, kWrapped) && life.brain.unlocked(Ask::Jig));
    life.brain.ask(Ask::Jig), life.pass(1);
    CHECK(life.did(Act::Jig));
    for (int i = 0; i < kThanks; ++i) CHECK(thanks(i).gifts > (i ? thanks(i - 1).gifts : 0) && *thanks(i).fr && *thanks(i).en);
    std::uint32_t luck = 5;
    for (int i = 0; i < 3000; ++i) CHECK(surprising(luck, 1000).of(Slot::Coat) != kWrapped);

    // La boîte, à chaque instant.
    Raster raster;
    raster.resize(200, 200);
    const Look who = Look::parse("skin=f3c9a5;hat=crown,ffd23f");
    for (const Box stage : {Box::Falling, Box::Waiting, Box::Opening, Box::Open})
        for (float t = 0; t < 3; t += 0.11f)
            for (const Look* one : {&who, static_cast<const Look*>(nullptr)}) {
                Pen pen(raster, {0.6f, 0, 0, 0.6f, 100, 160});
                drawBox(pen, one, stage, t, t);
            }
}

int main() {
    duoTests();
    cutTests();
    weekTests();
    oddTests();
    giftTests();
    habitTests();
    windowTests(), likeYouTests(), missionTests(), critterTests(), beatTests();
    musicTests();
    homeTests();
    smoothTests();
    memoryTests(), moodTests(), awayTests(), bedTests(), napTests(), talkTests(), danceTests(), danceRoomTests(), faceTests(), putTests(), blanketTests(), physicsTests(), snackTests(), friendshipTests(), worldTests(), chosenTests(), lifeTests(), wordTests(), lookTests();
    if (failures) std::printf("%d échec(s)\n", failures);
    else std::printf("moteur : tout va bien\n");
    return failures ? 1 : 0;
}
