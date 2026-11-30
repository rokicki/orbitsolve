// relexact: exact cheapest solve of one wing orbit by the relative 3-cycle lines of relcycles.txt (one line per
// 3-cycle), tracking the frame.  State p in line coordinates (the relative state seen through the frame); a line
// with relative effect R and outer turns G lowers p when need(R o p) = need(p) - 1 and takes p to G (R o p) G^-1
// (the frame moves by G, so the remaining 3-cycles are seen conjugated).  Branch and bound over lowering lines
// (cheapest first), bound = cost + 5 x need.  Gives a lower bound on what the 3-cycle method can guarantee.
//
//   relexact RELCYCLES (--flip | --cycles "(a b c)(d e)..." | --stuck K [--n COUNT] [--seed S])
//     --flip     all 12 edges flipped (every partner pair swapped)
//     --stuck K  random products of K disjoint 3-cycles whose inverse costs 9, kept if every lowering 3-cycle costs 9
#include "certcube.h"
#include <algorithm>
#include <chrono>
#include <map>
#include <random>
#include <sstream>
#include <set>
#include <unordered_map>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
typedef std::array<int8_t, 24> P;
static int need(const int8_t *p) {
  bool s[24] = {};
  int o = 0;
  for (int k = 0; k < 24; k++) if (!s[k]) { int l = 0; for (int j = k; !s[j]; j = p[j]) s[j] = 1, l++; o += l & 1; }
  return (24 - o) / 2;
}
struct L { P R, G, Gi; int len; int a, b, c; std::string text; };  // R = 3-cycle a -> b -> c -> a
// O(1) lowering test.  q = t o p with t = (a b c) changes p only at u1 = p^-1(a) (q: -> b), u2 = p^-1(b) (-> c),
// u3 = p^-1(c) (-> a).  The q-cycles through them are made of the p-segments starting at b, c, a and running to the
// next of u1, u2, u3 along p; the other cycles are unchanged.  Returns the change in the number of odd cycles
// (need drops by 1 exactly when it is +2).
struct PI { int8_t pinv[24], cid[24], pos[24], clen[24]; };
static void mkPI(const int8_t *p, PI &I) {
  for (int x = 0; x < 24; x++) I.pinv[p[x]] = x, I.cid[x] = -1;
  int nc = 0;
  for (int x = 0; x < 24; x++) if (I.cid[x] < 0) { int l = 0; for (int j = x; I.cid[j] < 0; j = p[j]) I.cid[j] = nc, I.pos[j] = l++; I.clen[nc++] = l; }
}
static int oddDelta(const PI &I, int a, int b, int c) {
  const int u[3] = {I.pinv[a], I.pinv[b], I.pinv[c]};
  const int st[3] = {b, c, a};  // segment i starts at st[i] (the image of u[i] under q)
  int nxt[3], sl[3];
  for (int i = 0; i < 3; i++) {
    const int v = st[i], L = I.clen[I.cid[v]];
    int bd = 99, bk = -1;
    for (int k = 0; k < 3; k++) if (I.cid[u[k]] == I.cid[v]) { const int d = (I.pos[u[k]] - I.pos[v] + L) % L; if (d < bd) bd = d, bk = k; }
    nxt[i] = bk, sl[i] = bd + 1;  // segment i ends at u[bk], continues with segment bk
  }
  int dOdd = 0;
  bool seen[3] = {};
  for (int i = 0; i < 3; i++) if (!seen[i]) { int l = 0; for (int j = i; !seen[j]; j = nxt[j]) seen[j] = 1, l += sl[j]; dOdd += l & 1; }
  int cids[3] = {I.cid[a], I.cid[b], I.cid[c]};
  for (int i = 0; i < 3; i++) { bool dup = false; for (int j = 0; j < i; j++) dup |= cids[j] == cids[i]; if (!dup) dOdd -= I.clen[cids[i]] & 1; }
  return dOdd;
}
static std::vector<L> lines;
static int best, minLen = 5;
static long nodes;
static int cap = 0;  // --cap C: only ask whether a solve of <= C exists; stop at the first one
static bool stopNow = false;
static long nodeLimit = 0;  // --nodelimit N: give up on a state after N nodes (reported UNDECIDED)
static std::vector<int> path, bestPath;

