#include "Screen_def.h"
#include <string.h>
#include <ctype.h>
#include <strings.h>

ScreenDef statDefs[MAX_STAT_DEFS];
ScreenDef gpio12Defs[MAX_STAT_DEFS];
ScreenDef speedDefs[MAX_SPEED_DEFS];
ScreenDef activeStat;
ScreenDef activeSpeed;

namespace {

struct Alias {
  const char* name;
  uint8_t param;
};
// Lowercase; the first name per parameter is the one shown on screen.
const Alias kAliases[] = {
    {"1s", P_1S},       {"2s", P_2S},         {"10s", P_10S},    {"0.5h", P_30MIN},
    {"30m", P_30MIN}, {".5h", P_30MIN}, {"1/2h", P_30MIN}, {"\xc2\xbdh", P_30MIN}, {"30min", P_30MIN}, {"1800s", P_30MIN},   {"1h", P_1H},      {"60m", P_1H},
    {"3600s", P_1H},    {"100m", P_100M},     {"250m", P_250M},  {"500m", P_500M},
    {"nm", P_NM},       {"1852m", P_NM},      {"mile", P_NM},    {"alfa", P_ALFA},
    {"alpha", P_ALFA},  {"alp", P_ALFA},      {"trk", P_TRK},    {"track", P_TRK},
    {"dist", P_DIST},   {"rdist", P_RDIST},   {"gate", P_GATE},  {"exit", P_EXIT},
    {"tdis", P_TDIS},   {"ttime", P_TTIME},   {"clock", P_CLOCK}, {"klok", P_CLOCK},
    {"time", P_CLOCK},  {"auto", P_AUTO},
};
const char* const kNames[P_COUNT] = {"", "1s", "2s", "10s", "0.5h", "1h",
                                     "100m", "250m", "500m", "NM", "Alfa", "Trk",
                                     "dist", "rdist", "gate", "exit", "tdis", "ttime", "clock", "auto"};
const char* const kVariants[V_COUNT] = {"", "act", "run", "max", "avg", "min"};

// Compact notation: one character per part, an optional lowercase variant.
//   1 2 X(10s) T(30 min) H(1 h) C(100m) Q(250m) D(500m) N(NM) A(Alfa) K(track)
//   S(distance) R(run distance) G(gate) E(exit) L(line) P(track time) O(clock)
//   c(act) r(run) m(max) a(avg) l(min = 5th of the top 5)
const char kCompactParts[] = "12XTHCQDNAKSRGELPOU";
const uint8_t kCompactParam[] = {P_1S,   P_2S,   P_10S, P_30MIN, P_1H,  P_100M, P_250M, P_500M, P_NM,
                                 P_ALFA, P_TRK,  P_DIST, P_RDIST, P_GATE, P_EXIT, P_TDIS, P_TTIME, P_CLOCK,
                                 P_AUTO};

uint8_t compactPart(char c) {
  const char* f = c ? strchr(kCompactParts, c) : nullptr;
  return f ? kCompactParam[f - kCompactParts] : P_NONE;
}
uint8_t compactVariant(char c) {
  switch (c) {
    case 'c': return V_ACT;
    case 'r': return V_RUN;
    case 'm': return V_MAX;
    case 'a': return V_AVG;
    case 'l': return V_MIN;
  }
  return V_DEFAULT;
}

// "(2rXm)": true and the parts/variants when the whole text is compact.
bool parseCompact(const char* a, const char* end, uint8_t* p, uint8_t* v) {  // p, v: MAX_SCREEN_PARAMS
  uint8_t k = 0;
  while (a < end) {
    if (*a == ' ') { a++; continue; }
    const uint8_t part = compactPart(*a++);
    if (part == P_NONE) return false;
    uint8_t var = V_DEFAULT;
    while (a < end && *a == ' ') a++;
    if (a < end && *a >= 'a' && *a <= 'z') {
      var = compactVariant(*a++);
      if (var == V_DEFAULT || !paramIsSpeed(part)) return false;
    }
    if (k < MAX_SCREEN_PARAMS) {
      p[k] = part;
      v[k] = var;
    }
    k++;
  }
  return k > 0;
}

uint8_t lookupVariant(const char* s, size_t n) {
  for (uint8_t v = V_ACT; v < V_COUNT; v++)
    if (strlen(kVariants[v]) == n && !strncasecmp(s, kVariants[v], n)) return v;
  return V_DEFAULT;
}

uint8_t lookup(const char* s, size_t n) {
  char low[8];
  if (n == 0 || n >= sizeof(low)) return P_NONE;
  for (size_t i = 0; i < n; i++) low[i] = tolower((unsigned char)s[i]);
  low[n] = 0;
  for (const Alias& a : kAliases)
    if (!strcmp(low, a.name)) return a.param;
  return P_NONE;
}

// Which parameters a screen accepts (the rest falls back to its default).
// Large speed screens accept every parameter in both places.
bool supports(bool stat, char code, uint8_t p, bool second, bool large = false) {
  if (p == P_NONE) return true;
  if (large) return !stat;
  if (p >= P_DIST) return false;  // only on large speed screens
  if (stat) {
    if (second) return false;
    if (code == '4' || statTop5(code)) return true;
    if (code == '7') return p == P_1S || p == P_2S || p == P_10S || (p >= P_100M && p <= P_ALFA);
    return false;
  }
  if (p == P_TRK) return false;  // track has no live run values
  if (code == '6') return true;
  if (second) return false;
  return code == '2' || code == 'A' || code == 'B';
}

bool isCode(char c) { return (c >= '1' && c <= '9') || (c >= 'A' && c <= 'Z'); }
bool isStyleLetter(char c) { return c == 'l' || c == 'b' || c == 't' || c == 'n' || c == 'a'; }

// Style letters l (large), b (bar), t (time), n (normal, no bar/time) and
// a (Alfa priority), in any order. Without l, b, t or n the template is the
// default (speed_large_font).
const char* readStyle(const char* s, ScreenDef& d) {
  const char* t = s;
  while (*t == ' ') t++;
  if (!isStyleLetter(*t)) return s;
  uint8_t set = 0;
  bool given = false;
  while (isStyleLetter(*t) || *t == ' ') {
    if (*t == 'l') set |= SS_LARGE;
    if (*t == 'b') set |= SS_BAR;
    if (*t == 't') set |= SS_TIME;
    if (*t == 'a') d.style |= SS_ALFA;
    given |= *t == 'l' || *t == 'b' || *t == 't' || *t == 'n';
    t++;
  }
  if (d.code == 'L') set |= SS_LARGE, given = true;  // L is always large
  if (given) d.style = (d.style & SS_ALFA) | SS_SET | set;
  return t;
}

}  // namespace

