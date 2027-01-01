#include "senses.h"

#include <algorithm>
#include <cstdlib>
#include <string>

namespace core {
namespace {

struct Known {
    std::string_view name;
    Program kind;
};
constexpr Known kKnown[] = {
    // Écrire du code
    {"code", Program::Code}, {"code - insiders", Program::Code}, {"vscodium", Program::Code}, {"cursor", Program::Code}, {"windsurf", Program::Code}, {"zed", Program::Code},
    {"devenv", Program::Code}, {"idea64", Program::Code}, {"pycharm64", Program::Code}, {"clion64", Program::Code}, {"webstorm64", Program::Code}, {"rider64", Program::Code},
    {"phpstorm64", Program::Code}, {"goland64", Program::Code}, {"rustrover64", Program::Code}, {"datagrip64", Program::Code}, {"studio64", Program::Code}, {"eclipse", Program::Code},
    {"sublime_text", Program::Code}, {"notepad++", Program::Code}, {"atom", Program::Code}, {"codeblocks", Program::Code}, {"qtcreator", Program::Code}, {"matlab", Program::Code},
    {"arduino ide", Program::Code}, {"arduino", Program::Code}, {"rstudio", Program::Code}, {"spyder", Program::Code}, {"windowsterminal", Program::Code},
    {"wezterm-gui", Program::Code}, {"alacritty", Program::Code}, {"gitkraken", Program::Code}, {"githubdesktop", Program::Code}, {"nvim-qt", Program::Code}, {"gvim", Program::Code},
    // Regarder un film
    {"vlc", Program::Film}, {"mpc-hc", Program::Film}, {"mpc-hc64", Program::Film}, {"mpc-be64", Program::Film}, {"potplayer", Program::Film}, {"potplayermini64", Program::Film},
    {"mpv", Program::Film}, {"mpvnet", Program::Film}, {"kmplayer64", Program::Film}, {"wmplayer", Program::Film}, {"microsoft.media.player", Program::Film}, {"video.ui", Program::Film},
    {"netflix", Program::Film}, {"disney+", Program::Film}, {"primevideo", Program::Film}, {"plex", Program::Film}, {"stremio", Program::Film}, {"kodi", Program::Film}, {"jellyfinmediaplayer", Program::Film},
    // Jouer
    {"minecraft", Program::Game}, {"minecraft.windows", Program::Game}, {"minecraftlauncher", Program::Game}, {"robloxplayerbeta", Program::Game}, {"robloxstudiobeta", Program::Game},
    {"leagueclientux", Program::Game}, {"league of legends", Program::Game}, {"valorant-win64-shipping", Program::Game}, {"fortniteclient-win64-shipping", Program::Game}, {"cs2", Program::Game},
    {"rocketleague", Program::Game}, {"genshinimpact", Program::Game}, {"osu!", Program::Game}, {"overwatch", Program::Game}, {"gta5", Program::Game}, {"gta5_enhanced", Program::Game}, {"fc26", Program::Game}, {"fc27", Program::Game},
    {"solitaire", Program::Game}, {"dolphin", Program::Game}, {"retroarch", Program::Game},
    // Dessiner
    {"photoshop", Program::Draw}, {"illustrator", Program::Draw}, {"krita", Program::Draw}, {"clipstudiopaint", Program::Draw}, {"mspaint", Program::Draw}, {"paintdotnet", Program::Draw}, {"gimp", Program::Draw},
    {"gimp-2.10", Program::Draw}, {"gimp-3", Program::Draw}, {"gimp-3.0", Program::Draw}, {"inkscape", Program::Draw}, {"figma", Program::Draw}, {"blender", Program::Draw}, {"aseprite", Program::Draw}, {"sai2", Program::Draw}, {"firealpaca", Program::Draw}, {"canva", Program::Draw},
    {"affinity", Program::Draw}, {"designer", Program::Draw}, {"photo", Program::Draw}, {"adobe premiere pro", Program::Draw}, {"afterfx", Program::Draw},
    // Écrire
    {"winword", Program::Write}, {"onenote", Program::Write}, {"notepad", Program::Write}, {"wordpad", Program::Write}, {"soffice.bin", Program::Write}, {"soffice", Program::Write}, {"swriter", Program::Write},
    {"obsidian", Program::Write}, {"notion", Program::Write}, {"texstudio", Program::Write}, {"texmaker", Program::Write}, {"typora", Program::Write}, {"scrivener", Program::Write}, {"powerpnt", Program::Write}, {"excel", Program::Write}, {"joplin", Program::Write},
    // Appeler
    {"ms-teams", Program::Call}, {"teams", Program::Call}, {"whatsapp", Program::Call}, {"whatsapp.root", Program::Call}, {"discord", Program::Call}, {"discordptb", Program::Call}, {"discordcanary", Program::Call},
    {"zoom", Program::Call}, {"skype", Program::Call}, {"telegram", Program::Call}, {"signal", Program::Call}, {"messenger", Program::Call}, {"viber", Program::Call}, {"webex", Program::Call}, {"ciscocollabhost", Program::Call},
    {"phoneexperiencehost", Program::Call}, {"slack", Program::Call}, {"facetime", Program::Call}, {"line", Program::Call}, {"wechat", Program::Call}, {"weixin", Program::Call},
    // Naviguer
    {"chrome", Program::Browser}, {"msedge", Program::Browser}, {"firefox", Program::Browser}, {"opera", Program::Browser}, {"brave", Program::Browser}, {"vivaldi", Program::Browser}, {"arc", Program::Browser}, {"zen", Program::Browser},
};
// Les dossiers où s'installent les jeux.
constexpr std::string_view kGameFolders[] = {"\\steamapps\\common\\", "\\epic games\\", "\\riot games\\", "\\xboxgames\\", "\\gog galaxy\\games\\", "\\ubisoft game launcher\\games\\", "\\ea games\\", "\\.minecraft\\", "4297127d64ec6"};

}  // namespace

std::vector<Edge> edgesOf(const std::vector<Pane>& panes, const Box& screen, int ground, float unit) {
    const auto px = [unit](int logical) { return int(float(logical) * unit); };
    std::vector<Edge> edges;
    for (std::size_t i = 0; i < panes.size(); ++i) {
        const Box& box = panes[i].box;
<<<<<<< HEAD
        // Assez grande, avec de la place pour lui au-dessus, et le haut au-dessus de la barre.
        if (!panes[i].seat || box.right - box.left < px(240) || box.bottom - box.top < px(120)) continue;
        if (box.top < screen.top + px(95) || box.top > ground - px(50)) continue;
=======
        // Assez grande, et le haut au-dessus de la barre.
        if (!panes[i].seat || box.right - box.left < px(240) || box.bottom - box.top < px(120) || box.top > ground - px(50)) continue;
        // Ses côtés : celui qu'on voit du bas jusqu'en haut se laisse escalader.
        const int bottom = box.bottom >= ground - px(70) ? ground : box.bottom;
        const auto open = [&](int side) {
            return std::none_of(panes.begin(), panes.begin() + std::ptrdiff_t(i), [&](const Pane& pane) {
                const Box& front = pane.box;
                return front.right > side - px(20) && front.left < side + px(20) && front.bottom > box.top && front.top < bottom;
            });
        };
        const bool byLeft = box.left >= screen.left + px(60) && open(box.left), byRight = box.right <= screen.right - px(60) && open(box.right);
        // Pas de place pour lui au-dessus : il peut au moins y grimper, et regarder la vue.
        if (box.top < screen.top + px(95)) {
            if (byLeft || byRight) edges.push_back({panes[i].id, 0, 0, std::max(box.top, screen.top + px(95)), box.left, box.right, byLeft, byRight, bottom, true});
            continue;
        }
>>>>>>> ancien-compagnon
        // Les boutons de la fenêtre restent libres : il ne s'assoit pas devant.
        std::vector<std::pair<int, int>> free{{std::max(box.left, screen.left), std::min(box.right - px(150), screen.right)}};
        for (std::size_t j = 0; j < i; ++j) {
            const Box& front = panes[j].box;
            if (front.top > box.top || front.bottom <= box.top) continue;
            std::vector<std::pair<int, int>> rest;
            for (const auto& [left, right] : free) {
                if (front.right <= left || front.left >= right) rest.push_back({left, right});
                else {
                    if (front.left > left) rest.push_back({left, front.left});
                    if (front.right < right) rest.push_back({front.right, right});
                }
            }
            free = std::move(rest);
        }
<<<<<<< HEAD
        // Peut-il escalader son côté gauche, du bas jusqu'en haut ?
        bool climbable = box.left >= screen.left + px(40) && box.bottom >= ground - px(70);
        for (std::size_t j = 0; climbable && j < i; ++j) {
            const Box& front = panes[j].box;
            climbable = front.right <= box.left - px(20) || front.left >= box.left + px(20) || front.bottom <= box.top || front.top >= ground;
        }
        for (const auto& [left, right] : free)
            if (right - left >= px(70)) edges.push_back({panes[i].id, left, right, box.top, box.left, box.right, climbable && left == box.left});
=======
        for (const auto& [left, right] : free)
            if (right - left >= px(70)) edges.push_back({panes[i].id, left, right, box.top, box.left, box.right, byLeft && left == box.left, byRight && right == box.right - px(150), bottom});
>>>>>>> ancien-compagnon
    }
    return edges;
}

Program programOf(std::string_view path) {
    std::string lower(path);
    for (char& c : lower) c = c >= 'A' && c <= 'Z' ? char(c + 32) : c == '/' ? '\\' : c;
    const std::size_t slash = lower.rfind('\\');
    std::string_view name = slash == std::string::npos ? std::string_view(lower) : std::string_view(lower).substr(slash + 1);
    if (name.ends_with(".exe")) name.remove_suffix(4);
    for (const Known& known : kKnown)
        if (known.name == name) return known.kind;
    for (const std::string_view folder : kGameFolders)
        if (lower.find(folder) != std::string::npos) return Program::Game;
    return Program::Other;
}

void Bell::hear(double now, bool loud, bool quiet) {
    const float step = last_ < 0 ? 0 : float(std::clamp(now - last_, 0.0, 1.0));
    last_ = now;
    if (quiet) {
        sound_ = 0, ringing_ = false;
        return;
    }
    // Un petit « ding » est vite oublié. Une sonnerie insiste : plus d'une seconde de son en quelques secondes.
    if (loud) sound_ = std::min(2.5f, sound_ + step), heard_ = now;
    else sound_ = std::max(0.f, sound_ - step * 0.3f);
    if (sound_ > 1.3f) ringing_ = true;
    if (now - heard_ > 3.5) ringing_ = false, sound_ = std::min(sound_, 0.6f);
}

}  // namespace core