// ---- relaxed bound: the partner relation (two wings on one edge) is preserved by outer turns, so it does not drift
// with the frame.  Every lowering 3-cycle containing a partner pair costs >= hardMin (7) at any frame, every other
// one >= easyMin (5, or 6 with --five6).  krel(p) = least number of partner-type steps in any sequence of lowering
// 3-cycles solving p (frame ignored) is invariant under conjugation by partner-preserving relabelings, so it is
// memoized on a canonical form.  h(p) = easyMin * need + (hardMin - easyMin) * krel(p) is admissible.
static int partnerOf[24];
static int hardMin = 7;
typedef std::array<uint8_t, 72> Key;
struct KeyHash { size_t operator()(const Key &k) const { size_t h = 1469598103934665603ull; for (auto c : k) h = (h ^ c) * 1099511628211ull; return h; } };
static std::unordered_map<Key, int8_t, KeyHash> kmemo;
static Key canon(const P &p) {
  int pinv[24];
  for (int x = 0; x < 24; x++) pinv[p[x]] = x;
  int comp[24];
  for (int x = 0; x < 24; x++) comp[x] = -1;
  std::vector<std::vector<uint8_t>> codes;
  for (int s0 = 0; s0 < 24; s0++) {
    if (comp[s0] >= 0) continue;
    std::vector<int> mem;  // the component of s0
    comp[s0] = s0, mem.push_back(s0);
    for (size_t i = 0; i < mem.size(); i++) {
      const int v = mem[i], nb[3] = {p[v], pinv[v], partnerOf[v]};
      for (int w : nb) if (comp[w] < 0) comp[w] = s0, mem.push_back(w);
    }
    const int m = mem.size();
    std::vector<uint8_t> best, cur(2 * m + 1);
    for (int s : mem) {
      int lab[24], order[24], len = 0;
      for (int v : mem) lab[v] = -1;
      lab[s] = 0, order[len++] = s;
      for (int i = 0; i < len; i++) {
        const int v = order[i], nb[3] = {p[v], pinv[v], partnerOf[v]};
        for (int w : nb) if (lab[w] < 0) lab[w] = len, order[len++] = w;
      }
      cur[0] = m;
      for (int i = 0; i < m; i++) cur[1 + 2 * i] = lab[p[order[i]]], cur[2 + 2 * i] = lab[partnerOf[order[i]]];
      if (best.empty() || cur < best) best = cur;
    }
    codes.push_back(best);
  }
  std::sort(codes.begin(), codes.end());
  Key k;
  k.fill(255);
  size_t o = 0;
  for (auto &c : codes) for (auto b : c) k[o++] = b;
  return k;
}
struct T3 { int a, b, c; bool partner; };
static std::vector<T3> all3;
static long kNodes;
static int krel(const P &p, int nb) {
  if (nb == 0) return 0;
  const Key key = canon(p);
  auto it = kmemo.find(key);
  if (it != kmemo.end()) return it->second;
  kNodes++;
  int best = 99;
  for (int pass = 0; pass < 2 && best > 0; pass++)  // 3-edge steps first, then partner steps
    for (auto &t : all3) {
      if (t.partner != (pass == 1)) continue;
      if (pass == 1 && best <= 1) break;
      P q = p;  // q[x] = t[p[x]]
      for (int x = 0; x < 24; x++) { const int y = p[x]; q[x] = y == t.a ? t.b : y == t.b ? t.c : y == t.c ? t.a : y; }
      if (need(q.data()) != nb - 1) continue;
      const int v = pass + krel(q, nb - 1);
      if (v < best) best = v;
      if (best == 0) break;
    }
  kmemo[key] = best;
  return best;
}
// d-step lookahead: least total cost of d lowering steps from p (or to solved), lines up to cheapest + slack
static int laSlack = 2;
static int lookahead(const P &p, int d, int *first) {
  const int nb = need(p.data());
  if (nb == 0 || d == 0) return 0;
  int mn = 99, bestV = 999;
  for (size_t i = 0; i < lines.size(); i++) {
    const L &l = lines[i];
    if (l.len > mn + laSlack) break;
    P q;
    for (int x = 0; x < 24; x++) q[x] = l.R[p[x]];
    if (need(q.data()) != nb - 1) continue;
    if (mn == 99) mn = l.len;
    P r;
    for (int x = 0; x < 24; x++) r[l.G[x]] = l.G[q[x]];
    const int v = l.len + lookahead(r, d - 1, nullptr);
    if (v < bestV) { bestV = v; if (first) *first = i; }
  }
  return bestV;
}
// budgeted version: kmemo2 holds (value, exact?) where a non-exact value is a proven lower bound.  kAtMost(p, j):
// is there a lowering sequence with <= j partner-type steps?  Only complete failures are recorded, so an abort
// (budget spent) leaves every recorded bound valid; krelLB returns the largest proven lower bound.
static std::unordered_map<Key, std::pair<int8_t, bool>, KeyHash> kmemo2;
static long kBudget, kBudgetPer = 20000;
static bool kAbort;
static bool kAtMost(const P &p, int nb, int j) {
  if (nb == 0) return true;
  if (j < 0) return false;
  const Key key = canon(p);
  auto it = kmemo2.find(key);
  if (it != kmemo2.end()) { if (it->second.second) return it->second.first <= j; if (it->second.first > j) return false; }
  if (--kBudget < 0) { kAbort = true; return false; }
  PI I;
  mkPI(p.data(), I);
  for (int pass = 0; pass < 2; pass++) {
    if (pass == 1 && j == 0) break;
    for (auto &t : all3) {
      if (t.partner != (pass == 1)) continue;
      if (oddDelta(I, t.a, t.b, t.c) != 2) continue;
      P q;
      for (int x = 0; x < 24; x++) { const int y = p[x]; q[x] = y == t.a ? t.b : y == t.b ? t.c : y == t.c ? t.a : y; }
      if (kAtMost(q, nb - 1, j - pass)) return true;
      if (kAbort) return false;
    }
  }
  auto &m = kmemo2[key];
  if (!m.second && m.first < j + 1) m = {(int8_t)(j + 1), false};
  return false;
}
static int krelLB(const P &p, int nb) {
  if (nb == 0) return 0;
  const Key key = canon(p);
  int j = 0;
  auto it = kmemo2.find(key);
  if (it != kmemo2.end()) { if (it->second.second) return it->second.first; j = it->second.first; }
  for (; j <= nb; j++) {
    kBudget = kBudgetPer, kAbort = false;
    const bool r = kAtMost(p, nb, j);
    if (kAbort) return j;  // kAtMost(j - 1) failed completely (or j came from the memo)
    if (r) { kmemo2[key] = {(int8_t)j, true}; return j; }
  }
  return nb;
}
static int hRel(const P &p, int nb) { return minLen * nb + (hardMin - minLen) * krelLB(p, nb); }
static bool useRel = true;