const char* paramName(uint8_t p) { return p < P_COUNT ? kNames[p] : ""; }
bool paramIsTime(uint8_t p) { return p >= P_1S && p <= P_1H; }
bool paramIsSpeed(uint8_t p) { return p >= P_1S && p <= P_TRK; }
const char* variantName(uint8_t v) { return v < V_COUNT ? kVariants[v] : ""; }
bool speedLarge(const ScreenDef& d, int largeFont) {
  return d.style & SS_SET ? (d.style & SS_LARGE) != 0 : largeFont >= 2;
}
bool speedBar(const ScreenDef& d, int largeFont) {
  return d.style & SS_SET ? (d.style & SS_BAR) != 0 : largeFont <= 1 || largeFont == 4;
}
bool speedClock(const ScreenDef& d, int largeFont) {
  return d.style & SS_SET ? (d.style & SS_TIME) != 0 : largeFont == 0;
}
uint8_t paramAt(const ScreenDef& d, int i) {
  return i == 0 ? d.p1 : i == 1 ? d.p2 : i < MAX_SCREEN_PARAMS ? d.p34[i - 2] : P_NONE;
}
uint8_t variantAt(const ScreenDef& d, int i) {
  return i == 0 ? d.v1 : i == 1 ? d.v2 : i < MAX_SCREEN_PARAMS ? d.v34[i - 2] : V_DEFAULT;
}

