#include "Pattern.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <cstdio>

namespace cp
{
std::vector<std::string> rateNames() { return { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; }

double rateToQuarters (Rate r)
{
    switch (r)
    {
        case Rate::Quarter:      return 1.0;
        case Rate::Eighth:       return 0.5;
        case Rate::EighthT:      return 1.0 / 3.0;
        case Rate::Sixteenth:    return 0.25;
        case Rate::SixteenthT:   return 1.0 / 6.0;
        case Rate::ThirtySecond: return 0.125;
        default:                 return 0.25;
    }
}

int stepsPerBar (TimeSig ts, Rate r)
{
    return std::max (1, (int) std::lround (ts.quartersPerBar() / rateToQuarters (r)));
}

int Pattern::findNoteAt (double step, int row) const
{
    for (size_t i = 0; i < notes.size(); ++i)
    {
        auto& n = notes[i];
        if (n.row == row && step >= n.start - 1e-9 && step < n.start + std::max (n.length, 1e-3))
            return (int) i;
    }
    return -1;
}

void Pattern::removeAt (double step, int row)
{
    int i = findNoteAt (step, row);
    if (i >= 0) notes.erase (notes.begin() + i);
}

void Pattern::addOrReplace (const SeqNote& n)
{
    notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (const SeqNote& o)
                 {
                     return o.row == n.row && o.start < n.start + n.length - 1e-9
                            && n.start < o.start + o.length - 1e-9;
                 }), notes.end());
    notes.push_back (n);
    sortByTime();
}

void Pattern::trimTo (double totalSteps)
{
    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [&] (const SeqNote& n) { return n.start >= totalSteps; }),
                 notes.end());
    for (auto& n : notes)
        n.length = std::min (n.length, totalSteps - n.start);
}

void Pattern::sortByTime()
{
    std::stable_sort (notes.begin(), notes.end(), [] (const SeqNote& a, const SeqNote& b)
    {
        return a.start < b.start || (a.start == b.start && a.row < b.row);
    });
}

std::string Pattern::toString() const
{
    std::ostringstream os;
    char buf[96];
    for (auto& n : notes)
    {
        if (n.source >= 0)
            std::snprintf (buf, sizeof (buf), "%.5f,%.5f,%d,%.3f,%d,%d;", n.start, n.length, n.row, n.velocity, n.inversion, n.source);
        else if (n.inversion >= 0)
            std::snprintf (buf, sizeof (buf), "%.5f,%.5f,%d,%.3f,%d;", n.start, n.length, n.row, n.velocity, n.inversion);
        else
            std::snprintf (buf, sizeof (buf), "%.5f,%.5f,%d,%.3f;", n.start, n.length, n.row, n.velocity);
        os << buf;
    }
    return os.str();
}

Pattern Pattern::fromString (const std::string& s)
{
    Pattern p;
    std::stringstream ss (s);
    std::string item;
    while (std::getline (ss, item, ';'))
    {
        SeqNote n;
        if (std::sscanf (item.c_str(), "%lf,%lf,%d,%f,%d,%d", &n.start, &n.length, &n.row, &n.velocity, &n.inversion, &n.source) >= 4)
            p.notes.push_back (n);
    }
    p.sortByTime();
    return p;
}
} // namespace cp