static void dfs(const P &p, int cost) {
  nodes++;
  if (nodeLimit && nodes > nodeLimit) stopNow = true;
  if (stopNow) return;
  const int nb = need(p.data());
  if (nb == 0) { if (cost < best) best = cost, bestPath = path; if (cap) stopNow = true; return; }
  if (cost + (useRel ? hRel(p, nb) : minLen * nb) >= best) return;
  struct Ch { int f, i; P r; };
  std::vector<Ch> ch;
  PI I;
  mkPI(p.data(), I);
  for (size_t i = 0; i < lines.size(); i++) {  // sorted by length
    const L &l = lines[i];
    if (cost + l.len + minLen * (nb - 1) >= best) break;
    if (oddDelta(I, l.a, l.b, l.c) != 2) continue;
    P q;
    for (int x = 0; x < 24; x++) q[x] = l.R[p[x]];
    Ch c;  // G q G^-1: r[G[x]] = G[q[x]]
    for (int x = 0; x < 24; x++) c.r[l.G[x]] = l.G[q[x]];
    c.i = i;
    c.f = l.len + (useRel ? hRel(c.r, nb - 1) : minLen * (nb - 1));
    if (cost + c.f < best) ch.push_back(c);
  }
  std::stable_sort(ch.begin(), ch.end(), [](const Ch &a, const Ch &b) { return a.f < b.f; });
  for (auto &c : ch) {
    if (stopNow || cost + c.f >= best) break;
    path.push_back(c.i);
    dfs(c.r, cost + lines[c.i].len);
    path.pop_back();
  }
}

