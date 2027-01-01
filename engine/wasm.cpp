// Le moteur vu par le site : quelques fonctions et un tableau de nombres partagé avec la page.
#include <cstdlib>
#include <memory>
#include <vector>

#include "brain.h"

using namespace grib;

// Compilé sans exceptions : une erreur de la bibliothèque (mémoire épuisée…) arrête le module.
extern "C" void* __cxa_allocate_exception(std::size_t) { std::abort(); }
extern "C" void __cxa_throw(void*, void*, void*) { std::abort(); }

#define EXPORT(name) extern "C" __attribute__((export_name(#name))) auto name

namespace {

struct Puppet {
    Look look;
    std::vector<std::uint8_t> photo;
    std::unique_ptr<Brain> brain;
};

// Un animal tout seul, à côté d'un maître qu'on ne dessine pas.
struct Beast {
    Critter critter;
    Species species;
    std::uint32_t random;
    Around around;
};

float io[32];
std::vector<char> text;
std::vector<std::uint8_t> bytes;
std::string answer;
Raster raster;

std::string_view given() { return {text.data(), text.size()}; }

World readWorld() {
    World w;
    w.now = double(io[0]) * 86400 + io[1];  // un seul float ne suffit pas pour des jours entiers
    w.left = io[2], w.right = io[3], w.home = io[4];
    w.cursorX = io[5], w.cursorY = io[6], w.cursor = io[7] != 0;
    w.idle = io[8], w.minute = int(io[9]), w.month = int(io[10]), w.day = int(io[11]);
    w.battery = int(io[12]), w.charging = io[13] != 0, w.sky = Sky(int(io[14])), w.celsius = io[15], w.seasonal = io[16] != 0;
    // Une fenêtre où grimper, la musique, et ce qu'on fait sur l'ordinateur.
<<<<<<< HEAD
    if (io[17] != 0) w.ledges.push_back({1, io[18], io[19], io[20], io[18], io[19], io[21] != 0});
=======
    if (io[17] != 0) w.ledges.push_back({1, io[18], io[19], io[20], io[18], io[19], io[21] != 0, io[21] != 0});
>>>>>>> ancien-compagnon
    w.music = io[22] != 0, w.beat = io[23], w.tempo = io[24];
    w.app = App(int(io[25])), w.ringing = io[26] != 0, w.studying = io[27] != 0;
    w.missions = false;
    return w;
}

const std::uint8_t* finish() {
    bytes.resize(std::size_t(raster.width()) * std::size_t(raster.height()) * 4);
    raster.write(bytes.data(), false, false);
    return bytes.data();
}

Pose poseNamed(int kind, const Look& look) {
    Pose p = kind == 1 ? standing() : sitting();
    if (kind <= 1) carry(p, look);
    if (kind == 2) p.joy = 1, p.mouth = Mouth::Happy, p.hands[0] = {-27, -12}, p.hands[1] = {27, -12}, p.blush = 0.5f;
    return p;
}

}  // namespace

EXPORT(shared)()->float* { return io; }
EXPORT(text_buffer)(int size)->char* { return text.resize(std::size_t(size)), text.data(); }

EXPORT(puppet_new)()->Puppet* { return new Puppet; }
EXPORT(puppet_free)(Puppet* p)->void { delete p; }
EXPORT(puppet_look)(Puppet* p)->void {
    const Picture photo = p->look.picture;
    p->look = Look::parse(given());
    p->look.picture = photo;
}
EXPORT(puppet_photo)(Puppet* p, int width, int height)->std::uint8_t* {
    p->photo.resize(std::size_t(width) * std::size_t(height) * 4);
    p->look.picture = {p->photo.data(), width, height};
    return p->photo.data();
}

