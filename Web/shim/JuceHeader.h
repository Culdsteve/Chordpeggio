#pragma once
// A very small stand-in for the parts of JUCE that the plug-in's preset, dice and parameter code
// uses, so that code compiles unchanged for the web version (WebAssembly), where JUCE isn't available.
// Only what Chordpeggio needs is here; it is not a general JUCE replacement.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#define jassert(x) ((void) 0)
#define jassertfalse ((void) 0)
#define JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(x)

namespace juce
{
using uint32 = unsigned int;
using uint = unsigned int;

template <typename T> T jlimit (T lo, T hi, T v) { return v < lo ? lo : (hi < v ? hi : v); }
template <typename T> T jmax (T a, T b) { return a < b ? b : a; }
template <typename T> T jmax (T a, T b, T c) { return jmax (jmax (a, b), c); }
template <typename T> T jmin (T a, T b) { return b < a ? b : a; }
template <typename T> T jmin (T a, T b, T c) { return jmin (jmin (a, b), c); }
inline int roundToInt (double v) { return (int) std::lround (v); }
template <typename... T> void ignoreUnused (const T&...) {}

class String
{
public:
    String() = default;
    String (const char* t) : s (t != nullptr ? t : "") {}
    String (const std::string& t) : s (t) {}
    String (char c) = delete;
    String (int v) : s (std::to_string (v)) {}
    String (unsigned v) : s (std::to_string (v)) {}
    String (long v) : s (std::to_string (v)) {}
    String (long long v) : s (std::to_string (v)) {}
    String (size_t v) : s (std::to_string (v)) {}
    String (float v, int decimals) : String ((double) v, decimals) {}
    String (double v, int decimals)
    {
        char b[64];
        std::snprintf (b, sizeof (b), "%.*f", decimals, v);
        s = b;
    }
    String (double v) : String (v, 3) {}

    const std::string& toStdString() const { return s; }
    const char* toRawUTF8() const { return s.c_str(); }
    int length() const { return (int) s.size(); }
    bool isEmpty() const { return s.empty(); }
    bool isNotEmpty() const { return ! s.empty(); }
    char operator[] (int i) const { return i >= 0 && i < (int) s.size() ? s[(size_t) i] : 0; }
    std::string::const_iterator begin() const { return s.begin(); }
    std::string::const_iterator end() const { return s.end(); }

    String& operator+= (const String& o) { s += o.s; return *this; }
    String& operator+= (const char* o) { s += o; return *this; }
    String& operator+= (char c) { s += c; return *this; }

    bool operator== (const String& o) const { return s == o.s; }
    bool operator!= (const String& o) const { return s != o.s; }
    bool operator== (const char* o) const { return s == (o != nullptr ? o : ""); }
    bool operator!= (const char* o) const { return ! (*this == o); }
    bool operator< (const String& o) const { return s < o.s; }

