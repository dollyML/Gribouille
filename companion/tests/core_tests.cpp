// Petits tests sans dépendance : chaque CHECK raté est affiché et fait échouer le programme.
#include <cmath>
#include <cstdio>
#include <string>

#include "../src/core/manifest.h"
#include "../src/core/outfit.h"
#include "../src/core/chores.h"
#include "../src/core/days.h"
#include "../src/core/files.h"
#include "../src/core/gift.h"
#include "../src/core/payload.h"
#include "../src/core/placement.h"
#include "../src/core/senses.h"
#include "../src/core/tiles.h"
#include "../src/core/weather.h"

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

static void manifestTests() {
    const auto m = Manifest::parse("version=2\nid=pet-1\nname=Zoé = la reine\nlang=en\nnature=drama\nplus-tard=1\nbizarre\nlook=skin=fbdcc4;hair=bun,3f3566");
    CHECK(m.has_value());
    if (!m) return;
    CHECK(m->id == "pet-1" && m->name == "Zoé = la reine" && !m->french && m->nature == "drama");
    CHECK(m->look == "skin=fbdcc4;hair=bun,3f3566");

    CHECK(!Manifest::parse(""));
    CHECK(!Manifest::parse("version=2\nid=..\\..\\Run\nname=x\nlook=a"));
    CHECK(!Manifest::parse("version=2\nid=a\nname=x"));
    CHECK(!Manifest::parse("id=a\nname=x\ncell=1,1,1\nsleep=1,1\n"));  // un fichier de la première génération
    CHECK(Manifest::firstGeneration("id=a\nname=x\ncell=1,1,1\nsleep=1,1\n"));
    CHECK(!Manifest::firstGeneration("") && !Manifest::firstGeneration("version=2\nid=a\nname=x\nlook=a"));
}

static void outfitTests() {
    const std::string look = "skin=fbdcc4;eyes=star,3f8ae0;hat=band,e5243b;ears=hoop,ffd23e;top=jersey,3f8ae0,ffffff;number=7;photo=0100,0200,0300,0400";
    CHECK(outfitOf(look) == "hat=band,e5243b;top=jersey,3f8ae0,ffffff;number=7");
    CHECK(outfitOf("top=tee,3f8ae0;hat=band,e5243b") == "hat=band,e5243b;top=tee,3f8ae0");
    CHECK(outfitOf("skin=fbdcc4") == "" && outfitOf("") == "" && outfitOf("hat=") == "" && outfitOf("hat=a\"b") == "");
    // Il garde son corps, son visage et sa photo ; l'ancienne tenue s'en va toute entière.
    CHECK(wearing(look, "top=dress,ff9db5") == "skin=fbdcc4;eyes=star,3f8ae0;ears=hoop,ffd23e;photo=0100,0200,0300,0400;top=dress,ff9db5");
    CHECK(wearing(look, "skin=000000;hat=cap,ffffff") == "skin=fbdcc4;eyes=star,3f8ae0;ears=hoop,ffd23e;photo=0100,0200,0300,0400;hat=cap,ffffff");

    auto kept = readOutfits("hat=cap,ffffff\r\n\nn'importe quoi\ntop=tee,3f8ae0\nhat=cap,ffffff\n");
    CHECK(kept.size() == 2 && kept[0] == "hat=cap,ffffff");
    keepOutfit(kept, "top=tee,3f8ae0");
    CHECK(kept.size() == 2 && kept[0] == "top=tee,3f8ae0" && readOutfits(writeOutfits(kept)) == kept);
    for (int i = 0; i < 99; ++i) keepOutfit(kept, "number=" + std::to_string(i));
    keepOutfit(kept, "");
    CHECK(kept.size() == kOutfits && kept[0] == "number=98");

    // Changer de tenue réécrit son fichier, sans toucher à sa photo.
    const std::string before = file(entry("manifest", "version=2\nid=a\nlook=hat=cap,ffffff\nname=Zoé") + entry("photo", std::string("\0png", 4)));
    const auto payload = Payload::parse(bytes(before));
    CHECK(payload);
    if (!payload) return;
    const auto after = payload->with("manifest", Manifest::dressed("version=2\nid=a\nlook=hat=cap,ffffff\nname=Zoé", "top=tee"));
    const auto again = Payload::parse(after);
    CHECK(again && again->find("photo") && again->find("photo")->size() == 4);
    if (!again) return;
    const Bytes text = *again->find("manifest");
    const auto m = Manifest::parse({reinterpret_cast<const char*>(text.data()), text.size()});
    CHECK(m && m->look == "top=tee" && m->name == "Zoé" && m->id == "a");
}

