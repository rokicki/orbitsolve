// relstep: a per-step bound for solving one wing orbit with 3-cycle lines of known cost (one line per 3-cycle,
// e.g. certificate/wing/relcycles.txt; its cost = its length, the 3-cycle = its relative effect with --relative,
// else its wing permutation).
//
// need(p) = (24 - #odd-length cycles)/2 is additive over the cycles of p (a cycle of length L contributes
// floor(L/2)).  A 3-cycle whose points all lie in a union Q of whole cycles of p changes only those cycles.
//   Step bound S: every even p with need >= 3 has a lowering 3-cycle of cost <= S.  Case analysis: p has
//   (a) a cycle of length 4 or 5: any 3-cycle on its points that lowers it (all placements enumerated);
//   (b) a cycle of length >= 6: for consecutive points a1..a6 (a_{i+1} = p(a_i)), the 3-cycle (a_{i+2} a_{i+1} a_i)
//       fixes a_i, a_{i+1} and shortens the cycle by 2, lowering need by one (i = 1..4; all 6-paths enumerated);
//   (c) else all cycles have length 2 or 3 and at least two are non-trivial: a pair of them, 2+2, 2+3 or 3+3 (all
//       placements; 3-cycles on the pair's points).
//   S = the worst over all cases of the cheapest choice.  (Need >= 2 has the same cases.)
//   Two-step bound T2: every even p with need exactly 2 (types 2.2, 3.3, 5; all placements) is solved by a lowering
//   3-cycle c and then the inverse of the 3-cycle c p, at total cost <= T2 (minimised over c).
//   Hence any even orbit with need m <= 12 costs at most max(cost of one 3-cycle [m = 1], T2 + (m - 2) S).
//
//   relstep FILE [--relative]
#include "certcube.h"
#include <algorithm>
#include <functional>
#include <map>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>