int main(int argc, char **argv) {
  setvbuf(stdout, nullptr, _IOLBF, 0);
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  if (argc < 3) { fprintf(stderr, "usage: relexact RELCYCLES (--flip | --cycles TEXT | --stuck K [--n COUNT] [--seed S])\n"); return 1; }
  cc::Cube C6(6);
  const auto wf = cc::wingFacelets(C6, 2);
  std::vector<int> in6(C6.pos.size(), -1);
  for (int k = 0; k < 24; k++) in6[wf[k]] = k;
  int mw[6][3][4][24];
  for (int f = 0; f < 6; f++) for (int d = 1; d <= 2; d++) for (int a = 1; a <= 3; a++) for (int k = 0; k < 24; k++) { int i = wf[k]; for (int q = 0; q < a; q++) i = C6.perms[f][d - 1][i]; mw[f][d][a][k] = in6[i]; }
  std::map<std::array<int, 3>, int> eid;
  int edge[24];
  for (int k = 0; k < 24; k++) {
    auto p = C6.pos[wf[k]]; auto n = C6.nrm[wf[k]];
    std::array<int, 3> c = {p[0] - n[0], p[1] - n[1], p[2] - n[2]};
    std::array<int, 3> e = {std::abs(c[0]) == 5 ? c[0] : 0, std::abs(c[1]) == 5 ? c[1] : 0, std::abs(c[2]) == 5 ? c[2] : 0};
    auto it = eid.find(e);
    if (it == eid.end()) { int id = eid.size(); eid[e] = id; edge[k] = id; } else edge[k] = it->second;
  }
  for (int a = 0; a < 24; a++) for (int b = 0; b < 24; b++) if (a != b && edge[a] == edge[b]) partnerOf[a] = b;
  for (int a = 0; a < 24; a++) for (int b = a + 1; b < 24; b++) for (int c = b + 1; c < 24; c++) {
    const bool pt = edge[a] == edge[b] || edge[a] == edge[c] || edge[b] == edge[c];
    all3.push_back({a, b, c, pt}), all3.push_back({a, c, b, pt});
  }
  FILE *f = fopen(argv[1], "r");
  if (!f) { fprintf(stderr, "cannot open %s\n", argv[1]); return 1; }
  char buf[4096];
  while (fgets(buf, sizeof buf, f)) {
    std::string s = buf;
    while (!s.empty() && s.back() == '\n') s.pop_back();
    std::vector<cc::Mv> mv;
    if (s.empty() || s[0] == '#' || !cc::parseMoves(s, mv)) continue;
    int W[24], G[24], Gi[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : mv) { for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]]; if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]]; }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    L l;
    for (int k = 0; k < 24; k++) l.R[k] = Gi[W[k]], l.G[k] = G[k], l.Gi[k] = Gi[k];
    l.len = mv.size();
    l.text = s;
    { int a = -1; for (int k = 0; k < 24; k++) if (l.R[k] != k) { a = k; break; }
      if (a < 0 || l.R[l.R[l.R[a]]] != a) { fprintf(stderr, "line is not a 3-cycle: %s\n", s.c_str()); return 1; }
      l.a = a, l.b = l.R[a], l.c = l.R[l.b]; }
    lines.push_back(l);
  }
  fclose(f);
  std::stable_sort(lines.begin(), lines.end(), [](const L &a, const L &b) { return a.len < b.len; });
  {  // self-test of oddDelta against direct cycle counting on random permutations
    std::mt19937_64 rg(12345);
    for (int it = 0; it < 20000; it++) {
      P p; for (int k = 0; k < 24; k++) p[k] = k;
      for (int k = 23; k > 0; k--) std::swap(p[k], p[rg() % (k + 1)]);
      PI I; mkPI(p.data(), I);
      auto &t = all3[rg() % all3.size()];
      P q; for (int x = 0; x < 24; x++) { const int y = p[x]; q[x] = y == t.a ? t.b : y == t.b ? t.c : y == t.c ? t.a : y; }
      if (2 * (need(p.data()) - need(q.data())) != oddDelta(I, t.a, t.b, t.c)) { fprintf(stderr, "oddDelta self-test FAILED\n"); return 1; }
    }
  }
  std::vector<P> states;
  std::vector<std::string> names;
  int count = 5;
  unsigned seed = 1;
  int stuckK = 0, randomNeed = 0;
  long climb = 0;
  std::string compareFn;
  long verifyN = 0;
  long kfracN = 0;  // --kfrac N: random even perms; frame-free proof <= 84 when a lowering sequence has k partner steps with 7(need-k)+9k <= 84  // --verify N [--seed S]: random even permutations; need <= 9 skipped (<= 81); greedy, else b&b capped at 84
  std::string capFn;  // --capfile FILE C [--part K/M]: for each state in FILE (cycle notation after the first '('), is there a solve <= C?
  int capC = 0, partK = 0, partM = 1;  // --compare FILE: for each saved state with greedy > 84, greedy's steps vs a solve <= 84
  std::string saveFn;  // --save FILE G: climb appends every distinct state with greedy >= G (cycles + greedy + exact <= 84?)
  int saveMin = 999;
  for (int i = 2; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--n" && i + 1 < argc) count = atoi(argv[++i]);
    else if (o == "--seed" && i + 1 < argc) seed = atoi(argv[++i]);
    else if (o == "--stuck" && i + 1 < argc) stuckK = atoi(argv[++i]);
    else if (o == "--norel") useRel = false;
    else if (o == "--climb" && i + 1 < argc) climb = atol(argv[++i]);
    else if (o == "--compare" && i + 1 < argc) compareFn = argv[++i];
    else if (o == "--verify" && i + 1 < argc) verifyN = atol(argv[++i]);
    else if (o == "--kfrac" && i + 1 < argc) kfracN = atol(argv[++i]);
    else if (o == "--capfile" && i + 2 < argc) capFn = argv[++i], capC = atoi(argv[++i]);
    else if (o == "--kbudget" && i + 1 < argc) kBudgetPer = atol(argv[++i]);
    else if (o == "--nodelimit" && i + 1 < argc) nodeLimit = atol(argv[++i]);
    else if (o == "--part" && i + 1 < argc) sscanf(argv[++i], "%d/%d", &partK, &partM);
    else if (o == "--save" && i + 2 < argc) saveFn = argv[++i], saveMin = atoi(argv[++i]);
    else if (o == "--cap" && i + 1 < argc) cap = atoi(argv[++i]);
    else if (o == "--random" && i + 1 < argc) randomNeed = atoi(argv[++i]);
    else if (o == "--five6") { for (auto &l : lines) if (l.len == 5) l.len = 6; minLen = 6; }
    else if (o == "--remap" && i + 1 < argc) {  // --remap 5:6,7:8 : cost model; the bound's minima are recomputed
      int mp[32];
      for (int c = 0; c < 32; c++) mp[c] = c;
      std::string t = argv[++i];
      for (size_t q = 0; q < t.size();) { int a, b, n; if (sscanf(t.c_str() + q, "%d:%d%n", &a, &b, &n) != 2) break; mp[a] = b; q += n; if (q < t.size() && t[q] == ',') q++; }
      for (auto &l : lines) l.len = mp[l.len];
      std::stable_sort(lines.begin(), lines.end(), [](const L &a, const L &b) { return a.len < b.len; });
      int eMin = 99, pMin = 99;
      for (auto &l : lines) { const bool pt = edge[l.a] == edge[l.b] || edge[l.a] == edge[l.c] || edge[l.b] == edge[l.c]; (pt ? pMin : eMin) = std::min(pt ? pMin : eMin, l.len); }
      minLen = std::min(eMin, pMin), hardMin = pMin;
      printf("  cost model %s: three-edge minimum %d, partner minimum %d\n", t.c_str(), eMin, pMin);
    }
    else if (o == "--flip11") {  // 10 edges flipped, the other two: partner 3-cycle (a a' b) and b' fixed
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      for (int a = 0; a < 24; a++) for (int b = a + 1; b < 24; b++) if (edge[a] == edge[b] && edge[a] < 10) p[a] = b, p[b] = a;
      int w10[2], w11[2], n10 = 0, n11 = 0;
      for (int k = 0; k < 24; k++) { if (edge[k] == 10) w10[n10++] = k; if (edge[k] == 11) w11[n11++] = k; }
      p[w10[0]] = w10[1], p[w10[1]] = w11[0], p[w11[0]] = w10[0];
      states.push_back(p), names.push_back("10 flipped + partner 3-cycle");
    } else if (o == "--flip") {
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      for (int a = 0; a < 24; a++) for (int b = a + 1; b < 24; b++) if (edge[a] == edge[b]) p[a] = b, p[b] = a;
      states.push_back(p), names.push_back("all 12 edges flipped");
    } else if (o == "--cycles" && i + 1 < argc) {
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      std::string t = argv[++i];
      for (char &c : t) if (c == '(' || c == ')') c = c == '(' ? '[' : ']';
      size_t pos = 0;
      while ((pos = t.find('[', pos)) != std::string::npos) {
        const size_t e = t.find(']', pos);
        std::istringstream in(t.substr(pos + 1, e - pos - 1));
        std::vector<int> c;
        int x;
        while (in >> x) c.push_back(x);
        for (size_t j = 0; j < c.size(); j++) p[c[j]] = c[(j + 1) % c.size()];
        pos = e;
      }
      states.push_back(p), names.push_back(argv[i]);
    } else { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
  }
  if (randomNeed) {  // random even permutations of the given need
    std::mt19937_64 rng(seed);
    long tries = 0;
    while ((int)states.size() < count) {
      tries++;
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      for (int k = 23; k > 0; k--) std::swap(p[k], p[rng() % (k + 1)]);
      if (need(p.data()) != randomNeed) continue;
      bool sn[24] = {};
      int cyc = 0;
      for (int k = 0; k < 24; k++) if (!sn[k]) { cyc++; for (int j = k; !sn[j]; j = p[j]) sn[j] = 1; }
      if ((24 - cyc) & 1) continue;
      states.push_back(p), names.push_back("random need " + std::to_string(randomNeed) + " #" + std::to_string(states.size()));
    }
  }
  if (stuckK) {
    std::vector<int> nine;
    for (size_t i = 0; i < lines.size(); i++) if (lines[i].len == 9) nine.push_back(i);
    std::mt19937_64 rng(seed);
    long tries = 0;
    while ((int)states.size() < count && tries < 10000000) {
      tries++;
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      bool used[24] = {}, ok = true;
      for (int j = 0; j < stuckK && ok; j++) {
        const L &l = lines[nine[rng() % nine.size()]];
        // the state's 3-cycle is the inverse of the line's: p gets R^-1 on its points
        for (int k = 0; k < 24; k++) if (l.R[k] != k) { if (used[k]) ok = false; }
        if (!ok) break;
        for (int k = 0; k < 24; k++) if (l.R[k] != k) used[k] = true, p[l.R[k]] = k;
      }
      if (!ok) continue;
      const int nb = need(p.data());
      int mn = 99;
      for (auto &l : lines) { P q; for (int x = 0; x < 24; x++) q[x] = l.R[p[x]]; if (need(q.data()) == nb - 1) mn = std::min(mn, l.len); }
      if (mn != 9) continue;
      states.push_back(p), names.push_back("stuck product of " + std::to_string(stuckK) + " (try " + std::to_string(tries) + ")");
    }
  }
  auto greedyOf = [&](P p) {
    int c = 0;
    while (need(p.data())) {
      const int n0 = need(p.data());
      for (auto &l : lines) {
        P q;
        for (int x = 0; x < 24; x++) q[x] = l.R[p[x]];
        if (need(q.data()) != n0 - 1) continue;
        for (int x = 0; x < 24; x++) p[l.G[x]] = l.G[q[x]];
        c += l.len;
        break;
      }
    }
    return c;
  };
  // step description: cost, type (P = partner pair inside, with the third wing's edge relation to the pair's edge:
  // adj / skew / opp(osite) / sfo (same-face opposite); E = three edges)
  std::map<std::array<int, 3>, int> dummy;
  auto edgeVec = [&](int e) { for (int k = 0; k < 24; k++) if (edge[k] == e) { auto p = C6.pos[wf[k]]; auto n = C6.nrm[wf[k]]; std::array<int, 3> c = {p[0] - n[0], p[1] - n[1], p[2] - n[2]}; for (auto &x : c) if (std::abs(x) != 5) x = 0; return c; } return std::array<int, 3>{}; };
  auto desc = [&](const P &p, int li) {
    // the 3-cycle as seen in the current state's coordinates is the line's R; describe by edges of its points
    const L &l = lines[li];
    int pts[3], np = 0;
    for (int k = 0; k < 24; k++) if (l.R[k] != k && np < 3) pts[np++] = k;
    (void)p;
    char buf[64];
    int e0 = edge[pts[0]], e1 = edge[pts[1]], e2 = edge[pts[2]];
    if (e0 != e1 && e0 != e2 && e1 != e2) { snprintf(buf, sizeof buf, "%dE", l.len); return std::string(buf); }
    int pe = e0 == e1 ? e0 : e0 == e2 ? e0 : e1, xe = e0 == e1 ? e2 : e0 == e2 ? e1 : e0;
    auto a = edgeVec(pe), b = edgeVec(xe);
    int dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];  // 50 shares a face direction (adjacent or same-face-opposite), -50.. etc
    int same = 0, opp = 0;
    for (int i = 0; i < 3; i++) if (a[i] && b[i]) { if (a[i] == b[i]) same++; else opp++; }
    const char *rel = same == 1 && opp == 0 ? "adj" : same == 0 && opp == 0 ? "skew" : opp == 2 ? "opp" : "sfo";
    (void)dot;
    snprintf(buf, sizeof buf, "%dP%s", l.len, rel);
    return std::string(buf);
  };
  if (getenv("RELEXACT_CLASSIFY")) {  // cost table by type: three-edge, or partner pair + third wing's edge relation
    std::map<std::string, std::map<int, int>> tab;
    for (auto &l : lines) {
      const int e0 = edge[l.a], e1 = edge[l.b], e2 = edge[l.c];
      std::string ty;
      if (e0 != e1 && e0 != e2 && e1 != e2) ty = "three edges";
      else {
        const int pe = e0 == e1 ? e0 : e0 == e2 ? e0 : e1, xe = e0 == e1 ? e2 : e0 == e2 ? e1 : e0;
        auto A = edgeVec(pe), B = edgeVec(xe);
        int same = 0, opp = 0, shared = 0;
        for (int i = 0; i < 3; i++) if (A[i] && B[i]) { shared++; if (A[i] == B[i]) same++; else opp++; }
        ty = shared == 2 ? (opp == 2 ? "partner + opposite (parallel)" : "partner + same-face parallel") : same == 1 ? "partner + adjacent (corner)" : "partner + skew";
        if (shared == 2) {  // rotate the cycle to p1 -> p2 -> x (p1, p2 partners); compare x's position along the axis
          int cyc[3] = {l.a, l.b, l.c};
          while (edge[cyc[0]] != edge[cyc[1]]) { int t = cyc[0]; cyc[0] = cyc[1]; cyc[1] = cyc[2]; cyc[2] = t; }
          int ax = 0;
          for (int i = 0; i < 3; i++) if (!A[i]) ax = i;
          auto along = [&](int k) { return C6.pos[wf[k]][ax]; };
          ty += along(cyc[2]) == along(cyc[0]) ? ", x level with p1 (p1->p2->x)" : ", x level with p2 (p1->p2->x)";
        }
      }
      tab[ty][l.len]++;
      { static std::map<std::string, int> shown; std::string k = ty + std::to_string(l.len); if (shown[k]++ < 3) printf("  example %-60s %d: %s\n", ty.c_str(), l.len, l.text.c_str()); }
    }
    for (auto &[ty, m] : tab) { printf("%-32s", ty.c_str()); for (auto &[c, n] : m) printf("  %d:%d", c, n); printf("\n"); }
    return 0;
  }
  if (kfracN) {
    std::mt19937_64 rng(seed);
    std::map<int, std::array<long, 3>> st;  // need -> {total, proved frame-free, undecided by budget}
    for (long it = 0; it < kfracN; it++) {
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      for (int k = 23; k > 0; k--) std::swap(p[k], p[rng() % (k + 1)]);
      { bool sn[24] = {}; int cyc = 0; for (int k = 0; k < 24; k++) if (!sn[k]) { cyc++; for (int j = k; !sn[j]; j = p[j]) sn[j] = 1; }
        if ((24 - cyc) & 1) std::swap(p[0], p[1]); }
      const int nb = need(p.data());
      auto &a = st[nb];
      a[0]++;
      const int kmax = (84 - 7 * nb) / 2;  // 7(n-k) + 9k <= 84
      if (kmax >= nb) { a[1]++; continue; }
      if (getenv("KFRAC_ONLY12") && nb != 12) { a[0]--; continue; }
      kBudget = kBudgetPer, kAbort = false;
      if (kAtMost(p, nb, kmax)) a[1]++;
      else if (kAbort) a[2]++;
    }
    for (auto &[n, a] : st) printf("need %2d: %8ld states, frame-free <= 84: %8ld (%.4f%%), budget out %ld, rest need geometry: %ld\n", n, a[0], a[1], 100.0 * a[1] / a[0], a[2], a[0] - a[1] - a[2]);
    return 0;
  }
  if (verifyN) {
    std::mt19937_64 rng(seed);
    long earlyOk = 0;
    long skipped = 0, greedyOk = 0, bbOk = 0, fail = 0, undecided = 0;
    std::map<int, long> needHist, greedyHist;
    const double t0 = now();
    double last = t0;
    for (long it = 0; it < verifyN; it++) {
      if ((it & 65535) == 0 && now() - last > 120) { last = now(); printf("  ... %ld permutations, %.0f/s, b&b %ld, FAIL %ld\n", it, it / (now() - t0), bbOk, fail); fflush(stdout); }
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      for (int k = 23; k > 0; k--) std::swap(p[k], p[rng() % (k + 1)]);
      { bool sn[24] = {}; int cyc = 0; for (int k = 0; k < 24; k++) if (!sn[k]) { cyc++; for (int j = k; !sn[j]; j = p[j]) sn[j] = 1; }
        if ((24 - cyc) & 1) std::swap(p[0], p[1]); }  // make it even
      const int nb = need(p.data());
      needHist[nb]++;
      if (nb <= 9) { skipped++; continue; }
      // greedy with the O(1) lowering test
      // proved: the cheapest lowering step costs <= 7 at need 12, <= 8 at need 10 and 11, <= 9 always
      auto ub = [](int r) { int u = 0; for (int k = 1; k <= r; k++) u += k == 12 ? 7 : k >= 10 ? 8 : 9; return u; };
      P q0 = p;
      int c = 0;
      bool early = false;
      for (int n0 = nb; n0 > 0; n0--) {
        if (c + ub(n0) <= 84) { early = true; break; }
        PI I;
        mkPI(q0.data(), I);
        for (auto &l : lines) {
          if (oddDelta(I, l.a, l.b, l.c) != 2) continue;
          P q;
          for (int x = 0; x < 24; x++) q[x] = l.R[q0[x]];
          for (int x = 0; x < 24; x++) q0[l.G[x]] = l.G[q[x]];
          c += l.len;
          break;
        }
      }
      if (early) { earlyOk++; continue; }
      greedyHist[c]++;
      if (c <= 84) { greedyOk++; continue; }
      best = 85, stopNow = false, nodes = 0, path.clear(), bestPath.clear();
      const int sc = cap; cap = 84; dfs(p, 0); cap = sc;
      if (nodeLimit && nodes > nodeLimit) { undecided++; printf("UNDECIDED:"); }
      else if (stopNow) { bbOk++; continue; }
      else { fail++; printf("FAIL (no solve <= 84):"); }
      for (int x = 0; x < 24; x++) printf(" %d", p[x]);
      printf("\n");
      if (now() - last > 60) { last = now(); }
    }
    const double dt = now() - t0;
    printf("%ld permutations in %.1fs (%.0f/s): skipped (need <= 9) %ld, greedy stopped early (cost + proved bound <= 84) %ld, greedy <= 84 %ld, b&b <= 84 %ld, undecided %ld, FAIL %ld\n", verifyN, dt, verifyN / dt, skipped, earlyOk, greedyOk, bbOk, undecided, fail);
    printf("need:");
    for (auto &[k, n] : needHist) printf(" %d:%ld", k, n);
    printf("\ngreedy:");
    for (auto &[k, n] : greedyHist) printf(" %d:%ld", k, n);
    printf("\n");
    return 0;
  }
  if (!capFn.empty()) {
    FILE *cf = fopen(capFn.c_str(), "r");
    if (!cf) { fprintf(stderr, "cannot open %s\n", capFn.c_str()); return 1; }
    char lb[1024];
    long n = 0, yes = 0, no = 0, und = 0;
    const double t0 = now();
    double last = t0;
    while (fgets(lb, sizeof lb, cf)) {
      if (!strchr(lb, '(')) continue;
      if (n++ % partM != partK) continue;
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      std::string t = strchr(lb, '(');
      size_t pos = 0;
      while ((pos = t.find('(', pos)) != std::string::npos) {
        const size_t e = t.find(')', pos);
        std::istringstream in(t.substr(pos + 1, e - pos - 1));
        std::vector<int> c;
        int x;
        while (in >> x) c.push_back(x);
        for (size_t j = 0; j < c.size(); j++) p[c[j]] = c[(j + 1) % c.size()];
        pos = e;
      }
      best = capC + 1, stopNow = false, nodes = 0, path.clear(), bestPath.clear();
      const int sc = cap; cap = capC; dfs(p, 0); cap = sc;
      if (nodeLimit && nodes > nodeLimit) { und++; while (strlen(lb) && lb[strlen(lb) - 1] == '\n') lb[strlen(lb) - 1] = 0; printf("UNDECIDED after %ld nodes: %s\n", nodeLimit, lb); }
      else if (stopNow) yes++;
      else { no++; while (strlen(lb) && lb[strlen(lb) - 1] == '\n') lb[strlen(lb) - 1] = 0; printf("NO SOLVE <= %d (%ld nodes): %s\n", capC, nodes, lb); }
      if (now() - last > 120) { last = now(); printf("  ... %ld states, %ld with a solve <= %d, %ld without, %ld undecided, %.0fs\n", yes + no + und, yes, capC, no, und, now() - t0); }
    }
    printf("done: %ld states, %ld with a solve <= %d, %ld without, %ld undecided (%.0fs)\n", yes + no + und, yes, capC, no, und, now() - t0);
    return 0;
  }
  if (!compareFn.empty()) {
    FILE *cf = fopen(compareFn.c_str(), "r");
    char lb[1024];
    long n = 0;
    while (fgets(lb, sizeof lb, cf)) {
      int nd, g;
      if (sscanf(lb, "need %d greedy %d", &nd, &g) != 2 || g <= 84) continue;
      P p;
      for (int k = 0; k < 24; k++) p[k] = k;
      std::string t = strchr(lb, '(') ? strchr(lb, '(') : "";
      size_t pos = 0;
      while ((pos = t.find('(', pos)) != std::string::npos) {
        const size_t e = t.find(')', pos);
        std::istringstream in(t.substr(pos + 1, e - pos - 1));
        std::vector<int> c;
        int x;
        while (in >> x) c.push_back(x);
        for (size_t j = 0; j < c.size(); j++) p[c[j]] = c[(j + 1) % c.size()];
        pos = e;
      }
      // greedy path
      std::string gs;
      { P q0 = p; int c = 0;
        while (need(q0.data())) { const int n0 = need(q0.data());
          for (size_t li = 0; li < lines.size(); li++) { const L &l = lines[li]; P q; for (int x = 0; x < 24; x++) q[x] = l.R[q0[x]]; if (need(q.data()) != n0 - 1) continue;
            gs += " " + desc(q0, li); for (int x = 0; x < 24; x++) q0[l.G[x]] = l.G[q[x]]; c += l.len; break; } }
        gs = "greedy " + std::to_string(c) + ":" + gs; }
      best = 85, stopNow = false, nodes = 0, path.clear(), bestPath.clear();
      const int sc = cap; cap = 84; dfs(p, 0); cap = sc;
      std::string bs = "b&b " + (stopNow ? std::to_string(best) : std::string("NONE")) + ":";
      { P q0 = p; for (int li : bestPath) { const L &l = lines[li]; P q; for (int x = 0; x < 24; x++) q[x] = l.R[q0[x]]; bs += " " + desc(q0, li); for (int x = 0; x < 24; x++) q0[l.G[x]] = l.G[q[x]]; } }
      std::string ts;
      for (int T = 3; T <= 6; T++) {  // greedy down to need T, then an exact optimal tail
        P q0 = p; int c = 0;
        while (need(q0.data()) > T) { const int n0 = need(q0.data());
          for (auto &l : lines) { P q; for (int x = 0; x < 24; x++) q[x] = l.R[q0[x]]; if (need(q.data()) != n0 - 1) continue;
            for (int x = 0; x < 24; x++) q0[l.G[x]] = l.G[q[x]]; c += l.len; break; } }
        best = 999, stopNow = false, path.clear(), bestPath.clear();
        const int sc = cap; cap = 0; dfs(q0, 0); cap = sc;
        ts += "  T" + std::to_string(T) + ":" + std::to_string(c + best);
      }
      for (int d = 2; d <= 3; d++) {  // lookahead-d greedy down to need 6, then exact tail
        P q0 = p; int c = 0;
        while (need(q0.data()) > 6) {
          int fi = -1;
          lookahead(q0, d, &fi);
          const L &l = lines[fi]; P q; for (int x = 0; x < 24; x++) q[x] = l.R[q0[x]];
          for (int x = 0; x < 24; x++) q0[l.G[x]] = l.G[q[x]]; c += l.len;
        }
        best = 999, stopNow = false, path.clear(), bestPath.clear();
        const int sc = cap; cap = 0; dfs(q0, 0); cap = sc;
        ts += "  LA" + std::to_string(d) + "+T6:" + std::to_string(c + best);
      }
      printf("#%ld %s  |  %s  |%s\n", ++n, gs.c_str(), bs.c_str(), ts.c_str());
    }
    return 0;
  }
  if (climb) {  // hill-climb on the greedy cost: mutate by relabeling two positions (keeps the cycle type, so need and parity)
    std::mt19937_64 rng(seed);
    const double t0 = now();
    double lastPrint = t0;
    int globalBest = 0;
    long checked = 0;
    for (size_t s = 0; s < states.size(); s++) {
      P cur = states[s];
      int cv = greedyOf(cur);
      for (long it = 0; it < climb; it++) {
        P nx = cur;
        const int a = rng() % 24, b = rng() % 24;
        if (a == b) continue;
        for (int x = 0; x < 24; x++) { if (nx[x] == a) nx[x] = b; else if (nx[x] == b) nx[x] = a; }
        std::swap(nx[a], nx[b]);
        const int v = greedyOf(nx);
        if (v >= cv || (rng() % 100) < 2) cur = nx, cv = v;
        if (cv > globalBest) {
          globalBest = cv;
          printf("  start %zu iter %ld: greedy %d\n", s, it, cv);
        }
        static std::set<P> saved;
        bool exactDone = false, exactOk = true;
        if (cv > 84) {  // exact question: is there a solve <= 84?
          checked++;
          best = 85, stopNow = false, nodes = 0, path.clear();
          const int sc = cap;
          cap = 84;
          dfs(cur, 0);
          cap = sc;
          exactDone = true, exactOk = stopNow;
          if (!stopNow) {
            printf("*** NO SOLVE <= 84:");
            for (int x = 0; x < 24; x++) printf(" %d", cur[x]);
            printf("\n");
          }
        }
        if (!saveFn.empty() && cv >= saveMin && saved.insert(cur).second) {
          FILE *sf = fopen(saveFn.c_str(), "a");
          bool sn[24] = {};
          fprintf(sf, "need %d greedy %d %s  ", need(cur.data()), cv, exactDone ? (exactOk ? "solve<=84" : "NO-SOLVE<=84") : "-");
          for (int k = 0; k < 24; k++) if (!sn[k] && cur[k] != k) { fprintf(sf, "("); for (int j = k; !sn[j]; j = cur[j]) sn[j] = 1, fprintf(sf, j == k ? "%d" : " %d", j); fprintf(sf, ")"); }
          fprintf(sf, "\n");
          fclose(sf);
        }
        if (now() - lastPrint > 120) { lastPrint = now(); printf("  ... start %zu iter %ld, current %d, best %d, exact checks %ld, %.0fs\n", s, it, cv, globalBest, checked, now() - t0); }
      }
    }
    printf("climb done: best greedy %d, exact checks of greedy > 84: %ld\n", globalBest, checked);
    return 0;
  }
  for (size_t s = 0; s < states.size(); s++) {
    const double t0 = now();
    const int nb = need(states[s].data());
    // greedy for an initial bound
    {  // greedy: cheapest lowering line each step, for the initial bound
      P p = states[s];
      int c = 0;
      while (need(p.data())) {
        const int n0 = need(p.data());
        for (auto &l : lines) {
          P q;
          for (int x = 0; x < 24; x++) q[x] = l.R[p[x]];
          if (need(q.data()) != n0 - 1) continue;
          for (int x = 0; x < 24; x++) p[l.G[x]] = l.G[q[x]];
          c += l.len;
          break;
        }
      }
      best = c + 1;
      if (cap && c <= cap) { printf("%s: need %d, greedy %d <= cap %d\n", names[s].c_str(), nb, c, cap); continue; }
      if (cap) best = std::min(best, cap + 1);
      if (!cap) printf("  greedy %d\n", c);
    }
    if (useRel) {
      const double t1 = now();
      const int k = krelLB(states[s], nb);
      printf("  relaxed: %d partner-type steps forced -> lower bound %d (%ld relaxed classes, %.1fs)\n", k, hRel(states[s], nb), (long)kmemo.size(), now() - t1);
    }
    nodes = 0;
    path.clear();
    stopNow = false;
    bestPath.clear();
    dfs(states[s], 0);
    if (cap) {
      if (stopNow) printf("%s: need %d, solve %d <= cap %d (%ld nodes, %.2fs)\n", names[s].c_str(), nb, best, cap, nodes, now() - t0);
      else printf("%s: need %d, NO SOLVE <= %d (%ld nodes, %.2fs)  ***\n", names[s].c_str(), nb, cap, nodes, now() - t0);
      continue;
    }
    printf("%s: need %d, exact cheapest 3-cycle solve %d moves (%.2f per step), %ld nodes, %.1fs; steps:", names[s].c_str(), nb, best, (double)best / std::max(1, nb), nodes, now() - t0);
    for (int i : bestPath) printf(" %d", lines[i].len);
    printf("\n");
    fflush(stdout);
  }
}