bool statTop5(char code) {
  return code == '5' || code == '8' || code == '9' || code == 'A' || code == 'F' || code == 'G';
}

uint8_t parseScreens(const char* text, ScreenDef* out, uint8_t max, bool stat, char fallback,
                     int largeFont) {
  uint8_t n = 0;
  const char* s = text ? text : "";
  while (*s && n < max) {
    const char c = *s++;
    if (!isCode(c)) continue;  // spaces, stray characters
    ScreenDef d;
    d.code = c;
    if (!stat && c == 'L') d.style = SS_SET | SS_LARGE;  // large screen, its values decide
    // Optional style letters before the brackets (compact: "6b(2rXm)").
    if (!stat) s = readStyle(s, d);
    // Optional "(a)" or "(a,b)": compact ("2rXm") or long ("2s.run,10s.max").
    uint8_t rawP[MAX_SCREEN_PARAMS] = {P_NONE, P_NONE, P_NONE, P_NONE};
    uint8_t rawV[MAX_SCREEN_PARAMS] = {V_DEFAULT, V_DEFAULT, V_DEFAULT, V_DEFAULT};
    const char* q = s;
    while (*q == ' ') q++;
    if (*q == '(') {
      const char* close = strchr(q, ')');
      const char* end = close ? close : q + strlen(q);
      const char* item = q + 1;
      if (parseCompact(item, end, rawP, rawV)) item = end;  // done, skip the long form
      uint8_t k = 0;
      while (item < end) {
        const char* comma = item;
        while (comma < end && *comma != ',') comma++;
        const char* a = item;
        const char* b = comma;
        while (a < b && *a == ' ') a++;
        while (b > a && b[-1] == ' ') b--;
        // The last dot separates the variant ("0.5h.max"), if a variant follows.
        const char* dot = b;
        while (dot > a && dot[-1] != '.') dot--;
        uint8_t v = V_DEFAULT;
        if (dot > a) v = lookupVariant(dot, b - dot);
        const char* nameEnd = v != V_DEFAULT ? dot - 1 : b;
        if (k < MAX_SCREEN_PARAMS) {
          rawP[k] = lookup(a, nameEnd - a);
          rawV[k] = v;
        }
        k++;
        item = comma + 1;
      }
      s = close ? close + 1 : end;
    }
    // Style letters may also follow the brackets ("6(2s.run,10s.max)lb").
    if (!stat) s = readStyle(s, d);
    const bool large = !stat && speedLarge(d, largeFont);
    // Large: up to 4 parameters, kept in order (empty or invalid ones skipped).
    uint8_t m = 0;
    for (uint8_t k = 0; k < (large ? MAX_SCREEN_PARAMS : 2); k++) {
      if (rawP[k] == P_NONE || !supports(stat, c, rawP[k], large ? m == 1 : k == 1, large)) continue;
      const uint8_t slot = large ? m++ : k;
      const uint8_t v = large && paramIsSpeed(rawP[k]) ? rawV[k] : V_DEFAULT;
      if (slot == 0) { d.p1 = rawP[k]; d.v1 = v; }
      else if (slot == 1) { d.p2 = rawP[k]; d.v2 = v; }
      else { d.p34[slot - 2] = rawP[k]; d.v34[slot - 2] = v; }
    }

    out[n++] = d;
    // Optional 'd': ranks 6-10 as the next screen (top 5 screens only).
    while (*s == ' ') s++;
    if (*s == 'd') {
      s++;
      if (stat && statTop5(c) && n < max) {
        d.page = 1;
        out[n++] = d;
      }
    }
  }
  if (n == 0) {
    out[0] = ScreenDef();
    out[0].code = fallback;
    n = 1;
  }
  return n;
}