static int needOf(const int *p) {
  bool sn[24] = {};
  int odd = 0;
  for (int k = 0; k < 24; k++)
    if (!sn[k]) { int l = 0; for (int j = k; !sn[j]; j = p[j]) sn[j] = true, l++; odd += l & 1; }
  return (24 - odd) / 2;
}

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  if (argc < 2) { fprintf(stderr, "usage: relstep FILE [--relative]\n"); return 1; }
  const bool relative = argc > 2 && std::string(argv[2]) == "--relative";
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
  // cost of the 3-cycle a->b->c->a (dst: a goes to b): cost3[a][b][c]
  static int cost3[24][24][24];
  for (auto &x : cost3) for (auto &y : x) for (auto &z : y) z = 1000;
  FILE *f = fopen(argv[1], "r");
  if (!f) { fprintf(stderr, "cannot open\n"); return 1; }
  char buf[4096];
  int n3 = 0;
  while (fgets(buf, sizeof buf, f)) {
    std::string l = buf;
    while (!l.empty() && l.back() == '\n') l.pop_back();
    std::vector<cc::Mv> mv;
    if (l.empty() || l[0] == '#' || !cc::parseMoves(l, mv) || mv.empty()) continue;
    int W[24], G[24], Gi[24], R[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : mv) {
      for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
    }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = relative ? Gi[W[k]] : W[k];
    std::vector<int> mvd;
    for (int k = 0; k < 24; k++) if (R[k] != k) mvd.push_back(k);
    if (mvd.size() != 3) { fprintf(stderr, "not a 3-cycle: %s\n", l.c_str()); return 1; }
    const int a = mvd[0], b = R[a], c = R[b];
    if (R[c] != a) { fprintf(stderr, "not a 3-cycle\n"); return 1; }
    const int len = mv.size();
    for (auto [x, y, z] : {std::array<int, 3>{a, b, c}, {b, c, a}, {c, a, b}}) cost3[x][y][z] = std::min(cost3[x][y][z], len);
    n3++;
  }
  fclose(f);
  int worst3 = 0;
  for (int a = 0; a < 24; a++) for (int b = 0; b < 24; b++) for (int c = 0; c < 24; c++)
    if (a != b && b != c && a != c) { if (cost3[a][b][c] >= 1000) { fprintf(stderr, "missing 3-cycle\n"); return 1; } worst3 = std::max(worst3, cost3[a][b][c]); }
  printf("%d lines; worst 3-cycle %d\n", n3, worst3);
  // cheapest lowering 3-cycle on a point set pts (whole cycles of p), p given in full (identity elsewhere)
  auto bestOn = [&](int *p, const std::vector<int> &pts) {
    const int n0 = needOf(p);
    int best = 1000;
    for (size_t i = 0; i < pts.size(); i++)
      for (size_t j = 0; j < pts.size(); j++)
        for (size_t k = 0; k < pts.size(); k++) {
          const int a = pts[i], b = pts[j], c = pts[k];
          if (a == b || b == c || a == c || a > b || a > c) continue;  // each 3-cycle once: smallest point first
          if (cost3[a][b][c] >= best) continue;
          // q = c3 o p: q(x) = c3(p(x)), c3: a->b->c->a
          int q[24];
          for (int x = 0; x < 24; x++) { int y = p[x]; q[x] = y == a ? b : y == b ? c : y == c ? a : y; }
          if (needOf(q) == n0 - 1) best = cost3[a][b][c];
        }
    return best;
  };
  const int T = std::max(1u, std::thread::hardware_concurrency());
  auto par = [&](int nOuter, auto fn) {  // fn(first, int &localMax) over first = 0..nOuter-1
    std::atomic<int> nx{0}, mx{0};
    std::vector<std::thread> th;
    for (int t = 0; t < T; t++)
      th.emplace_back([&] {
        int lm = 0;
        for (int a; (a = nx.fetch_add(1)) < nOuter;) fn(a, lm);
        int c = mx.load();
        while (lm > c && !mx.compare_exchange_weak(c, lm)) {}
      });
    for (auto &x : th) x.join();
    return mx.load();
  };
  // (a) 4-cycles and 5-cycles: all placements (first point = smallest)
  auto cyc = [&](int L) {
    return par(24, [&](int a, int &lm) {
      std::vector<int> pts = {a};
      std::function<void()> rec = [&] {
        if ((int)pts.size() == L) {
          int p[24];
          for (int x = 0; x < 24; x++) p[x] = x;
          for (int i = 0; i < L; i++) p[pts[i]] = pts[(i + 1) % L];
          lm = std::max(lm, bestOn(p, pts));
          return;
        }
        for (int x = a + 1; x < 24; x++) if (std::find(pts.begin(), pts.end(), x) == pts.end()) { pts.push_back(x); rec(); pts.pop_back(); }
      };
      rec();
    });
  };
  const int s4 = cyc(4), s5 = cyc(5);
  // (b) 6-paths: the four consecutive-triple 3-cycles
  const int s6 = par(24, [&](int a1, int &lm) {
    for (int a2 = 0; a2 < 24; a2++) { if (a2 == a1) continue;
    for (int a3 = 0; a3 < 24; a3++) { if (a3 == a1 || a3 == a2) continue;
    for (int a4 = 0; a4 < 24; a4++) { if (a4 == a1 || a4 == a2 || a4 == a3) continue;
      const int c1 = cost3[a3][a2][a1], c2 = cost3[a4][a3][a2];
      const int m12 = std::min(c1, c2);
      if (m12 <= lm) continue;  // cannot raise the maximum
    for (int a5 = 0; a5 < 24; a5++) { if (a5 == a1 || a5 == a2 || a5 == a3 || a5 == a4) continue;
      const int m3 = std::min(m12, cost3[a5][a4][a3]);
      if (m3 <= lm) continue;
    for (int a6 = 0; a6 < 24; a6++) { if (a6 == a1 || a6 == a2 || a6 == a3 || a6 == a4 || a6 == a5) continue;
      lm = std::max(lm, std::min(m3, cost3[a6][a5][a4]));
    }}}}}
  });
  // the consecutive-triple 3-cycle (a3 a2 a1) maps a3->a2->a1->a3: check it lowers a long cycle (sanity on one example)
  {
    int p[24];
    for (int x = 0; x < 24; x++) p[x] = x;
    for (int i = 0; i < 8; i++) p[i] = (i + 1) % 8;  // 8-cycle 0..7
    int q[24];
    const int a = 2, b = 1, c = 0;  // a3=2 -> a2=1 -> a1=0 -> a3
    for (int x = 0; x < 24; x++) { int y = p[x]; q[x] = y == a ? b : y == b ? c : y == c ? a : y; }
    if (needOf(q) != needOf(p) - 1) { fprintf(stderr, "consecutive-triple lemma fails\n"); return 1; }
  }
  // (c) pairs of cycles of length 2 or 3
  auto pairCase = [&](int L1, int L2) {
    return par(24, [&](int a, int &lm) {
      // first cycle starts with its smallest point a; enumerate both cycles fully
      std::vector<int> A = {a};
      std::function<void(std::vector<int> &)> recB;
      std::function<void()> recA = [&] {
        if ((int)A.size() == L1) {
          std::vector<int> B;
          for (int b0 = 0; b0 < 24; b0++) {
            if (std::find(A.begin(), A.end(), b0) != A.end()) continue;
            if (L1 == L2 && b0 < a) continue;
            B = {b0};
            recB(B);
          }
          return;
        }
        for (int x = a + 1; x < 24; x++) if (std::find(A.begin(), A.end(), x) == A.end()) { A.push_back(x); recA(); A.pop_back(); }
      };
      recB = [&](std::vector<int> &B) {
        if ((int)B.size() == L2) {
          int p[24];
          for (int x = 0; x < 24; x++) p[x] = x;
          for (int i = 0; i < L1; i++) p[A[i]] = A[(i + 1) % L1];
          for (int i = 0; i < L2; i++) p[B[i]] = B[(i + 1) % L2];
          std::vector<int> pts = A;
          pts.insert(pts.end(), B.begin(), B.end());
          lm = std::max(lm, bestOn(p, pts));
          return;
        }
        for (int x = B[0] + 1; x < 24; x++)
          if (std::find(A.begin(), A.end(), x) == A.end() && std::find(B.begin(), B.end(), x) == B.end()) { B.push_back(x); recB(B); B.pop_back(); }
      };
      recA();
    });
  };
  const int s22 = pairCase(2, 2), s23 = pairCase(2, 3), s33 = pairCase(3, 3);
  const int S = std::max({s4, s5, s6, s22, s23, s33});
  printf("step bound S = %d: 4-cycle %d, 5-cycle %d, 6-path %d, 2+2 %d, 2+3 %d, 3+3 %d\n", S, s4, s5, s6, s22, s23, s33);
  fflush(stdout);
  // T2: need exactly 2: types 2.2, 3.3, 5, all placements; c lowering, then the remaining 3-cycle's inverse
  auto two = [&](int *p) {
    const int n0 = needOf(p);
    int best = 1000;
    for (int a = 0; a < 24; a++)
      for (int b = 0; b < 24; b++)
        for (int c = 0; c < 24; c++) {
          if (a == b || b == c || a == c || a > b || a > c) continue;
          if (cost3[a][b][c] + 5 >= best) continue;
          int q[24];
          for (int x = 0; x < 24; x++) { int y = p[x]; q[x] = y == a ? b : y == b ? c : y == c ? a : y; }
          if (needOf(q) != n0 - 1) continue;
          // q is a 3-cycle x->q[x]; its inverse costs cost3 of (x, q^-1...) : the solving 3-cycle maps q[x] -> x
          int x = -1;
          for (int t = 0; t < 24; t++) if (q[t] != t) { x = t; break; }
          const int y = q[x], z = q[y];  // q: x->y->z->x; inverse: x->z->y->x
          best = std::min(best, cost3[a][b][c] + cost3[x][z][y]);
        }
    return best;
  };
  auto twoCase = [&](std::vector<int> shape) {  // cycles of given lengths, all placements
    return par(24, [&](int a, int &lm) {
      std::vector<std::vector<int>> cy(shape.size());
      std::vector<char> used(24, 0);
      std::function<void(size_t)> rec = [&](size_t ci) {
        if (ci == shape.size()) {
          int p[24];
          for (int x = 0; x < 24; x++) p[x] = x;
          for (auto &c : cy) for (size_t i = 0; i < c.size(); i++) p[c[i]] = c[(i + 1) % c.size()];
          lm = std::max(lm, two(p));
          return;
        }
        auto &c = cy[ci];
        if (c.empty()) {  // each cycle starts with its smallest point; the first one with a (duplicates are harmless)
          const int lo = ci == 0 ? a : 0, hi = ci == 0 ? a : 23;
          for (int s = lo; s <= hi; s++) {
            if (used[s]) continue;
            c.push_back(s), used[s] = 1;
            rec(ci);
            c.pop_back(), used[s] = 0;
          }
          return;
        }
        if ((int)c.size() == shape[ci]) { rec(ci + 1); return; }
        for (int x = c[0] + 1; x < 24; x++) if (!used[x]) { c.push_back(x), used[x] = 1; rec(ci); c.pop_back(), used[x] = 0; }
      };
      rec(0);
    });
  };
  const int t22 = twoCase({2, 2}), t33 = twoCase({3, 3}), t5 = twoCase({5});
  const int T2 = std::max({t22, t33, t5});
  printf("two-step bound T2 = %d: 2.2 %d, 3.3 %d, 5 %d\n", T2, t22, t33, t5);
  const int W12 = std::max(worst3, T2 + 10 * S);
  printf("per orbit: max(%d, T2 + 10 S) = %d; with the parity fix 5 + %d = %d (was 5 + 12 x %d = %d)\n", worst3, W12, W12, 5 + W12, worst3, 5 + 12 * worst3);
  return 0;
}
