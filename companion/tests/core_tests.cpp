// Petits tests sans dépendance : chaque CHECK raté est affiché et fait échouer le programme.
#include <cstdio>
#include <initializer_list>
#include <string>

#include "../src/core/behavior.h"
#include "../src/core/caress.h"
#include "../src/core/manifest.h"
#include "../src/core/payload.h"
#include "../src/core/placement.h"

using namespace core;

static int failures = 0;
#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            std::printf("%s:%d: %s\n", __FILE__, __LINE__, #condition);        \
            ++failures;                                                        \
        }                                                                      \
    } while (0)

static Bytes bytes(const std::string& s) { return {reinterpret_cast<const std::uint8_t*>(s.data()), s.size()}; }
static std::string u32(std::uint32_t v) {
    return {char(v), char(v >> 8), char(v >> 16), char(v >> 24)};
}
static std::string entry(const std::string& name, const std::string& data) {
    return std::string{char(name.size()), char(name.size() >> 8)} + u32(data.size()) + name + data;
}
static std::string file(const std::string& entries) {
    return "MZ..." + entries + u32(entries.size()) + u32(crc32(bytes(entries))) + "GRIBOUI1";
}

static void payloadTests() {
    CHECK(crc32(bytes("123456789")) == 0xCBF43926u);

    const std::string good = file(entry("manifest", "abc") + entry("vide", ""));
    const auto p = Payload::parse(bytes(good));
    CHECK(p.has_value());
    CHECK(p && p->find("manifest") && p->find("manifest")->size() == 3);
    CHECK(p && p->find("vide") && p->find("vide")->empty());
    CHECK(p && !p->find("absent"));

    CHECK(!Payload::parse({}));
    CHECK(!Payload::parse(bytes("MZ : un .exe sans compagnon, assez long")));
    std::string damaged = good;
    damaged[12] ^= 1;
    CHECK(!Payload::parse(bytes(damaged)));
    // Un téléchargement coupé, à n'importe quel endroit, ne doit jamais être accepté.
    for (std::size_t n = 0; n < good.size(); ++n) CHECK(!Payload::parse(bytes(good.substr(0, n))));
    // Des longueurs mensongères, avec un crc valide.
    CHECK(!Payload::parse(bytes(file(std::string("\xff\xff", 2) + u32(0xFFFFFFFF) + "a"))));
    CHECK(!Payload::parse(bytes(file(entry("a", "b") + "xyz"))));
    const std::string huge = "MZ" + u32(0xFFFFFFF0) + u32(0) + "GRIBOUI1";
    CHECK(!Payload::parse(bytes(huge)));
}

static const std::string kManifest =
    "id=pet-1\nname=Zoé, la reine\ncell=140,150,2\nsleep=300000,30000\n"
    "anim=hello,24,6,24,0,0,280,300\nanim=idle,24,6,12,0,0,280,300\nanim=blink,24,6,12,0,0,280,300\n"
    "anim=look,36,6,12,0,0,280,300\nanim=annoyed,36,6,24,0,0,280,300\nanim=sulk,48,6,16,0,0,280,300\n"
    "anim=doze,24,6,12,0,0,280,300\nanim=sleep,36,6,12,0,0,280,300\nanim=wake,24,6,24,0,0,280,300\n"
    "anim=happy,40,6,16,0,0,280,300\nanim=held,12,6,12,0,0,280,300\nanim=bye,36,6,24,0,0,280,300\n"
    "panel=menu,240,180\nbutton=bye,10,20,200,60\nplus-tard=1\n";

static void manifestTests() {
    const auto m = Manifest::parse(kManifest);
    CHECK(m.has_value());
    if (!m) return;
    CHECK(m->name == "Zoé, la reine");
    CHECK(m->anim("bye") && m->anim("bye")->durationMs() == 1500);
    CHECK(m->panel("menu") && m->panel("menu")->buttons.at(0).rect.contains(10, 20));
    CHECK(!m->panel("menu")->buttons.at(0).rect.contains(210, 20));

    CHECK(!Manifest::parse(""));
    CHECK(!Manifest::parse("id=..\\..\\Run\nname=x\ncell=1,1,1\nsleep=1,1\n"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,1,1\nsleep=1,1\nanim=idle,0,1,1,0,0,1,1\n"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,1,1\nsleep=1,1\nanim=idle,1,1,0,0,0,1,1\n"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,abc,1\nsleep=1,1\n"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,99999999999,1\nsleep=1,1\n"));
    CHECK(!Manifest::parse("button=bye,1,1,1,1\n"));
}

