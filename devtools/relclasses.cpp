// relclasses: count the two-colour graphs (permutation arrows + partner pairs, i.e. wing states up to relabelings
// that keep partners together) by need, level by level: every need k+1 state is t^-1 q for a need-k state q and a
// 3-cycle t, so level k+1 = canonical images of (3-cycles applied to level-k representatives) that raise the need.
//   relclasses [--max K] [--limit N]    (stops a level once it exceeds N classes)
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unordered_set>
#include <vector>
typedef std::array<int8_t, 24> P;
typedef std::array<uint8_t, 72> Key;
struct KeyHash { size_t operator()(const Key &k) const { size_t h = 1469598103934665603ull; for (auto c : k) h = (h ^ c) * 1099511628211ull; return h; } };
static int partnerOf[24];
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static int need(const P &p) { bool s[24] = {}; int o = 0; for (int k = 0; k < 24; k++) if (!s[k]) { int l = 0; for (int j = k; !s[j]; j = p[j]) s[j] = 1, l++; o += l & 1; } return (24 - o) / 2; }
// canonical form; also returns the canonically relabeled permutation (a representative)
static Key canon(const P &p, P *rep) {
  int pinv[24];
  for (int x = 0; x < 24; x++) pinv[p[x]] = x;
  int comp[24];
  for (int x = 0; x < 24; x++) comp[x] = -1;
  struct C { std::vector<uint8_t> code; std::vector<int> order; };
  std::vector<C> cs;
  for (int s0 = 0; s0 < 24; s0++) {
    if (comp[s0] >= 0) continue;
    std::vector<int> mem;
    comp[s0] = s0, mem.push_back(s0);
    for (size_t i = 0; i < mem.size(); i++) { const int v = mem[i], nb[3] = {p[v], pinv[v], partnerOf[v]}; for (int w : nb) if (comp[w] < 0) comp[w] = s0, mem.push_back(w); }
    const int m = mem.size();
    C best;
    std::vector<uint8_t> cur(2 * m + 1);
    for (int s : mem) {
      int lab[24], order[24], len = 0;
      for (int v : mem) lab[v] = -1;
      lab[s] = 0, order[len++] = s;
      for (int i = 0; i < len; i++) { const int v = order[i], nb[3] = {p[v], pinv[v], partnerOf[v]}; for (int w : nb) if (lab[w] < 0) lab[w] = len, order[len++] = w; }
      cur[0] = m;
      for (int i = 0; i < m; i++) cur[1 + 2 * i] = lab[p[order[i]]], cur[2 + 2 * i] = lab[partnerOf[order[i]]];
      if (best.code.empty() || cur < best.code) best.code = cur, best.order.assign(order, order + m);
    }
    cs.push_back(best);
  }
  std::sort(cs.begin(), cs.end(), [](const C &a, const C &b) { return a.code < b.code; });
  Key k;
  k.fill(255);
  size_t o = 0;
  int newLab[24], base = 0;
  for (auto &c : cs) {
    for (auto b : c.code) k[o++] = b;
    for (size_t i = 0; i < c.order.size(); i++) newLab[c.order[i]] = base + i;
    base += c.order.size();
  }
  if (rep) {
    // relabel so partners stay (2i, 2i+1)-free form is not needed: keep original labels' partner map by mapping back
    // onto a fixed labeling where label L's partner is the label of partnerOf[original]; we instead return p itself
    *rep = p;
  }
  (void)newLab;
  return k;
}
int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  setvbuf(stdout, nullptr, _IOLBF, 0);
  int maxK = 12;
  long limit = 200000000;
  for (int i = 1; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--max" && i + 1 < argc) maxK = atoi(argv[++i]);
    else if (o == "--limit" && i + 1 < argc) limit = atol(argv[++i]);
    else { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
  }
  for (int x = 0; x < 24; x++) partnerOf[x] = x ^ 1;  // wings 2e, 2e+1 on edge e
  std::vector<std::array<int, 3>> t3;
  for (int a = 0; a < 24; a++) for (int b = a + 1; b < 24; b++) for (int c = b + 1; c < 24; c++) t3.push_back({a, b, c}), t3.push_back({a, c, b});
  std::vector<P> level;
  P id;
  for (int k = 0; k < 24; k++) id[k] = k;
  level.push_back(id);
  printf("need 0: 1 class\n");
  const double t0 = now();
  for (int k = 1; k <= maxK; k++) {
    std::unordered_set<Key, KeyHash> seen;
    std::vector<P> next;
    double last = now();
    for (size_t r = 0; r < level.size(); r++) {
      const P &p = level[r];
      for (auto &t : t3) {
        P q;
        for (int x = 0; x < 24; x++) { const int y = p[x]; q[x] = y == t[0] ? t[1] : y == t[1] ? t[2] : y == t[2] ? t[0] : y; }
        if (need(q) != k) continue;
        if (seen.insert(canon(q, nullptr)).second) next.push_back(q);
      }
      if (now() - last > 120) { last = now(); printf("  need %d: %zu of %zu parents, %zu classes so far, %.0fs\n", k, r, level.size(), seen.size(), now() - t0); }
      if ((long)seen.size() > limit) { printf("need %d: over %ld classes, stopping\n", k, limit); return 0; }
    }
    printf("need %d: %zu classes (%.0fs)\n", k, next.size(), now() - t0);
    level.swap(next);
  }
}