    static std::string lower (std::string t) { for (auto& c : t) c = (char) std::tolower ((unsigned char) c); return t; }
    String toLowerCase() const { return lower (s); }
    String toUpperCase() const { auto t = s; for (auto& c : t) c = (char) std::toupper ((unsigned char) c); return t; }
    bool equalsIgnoreCase (const String& o) const { return lower (s) == lower (o.s); }
    bool contains (const String& o) const { return s.find (o.s) != std::string::npos; }
    bool containsIgnoreCase (const String& o) const { return lower (s).find (lower (o.s)) != std::string::npos; }
    bool startsWith (const String& o) const { return s.compare (0, o.s.size(), o.s) == 0; }
    bool startsWithIgnoreCase (const String& o) const { return lower (s).compare (0, o.s.size(), lower (o.s)) == 0; }
    bool endsWith (const String& o) const { return s.size() >= o.s.size() && s.compare (s.size() - o.s.size(), o.s.size(), o.s) == 0; }
    int indexOf (const String& o) const { auto p = s.find (o.s); return p == std::string::npos ? -1 : (int) p; }
    int indexOfChar (char c) const { auto p = s.find (c); return p == std::string::npos ? -1 : (int) p; }
    String substring (int a) const { return a >= length() ? String() : String (s.substr ((size_t) std::max (0, a))); }
    String substring (int a, int b) const
    {
        a = std::max (0, a); b = std::min (length(), b);
        return b <= a ? String() : String (s.substr ((size_t) a, (size_t) (b - a)));
    }
    String fromFirstOccurrenceOf (const String& sub, bool include, bool ignoreCase) const
    {
        auto p = ignoreCase ? lower (s).find (lower (sub.s)) : s.find (sub.s);
        if (p == std::string::npos) return {};
        return s.substr (include ? p : p + sub.s.size());
    }
    String upToFirstOccurrenceOf (const String& sub, bool include, bool ignoreCase) const
    {
        auto p = ignoreCase ? lower (s).find (lower (sub.s)) : s.find (sub.s);
        if (p == std::string::npos) return *this;
        return s.substr (0, include ? p + sub.s.size() : p);
    }
    String fromLastOccurrenceOf (const String& sub, bool include, bool) const
    {
        auto p = s.rfind (sub.s);
        if (p == std::string::npos) return *this;
        return s.substr (include ? p : p + sub.s.size());
    }
    String upToLastOccurrenceOf (const String& sub, bool include, bool) const
    {
        auto p = s.rfind (sub.s);
        if (p == std::string::npos) return *this;
        return s.substr (0, include ? p + sub.s.size() : p);
    }
    String replace (const String& a, const String& b) const
    {
        if (a.isEmpty()) return *this;
        std::string r; size_t i = 0;
        for (;;)
        {
            auto p = s.find (a.s, i);
            if (p == std::string::npos) { r += s.substr (i); break; }
            r += s.substr (i, p - i); r += b.s; i = p + a.s.size();
        }
        return r;
    }
    String trim() const
    {
        size_t a = 0, b = s.size();
        while (a < b && std::isspace ((unsigned char) s[a])) ++a;
        while (b > a && std::isspace ((unsigned char) s[b - 1])) --b;
        return s.substr (a, b - a);
    }
    String trimEnd() const { size_t b = s.size(); while (b > 0 && std::isspace ((unsigned char) s[b - 1])) --b; return s.substr (0, b); }
    String trimStart() const { size_t a = 0; while (a < s.size() && std::isspace ((unsigned char) s[a])) ++a; return s.substr (a); }
    String trimCharactersAtEnd (const String& chars) const
    {
        size_t b = s.size();
        while (b > 0 && chars.s.find (s[b - 1]) != std::string::npos) --b;
        return s.substr (0, b);
    }
    String trimCharactersAtStart (const String& chars) const
    {
        size_t a = 0;
        while (a < s.size() && chars.s.find (s[a]) != std::string::npos) ++a;
        return s.substr (a);
    }
    String dropLastCharacters (int n) const { return substring (0, length() - n); }
    String paddedLeft (char c, int len) const { auto t = s; while ((int) t.size() < len) t.insert (t.begin(), c); return t; }
    String quoted() const { return "\"" + s + "\""; }
    int getIntValue() const { return std::atoi (s.c_str()); }
    float getFloatValue() const { return (float) std::atof (s.c_str()); }
    double getDoubleValue() const { return std::atof (s.c_str()); }
    char getLastCharacter() const { return s.empty() ? 0 : s.back(); }