static void behaviorTests() {
    const auto m = Manifest::parse(kManifest);
    if (!m) return;
    using S = Behavior::State;
    auto run = [&](Behavior& b, std::int64_t& now, std::int64_t ms) {
        for (const std::int64_t end = now + ms; now < end; now += 20) {
            b.update(now);
            const Anim* a = m->anim(b.anim());
            CHECK(a && b.frame() >= 0 && b.frame() < a->frames);
        }
    };
    {
        std::int64_t now = 5000;
        Behavior b(*m, now);
        CHECK(b.state() == S::Hello);
        run(b, now, 1100);
        CHECK(b.state() == S::Idle);
        b.click(now);
        CHECK(b.state() == S::Annoyed);
        run(b, now, 1600);
        CHECK(b.state() == S::Idle);
    }
    {   // Cinq minutes sans le toucher : il dort 30 secondes, puis recommence cinq minutes plus tard.
        std::int64_t now = 0;
        Behavior b(*m, now);
        run(b, now, 299'000);
        CHECK(b.state() == S::Idle);
        run(b, now, 9'000);
        CHECK(b.state() == S::Sleep);
        run(b, now, 24'000);
        CHECK(b.state() == S::Sleep);
        run(b, now, 12'000);
        CHECK(b.state() == S::Idle);
        run(b, now, 280'000);
        CHECK(b.state() == S::Idle);
        run(b, now, 30'000);
        CHECK(b.state() == S::Sleep);
        b.click(now);
        CHECK(b.state() == S::Annoyed);
    }
    {   // Trois clics rapides : il boude, et cliquer encore ne relance pas l'animation.
        std::int64_t now = 0;
        Behavior b(*m, now);
        b.click(now), b.click(now + 200);
        CHECK(b.state() == S::Annoyed);
        b.click(now + 400);
        CHECK(b.state() == S::Sulk);
        now = 400;
        for (int i = 0; i < 40 && b.state() == S::Sulk; ++i) {
            run(b, now, 100);
            b.click(now);
        }
        CHECK(now >= 3400 && now <= 3600);
    }
    {   // Pendant l'au revoir, plus rien ne l'arrête.
        std::int64_t now = 0;
        Behavior b(*m, now);
        b.leave(now);
        b.click(now), b.grab(now), b.release(now), b.leave(now + 1000);
        CHECK(b.state() == S::Bye);
        run(b, now, 1600);
        CHECK(b.state() == S::Gone);
    }
    {   // Une caresse le console, mais ne réveille pas un dormeur.
        std::int64_t now = 0;
        Behavior b(*m, now);
        run(b, now, 1100);
        b.click(now), b.click(now), b.click(now);
        CHECK(b.state() == S::Sulk);
        b.caress(now);
        CHECK(b.state() == S::Happy);
        run(b, now, 2600);
        CHECK(b.state() == S::Idle);
        run(b, now, 310'000);
        CHECK(b.state() == S::Sleep);
        b.caress(now);
        CHECK(b.state() == S::Sleep);
        CHECK(b.greet(now) && b.state() == S::Hello);
        CHECK(!b.greet(now));
        b.leave(now);
        CHECK(!b.greet(now) && b.state() == S::Bye);
    }
    {   // Porté, il reste porté, puis se rassoit.
        std::int64_t now = 0;
        Behavior b(*m, now);
        b.grab(now);
        run(b, now, 400'000);
        CHECK(b.state() == S::Held);
        b.release(now);
        run(b, now, 1000);
        CHECK(b.state() == S::Idle);
    }
    {   // L'ordinateur sort de deux jours de veille.
        Behavior b(*m, 0);
        b.update(172'800'000);
        b.update(172'800'020);
        CHECK(b.state() == S::Idle);
    }
}

static void caressTests() {
    auto strokes = [](std::initializer_list<int> xs, std::int64_t stepMs) {
        Caress c;
        std::int64_t now = 0;
        int count = 0;
        for (const int x : xs) count += c.move(x, now += stepMs);
        return count;
    };
    CHECK(strokes({40, 60, 80, 60, 40, 60, 80, 60, 40}, 40) == 1);
    CHECK(strokes({0, 20, 40, 60, 80, 100, 120, 140}, 20) == 0);     // traverse seulement
    CHECK(strokes({40, 44, 40, 44, 40, 44, 40, 44, 40, 44}, 20) == 0);  // une main qui tremble
    CHECK(strokes({40, 80, 40, 80, 40, 80}, 600) == 0);              // trop lent pour une caresse
}

static void placementTests() {
    const Span screen{0, 1920};
    CHECK(placeX(screen, 140, 10, {}) == 1770);
    CHECK(placeX(screen, 140, 10, {{1770, 1910}}) == 1630);
    CHECK(placeX(screen, 140, 10, {{1630, 1770}, {1770, 1910}}) == 1490);
    CHECK(placeX(screen, 140, 10, {{100, 240}}) == 1770);
    CHECK(placeX(screen, 140, 99999, {}) == 0);
    CHECK(placeX({0, 100}, 140, 0, {}) == 0);
    CHECK(placeX({-1920, 0}, 140, 10, {}) == -150);
}

int main() {
    payloadTests();
    manifestTests();
    behaviorTests();
    caressTests();
    placementTests();
    std::printf(failures ? "%d vérification(s) ratée(s)\n" : "Tous les tests passent\n", failures);
    return failures ? 1 : 0;
}