static void weatherTests() {
    CHECK(cityPath("Trois-Rivières &x=1", true) == "/v1/search?count=1&format=json&language=fr&name=Trois-Rivi%C3%A8res%20%26x%3D1");
    const auto city = readCity(R"({"results":[{"id":6077243,"name":"Montr\u00e9al","latitude":45.50884,"longitude":-73.58781,"elevation":216.0,"country_code":"CA","timezone":"America/Toronto","country":"Canada"}],"generationtime_ms":0.5})");
    CHECK(city && city->name == "Montréal" && city->country == "Canada" && city->latitude == "45.51" && city->longitude == "-73.59");
    CHECK(!readCity(R"({"generationtime_ms":0.3})"));
    CHECK(!readCity("") && !readCity("<html>") && !readCity(R"({"results":[{"name":"x","latitude":999,"longitude":0}]})"));

    const auto weather = [](const char* code) {
        return readWeather(std::string(R"({"latitude":45.5,"current_units":{"temperature_2m":"°C","weather_code":"wmo code"},"current":{"time":"2027-01-01T02:00","temperature_2m":-5.3,"weather_code":)") + code + "}}");
    };
    CHECK(weather("0") && weather("0")->sky == Sky::Clear && weather("0")->celsius < -5.2f && weather("0")->celsius > -5.4f);
    CHECK(weather("3")->sky == Sky::Cloudy && weather("61")->sky == Sky::Rain && weather("75")->sky == Sky::Snow && weather("95")->sky == Sky::Rain);
    CHECK(!weather("null") && !readWeather("") && !readWeather(R"({"error":true,"reason":"x"})"));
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

static void bubbleTests() {
    const Box area{0, 0, 1920, 1008};
    const auto inside = [&](const Spot& s, int w, int h, int tail) {
        const int width = w + (s.side == Side::Above ? 0 : tail), height = h + (s.side == Side::Above ? tail : 0);
        return s.x >= area.left && s.y >= area.top && s.x + width <= area.right && s.y + height <= area.bottom;
    };
    // Sur la barre des tâches, la bulle est au-dessus de sa tête, et sa pointe aussi.
    Spot s = placeBubble(area, {1000, 880, 940, 940, 1060}, 400, 480, 18, 0);
    CHECK(s.side == Side::Above && s.x == 800 && s.y == 880 - 498 && s.tail == 200);
    // Près du bord, elle reste dans l'écran, et sa pointe le suit.
    s = placeBubble(area, {1860, 880, 940, 1800, 1915}, 400, 480, 18, 0);
    CHECK(s.side == Side::Above && s.x == 1520 && s.tail == 340);
    // Assis tout en haut d'une fenêtre : elle se range à côté, et ne le cache jamais.
    for (const int x : {70, 300, 960, 1400, 1700, 1850})
        for (const int top : {40, 200, 400, 497}) {
            const Him him{x, top, top + 60, x - 90, x + 50};
            s = placeBubble(area, him, 400, 480, 18, 0);
            CHECK(s.side != Side::Above && inside(s, 400, 480, 18));
            CHECK(s.side == Side::Right ? s.x >= him.right : s.x + 418 <= him.left);
            CHECK(s.y + s.tail == him.face);
        }
    // Il y a de la place des deux côtés : elle évite celui de son animal.
    CHECK(placeBubble(area, {960, 200, 260, 870, 1010}, 400, 480, 18, 0).side == Side::Right);
    CHECK(placeBubble(area, {960, 200, 260, 910, 1050}, 400, 480, 18, 0).side == Side::Left);
    // Une petite page se range du même côté que la plus grande : le menu ne saute pas d'une page à l'autre.
    CHECK(placeBubble(area, {960, 400, 460, 910, 1010}, 400, 200, 18, 480).side == Side::Right);
    CHECK(placeBubble(area, {960, 400, 460, 910, 1010}, 400, 200, 18, 0).side == Side::Above);
    // Aucun côté n'est assez large : elle reste en haut de l'écran.
    s = placeBubble({0, 0, 500, 1008}, {250, 200, 260, 200, 300}, 400, 480, 18, 0);
    CHECK(s.side == Side::Above && s.y == 0 && s.x == 50);
    // Un écran à gauche du principal.
    s = placeBubble({-1920, -200, 0, 880}, {-960, 0, 60, -1010, -910}, 400, 480, 18, 0);
    CHECK(s.side == Side::Right && s.x == -910 && s.y >= -200);
}

static void edgeTests() {
    const Box screen{0, 0, 1920, 1080};
    const int ground = 1032;
    const auto edges = [&](const std::vector<Pane>& panes) { return edgesOf(panes, screen, ground, 1); };
    // Une fenêtre seule, qui touche la barre : il peut l'escalader, et s'asseoir partout sauf devant ses boutons.
    auto e = edges({{1, {400, 300, 1200, 1020}, true}});
    CHECK(e.size() == 1 && e[0].left == 400 && e[0].right == 1050 && e[0].top == 300 && e[0].from == 400 && e[0].to == 1200 && e[0].climbable && e[0].climbRight && e[0].bottom == ground);
    // Elle flotte au milieu de l'écran : il sautera pour en attraper le bas.
    e = edges({{1, {400, 300, 1200, 700}, true}});
    CHECK(e.size() == 1 && e[0].climbable && e[0].climbRight && e[0].bottom == 700 && !e[0].roof);
    // Trop haute pour s'asseoir dessus, elle se laisse escalader. Deux fenêtres côte à côte : il passe entre les deux.
    e = edges({{1, {0, 0, 960, 1032}, true}, {2, {960, 0, 1920, 1032}, true}});
    CHECK(e.size() == 1 && e[0].id == 1 && e[0].roof && !e[0].climbable && e[0].climbRight && e[0].left == e[0].right && e[0].top == 95);
    // Plein écran, trop haute, trop petite, ou cachée derrière une autre.
    CHECK(edges({{1, {0, 0, 1920, 1032}, true}}).empty() && edges({{1, {400, 300, 600, 700}, true}}).empty());
    CHECK(edges({{2, {0, 0, 1920, 1032}, false}, {1, {400, 300, 1200, 700}, true}}).empty());
    // Une autre passe devant : il reste deux morceaux, et le côté gauche se voit toujours.
    e = edges({{2, {600, 200, 800, 500}, false}, {1, {400, 300, 1200, 1030}, true}});
    CHECK(e.size() == 2 && e[0].left == 400 && e[0].right == 600 && e[0].climbable && e[1].left == 800 && e[1].right == 1050 && !e[1].climbable && !e[0].climbRight && e[1].climbRight);
    e = edges({{2, {300, 500, 500, 900}, false}, {1, {400, 300, 1200, 1030}, true}});
    CHECK(e.size() == 1 && !e[0].climbable && e[0].climbRight);
    // Celle de derrière ne cache rien, et une fenêtre à moitié sortie de l'écran se coupe au bord.
    e = edges({{1, {-300, 300, 700, 1030}, true}, {2, {0, 200, 1920, 900}, false}});
    CHECK(e.size() == 1 && e[0].left == 0 && e[0].from == -300 && !e[0].climbable);
    // Tout grandit avec l'écran.
    CHECK(edgesOf({{1, {400, 300, 1200, 1030}, true}}, screen, ground, 1.5f).at(0).right == 975);
}

static void programTests() {
    CHECK(programOf("C:\\Users\\x\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe") == Program::Code && programOf("VLC.EXE") == Program::Film);
    CHECK(programOf("D:\\SteamLibrary\\steamapps\\common\\Hades II\\Ship\\Hades2.exe") == Program::Game && programOf("ms-teams.exe") == Program::Call);
    CHECK(programOf("C:\\Program Files\\Blender Foundation\\Blender 4.5\\blender.exe") == Program::Draw && programOf("WINWORD.EXE") == Program::Write);
    CHECK(programOf("chrome.exe") == Program::Browser && programOf("explorer.exe") == Program::Other && programOf("") == Program::Other && programOf("\\") == Program::Other);
}

static void bellTests() {
    const auto listen = [](double ringFor, double pause, double seconds, bool quiet = false) {
        Bell bell;
        double first = -1;
        for (double t = 0; t < seconds; t += 0.25) {
            bell.hear(t, std::fmod(t, ringFor + pause) < ringFor, quiet);
            if (bell.ringing() && first < 0) first = t;
        }
        return first;
    };
    CHECK(listen(1, 1, 20) > 1 && listen(1, 1, 20) < 5 && listen(2, 3, 20) > 0 && listen(0.5, 1, 20) > 0);  // des sonneries
    CHECK(listen(0.5, 8, 60) < 0 && listen(1, 15, 60) < 0);                                              // des messages qui arrivent
    CHECK(listen(1, 1, 20, true) < 0);                                                                   // on parle déjà
    Bell bell;
    for (double t = 0; t < 5; t += 0.25) bell.hear(t, true, false);
    CHECK(bell.ringing());
    for (double t = 5; t < 9; t += 0.25) bell.hear(t, false, false);
    CHECK(!bell.ringing());
}

static void giftTests() {
    const std::string manifest = "version=2\nid=abc\nname=Kiro\nlang=fr\nlook=skin=f3c9a5;hat=crown,ffd23f;top=suit,3a4a8a";
    const std::string plain = file(entry("manifest", manifest) + entry("photo", "png"));
    const auto payload = Payload::parse(bytes(plain));
    CHECK(payload && !Gift::of(payload));
    Gift gift{false, "00ff", "Kiro\n\x01 le grand", 3, ""};
    const auto made = payload->with("gift", gift.write());
    const auto opened = Payload::parse(made);
    const auto got = Gift::of(opened);
    CHECK(got && !got->outfit && got->from == "00ff" && got->giver == "Kiro le grand" && got->words == 3);
    CHECK(Manifest::of(opened) && Manifest::of(opened)->name == "Kiro" && opened->find("photo"));
    // Déballé, ce n'est plus un cadeau, et il parle une autre langue.
    const auto kept = opened->with("gift", "");
    CHECK(Payload::parse(kept) && !Gift::of(Payload::parse(kept)) && Manifest::of(Payload::parse(kept)));
    CHECK(!Manifest::parse(Manifest::with(manifest, "lang", "en"))->french && Manifest::parse(Manifest::with(manifest, "lang", "en"))->look == Manifest::parse(manifest)->look);

    // Une tenue n'emporte rien d'autre : ni visage, ni photo.
    const Gift dress{true, "00ff", "Kiro", 0, "hat=crown,ffd23f;top=suit,3a4a8a"};
    const auto box = Payload{}.with("gift", dress.write());
    CHECK(Gift::of(Payload::parse(box)) == dress && !Payload::parse(box)->find("manifest") && !Payload::parse(box)->find("photo"));
    // Ce qui n'est pas un vrai cadeau est refusé.
    for (const char* text : {"", "kind=pet", "kind=pet\nfrom=../..", "kind=outfit\nfrom=1", "kind=outfit\nfrom=1\nwear=skin=f3c9a5", "kind=autre\nfrom=1\nwear=hat=crown"}) CHECK(!Gift::of(Payload::parse(Payload{}.with("gift", text))));
    CHECK(!Gift::of(Payload::parse(Payload{}.with("gift", gift.write()))));  // un compagnon sans compagnon
    CHECK(Gift::of(Payload::parse(payload->with("gift", "kind=pet\nfrom=1\nwords=99")))->words == 0);
    CHECK(Gift::of(Payload::parse(payload->with("gift", "kind=pet\nfrom=1\ngiver=" + std::string(59, 'a') + "éé")))->giver == std::string(59, 'a'));
    for (int i = 0; i < kWords; ++i) CHECK(*wordsOf(i, true) && *wordsOf(i, false));

    // Un cadeau abîmé en route, à n'importe quel octet : refusé, sans rien casser.
    for (std::size_t i = 0; i < made.size(); ++i) {
        auto bad = made;
        bad[i] ^= 0x55;
        const auto odd = Payload::parse(bad);
        CHECK(!odd || !Gift::of(odd));
        const auto cut = Payload::parse({made.data(), i});
        CHECK(!cut);
    }

    // Le même cadeau ne compte qu'une fois ; un autre, oui.
    std::string seen;
    const std::string key = got->key(Manifest::of(opened)), other = dress.key(std::nullopt);
    CHECK(receive(seen, key) && !receive(seen, key) && receive(seen, other) && !receive(seen, key) && key != other);
    for (int i = 0; i < 2000; ++i) CHECK(receive(seen, std::to_string(10000000 + i)));
    CHECK(seen.size() < 3700 && !receive(seen, "10001999"));
}

static void choreTests() {
    const std::string web = "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe", edge = "C:\\Program Files (x86)\\Microsoft\\EdgeWebView\\msedgewebview2.exe";
    const std::string steam = "C:\\Program Files (x86)\\Steam\\steam.exe", helper = "C:\\Program Files (x86)\\Steam\\bin\\cef\\steamwebhelper.exe", game = "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Jeu\\jeu.exe";
    const std::string teams = "C:\\Program Files\\WindowsApps\\MSTeams\\ms-teams.exe", shell = "C:\\Windows\\explorer.exe", mine = "C:\\Gribouille\\Gribouille.exe";
    const std::vector<Running> list{
        {1, 0, "", 9000, 9000, 1}, {2, 0, shell, 800, 50, 2}, {3, 2, web, 300, 100, 10}, {4, 3, web, 500, 900, 11}, {5, 3, "c:\\program files\\google\\chrome\\application\\CHROME.EXE", 200, 10, 12},
        {6, 2, teams, 100, 5, 13}, {7, 6, edge, 400, 5, 14}, {8, 7, edge, 100, 5, 15}, {9, 2, steam, 50, 5, 16}, {10, 9, helper, 250, 5, 17}, {11, 9, game, 900, 5, 18}, {12, 2, mine, 5000, 5, 19},
        {13, 14, edge, 70, 5, 20}, {14, 2, "C:\\Jeune\\jeune.exe", 20, 5, 30}};  // 13 : son vrai parent est parti, et son numéro a resservi
    const std::vector<Running> before{{3, 2, web, 300, 90, 10}, {4, 3, web, 500, 400, 11}, {11, 9, game, 900, 0, 7}};
    const auto found = hogs(list, before, {"C:\\WINDOWS\\", "C:\\Gribouille\\"});
    CHECK(found.size() == 6);
    CHECK(found.size() == 6 && found[0].path == web && found[0].memory == 1000 && found[0].ids.size() == 3 && found[0].work == 510);
    CHECK(found.size() == 6 && found[1].path == game && found[1].memory == 900 && found[1].work == 0);
    CHECK(found.size() == 6 && found[2].path == teams && found[2].memory == 600 && found[3].path == steam && found[3].memory == 300);
    CHECK(found.size() == 6 && found[4].path == edge && found[5].memory == 20);
    CHECK(hogs({}, {}, {}).empty() && hogs({{7, 7, web, 1, 1, 1}}, {}, {}).size() == 1);

    const std::uint64_t mega = 1024 * 1024;
    CHECK(weight(450 * mega, true) == "450 Mo" && weight(450 * mega, false) == "450 MB" && weight(1843 * mega, true) == "1,8 Go" && weight(2048 * mega, false) == "2.0 GB" && weight(1010 * mega, true) == "1,0 Go" && weight(10, true) == "1 Ko");

    using Step = Bedtime::Step;
    Bedtime bed;
    CHECK(!bed.on() && bed.step(1000) == Step::Nothing);
    const auto run = [&](std::int64_t from, std::int64_t to) {
        std::string told;
        for (std::int64_t t = from; t <= to; t += 250)
            if (const Step step = bed.step(t); step != Step::Nothing) told += step == Step::Warn ? 'w' : 's';
        return told;
    };
    bed.set(0, 15 * 60000);
    CHECK(run(0, 14 * 60000 - 250).empty() && bed.on() && !bed.warning() && bed.left(0) == 15 * 60000);
    CHECK(run(14 * 60000, 15 * 60000 - 250) == "w" && bed.warning());
    CHECK(run(15 * 60000, 16 * 60000) == "s" && !bed.on());
    bed.set(0, 15 * 60000), run(0, 14 * 60000 + 30000), bed.cancel();
    CHECK(run(14 * 60000 + 30000, 20 * 60000).empty());
    bed.set(0, 15 * 60000), run(0, 14 * 60000 + 30000), bed.set(14 * 60000 + 30000, 15 * 60000);
    CHECK(!bed.warning() && run(14 * 60000 + 30000, 40 * 60000) == "ws");
    // L'ordinateur s'est endormi tout seul, et on le rallume le lendemain : il ne se rendort pas aussitôt.
    bed.set(0, 60 * 60000), run(0, 5 * 60000);
    CHECK(run(500 * 60000, 510 * 60000).empty() && !bed.on());
    // Une petite sieste au milieu ne change rien.
    bed.set(0, 60 * 60000), run(0, 5 * 60000);
    CHECK(run(20 * 60000, 61 * 60000) == "ws");
}

static void tileTests() {
    const auto apart = [](const std::vector<Box>& all, const Box& area) {
        for (std::size_t i = 0; i < all.size(); ++i) {
            const Box& a = all[i];
            if (a.left < area.left || a.top < area.top || a.right > area.right || a.bottom > area.bottom || a.right - a.left < 100 || a.bottom - a.top < 100) return false;
            for (std::size_t j = 0; j < i; ++j)
                if (a.left < all[j].right && all[j].left < a.right && a.top < all[j].bottom && all[j].top < a.bottom) return false;
        }
        return true;
    };
    for (const Box& area : {Box{0, 0, 1920, 1032}, Box{0, 0, 1367, 721}, Box{60, 0, 1080, 1920}, Box{-1920, 200, 0, 1200}})
        for (int count = 2; count <= 4; ++count) CHECK(int(places(area, count, 8).size()) == count && apart(places(area, count, 8), area));
    CHECK(places({0, 0, 1000, 800}, 1, 8).empty() && places({0, 0, 1000, 800}, 5, 8).empty());
    const auto two = places({0, 0, 1000, 800}, 2, 8), three = places({0, 0, 1000, 800}, 3, 8);
    CHECK(two[0].left == 8 && two[0].right == 496 && two[1].left == 504 && two[1].right == 992 && two[1].bottom == 792);
    const auto upright = places({0, 0, 800, 1000}, 2, 8);
    CHECK(upright[0].bottom == 496 && upright[1].top == 504 && upright[0].right == 792);
    // Chacune va à la place la plus proche, mais celle de devant garde la grande.
    const Box left{0, 0, 400, 400}, right{600, 0, 1000, 400}, low{600, 400, 1000, 800};
    CHECK((seats({right, left}, two) == std::vector<std::size_t>{1, 0}) && (seats({left, right}, two) == std::vector<std::size_t>{0, 1}));
    CHECK((seats({low, left, right}, three) == std::vector<std::size_t>{0, 2, 1}) || seats({low, left, right}, three)[0] == 0);
    CHECK((seats({left, low, right}, three) == std::vector<std::size_t>{0, 2, 1}));
    CHECK(seats({left}, two).empty() && seats({}, {}).empty());
    // Elle avance toujours, sans dépasser.
    Box last = left;
    for (int i = 0; i <= 30; ++i) {
        const Box now = glide(left, low, float(i) / 30);
        CHECK(now.left >= last.left && now.top >= last.top && now.left <= low.left && now.bottom <= low.bottom);
        last = now;
    }
    CHECK(last.left == low.left && last.bottom == low.bottom && glide(left, low, -1).right == left.right && glide(left, low, 9).right == low.right);
    const Box inside = keptInside({700, 500, 1300, 900}, {0, 0, 1000, 800}), huge = keptInside({-50, -50, 1400, 900}, {0, 0, 1000, 800});
    CHECK(inside.left == 400 && inside.top == 400 && inside.right == 1000 && huge.left == 0 && huge.top == 0 && huge.right == 1450);
}

static void dayTests() {
    Days days;
    CHECK(days.empty() && days.of(20270102).empty() && days.before(20270102) == 0);
    days.add(20270102, "C:\\a.exe", 60), days.add(20270102, "C:\\b.exe", 200), days.add(20270102, "C:\\a.exe", 30), days.add(20270102, "", 30), days.add(20270102, "C:\\c.exe", -5);
    CHECK(days.of(20270102).size() == 2 && days.of(20270102)[0].path == "C:\\b.exe" && days.of(20270102)[1].seconds == 90 && days.total(20270102) == 290);
    for (int day = 1; day <= 9; ++day) days.add(20261220 + day, "x", day);
    // Sept jours au plus, les plus récents.
    CHECK(days.total(20270102) == 290 && days.before(20270102) == 20261229 && days.of(20261223).empty() && days.total(20261224) == 4);
    const Days again = Days::read(days.write() + "pas une ligne\n1\tdeux\tz\n\n");
    CHECK(again.write() == days.write() && Days::read("").empty());
    days.add(20270102, "C:\\a.exe", 1000000);
    CHECK(days.of(20270102)[0].seconds == 86400);
    CHECK(lasted(20) == "< 1 min" && lasted(125) == "2 min" && lasted(7500) == "2 h 05" && lasted(7200) == "2 h" && lasted(4260) == "1 h 11");
}

static void fileTests() {
    CHECK(weight(900 * 1024, true) == "900 Ko" && weight(10, false) == "1 KB" && weight(252ull << 30, true) == "252 Go" && weight(3ull << 29, true) == "1,5 Go");
    CHECK(heapOf("Photo.JPG") == Heap::Images && heapOf("tp1.final.pdf") == Heap::Documents && heapOf("film.mkv") == Heap::Videos && heapOf("air.flac") == Heap::Music && heapOf("Setup.exe") == Heap::Installers && heapOf("a.tar.gz") == Heap::Archives);
    // On ne touche pas à ce qui n'est pas fini, à un raccourci, à un compagnon, ni à l'inconnu.
    for (const char* name : {"film.mp4.crdownload", "a.part", "b.tmp", "Jeu.lnk", "desktop.ini", "Kiro.gribouille", "sansfin", ".pdf", "bizarre.xyz", "fin.", "a.pdf doc", ""}) CHECK(heapOf(name) == Heap::None);
    CHECK(isPicture("a.PNG") && isPicture("IMG_1.heic") && !isPicture("a.svg") && !isPicture("png"));
    CHECK(heapName(Heap::Videos, true) == "Vidéos" && heapName(Heap::Videos, false) == "Videos" && heapName(Heap::None, true).empty());
    for (int i = 1; i < int(Heap::Count); ++i) CHECK(!heapName(Heap(i), true).empty() && !heapName(Heap(i), false).empty());
    CHECK(numbered("photo.jpg", 2) == "photo (2).jpg" && numbered("notes", 3) == "notes (3)" && numbered(".env", 2) == ".env (2)");

    const auto moves = readMoves(write(Move{"C:\\é.pdf", "C:\\Documents\\é.pdf"}) + "ligne coupée au mil\n\tb\na\t\n" + write(Move{"a", "b"}) + "x\ty\r\n");
    CHECK(moves.size() == 3 && moves[0].from == "C:\\é.pdf" && moves[0].to == "C:\\Documents\\é.pdf" && moves[1].to == "b" && moves[2].to == "y");
    const auto found = readFound(write(Found{5'000'000'000, "C:\\gros.iso"}) + "abc\tx\n12\n12\t\n-3\tz\n");
    CHECK(found.size() == 1 && found[0].size == 5'000'000'000 && found[0].path == "C:\\gros.iso");
    const auto twins = readTwins(write(std::vector<Twins>{{10, {"a", "b", "c"}}, {7, {"d", "e"}}}) + "3\tseul\n\n");
    CHECK(twins.size() == 2 && twins[0].paths.size() == 3 && twins[0].waste() == 20 && twins[1].size == 7 && twins[1].paths[1] == "e" && Twins{}.waste() == 0);
    CHECK(readTwins("").empty() && readFound("").empty() && readMoves("").empty());

    CHECK(fitted({4000, 3000}, 2560).width == 2560 && fitted({4000, 3000}, 2560).height == 1920 && fitted({800, 600}, 2560).width == 800 && fitted({10000, 1}, 2560).height == 1);
    CHECK(shortName("court.pdf", 20) == "court.pdf" && shortName("Rapport de laboratoire numéro trois.docx", 20).size() < 30 && shortName("Rapport de laboratoire numéro trois.docx", 20).ends_with(".docx"));
    CHECK(shortName("ééééééééééééééé", 9) == "ééééé…ééé");
}

int main() {
    choreTests(), tileTests(), fileTests(), dayTests();
    edgeTests(), programTests(), bellTests();
    payloadTests();
    giftTests();
    manifestTests();
    outfitTests();
    weatherTests();
    placementTests(), bubbleTests();
    std::printf(failures ? "%d vérification(s) ratée(s)\n" : "Tous les tests passent\n", failures);
    return failures ? 1 : 0;
}