    std::string s;
};

inline String operator+ (String a, const String& b) { a.s += b.s; return a; }
inline String operator+ (String a, const char* b) { a.s += b; return a; }
inline String operator+ (const char* a, const String& b) { return String (a) + b; }
inline String operator+ (String a, const std::string& b) { a.s += b; return a; }
inline String operator+ (const std::string& a, const String& b) { return String (a) + b; }
inline String operator+ (String a, char c) { a.s += c; return a; }
inline bool operator== (const char* a, const String& b) { return b == a; }
inline bool operator!= (const char* a, const String& b) { return b != a; }
inline String& operator<< (String& a, const String& b) { a.s += b.s; return a; }
inline String& operator<< (String& a, const char* b) { a.s += b; return a; }
inline String& operator<< (String& a, const std::string& b) { a.s += b; return a; }
inline String& operator<< (String& a, int v) { a.s += std::to_string (v); return a; }
inline String& operator<< (String& a, double v) { a.s += String (v, 2).s; return a; }
inline String& operator<< (String& a, char c) { a.s += c; return a; }

class StringArray
{
public:
    StringArray() = default;
    StringArray (std::initializer_list<const char*> l) { for (auto* t : l) a.push_back (t); }
    StringArray (const std::vector<String>& v) : a (v) {}
    int size() const { return (int) a.size(); }
    bool isEmpty() const { return a.empty(); }
    String operator[] (int i) const { return i >= 0 && i < size() ? a[(size_t) i] : String(); }
    String& getReference (int i) { return a[(size_t) i]; }
    void add (const String& t) { a.push_back (t); }
    void addArray (const StringArray& o) { for (auto& t : o.a) a.push_back (t); }
    bool addIfNotAlreadyThere (const String& t) { if (contains (t)) return false; a.push_back (t); return true; }
    bool contains (const String& t) const { return std::find (a.begin(), a.end(), t) != a.end(); }
    int indexOf (const String& t) const { auto it = std::find (a.begin(), a.end(), t); return it == a.end() ? -1 : (int) (it - a.begin()); }
    void remove (int i) { if (i >= 0 && i < size()) a.erase (a.begin() + i); }
    void clear() { a.clear(); }
    void sort (bool ignoreCase)
    {
        std::sort (a.begin(), a.end(), [ignoreCase] (const String& x, const String& y)
                   { return ignoreCase ? String::lower (x.s) < String::lower (y.s) : x.s < y.s; });
    }
    void trim() { for (auto& t : a) t = t.trim(); }
    void removeEmptyStrings (bool ignoreWhitespace = true)
    {
        a.erase (std::remove_if (a.begin(), a.end(), [ignoreWhitespace] (const String& t)
                                 { return ignoreWhitespace ? t.trim().isEmpty() : t.isEmpty(); }), a.end());
    }
    int addTokens (const String& text, const String& separators, const String& /*quotes*/)
    {
        int n = 0; std::string cur;
        for (char c : text.s)
        {
            if (separators.s.find (c) != std::string::npos) { a.push_back (cur); cur.clear(); ++n; }
            else cur += c;
        }
        a.push_back (cur); ++n;
        return n;
    }
    String joinIntoString (const String& sep) const
    {
        String r;
        for (size_t i = 0; i < a.size(); ++i) { if (i > 0) r += sep; r += a[i]; }
        return r;
    }
    std::vector<String>::const_iterator begin() const { return a.begin(); }
    std::vector<String>::const_iterator end() const { return a.end(); }
    std::vector<String>::iterator begin() { return a.begin(); }
    std::vector<String>::iterator end() { return a.end(); }
    std::vector<String> a;
};

class SpinLock
{
public:
    struct ScopedLockType { explicit ScopedLockType (const SpinLock&) {} };
    struct ScopedTryLockType { explicit ScopedTryLockType (const SpinLock&) {} bool isLocked() const { return true; } };
};

// ---- parameters ---------------------------------------------------------------------------
template <typename T>
struct NormalisableRange
{
    NormalisableRange() = default;
    NormalisableRange (T s, T e) : start (s), end (e) {}
    NormalisableRange (T s, T e, T i) : start (s), end (e), interval (i) {}
    NormalisableRange (T s, T e, T i, T sk) : start (s), end (e), interval (i), skew (sk) {}
    void setSkewForCentre (T centre)
    {
        if (centre > start && centre < end) skew = (T) (std::log (0.5) / std::log ((centre - start) / (end - start)));
    }
    T convertTo0to1 (T v) const
    {
        T p = jlimit ((T) 0, (T) 1, (v - start) / (end - start));
        return skew == (T) 1 ? p : (T) std::pow (p, skew);
    }
    T convertFrom0to1 (T p) const
    {
        p = jlimit ((T) 0, (T) 1, p);
        if (skew != (T) 1 && p > 0) p = (T) std::exp (std::log (p) / skew);
        return start + (end - start) * p;
    }
    T snapToLegalValue (T v) const
    {
        if (interval > 0) v = start + interval * (T) std::floor ((v - start) / interval + (T) 0.5);
        return jlimit (start, end, v);
    }
    T start = 0, end = 1, interval = 0, skew = 1;
};

struct ParameterID
{
    ParameterID() = default;
    ParameterID (const String& i, int v = 0) : id (i), version (v) {}
    ParameterID (const char* i, int v = 0) : id (i), version (v) {}
    String id;
    int version = 0;
};

struct AudioParameterFloatAttributes
{
    std::function<String (float, int)> toText;
    std::function<float (const String&)> fromText;
    AudioParameterFloatAttributes withStringFromValueFunction (std::function<String (float, int)> f) const { auto c = *this; c.toText = std::move (f); return c; }
    AudioParameterFloatAttributes withValueFromStringFunction (std::function<float (const String&)> f) const { auto c = *this; c.fromText = std::move (f); return c; }
};

struct AudioParameterIntAttributes
{
    std::function<String (int, int)> toText;
    std::function<int (const String&)> fromText;
    AudioParameterIntAttributes withStringFromValueFunction (std::function<String (int, int)> f) const { auto c = *this; c.toText = std::move (f); return c; }
    AudioParameterIntAttributes withValueFromStringFunction (std::function<int (const String&)> f) const { auto c = *this; c.fromText = std::move (f); return c; }
};

/** Every parameter: a range, a default and the plain value (what getRawParameterValue reads). */
class RangedAudioParameter
{
public:
    enum class Kind { Float, Int, Bool, Choice };
    RangedAudioParameter (const ParameterID& pid, const String& nm, NormalisableRange<float> r, float def, Kind k)
        : id (pid.id), name (nm), range (r), defaultPlain (r.snapToLegalValue (def)), kind (k)
    {
        value.store (defaultPlain);
    }
    virtual ~RangedAudioParameter() = default;
    const String& getParameterID() const { return id; }
    const String& getName() const { return name; }
    float convertTo0to1 (float plain) const { return range.convertTo0to1 (range.snapToLegalValue (plain)); }
    float convertFrom0to1 (float norm) const { return range.snapToLegalValue (range.convertFrom0to1 (norm)); }
    float getValue() const { return convertTo0to1 (value.load()); }
    float getDefaultValue() const { return convertTo0to1 (defaultPlain); }
    void setValue (float norm) { value.store (convertFrom0to1 (norm)); }
    void setValueNotifyingHost (float norm) { setValue (norm); }
    /** Sets the plain value (the web page's knobs and menus). */
    void setPlain (float plain) { value.store (range.snapToLegalValue (plain)); }
    float getPlain() const { return value.load(); }
    float getDefaultPlain() const { return defaultPlain; }
    virtual String getText (float plain) const = 0;

