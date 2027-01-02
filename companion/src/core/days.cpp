#include "days.h"

#include <algorithm>
#include <charconv>

namespace core {

void Days::add(int date, const std::string& path, int seconds) {
    if (path.empty() || seconds <= 0 || date <= 0) return;
    auto day = std::lower_bound(days_.begin(), days_.end(), date, [](const Day& one, int wanted) { return one.date < wanted; });
    if (day == days_.end() || day->date != date) day = days_.insert(day, Day{date, {}});
    const auto app = std::find_if(day->apps.begin(), day->apps.end(), [&](const Spent& one) { return one.path == path; });
    if (app == day->apps.end()) day->apps.push_back({path, seconds});
    else app->seconds = std::min(app->seconds + seconds, 24 * 3600);
    if (days_.size() > std::size_t(kKept)) days_.erase(days_.begin(), days_.end() - kKept);
}

std::vector<Spent> Days::of(int date) const {
    for (const Day& day : days_) {
        if (day.date != date) continue;
        std::vector<Spent> apps = day.apps;
        std::stable_sort(apps.begin(), apps.end(), [](const Spent& a, const Spent& b) { return a.seconds > b.seconds; });
        return apps;
    }
    return {};
}

int Days::total(int date) const {
    int seconds = 0;
    for (const Spent& one : of(date)) seconds += one.seconds;
    return seconds;
}

int Days::before(int date) const {
    int found = 0;
    for (const Day& day : days_)
        if (day.date < date) found = day.date;
    return found;
}

std::string Days::write() const {
    std::string text;
    for (const Day& day : days_)
        for (const Spent& one : day.apps) text += std::to_string(day.date) + "\t" + std::to_string(one.seconds) + "\t" + one.path + "\n";
    return text;
}

Days Days::read(std::string_view text) {
    Days days;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        const std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        const std::size_t one = line.find('\t'), two = one == std::string_view::npos ? one : line.find('\t', one + 1);
        if (two == std::string_view::npos) continue;
        int date = 0, seconds = 0;
        if (std::from_chars(line.data(), line.data() + one, date).ptr != line.data() + one || std::from_chars(line.data() + one + 1, line.data() + two, seconds).ptr != line.data() + two) continue;
        days.add(date, std::string(line.substr(two + 1)), seconds);
    }
    return days;
}

std::string lasted(int seconds) {
    const int minutes = seconds / 60;
    if (minutes < 1) return "< 1 min";
    if (minutes < 60) return std::to_string(minutes) + " min";
    return std::to_string(minutes / 60) + " h" + (minutes % 60 ? (minutes % 60 < 10 ? " 0" : " ") + std::to_string(minutes % 60) : "");
}

}  // namespace core
