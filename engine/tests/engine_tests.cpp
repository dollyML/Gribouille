// Petits tests sans dépendance : chaque CHECK raté est affiché et fait échouer le programme.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <string>

#include "../brain.h"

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

    Life night;
    night.pass(1000, false);
    CHECK(night.brain.act() == Act::Bed && night.brain.pose().blanket > 0.9f);
    night.pass(600, false);
    CHECK(night.brain.act() == Act::Bed);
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
    CHECK(hatOn(5, 10, 14, 12, Sky::Rain).top.is("raincoat"));
    CHECK(hatOn(12, 31, 23, 1000, Sky::Unknown).hat.is("party"));
    CHECK(hatOn(12, 20, 14, 1000, Sky::Unknown).hat.is("santa"));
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
        Life life(nature);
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
            if (i % 3 == 0) life.brain.ask(Ask(i % 16));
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

int main() {
    musicTests();
    homeTests();
    smoothTests();
    memoryTests(), moodTests(), awayTests(), napTests(), blanketTests(), physicsTests(), snackTests(), friendshipTests(), worldTests(), lifeTests(), wordTests(), lookTests();
    if (failures) std::printf("%d échec(s)\n", failures);
    else std::printf("moteur : tout va bien\n");
    return failures ? 1 : 0;
}