    String id, name;
    NormalisableRange<float> range;
    float defaultPlain;
    Kind kind;
    std::atomic<float> value { 0.0f };
    StringArray choices;   // Choice
};

class AudioParameterFloat : public RangedAudioParameter
{
public:
    AudioParameterFloat (const ParameterID& pid, const String& nm, NormalisableRange<float> r, float def,
                         AudioParameterFloatAttributes a = {})
        : RangedAudioParameter (pid, nm, r, def, Kind::Float), attr (std::move (a)) {}
    AudioParameterFloat (const ParameterID& pid, const String& nm, float lo, float hi, float def)
        : RangedAudioParameter (pid, nm, NormalisableRange<float> (lo, hi), def, Kind::Float) {}
    String getText (float v) const override { return attr.toText ? attr.toText (v, 0) : String (v, 2); }
    AudioParameterFloatAttributes attr;
};

class AudioParameterInt : public RangedAudioParameter
{
public:
    AudioParameterInt (const ParameterID& pid, const String& nm, int lo, int hi, int def, AudioParameterIntAttributes a = {})
        : RangedAudioParameter (pid, nm, NormalisableRange<float> ((float) lo, (float) hi, 1.0f), (float) def, Kind::Int), attr (std::move (a)) {}
    String getText (float v) const override { return attr.toText ? attr.toText (roundToInt (v), 0) : String (roundToInt (v)); }
    AudioParameterIntAttributes attr;
};

class AudioParameterBool : public RangedAudioParameter
{
public:
    AudioParameterBool (const ParameterID& pid, const String& nm, bool def)
        : RangedAudioParameter (pid, nm, NormalisableRange<float> (0.0f, 1.0f, 1.0f), def ? 1.0f : 0.0f, Kind::Bool) {}
    String getText (float v) const override { return v > 0.5f ? "On" : "Off"; }
};

class AudioParameterChoice : public RangedAudioParameter
{
public:
    AudioParameterChoice (const ParameterID& pid, const String& nm, const StringArray& items, int def)
        : RangedAudioParameter (pid, nm, NormalisableRange<float> (0.0f, (float) std::max (1, items.size() - 1), 1.0f), (float) def, Kind::Choice)
    {
        choices = items;
    }
    String getText (float v) const override { return choices[roundToInt (v)]; }
};

class AudioProcessor {};

class AudioProcessorValueTreeState
{
public:
    struct ParameterLayout
    {
        ParameterLayout() = default;
        template <typename It> ParameterLayout (It b, It e) { for (; b != e; ++b) params.push_back (std::move (*b)); }
        std::vector<std::unique_ptr<RangedAudioParameter>> params;
    };
    AudioProcessorValueTreeState (AudioProcessor&, void*, const String&, ParameterLayout layout)
        : params (std::move (layout.params))
    {
        for (auto& p : params) index[p->id.s] = p.get();
    }
    RangedAudioParameter* getParameter (const String& id) const
    {
        auto it = index.find (id.s);
        return it != index.end() ? it->second : nullptr;
    }
    std::atomic<float>* getRawParameterValue (const String& id) const
    {
        auto* p = getParameter (id);
        return p != nullptr ? &p->value : nullptr;
    }
    std::vector<std::unique_ptr<RangedAudioParameter>> params;
    std::unordered_map<std::string, RangedAudioParameter*> index;
};
} // namespace juce
