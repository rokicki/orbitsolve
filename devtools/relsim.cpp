// relsim: simulate solving one wing orbit relative to the frame with relative 3-cycle sequences (relwing --out
// file: one sequence per 3-cycle, 6x6x6 depth 1/2).  State: r = the wings relative to the frame (r[k] = frame
// position wing k occupies), F = the frame (outer turns so far, as a permutation of wing slots).  Playing a
// sequence with wing permutation W and outer permutation G at frame F: the wing at frame position x sits in
// slot F[x]; W moves slots; the frame becomes G F.  Random even r, greedy or beam over 3-cycles that lower
// need = (24 - #odd cycles)/2 by one.  Reports mean and max moves per orbit.
//
//   relsim FILE [--n COUNT] [--beam B] [--seed S]
#include "certcube.h"
#include <algorithm>
#include <map>
#include <random>
#include <unordered_set>

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  if (argc < 2) { fprintf(stderr, "usage: relsim FILE [--n COUNT] [--beam B] [--seed S]\n"); return 1; }
  int count = 1000, beamW = 1;
  double lambda = 0;
  int orbits = 1;  // > 1: that many orbits share the frame; each step plays the cheapest line lowering any orbit  // > 0: accept any sequence that lowers need; rank by cost + lambda * need
  std::vector<std::string> extra;
  unsigned seed = 1;
  for (int i = 2; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--n" && i + 1 < argc) count = atoi(argv[++i]);
    else if (o == "--beam" && i + 1 < argc) beamW = atoi(argv[++i]);
    else if (o == "--seed" && i + 1 < argc) seed = atoi(argv[++i]);
    else if (o == "--lambda" && i + 1 < argc) lambda = atof(argv[++i]);
    else if (o == "--orbits" && i + 1 < argc) orbits = atoi(argv[++i]);
    else if (o == "--extra" && i + 1 < argc) extra.push_back(argv[++i]);
    else { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
  }
  cc::Cube C6(6);
  const auto wf6 = cc::wingFacelets(C6, 2);
  std::vector<int> in6(C6.pos.size(), -1);
  for (int k = 0; k < 24; k++) in6[wf6[k]] = k;
  int mw[6][3][4][24];
  for (int f = 0; f < 6; f++)
    for (int dp = 1; dp <= 2; dp++)
      for (int a = 1; a <= 3; a++)
        for (int k = 0; k < 24; k++) {
          int i = wf6[k];
          for (int q = 0; q < a; q++) i = C6.perms[f][dp - 1][i];
          mw[f][dp][a][k] = in6[i];
        }
  struct A { int W[24], G[24], len; };
  std::vector<A> algs;
  std::vector<std::string> fns = {argv[1]};
  for (auto &e : extra) fns.push_back(e);
  for (auto &fn : fns) {
  FILE *f = fopen(fn.c_str(), "r");
  if (!f) { fprintf(stderr, "cannot open\n"); return 1; }
  char buf[4096];
  while (fgets(buf, sizeof buf, f)) {
    std::vector<cc::Mv> mv;
    std::string l = buf;
    while (!l.empty() && (l.back() == '\n')) l.pop_back();
    if (!cc::parseMoves(l, mv) || mv.empty()) continue;
    A a;
    for (int k = 0; k < 24; k++) a.W[k] = a.G[k] = k;
    for (auto &m : mv) {
      for (int k = 0; k < 24; k++) a.W[k] = mw[m.face][m.depth][m.amt][a.W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) a.G[k] = mw[m.face][1][m.amt][a.G[k]];
    }
    a.len = mv.size();
    algs.push_back(a);
  }
  fclose(f);
  }
  printf("%zu sequences\n", algs.size());
  auto need = [](const int *p) {
    bool seen[24] = {};
    int odd = 0;
    for (int k = 0; k < 24; k++) if (!seen[k]) { int len = 0; for (int j = k; !seen[j]; j = p[j]) seen[j] = true, len++; odd += len & 1; }
    return (24 - odd) / 2;
  };
  // relative state from slots: slot[k] = slot of wing k; frame F[x] = slot of frame position x; r[k] = Finv[slot[k]]
  std::mt19937_64 rng(seed);
  if (orbits > 1) {
    // interleaved greedy over K orbits sharing one frame
    auto relOf = [](const int *slot, const int *F, int *r) { int Fi[24]; for (int k = 0; k < 24; k++) Fi[F[k]] = k; for (int k = 0; k < 24; k++) r[k] = Fi[slot[k]]; };
    long total = 0, seqTotal = 0;
    for (int t = 0; t < count; t++) {
      std::vector<std::array<int, 24>> slots(orbits);
      for (auto &sl : slots) {
        for (int k = 0; k < 24; k++) sl[k] = k;
        while (true) {
          std::shuffle(sl.begin(), sl.end(), rng);
          bool sn[24] = {}; int c = 0;
          for (int k = 0; k < 24; k++) if (!sn[k]) { c++; for (int j = k; !sn[j]; j = sl[j]) sn[j] = true; }
          if (((24 - c) & 1) == 0) break;
        }
      }
      for (int mode = 0; mode < 2; mode++) {  // 0: one orbit at a time (greedy), 1: interleaved greedy
        auto S = slots;
        int F[24];
        for (int k = 0; k < 24; k++) F[k] = k;
        long cost = 0;
        while (true) {
          int bestO = -1, bestA = -1;
          double bestC = 1e9;
          for (int o = 0; o < orbits; o++) {
            int r[24];
            relOf(S[o].data(), F, r);
            const int nb = need(r);
            if (nb == 0) continue;
            for (size_t ai = 0; ai < algs.size(); ai++) {
              const auto &a = algs[ai];
              if (a.len >= bestC * (lambda > 0 ? 4 : 1)) continue;
              int sl[24], F2[24], rc[24];
              for (int k = 0; k < 24; k++) sl[k] = a.W[S[o][k]], F2[k] = a.G[F[k]];
              relOf(sl, F2, rc);
              const int drop = nb - need(rc);
              if (lambda > 0 ? drop < 1 : drop != 1) continue;
              const double sc = (double)a.len / drop;  // moves per unit of need
              if (sc < bestC) bestO = o, bestA = ai, bestC = sc;
            }
            if (mode == 0 && bestO >= 0) break;  // sequential: the first unsolved orbit only
          }
          if (bestO < 0) break;
          const auto &a = algs[bestA];
          for (int o = 0; o < orbits; o++) {
            int sl[24];
            if (o == bestO) { for (int k = 0; k < 24; k++) sl[k] = a.W[S[o][k]]; }
            else { for (int k = 0; k < 24; k++) sl[k] = S[o][k]; }
            // other orbits: their slices are untouched, the outer turns move their wings like the frame
            if (o != bestO) for (int k = 0; k < 24; k++) sl[k] = a.G[S[o][k]];
            for (int k = 0; k < 24; k++) S[o][k] = sl[k];
          }
          int F2[24];
          for (int k = 0; k < 24; k++) F2[k] = a.G[F[k]];
          memcpy(F, F2, sizeof F);
          cost += a.len;
        }
        (mode ? total : seqTotal) += cost;
      }
    }
    printf("%d orbits sharing a frame, %d cubes: one at a time %.2f per orbit, interleaved %.2f per orbit\n", orbits, count,
           (double)seqTotal / count / orbits, (double)total / count / orbits);
    return 0;
  }
  long tot = 0;
  int mx = 0;
  std::map<int, long> hist;
  for (int t = 0; t < count; t++) {
    int slot[24];
    for (int k = 0; k < 24; k++) slot[k] = k;
    do { std::shuffle(slot, slot + 24, rng); } while (([&] { int p[24]; for (int k = 0; k < 24; k++) p[k] = slot[k]; bool s[24] = {}; int c = 0; for (int k = 0; k < 24; k++) if (!s[k]) { c++; for (int j = k; !s[j]; j = p[j]) s[j] = true; } return (24 - c) & 1; })());
    struct B { int slot[24], F[24], cost; double score; };
    std::vector<B> beam(1);
    memcpy(beam[0].slot, slot, sizeof slot);
    for (int k = 0; k < 24; k++) beam[0].F[k] = k;
    beam[0].cost = 0;
    auto rel = [](const B &b, int *r) { int Fi[24]; for (int k = 0; k < 24; k++) Fi[b.F[k]] = k; for (int k = 0; k < 24; k++) r[k] = Fi[b.slot[k]]; };
    int r0[24];
    rel(beam[0], r0);
    const int n0 = need(r0);
    for (int step = 0; step < 4 * n0 + 4; step++) {
      { int rb[24]; rel(beam[0], rb); if (need(rb) == 0) break; }
      std::vector<B> nx;
      for (auto &b : beam) {
        int r[24];
        rel(b, r);
        const int nb = need(r);
        if (nb == 0) { B c = b; c.score = c.cost; nx.push_back(c); continue; }
        for (auto &a : algs) {
          B c;
          for (int k = 0; k < 24; k++) c.slot[k] = a.W[b.slot[k]], c.F[k] = a.G[b.F[k]];
          int rc[24];
          rel(c, rc);
          const int nc = need(rc);
          if (lambda > 0 ? nc >= nb : nc != nb - 1) continue;
          c.cost = b.cost + a.len;
          c.score = c.cost + lambda * nc;
          nx.push_back(c);
        }
      }
      std::stable_sort(nx.begin(), nx.end(), [](const B &x, const B &y) { return x.score < y.score; });
      std::vector<B> keep;
      std::unordered_set<std::string> seen;
      for (auto &c : nx) {
        if ((int)keep.size() >= beamW) break;
        int rc[24];
        rel(c, rc);
        if (seen.insert(std::string((char *)rc, sizeof rc)).second) keep.push_back(c);
      }
      if (keep.empty()) { fprintf(stderr, "stuck\n"); return 1; }
      beam = keep;
    }
    int rr[24];
    rel(beam[0], rr);
    for (int k = 0; k < 24; k++) if (rr[k] != k) { fprintf(stderr, "not solved\n"); return 1; }
    tot += beam[0].cost;
    mx = std::max(mx, beam[0].cost);
    hist[beam[0].cost / 10 * 10]++;
  }
  printf("beam %d: %d orbits, mean %.2f moves, max %d\n", beamW, count, (double)tot / count, mx);
  return 0;
}
