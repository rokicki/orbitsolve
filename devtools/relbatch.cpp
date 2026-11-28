// relbatch: simulate solving K wing orbits at once, relative to one shared frame, with batched moves.
//
// A batch is A B A^-1: B a sequence of outer turns, A a product of the two orbit slices on one axis (dX^a,
// d'X^b where d' = n+1-d; 15 choices, 1 or 2 slice turns), chosen PER ORBIT (or none).  Outer turns move
// only their own face's centres, so when B's net turn on each face cut by that axis is 0 mod 4, the centre
// effect of B (rotations of the two faces on the axis, which the slices never touch) commutes with every
// such A, and A B A^-1 keeps centres solved whatever the orbits choose, at every depth at once.  Each
// slice moves only its own orbit; orbits that choose nothing just ride with B like the frame.  Cost:
// |B| + sum over orbits of the slice turns in A (each played twice).
//
// Pool: every canonical outer B of length 1..LB meeting the condition for an axis (deduplicated by the
// effect), plus optionally single-orbit relative lines (relcycles.txt etc.: --single FILE, one orbit each).
// Beam search over the K-orbit state (slots of each orbit's wings + the frame); each candidate batch is
// expanded with the best A per orbit (most need removed, then fewest turns; taken when it removes need).
// Score = moves + lambda * total need.  Reports moves per orbit.  --check verifies the batch model with
// stickers on a big cube (centres colour-solved, every orbit's wings and the frame as modelled).
//
//   relbatch [--k K] [--lb LB] [--beam W] [--lambda L] [--n COUNT] [--seed S] [--threads T]
//            [--single FILE]... [--check]
#include "certcube.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <random>
#include <thread>
#include <unordered_set>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const int axisOf[6] = {0, 1, 2, 1, 2, 0};  // ULFRBD
typedef std::array<int8_t, 24> P24;
static int need(const int8_t *p) {
  bool sn[24] = {};
  int odd = 0;
  for (int k = 0; k < 24; k++)
    if (!sn[k]) { int l = 0; for (int j = k; !sn[j]; j = p[j]) sn[j] = true, l++; odd += l & 1; }
  return (24 - odd) / 2;
}
struct Opt { P24 W; int turns; int a1, a2; };  // W: wing slots (dst form) for an orbit taking this A
struct Cand { std::vector<cc::Mv> B; int axis; P24 G; std::vector<Opt> opt; bool single; };

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  int K = 8, LB = 3, beamW = 1, count = 20, threads = 4;
  double lambda = 4;
  unsigned seed = 1;
  bool check = false;
  std::vector<std::string> singles;
  for (int i = 1; i < argc; i++) {
    std::string o = argv[i];
    auto nx = [&] { if (i + 1 >= argc) { fprintf(stderr, "%s needs a value\n", o.c_str()); exit(1); } return std::string(argv[++i]); };
    if (o == "--k") K = stoi(nx());
    else if (o == "--lb") LB = stoi(nx());
    else if (o == "--beam") beamW = stoi(nx());
    else if (o == "--lambda") lambda = stod(nx());
    else if (o == "--n") count = stoi(nx());
    else if (o == "--seed") seed = stoi(nx());
    else if (o == "--threads") threads = stoi(nx());
    else if (o == "--single") singles.push_back(nx());
    else if (o == "--check") check = true;
    else { fprintf(stderr, "unknown option %s\nusage: relbatch [--k K] [--lb LB] [--beam W] [--lambda L] [--n COUNT] [--seed S] [--threads T] [--single FILE]... [--check]\n", o.c_str()); return 1; }
  }
  cc::Cube C6(6);
  const auto wf6 = cc::wingFacelets(C6, 2);
  std::vector<int> in6(C6.pos.size(), -1);
  for (int k = 0; k < 24; k++) in6[wf6[k]] = k;
  int mw[6][3][4][24];  // the wing in slot k goes to mw[f][depth][amt][k] (depth 1 outer, 2 slice)
  for (int f = 0; f < 6; f++)
    for (int dp = 1; dp <= 2; dp++)
      for (int a = 0; a <= 3; a++)
        for (int k = 0; k < 24; k++) {
          int i = wf6[k];
          for (int q = 0; q < a; q++) i = C6.perms[f][dp - 1][i];
          mw[f][dp][a][k] = in6[i];
        }
  auto compose = [](const int8_t *first, const int8_t *then, int8_t *out) { for (int k = 0; k < 24; k++) out[k] = then[first[k]]; };
  // ---- batch pool
  std::vector<Cand> pool;
  {
    std::unordered_set<std::string> seen;
    std::vector<cc::Mv> B;
    long nB = 0;
    std::function<void(int)> gen = [&](int len) {
      if (len > 0) {
        nB++;
        P24 G;
        int net[6] = {};
        for (int k = 0; k < 24; k++) G[k] = k;
        for (auto &m : B) { for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]]; net[m.face] += m.amt; }
        for (int ax = 0; ax < 3; ax++) {
          bool ok = true;
          for (int f = 0; f < 6; f++) if (axisOf[f] != ax && net[f] % 4 && !getenv("RELBATCH_NOCOND")) ok = false;
          if (!ok) continue;
          int fa[2], nf = 0;
          for (int f = 0; f < 6; f++) if (axisOf[f] == ax) fa[nf++] = f;
          Cand c;
          c.B = B, c.axis = ax, c.G = G, c.single = false;
          std::string key((char *)G.data(), 24);
          for (int a1 = 0; a1 < 4; a1++)
            for (int a2 = 0; a2 < 4; a2++) {
              if (!a1 && !a2) continue;
              P24 A, Ai, W, t;
              for (int k = 0; k < 24; k++) A[k] = mw[fa[1]][2][a2][mw[fa[0]][2][a1][k]], Ai[A[k]] = k;
              compose(A.data(), G.data(), t.data());
              compose(t.data(), Ai.data(), W.data());
              // relative effect identity?  R = G^-1 W
              bool moved = false;
              for (int k = 0; k < 24; k++) moved |= W[k] != G[k];
              if (!moved) continue;
              c.opt.push_back({W, (a1 > 0) + (a2 > 0), a1, a2});
              key += std::string((char *)W.data(), 24);
            }
          if (c.opt.empty()) continue;
          if (seen.insert(key).second) pool.push_back(c);
        }
      }
      if (len == LB) return;
      for (int f = 0; f < 6; f++) {
        if (!B.empty()) {
          const int pf = B.back().face;
          if (pf == f) continue;
          if (axisOf[pf] == axisOf[f] && pf > f) continue;
        }
        for (int a = 1; a <= 3; a++) { B.push_back({f, 1, a}); gen(len + 1); B.pop_back(); }
      }
    };
    gen(0);
    printf("batch pool: %ld outer sequences of length 1..%d, %zu distinct batches\n", nB, LB, pool.size());
  }
  // ---- single-orbit lines
  for (auto &fn : singles) {
    FILE *f = fopen(fn.c_str(), "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", fn.c_str()); return 1; }
    char buf[4096];
    long n0 = pool.size();
    std::unordered_set<std::string> seen;
    while (fgets(buf, sizeof buf, f)) {
      std::string l = buf;
      while (!l.empty() && l.back() == '\n') l.pop_back();
      std::vector<cc::Mv> mv;
      if (l.empty() || l[0] == '#' || !cc::parseMoves(l, mv) || mv.empty()) continue;
      P24 W, G;
      for (int k = 0; k < 24; k++) W[k] = G[k] = k;
      for (auto &m : mv) {
        for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
        if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
      }
      std::string key((char *)W.data(), 24);
      key += std::string((char *)G.data(), 24);
      if (!seen.insert(key).second) continue;
      Cand c;
      c.B = mv, c.axis = -1, c.G = G, c.single = true;
      c.opt.push_back({W, (int)mv.size(), 0, 0});
      pool.push_back(c);
    }
    fclose(f);
    printf("single-orbit lines from %s: %ld\n", fn.c_str(), (long)pool.size() - n0);
  }
  // ---- sticker check of the batch model on a 13x13x13 (orbits 2..6)
  if (check) {
    const int N = 13, NO = 5;
    cc::Cube C(N);
    std::vector<std::vector<int>> wfs;
    std::vector<std::vector<int>> inw;
    for (int d = 2; d < 2 + NO; d++) {
      wfs.push_back(cc::wingFacelets(C, d));
      std::vector<int> iv(C.pos.size(), -1);
      for (int k = 0; k < 24; k++) iv[wfs.back()[k]] = k;
      inw.push_back(iv);
    }
    std::mt19937_64 rng(seed);
    long tested = 0, bad = 0;
    for (auto &c : pool) {
      if (c.single) continue;
      int fa[2], nf = 0;
      for (int f = 0; f < 6; f++) if (axisOf[f] == c.axis) fa[nf++] = f;
      std::vector<int> choice(NO);
      for (int o = 0; o < NO; o++) choice[o] = (int)(rng() % (c.opt.size() + 1)) - 1;
      std::vector<cc::Mv> A;
      for (int o = 0; o < NO; o++)
        if (choice[o] >= 0) {
          if (c.opt[choice[o]].a1) A.push_back({fa[0], o + 2, c.opt[choice[o]].a1});
          if (c.opt[choice[o]].a2) A.push_back({fa[1], o + 2, c.opt[choice[o]].a2});
        }
      std::vector<cc::Mv> seq = A;
      for (auto &m : c.B) seq.push_back(m);
      for (int i = (int)A.size() - 1; i >= 0; i--) seq.push_back({A[i].face, A[i].depth, 4 - A[i].amt});
      std::vector<int> pos(C.pos.size()), tmp;  // pos as content: a[i] = original facelet now at i
      for (size_t i = 0; i < pos.size(); i++) pos[i] = i;
      for (auto &m : seq) C.apply(pos, m, tmp);
      bool ok = true;
      // centres colour-solved: every facelet not on the border of its face holds a facelet of the same face
      for (size_t i = 0; i < pos.size(); i++) {
        const int f = i / (N * N), r = i / N % N, col = i % N;
        if (r == 0 || r == N - 1 || col == 0 || col == N - 1) continue;
        if (pos[i] / (N * N) != f) ok = false;
      }
      // each orbit: the wing now in slot j came from slot W^-1(j): compare with the model
      for (int o = 0; o < NO; o++) {
        const int8_t *W = choice[o] >= 0 ? c.opt[choice[o]].W.data() : c.G.data();
        for (int k = 0; k < 24; k++) {
          // wing k (in slot k) moves to W[k]: the facelet now at slot W[k] came from slot k
          if (inw[o][pos[wfs[o][W[k]]]] != k) ok = false;
        }
      }
      tested++;
      if (!ok) { if (bad++ < 3) { printf("  model mismatch:"); for (auto &m : seq) printf(" %s", cc::mvText(m).c_str()); printf("\n"); } }
    }
    printf("check on %dx%dx%d, orbits 2..%d: %ld sampled batches with random per-orbit choices, %ld mismatches: %s\n", N, N, N, NO + 1, tested, bad, bad ? "FAIL" : "PASS");
    if (bad) return 1;
  }
  // ---- simulate
  struct St { std::vector<P24> S; P24 F; int cost, needT; double score; };
  std::mt19937_64 rng(seed + 1000);
  long total = 0, batchMoves = 0, singleMoves = 0;
  int worst = 0;
  const double t0 = now();
  for (int t = 0; t < count; t++) {
    St s0;
    s0.S.resize(K);
    for (auto &sl : s0.S) {
      for (int k = 0; k < 24; k++) sl[k] = k;
      while (true) {
        std::shuffle(sl.begin(), sl.end(), rng);
        bool sn[24] = {};
        int c = 0;
        for (int k = 0; k < 24; k++) if (!sn[k]) { c++; for (int j = k; !sn[j]; j = sl[j]) sn[j] = true; }
        if (((24 - c) & 1) == 0) break;
      }
    }
    for (int k = 0; k < 24; k++) s0.F[k] = k;
    s0.cost = 0, s0.needT = 0;
    for (auto &sl : s0.S) s0.needT += need(sl.data());  // F = identity: relative = slots
    s0.score = lambda * s0.needT;
    std::vector<St> beam = {s0};
    long bm = 0, sm = 0;
    while (beam[0].needT > 0) {
      // children: per beam state, per candidate
      struct Child { int bi; size_t ci; std::vector<int8_t> ch; int cost, needT; double score; };
      std::vector<std::vector<Child>> per(threads);
      for (size_t bi = 0; bi < beam.size(); bi++) {
        const St &b = beam[bi];
        if (b.needT == 0) { per[0].push_back({(int)bi, (size_t)-1, {}, b.cost, 0, b.score}); continue; }
        std::vector<int> nb(K);
        for (int o = 0; o < K; o++) {
          int8_t Fi[24], r[24];
          for (int k = 0; k < 24; k++) Fi[b.F[k]] = k;
          for (int k = 0; k < 24; k++) r[k] = Fi[b.S[o][k]];
          nb[o] = need(r);
        }
        std::atomic<size_t> next{0};
        auto work = [&](int tid) {
          for (size_t ci; (ci = next.fetch_add(1)) < pool.size();) {
            const Cand &c = pool[ci];
            int8_t F2[24], Fi2[24];
            for (int k = 0; k < 24; k++) F2[k] = c.G[b.F[k]];
            for (int k = 0; k < 24; k++) Fi2[F2[k]] = k;
            std::vector<int8_t> ch(K, -1);
            int cost = c.single ? 0 : (int)c.B.size(), needT = 0, gain = 0;
            int bestO = -1, bestD = 0;
            for (int o = 0; o < K; o++) {
              if (!nb[o]) continue;
              int bd = 0, bt = 0, bj = -1;
              for (size_t j = 0; j < c.opt.size(); j++) {
                const auto &op = c.opt[j];
                int8_t r[24];
                for (int k = 0; k < 24; k++) r[k] = Fi2[op.W[b.S[o][k]]];
                const int d = nb[o] - need(r);
                if (d > bd || (d == bd && d > 0 && op.turns < bt)) bd = d, bt = op.turns, bj = j;
              }
              if (c.single) { if (bd > bestD) bestD = bd, bestO = o, bj = 0; continue; }
              if (bj >= 0 && lambda * bd > 2 * bt) { ch[o] = bj; cost += 2 * bt; gain += bd; }
            }
            if (c.single) {
              if (bestO < 0) continue;
              ch[bestO] = 0, gain = bestD, cost = c.opt[0].turns;
            }
            if (!gain) continue;
            needT = b.needT - gain;
            per[tid].push_back({(int)bi, ci, ch, b.cost + cost, needT, b.cost + cost + lambda * needT});
          }
        };
        std::vector<std::thread> th;
        for (int i = 1; i < threads; i++) th.emplace_back(work, i);
        work(0);
        for (auto &x : th) x.join();
      }
      std::vector<Child> all;
      for (auto &v : per) for (auto &c : v) all.push_back(std::move(c));
      if (all.empty()) { fprintf(stderr, "stuck\n"); return 1; }
      // keep the best beamW (by score; ratio-like tie break)
      std::sort(all.begin(), all.end(), [](const Child &a, const Child &b) { return a.score < b.score; });
      std::vector<St> nbm;
      std::unordered_set<std::string> seenS;
      for (auto &c : all) {
        if ((int)nbm.size() >= beamW) break;
        const St &b = beam[c.bi];
        St n = b;
        if (c.ci != (size_t)-1) {
          const Cand &cd = pool[c.ci];
          for (int o = 0; o < K; o++) {
            const int8_t *W = c.ch[o] >= 0 ? cd.opt[c.ch[o]].W.data() : cd.G.data();
            P24 sl;
            for (int k = 0; k < 24; k++) sl[k] = W[n.S[o][k]];
            n.S[o] = sl;
          }
          P24 F2;
          for (int k = 0; k < 24; k++) F2[k] = cd.G[n.F[k]];
          n.F = F2;
          n.cost = c.cost, n.needT = c.needT, n.score = c.score;
        }
        // dedupe by relative state
        std::string key;
        int8_t Fi[24];
        for (int k = 0; k < 24; k++) Fi[n.F[k]] = k;
        for (int o = 0; o < K; o++) for (int k = 0; k < 24; k++) key += (char)Fi[n.S[o][k]];
        if (seenS.insert(key).second) nbm.push_back(std::move(n));
      }
      // greedy-beam steps are not cost-aligned: a state with lower score but fewer steps is fine
      beam = std::move(nbm);
      std::stable_sort(beam.begin(), beam.end(), [](const St &a, const St &b) { return a.needT < b.needT || (a.needT == b.needT && a.cost < b.cost); });
      if (beam[0].needT == 0) break;
    }
    // finished: the solved state with least cost
    int best = 1 << 30;
    for (auto &b : beam) if (b.needT == 0) best = std::min(best, b.cost);
    total += best;
    worst = std::max(worst, best);
    (void)bm, (void)sm;
  }
  (void)batchMoves, (void)singleMoves;
  printf("K %d orbits, LB %d, beam %d, lambda %.1f, %d trials: %.2f moves per orbit (worst trial %.2f per orbit) (%.0fs)\n", K, LB, beamW,
         lambda, count, (double)total / count / K, (double)worst / K, now() - t0);
  return 0;
}
