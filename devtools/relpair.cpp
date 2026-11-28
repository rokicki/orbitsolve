// relpair: joint cost of a pair of relative 3-cycles (t1 on one wing orbit, t2 on another), both relative to
// the shared frame, from SEQUENTIAL lines: a line M1 for one orbit (any line whose relative effect is a
// 3-cycle, e.g. relbrute cores and relcycles.txt), then a line M2 for the other.  M1 is outer-only for the
// second orbit, so it acts there as a leading setup: the pair realized is (R1, G1^-1 R2 G1) at cost |M1|+|M2|
// (and the mirror order).  Then shared setups: a leading outer turn h conjugates both (cost +1), Dijkstra.
// Since each line is a verified single-orbit line (centres kept, everything else as outer turns, any N, any
// depth), every pair line is valid for any two distinct orbits on any N.
// Reports the histogram of pair costs and the worst pairs; --check replays sampled pairs with stickers.
//
//   relpair CYCLES LINES... [--check] [--threads T]
//     CYCLES: one line per 3-cycle (relcycles.txt; its lengths are the single costs used for M2)
//     LINES : extra line files for M1 (relbrute7all.txt etc.; only lines with a 3-cycle effect are used)
#include "certcube.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <random>
#include <atomic>
#include <functional>
#include <thread>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
typedef std::array<int8_t, 24> P24;

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  std::vector<std::string> files;
  bool check = false;
  int batchL = 0;  // --batch L: also seed with batches A1 A2 B A2^-1 A1^-1 (B outer, length <= L, net 0 mod 4 on the
                   // faces cut by the axis; A1, A2 products of each orbit's two slices on that axis): cost |B| + 2(|A1|+|A2|)
  int threads = 8;
  std::string outFn;  // --out FILE: one two-depth line (depth 2 = first orbit, depth 3 = second, 6x6x6) per symmetry
                      // class of the pairs whose 3-cycles both cost 9 (the only pairs certsolve needs)
  for (int i = 1; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--check") check = true;
    else if (o == "--batch" && i + 1 < argc) batchL = atoi(argv[++i]);
    else if (o == "--threads" && i + 1 < argc) threads = atoi(argv[++i]);
    else if (o == "--out" && i + 1 < argc) outFn = argv[++i];
    else if (o.size() > 1 && o[0] == '-') { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
    else files.push_back(o);
  }
  if (files.empty()) { fprintf(stderr, "usage: relpair CYCLES LINES... [--check]\n"); return 1; }
  const double t0 = now();
  cc::Cube C6(6);
  const auto wf6 = cc::wingFacelets(C6, 2);
  std::vector<int> in6(C6.pos.size(), -1);
  for (int k = 0; k < 24; k++) in6[wf6[k]] = k;
  int mw[6][3][4][24];
  for (int f = 0; f < 6; f++)
    for (int dp = 1; dp <= 2; dp++)
      for (int a = 0; a <= 3; a++)
        for (int k = 0; k < 24; k++) {
          int i = wf6[k];
          for (int q = 0; q < a; q++) i = C6.perms[f][dp - 1][i];
          mw[f][dp][a][k] = in6[i];
        }
  // 3-cycle ids
  std::vector<P24> cyc;
  std::vector<int> idOf(24 * 24 * 24, -1);  // (a, R[a], R[R[a]]) with a the smallest moved point
  auto key3 = [](const int8_t *R) {
    int a = -1;
    for (int k = 0; k < 24; k++) if (R[k] != k) { a = k; break; }
    if (a < 0) return -1;
    int moved = 0;
    for (int k = 0; k < 24; k++) moved += R[k] != k;
    if (moved != 3 || R[R[R[a]]] != a) return -1;
    return (a * 24 + R[a]) * 24 + R[R[a]];
  };
  for (int a = 0; a < 24; a++)
    for (int b = 0; b < 24; b++)
      for (int c = 0; c < 24; c++) {
        if (a >= b || a >= c || b == c) continue;
        P24 R;
        for (int k = 0; k < 24; k++) R[k] = k;
        R[a] = b, R[b] = c, R[c] = a;
        idOf[key3(R.data())] = cyc.size();
        cyc.push_back(R);
      }
  const int NC = cyc.size();
  printf("%d 3-cycles\n", NC);
  struct Line { int id, len; P24 G; std::string text; };
  auto effect = [&](const std::vector<cc::Mv> &mv, P24 &R, P24 &G) {
    P24 W;
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : mv) {
      for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
    }
    int8_t Gi[24];
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
  };
  std::vector<int> cost1(NC, 99);
  std::vector<std::string> line1(NC);
  std::vector<Line> lines;
  for (size_t fi = 0; fi < files.size(); fi++) {
    FILE *f = fopen(files[fi].c_str(), "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", files[fi].c_str()); return 1; }
    char buf[4096];
    long n = 0;
    while (fgets(buf, sizeof buf, f)) {
      std::string l = buf;
      while (!l.empty() && l.back() == '\n') l.pop_back();
      std::vector<cc::Mv> mv;
      if (l.empty() || l[0] == '#' || !cc::parseMoves(l, mv) || mv.empty()) continue;
      bool ok = true;
      for (auto &m : mv) ok &= m.depth == 1 || m.depth == 2;
      if (!ok) continue;
      P24 R, G;
      effect(mv, R, G);
      const int k = key3(R.data());
      if (k < 0) continue;
      const int id = idOf[k];
      if (fi == 0 && (int)mv.size() < cost1[id]) cost1[id] = mv.size(), line1[id] = l;
      lines.push_back({id, (int)mv.size(), G, l});
      n++;
    }
    fclose(f);
    printf("%s: %ld lines with a 3-cycle effect\n", files[fi].c_str(), n);
  }
  for (int i = 0; i < NC; i++) if (cost1[i] > 30) { fprintf(stderr, "3-cycle %d has no line in %s\n", i, files[0].c_str()); return 1; }
  int worst1 = *std::max_element(cost1.begin(), cost1.end());
  printf("single costs: worst %d\n", worst1);
  // pair table: cost2[i1 * NC + i2], i1 = orbit A's 3-cycle, i2 = orbit B's.  Seed with both orders.
  // packed entry: cost << 56 | kind << 54 | payload.  kind 1 sequential (li << 14 | j << 1 | order), 2 batch
  // (B moves 5 bits each (face << 2 | amt - 1), |B| << 35, axis << 38, A choices a1A a2A a1B a2B << 40),
  // 3 setup (parent pair << 5 | h)
  const uint64_t NONE = ~0ull;
  std::vector<std::atomic<uint64_t>> E((size_t)NC * NC);
  for (auto &e : E) e.store(NONE, std::memory_order_relaxed);
  auto costOf = [&](size_t p) { const uint64_t v = E[p].load(std::memory_order_relaxed); return v == NONE ? 255 : (int)(v >> 56); };
  auto offer = [&](size_t p, uint64_t v) {
    uint64_t cur = E[p].load(std::memory_order_relaxed);
    while (v < cur && !E[p].compare_exchange_weak(cur, v)) {}
  };
  auto conjId = [&](const P24 &G, int id) {  // G^-1 R G : r[k] = Gi[R[G[k]]]
    int8_t Gi[24], r[24];
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) r[k] = Gi[cyc[id][G[k]]];
    return idOf[key3(r)];
  };
  for (size_t li = 0; li < lines.size(); li++) {
    const auto &L = lines[li];
    for (int j = 0; j < NC; j++) {
      const int e = conjId(L.G, j);
      const int c = L.len + cost1[j];
      // order 1: L on A, then j's line on B -> (L.id, e)
      offer((size_t)L.id * NC + e, (uint64_t)c << 56 | 1ull << 54 | (uint64_t)li << 14 | (uint64_t)j << 1 | 0);
      // order 2: L on B, then j's line on A -> (e, L.id)
      offer((size_t)e * NC + L.id, (uint64_t)c << 56 | 1ull << 54 | (uint64_t)li << 14 | (uint64_t)j << 1 | 1);
    }
  }
  if (batchL > 0) {
    static const int axisOf[6] = {0, 1, 2, 1, 2, 0};
    // roots: first two moves; each thread owns a private table, merged by min
    std::vector<std::pair<int, int>> roots;
    for (int f = 0; f < 6; f++) for (int a = 1; a <= 3; a++) roots.push_back({f, a});
    std::atomic<size_t> next{0};
    std::atomic<long> nB{0}, nSeed{0};
    auto work = [&](int tid) {
      (void)tid;
      std::vector<int> fs, as;
      long myB = 0, mySeed = 0;
      std::function<void(const P24 &, int *)> rec = [&](const P24 &G, int *net) {
        const int len = fs.size();
        myB++;
        for (int ax = 0; ax < 3; ax++) {
          bool ok = true;
          for (int f = 0; f < 6; f++) if (axisOf[f] != ax && net[f] % 4) ok = false;
          if (!ok) continue;
          int fa[2], nf = 0;
          for (int f = 0; f < 6; f++) if (axisOf[f] == ax) fa[nf++] = f;
          int ids[16], tu[16], ac[16], no = 0;
          for (int a1 = 0; a1 < 4; a1++)
            for (int a2 = 0; a2 < 4; a2++) {
              if (!a1 && !a2) continue;
              int8_t A[24], Ai[24], W[24], Gi[24], R[24];
              for (int k = 0; k < 24; k++) A[k] = mw[fa[1]][2][a2][mw[fa[0]][2][a1][k]];
              for (int k = 0; k < 24; k++) Ai[A[k]] = k, Gi[G[k]] = k;
              for (int k = 0; k < 24; k++) W[k] = Ai[G[A[k]]];
              for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
              const int kk = key3(R);
              if (kk < 0) continue;
              ids[no] = idOf[kk], tu[no] = (a1 > 0) + (a2 > 0), ac[no] = a1 << 2 | a2, no++;
            }
          for (int x = 0; x < no; x++)
            for (int y = 0; y < no; y++) {
              const uint64_t c = len + 2 * (tu[x] + tu[y]);
              const size_t p = (size_t)ids[x] * NC + ids[y];
              if ((int)c >= costOf(p)) continue;
              uint64_t bm = 0;
              for (int i = 0; i < len; i++) bm |= (uint64_t)(fs[i] << 2 | (as[i] - 1)) << (5 * i);
              offer(p, c << 56 | 2ull << 54 | (uint64_t)(ac[x] << 4 | ac[y]) << 40 | (uint64_t)ax << 38 | (uint64_t)len << 35 | bm);
              mySeed++;
            }
        }
        if (len == batchL) return;
        for (int f = 0; f < 6; f++) {
          const int pf = fs.back();
          if (pf == f || (axisOf[pf] == axisOf[f] && pf > f)) continue;
          for (int a = 1; a <= 3; a++) {
            P24 G2;
            for (int k = 0; k < 24; k++) G2[k] = mw[f][1][a][G[k]];
            fs.push_back(f), as.push_back(a);
            net[f] += a;
            rec(G2, net);
            net[f] -= a;
            fs.pop_back(), as.pop_back();
          }
        }
      };
      for (size_t ri; (ri = next.fetch_add(1)) < roots.size();) {
        auto [f, a] = roots[ri];
        P24 G;
        for (int k = 0; k < 24; k++) G[k] = mw[f][1][a][k];
        int net[6] = {};
        net[f] = a;
        fs = {f}, as = {a};
        rec(G, net);
      }
      nB += myB, nSeed += mySeed;
    };
    std::vector<std::thread> th;
    for (int t = 0; t < threads; t++) th.emplace_back(work, t);
    for (auto &x : th) x.join();
    printf("batches: %ld outer sequences of length 1..%d; %ld offers (%.0fs)\n", nB.load(), batchL, nSeed.load(), now() - t0);
  }
  printf("seeded (%.0fs)\n", now() - t0);
  // shared setups: (i1, i2) -> (h^-1 t1 h, h^-1 t2 h) at +1.  Dijkstra by buckets.
  std::vector<std::vector<int>> cj(18, std::vector<int>(NC));
  for (int f = 0; f < 6; f++)
    for (int a = 1; a <= 3; a++) {
      P24 H;
      for (int k = 0; k < 24; k++) H[k] = mw[f][1][a][k];
      for (int i = 0; i < NC; i++) cj[f * 3 + a - 1][i] = conjId(H, i);
    }
  for (int c = 0; c < 60; c++) {
    for (size_t p = 0; p < E.size(); p++) {
      if (costOf(p) != c) continue;
      const int i1 = p / NC, i2 = p % NC;
      for (int h = 0; h < 18; h++) {
        const size_t q = (size_t)cj[h][i1] * NC + cj[h][i2];
        if (costOf(q) > c + 1) E[q].store((uint64_t)(c + 1) << 56 | 3ull << 54 | (uint64_t)p << 5 | h);
      }
    }
  }
  std::vector<uint8_t> cost2(E.size());
  for (size_t p = 0; p < E.size(); p++) cost2[p] = costOf(p);
  std::map<int, long> hist;
  int worst = 0;
  for (auto c : cost2) hist[c]++, worst = std::max(worst, (int)c);
  printf("pair costs (%zu pairs):", cost2.size());
  for (auto &[c, n] : hist) printf(" %d:%ld", c, n);
  printf("\nworst pair %d  (naive sequential worst %d)\n", worst, 2 * worst1);
  // breakdown of the worst by the single costs
  std::map<std::pair<int, int>, std::pair<long, int>> by;
  for (size_t p = 0; p < cost2.size(); p++) {
    auto &e = by[{cost1[p / NC], cost1[p % NC]}];
    e.first++;
    e.second = std::max(e.second, (int)cost2[p]);
  }
  printf("by single costs (c1,c2): pairs, worst joint\n");
  for (auto &[k, e] : by) printf("  (%d,%d) %ld worst %d\n", k.first, k.second, e.first, e.second);
  // ---- reconstruction: the two-depth line of a pair (6x6x6: depth 2 = first orbit, depth 3 = second)
  static const int axisOf2[6] = {0, 1, 2, 1, 2, 0};
  std::function<std::vector<cc::Mv>(size_t)> seqOf = [&](size_t p) -> std::vector<cc::Mv> {
    const uint64_t v = E[p].load();
    const int kind = v >> 54 & 3;
    std::vector<cc::Mv> out, a, b;
    if (kind == 3) {
      const int h = v & 31;
      out.push_back({h / 3, 1, h % 3 + 1});
      for (auto &m : seqOf(v >> 5 & ((1ull << 49) - 1))) out.push_back(m);
      return out;
    }
    if (kind == 1) {
      const size_t li = v >> 14 & ((1ull << 40) - 1);
      const int j = v >> 1 & 8191, ord = v & 1;
      cc::parseMoves(lines[li].text, a);
      cc::parseMoves(line1[j], b);
      for (auto m : a) { if (m.depth == 2) m.depth = ord ? 3 : 2; out.push_back(m); }
      for (auto m : b) { if (m.depth == 2) m.depth = ord ? 2 : 3; out.push_back(m); }
      return out;
    }
    if (kind == 2) {
      const int len = v >> 35 & 7, ax = v >> 38 & 3, ac = v >> 40 & 255;
      int fa[2], nf = 0;
      for (int f = 0; f < 6; f++) if (axisOf2[f] == ax) fa[nf++] = f;
      std::vector<cc::Mv> A;
      const int aA = ac >> 4, aB = ac & 15;
      if (aA >> 2) A.push_back({fa[0], 2, aA >> 2});
      if (aA & 3) A.push_back({fa[1], 2, aA & 3});
      if (aB >> 2) A.push_back({fa[0], 3, aB >> 2});
      if (aB & 3) A.push_back({fa[1], 3, aB & 3});
      out = A;
      for (int i = 0; i < len; i++) { const int c = v >> (5 * i) & 31; out.push_back({c >> 2, 1, (c & 3) + 1}); }
      for (int i = (int)A.size() - 1; i >= 0; i--) out.push_back({A[i].face, A[i].depth, 4 - A[i].amt});
      return out;
    }
    fprintf(stderr, "pair %zu has no realization\n", p);
    exit(1);
  };
  // relative effects of a two-depth line on the 6x6x6 model: orbit A ignores depth-3 turns, orbit B ignores
  // depth-2 turns and reads depth 3 as its slice
  auto pairOf = [&](const std::vector<cc::Mv> &mv) -> size_t {
    std::vector<cc::Mv> ma, mb;
    for (auto m : mv) {
      if (m.depth != 3) ma.push_back(m);
      if (m.depth != 2) { if (m.depth == 3) m.depth = 2; mb.push_back(m); }
    }
    P24 R, G;
    effect(ma, R, G);
    const int ka = key3(R.data());
    effect(mb, R, G);
    const int kb = key3(R.data());
    if (ka < 0 || kb < 0) return (size_t)-1;
    return (size_t)idOf[ka] * NC + idOf[kb];
  };
  auto text = [](const std::vector<cc::Mv> &mv) { std::string t; for (auto &m : mv) t += (t.empty() ? "" : " ") + cc::mvText(m); return t; };
  if (check) {
    // replay sampled pairs (every kind) with stickers on a 9x9x9 at depths 2+4 and 3+4 (and 4+2)
    std::mt19937_64 rng(5);
    long tested = 0, bad = 0, model = 0;
    for (int dp = 0; dp < 3; dp++) {
      const int N = 9, dA = dp == 0 ? 2 : dp == 1 ? 3 : 4, dB = dp == 2 ? 2 : 4;
      cc::Cube C(N);
      auto wA = cc::wingFacelets(C, dA), wB = cc::wingFacelets(C, dB);
      std::vector<int> iA(C.pos.size(), -1), iB(C.pos.size(), -1);
      for (int k = 0; k < 24; k++) iA[wA[k]] = k, iB[wB[k]] = k;
      auto relOn = [&](const std::vector<int> &pos, const std::vector<int> &wf, const std::vector<int> &iw, const P24 &G, int8_t *r) {
        int8_t slot[24], Gi[24];
        for (int s2 = 0; s2 < 24; s2++) slot[iw[pos[wf[s2]]]] = s2;
        for (int k = 0; k < 24; k++) Gi[G[k]] = k;
        for (int k = 0; k < 24; k++) r[k] = Gi[slot[k]];
      };
      for (int t = 0; t < 600; t++) {
        size_t p = rng() % E.size();
        if (t % 3 == 0) {  // bias to the expensive pairs
          do p = rng() % E.size(); while (cost1[p / NC] < 9 || cost1[p % NC] < 9);
        }
        auto seq = seqOf(p);
        if (pairOf(seq) != p || (int)seq.size() != cost2[p]) model++;
        for (auto &m : seq) m.depth = m.depth == 2 ? dA : m.depth == 3 ? dB : m.depth;
        std::vector<int> pos(C.pos.size()), tmp;
        for (size_t i = 0; i < pos.size(); i++) pos[i] = i;
        P24 G;
        for (int k = 0; k < 24; k++) G[k] = k;
        for (auto &m : seq) {
          C.apply(pos, m, tmp);
          if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
        }
        bool ok = true;
        for (size_t i = 0; i < pos.size(); i++) {
          const int f = i / (N * N), r = i / N % N, col = i % N;
          if (r == 0 || r == N - 1 || col == 0 || col == N - 1) continue;
          if (pos[i] / (N * N) != f) ok = false;
        }
        int8_t rA[24], rB[24];
        relOn(pos, wA, iA, G, rA);
        relOn(pos, wB, iB, G, rB);
        const int i1 = p / NC, i2 = p % NC;
        for (int k = 0; k < 24; k++) ok &= rA[k] == cyc[i1][k] && rB[k] == cyc[i2][k];
        tested++;
        if (!ok && bad++ < 3) printf("  sticker mismatch: %s\n", text(seqOf(p)).c_str());
      }
    }
    printf("check (9x9x9, depths 2+4, 3+4, 4+2): %ld pairs reconstructed and replayed, %ld model mismatches, %ld sticker mismatches: %s\n",
           tested, model, bad, bad || model ? "FAIL" : "PASS");
  }
  if (!outFn.empty()) {
    // the 48 symmetries as face maps (+ reflection flips amounts)
    std::vector<std::pair<std::array<int, 6>, bool>> syms;
    int perm[3] = {0, 1, 2};
    do for (int sg = 0; sg < 8; sg++) {
      int M[3][3] = {};
      for (int r = 0; r < 3; r++) M[r][perm[r]] = (sg >> r & 1) ? -1 : 1;
      const int det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
      std::array<int, 6> fm;
      for (int f = 0; f < 6; f++) {
        const auto n = cc::Cube::normalOf(f);
        std::array<int, 3> w = {M[0][0] * n[0] + M[0][1] * n[1] + M[0][2] * n[2], M[1][0] * n[0] + M[1][1] * n[1] + M[1][2] * n[2], M[2][0] * n[0] + M[2][1] * n[1] + M[2][2] * n[2]};
        for (int g = 0; g < 6; g++) if (cc::Cube::normalOf(g) == w) fm[f] = g;
      }
      syms.push_back({fm, det < 0});
    } while (std::next_permutation(perm, perm + 3));
    std::vector<char> covered(E.size(), 0);
    long need99 = 0, classes = 0;
    int longest = 0;
    FILE *o = fopen(outFn.c_str(), "w");
    for (size_t p = 0; p < E.size(); p++) {
      if (cost1[p / NC] != 9 || cost1[p % NC] != 9) continue;
      need99++;
      if (covered[p]) continue;
      const auto seq = seqOf(p);
      if (pairOf(seq) != p) { fprintf(stderr, "reconstruction mismatch\n"); return 1; }
      classes++;
      longest = std::max(longest, (int)seq.size());
      fprintf(o, "%s\n", text(seq).c_str());
      for (auto &[fm, refl] : syms) {
        std::vector<cc::Mv> s2;
        for (auto &m : seq) s2.push_back({fm[m.face], m.depth, refl ? 4 - m.amt : m.amt});
        const size_t q = pairOf(s2);
        if (q == (size_t)-1) { fprintf(stderr, "symmetry image not a 3-cycle pair\n"); return 1; }
        covered[q] = 1;
      }
    }
    fclose(o);
    long cov = 0;
    for (size_t p = 0; p < E.size(); p++) if (cost1[p / NC] == 9 && cost1[p % NC] == 9 && covered[p]) cov++;
    printf("wrote %s: %ld lines (symmetry classes) covering %ld of %ld pairs of cost-9 3-cycles, longest %d\n", outFn.c_str(), classes, cov, need99, longest);
  }
  printf("(%.0fs)\n", now() - t0);
  return 0;
}
