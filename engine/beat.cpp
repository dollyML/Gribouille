#include "beat.h"

#include <algorithm>
#include <cmath>

namespace grib {
namespace {

constexpr int kPerSecond = 100;
constexpr int kMemory = 8 * kPerSecond;
constexpr int kFastest = 33, kSlowest = 92;  // de 65 à 180 temps par minute

}  // namespace

void BeatTracker::reset() { *this = BeatTracker(); }

double BeatTracker::beat(double now) const { return count_ + (now - at_) / double(period_); }

void BeatTracker::feed(const float* samples, std::size_t count, int rate, double now) {
    if (rate != rate_) reset(), rate_ = rate;
    const float a = 1 - std::exp(-6.2832f * 160 / float(rate)), b = 1 - std::exp(-6.2832f * 2000 / float(rate));
    const int size = rate / kPerSecond;
    for (std::size_t i = 0; i < count; ++i) {
        // Trois bandes : la grosse caisse, les voix et les notes, les cymbales.
        const float x = samples[i];
        low_ += (x - low_) * a, low2_ += (low_ - low2_) * a, mid_ += (x - mid_) * b;
        const float middle = mid_ - low_, high = x - mid_;
        energy_[0] += low2_ * low2_, energy_[1] += middle * middle, energy_[2] += high * high;
        if (++inFrame_ < size) continue;
        inFrame_ = 0;
        frame(now - double(count - 1 - i) / rate);
    }
}

void BeatTracker::frame(double now) {
    constexpr float kWeight[3] = {1.4f, 1, 0.8f};
    float tap = 0;
    for (int i = 0; i < 3; ++i) {
        const float level = std::log1p(3000 * energy_[i] * float(kPerSecond) / float(rate_));
        tap += kWeight[i] * std::max(0.f, level - before_[i]);
        before_[i] += (level - before_[i]) * 0.5f;
        energy_[i] = 0;
    }
    taps_.push_back(tap);
    if (taps_.size() > 2 * kMemory) taps_.erase(taps_.begin(), taps_.end() - kMemory);
    if (++sinceListen_ < kPerSecond / 2 || int(taps_.size()) < 4 * kPerSecond) return;
    sinceListen_ = 0;
    listen(now);
}

// Deux fois par seconde : quel écart se répète le plus, et où tombent les temps ?
void BeatTracker::listen(double now) {
    const int size = std::min<int>(kMemory, int(taps_.size()));
    std::vector<float> x(taps_.end() - size, taps_.end());
    // Ce qui dépasse de la moyenne des alentours, sans laisser un seul grand coup tout décider.
    std::vector<float> sums(std::size_t(size) + 1);
    for (int i = 0; i < size; ++i) sums[std::size_t(i) + 1] = sums[std::size_t(i)] + x[std::size_t(i)];
    double energy = 1e-9, total = 0;
    for (int i = 0; i < size; ++i) {
        const int from = std::max(0, i - 40), to = std::min(size, i + 41);
        const float mean = (sums[std::size_t(to)] - sums[std::size_t(from)]) / float(to - from);
        total += x[std::size_t(i)];
        x[std::size_t(i)] = std::min(std::max(0.f, x[std::size_t(i)] - mean * 1.1f), 6 * mean + 0.05f);
    }
    // Un léger flou : un musicien n'est jamais pile à l'heure.
    for (int pass = 0; pass < 2; ++pass) {
        float last = 0;
        for (float& v : x) {
            const float keep = v;
            v = 0.5f * v + 0.5f * last;
            last = keep;
        }
    }
    float mean = 0;
    for (const float v : x) mean += v / float(size);
    for (float& v : x) v -= mean, energy += double(v) * v;
    energy /= size;

    float same[2 * kSlowest + 3] = {};
    for (int lag = kFastest - 1; lag < int(std::size(same)); ++lag) {
        double sum = 0;
        for (int i = lag; i < size; ++i) sum += double(x[std::size_t(i)]) * x[std::size_t(i - lag)];
        same[lag] = float(sum / (size - lag) / energy);
    }
    const auto score = [&](int lag) {
        const float usual = std::log2(float(lag) / (0.5f * kPerSecond));  // autour de 120 temps par minute, comme un pied qui tape
        const float twice = std::max({same[2 * lag - 1], same[2 * lag], same[2 * lag + 1]});
        float s = (same[lag] + 0.6f * twice) * std::exp(-0.9f * usual * usual);
        if (known_ && std::fabs(float(lag) / kPerSecond - period_) < 0.04f * period_) s *= 1.4f;
        return s;
    };
    int best = kFastest;
    for (int lag = kFastest; lag <= kSlowest; ++lag)
        if (score(lag) > score(best)) best = lag;
    const float l = same[best - 1], m = same[best], r = same[best + 1], bend = l - 2 * m + r;
    const float period = (float(best) + (bend < 0 ? std::clamp(0.5f * (l - r) / bend, -0.5f, 0.5f) : 0)) / kPerSecond;
    const float twice = std::max({same[2 * best - 1], same[2 * best], same[2 * best + 1]});
    const bool heard = total / size > 0.01;
    const float steady = heard ? std::clamp((m + twice) / 2, 0.f, 1.f) : 0;
    steady_ += (steady - steady_) * 0.35f;

    // Où tombent les temps : le décalage qui ramasse le plus de coups.
    const float step = period * kPerSecond;
    int phase = 0;
    float most = -1e9f;
    for (int offset = 0; offset < int(step); ++offset) {
        float sum = 0, weight = 1;
        for (float at = float(size - 1 - offset); at >= 1; at -= step, weight *= 0.93f) sum += x[std::size_t(at + 0.5f)] * weight;
        if (sum > most) most = sum, phase = offset;
    }
    const bool jumped = !known_ || std::fabs(period - period_) > 0.07f * period_;
    const double counted = beat(now);
    const double since = (phase + 1.0) / kPerSecond / period;  // le flou et les filtres ont un peu de retard
    // Un nouveau rythme doit tenir deux secondes avant qu'il le suive.
    doubt_ = jumped && music_ ? doubt_ + 1 : 0;
    const bool wait = doubt_ > 0 && doubt_ < 5;
    // Le compte reste continu : on le pousse doucement vers le bon moment, sauf si tout a changé.
    const double error = std::remainder(since - counted, 1.0);
    if (!wait) {
        count_ = counted + error * (jumped ? 1 : 0.35);
        at_ = now;
        period_ = jumped ? period : period_ + (period - period_) * 0.3f;
        known_ = true;
        doubt_ = 0;
    }

    if (steady_ > 0.25f) ++good_, bad_ = 0;
    else if (steady_ < 0.17f) ++bad_, good_ = 0;
    if (good_ >= 4) music_ = true;
    if (bad_ >= 4 || !heard) music_ = false, good_ = heard ? good_ : 0;
}

}  // namespace grib