EXPORT(puppet_wake)(Puppet* p, int nature, unsigned seed)->void {
    p->brain = std::make_unique<Brain>(Nature(nature), seed, Memory::read(given()));
    p->brain->start(readWorld());
}
EXPORT(puppet_update)(Puppet* p)->void {
    Brain& b = *p->brain;
    b.update(readWorld());
    io[0] = b.x(), io[1] = b.height(), io[2] = b.sunk(), io[3] = float(b.takeWords()), io[4] = b.gone(), io[5] = b.takeMoved();
    io[6] = float(b.memory().level()), io[7] = b.memory().friendship, io[8] = float(b.mood()), io[9] = b.asleep(), io[10] = float(b.act());
    io[11] = b.pose().blanket, io[12] = b.away(), io[13] = float(b.memory().treasures);
    io[14] = bool(b.critter()), io[15] = b.critter().offset(), io[16] = b.critter().height();
}
EXPORT(puppet_press)(Puppet* p, float x, float y)->void { p->brain->press(x, y); }
EXPORT(puppet_move)(Puppet* p, float x, float y)->void { p->brain->move(x, y); }
EXPORT(puppet_release)(Puppet* p)->void { p->brain->release(); }
EXPORT(puppet_ask)(Puppet* p, int what)->void { p->brain->ask(Ask(what)); }
EXPORT(puppet_feed)(Puppet* p, int snack)->void { p->brain->feed(Snack(snack)); }
EXPORT(puppet_leave)(Puppet* p)->void { p->brain->leave(); }
EXPORT(puppet_adopt)(Puppet* p, int species)->void { p->brain->adopt(Species(species)); }
EXPORT(puppet_dress_pet)(Puppet* p)->void { p->brain->surprisePet(); }

// Dessine le compagnon vivant ; l'origine (le bord de la barre) est en (ox, oy), en pixels.
EXPORT(puppet_draw)(Puppet* p, int width, int height, float scale, float ox, float oy)->const std::uint8_t* {
    raster.resize(width, height);
    raster.clear();
    raster.setHalo(1.3f * scale);
    drawScene(raster, p->look, *p->brain, scale, ox, oy);
    return finish();
}
// Une image fixe : 0 assis, 1 debout, 2 content, 3 la tête seule. `reveal` : la part du dessin déjà tracée.
EXPORT(puppet_still)(Puppet* p, int kind, int width, int height, float scale, float ox, float oy, float reveal, int boil)->const std::uint8_t* {
    const Pose pose = poseNamed(kind, p->look);
    const auto draw = [&](Pen& pen) {
        if (kind == 3) drawHeadOnly(pen, p->look, pose);
        else drawFigure(pen, p->look, pose, 1);
    };
    const Matrix place{scale, 0, 0, scale, ox, oy};
    int shapes = 1;
    if (reveal < 1) {
        raster.resize(0, 0);
        Pen counting(raster, place);
        draw(counting);
        shapes = counting.count();
    }
    raster.resize(width, height);
    raster.clear();
    raster.setHalo(1.3f * scale);
    Pen pen(raster, place, boil);
    pen.reveal(reveal, shapes);
    draw(pen);
    return finish();
}

EXPORT(beast_new)(int species, unsigned seed)->Beast* {
    auto* b = new Beast{{}, Species(species), seed | 1, {}};
    b->critter.become(b->species, natural(b->species), kGrownAt[kStages - 1]);
    b->around.still = true, b->around.pose = sitting();
    return b;
}
EXPORT(beast_free)(Beast* b)->void { delete b; }
EXPORT(beast_dress)(Beast* b)->void { b->critter.become(b->species, surprising(b->random, 100), kGrownAt[kStages - 1]); }
EXPORT(beast_play)(Beast* b, int what, float seconds)->void { b->critter.begin(Critter::Do(what), seconds, b->around.now); }
EXPORT(beast_draw)(Beast* b, float step, int width, int height, float scale, float ox, float oy)->const std::uint8_t* {
    b->around.now += b->around.step = step;
    b->critter.update(b->around);
    b->around.still = false;
    raster.resize(width, height);
    raster.clear();
    raster.setHalo(1.3f * scale);
    Pen pen(raster, {scale, 0, 0, scale, ox - scale * b->critter.offset(), oy});
    b->critter.draw(pen, float(b->around.now));
    return finish();
}

EXPORT(beast_name)(int species, int french)->const char* { return speciesName(Species(species), french != 0); }

EXPORT(say)(int what, int french, unsigned turn)->const char* { return answer = words(Say(what), french != 0, turn), answer.c_str(); }
EXPORT(remember)(Puppet* p)->const char* { return answer = p->brain->memory().write(), answer.c_str(); }
