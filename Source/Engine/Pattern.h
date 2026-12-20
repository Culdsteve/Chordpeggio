#pragma once
// Step-sequencer pattern data shared by the Arp, Chord and Record sections.
#include <vector>
#include <string>
#include <cstdint>
#include <algorithm>

namespace cp
{
/** Longest pattern, in bars, for every section. */
constexpr int kMaxBars = 16;

/** Note-length / step-rate choices. */
enum class Rate { Quarter, Eighth, EighthT, Sixteenth, SixteenthT, ThirtySecond, NumRates };

std::vector<std::string> rateNames();
double rateToQuarters (Rate r);

struct TimeSig
{
    int num = 4, den = 4;
    double quartersPerBar() const { return num * 4.0 / den; }
};

/** A note in a pattern. `start` and `length` are in steps (fractional for recorded notes).
    `row` means: Arp = tone index, Chord = scale degree, Record = MIDI pitch. */
struct SeqNote
{
    double start = 0;
    double length = 1;
    int row = 0;
    float velocity = 0.8f;
    int inversion = -1;   // Chord section: per-chord inversion, -1 = use the global setting
    int source = -1;      // Record section: section that played the note (-1 = keyboard / unknown)
};

struct Pattern
{
    std::vector<SeqNote> notes;

    void clear() { notes.clear(); }
    bool empty() const { return notes.empty(); }

    /** Notes whose start lies in [stepFrom, stepTo). */
    template <typename Fn> void forEachStartingIn (double from, double to, Fn&& fn) const
    {
        for (auto& n : notes)
            if (n.start >= from && n.start < to) fn (n);
    }

    int findNoteAt (double step, int row) const;  // index or -1
    void removeAt (double step, int row);
    void addOrReplace (const SeqNote& n);
    void trimTo (double totalSteps);
    void sortByTime();

    std::string toString() const;
    static Pattern fromString (const std::string& s);
};

/** Keeps a preset list grouped: items of a category move up next to the first item of that
    category (order otherwise unchanged), so menus show each category once. */
template <typename T> void regroupByCategory (std::vector<T>& v)
{
    std::vector<std::string> order;
    for (auto& x : v)
        if (std::find (order.begin(), order.end(), std::string (x.category)) == order.end()) order.push_back (x.category);
    auto rank = [&] (const T& x) { return std::find (order.begin(), order.end(), std::string (x.category)) - order.begin(); };
    std::stable_sort (v.begin(), v.end(), [&] (const T& a, const T& b) { return rank (a) < rank (b); });
}

/** Steps in one bar for a time signature and rate (at least 1). */
int stepsPerBar (TimeSig ts, Rate r);
} // namespace cp
