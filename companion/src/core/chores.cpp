#include "chores.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

namespace core {
namespace {

std::string lower(std::string text) {
    for (char& c : text) c = c >= 'A' && c <= 'Z' ? char(c + 32) : c;
    return text;
}
std::string folderOf(const std::string& path) { return path.substr(0, path.rfind('\\') + 1); }
bool inside(const std::string& path, const std::string& folder) { return !folder.empty() && path.starts_with(folder); }

// Un morceau de son parent, et pas une autre application : un navigateur caché dedans, ou un programme rangé dans son dossier.
bool partOf(const std::string& child, const std::string& parent) {
    if (child.ends_with("\\msedgewebview2.exe")) return true;
    const std::string folder = folderOf(parent);
    // Les jeux sont rangés chez Steam, mais ce sont de vraies applications.
    return std::count(folder.begin(), folder.end(), '\\') > 1 && inside(child, folder) && child.find("\\steamapps\\") == std::string::npos;
}

}  // namespace

std::vector<Hog> hogs(const std::vector<Running>& list, const std::vector<Running>& before, const std::vector<std::string>& hidden) {
    std::map<std::uint32_t, const Running*> byId, earlier;
    std::map<std::uint32_t, std::string> paths;
    for (const Running& one : list) byId[one.id] = &one, paths[one.id] = lower(one.path);
    for (const Running& one : before) earlier[one.id] = &one;
    const auto secret = [&](const std::string& path) { return path.empty() || std::any_of(hidden.begin(), hidden.end(), [&](const std::string& folder) { return inside(path, lower(folder)); }); };

    std::map<std::string, Hog> found;
    for (const Running& one : list) {
        if (secret(paths[one.id])) continue;
        const Running* owner = &one;
        for (int i = 0; i < 8; ++i) {
            const auto above = byId.find(owner->parent);
            // Un numéro libéré peut resservir : un parent plus jeune que son enfant n'en est pas un.
            if (above == byId.end() || above->second == owner || above->second->born > owner->born) break;
            const std::string& parent = paths[above->first];
            if (secret(parent) || !partOf(paths[owner->id], parent)) break;
            owner = above->second;
        }
        Hog& hog = found[paths[owner->id]];
        if (hog.path.empty()) hog.path = owner->path;
        hog.memory += one.memory, hog.ids.push_back(one.id);
        if (const auto past = earlier.find(one.id); past != earlier.end() && past->second->born == one.born && one.work > past->second->work) hog.work += one.work - past->second->work;
    }
    std::vector<Hog> sorted;
    for (auto& [path, hog] : found) sorted.push_back(std::move(hog));
    std::stable_sort(sorted.begin(), sorted.end(), [](const Hog& a, const Hog& b) { return a.memory > b.memory; });
    return sorted;
}

std::string weight(std::uint64_t bytes, bool french) {
    constexpr double kMega = 1024 * 1024;
    const double mega = double(bytes) / kMega;
    char text[32];
    if (mega < 0.95) std::snprintf(text, sizeof text, "%d %s", std::max(1, int(std::lround(mega * 1024))), french ? "Ko" : "KB");
    else if (mega < 1000) std::snprintf(text, sizeof text, "%d %s", int(std::lround(mega)), french ? "Mo" : "MB");
    else {
        const int tenths = int(std::lround(mega / 1024 * 10));
        if (tenths >= 1000) std::snprintf(text, sizeof text, "%d %s", (tenths + 5) / 10, french ? "Go" : "GB");
        else std::snprintf(text, sizeof text, "%d%c%d %s", tenths / 10, french ? ',' : '.', tenths % 10, french ? "Go" : "GB");
    }
    return text;
}

Bedtime::Step Bedtime::step(std::int64_t now) {
    if (!end_) return Step::Nothing;
    // Il n'a rien vu passer pendant un moment : l'ordinateur s'est endormi sans lui, et on vient de le rallumer.
    const bool slept = now - last_ > 30000;
    last_ = now;
    if (slept && now >= end_ - kWarning) return cancel(), Step::Nothing;
    if (now >= end_) return cancel(), Step::Sleep;
    if (warned_ || now < end_ - kWarning) return Step::Nothing;
    warned_ = true;
    return Step::Warn;
}

}  // namespace core
