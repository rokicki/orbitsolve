// relneed: how much need can a wing state have while every 3-cycle that lowers it costs at least THR moves?
//
// State: an even permutation p of the 24 wings in line coordinates (the relative state conjugated by the frame, so
// a 3-cycle t lowers it when need(t o p) = need(p) - 1, and t costs cost1(t), its relcycles.txt length).
// need(p) = (24 - #odd cycles) / 2.  DFS over p cycle by cycle (each cycle starts at the smallest unused point),
// pruning as soon as a lowering 3-cycle of cost < THR is certain:
//   - three consecutive points b -> c -> d of a cycle: t = (c b d) (c->b, b->d, d->c) removes b and c from it;
//   - when a cycle closes, every 3-cycle whose points all lie in closed cycles and that touches the new cycle is
//     judged exactly (its effect on need depends only on the cycles it touches);
// and by need: closed need + (unused points) / 2 must reach the target.  Reports the largest need of a state
// whose every lowering 3-cycle costs >= THR (and one such state), or proves none reaches TARGET.
//
//   relneed RELCYCLES [--thr T (default 9)] [--target J (default: search the maximum)] [--threads N]
#include "certcube.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

static double tStart = 0;
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static int cost3[24][24][24];  // cost of the 3-cycle a->b, b->c, c->a
static int THR = 9;
static std::atomic<int> bestNeed{-1};
static std::mutex outM;
static int bestP[24];
static std::atomic<long> nodes{0};
static bool stopAtFirst = false;
static int splitK = 0, splitM = 1;  // --split K/M: this process explores subtree roots (first node with >= 6 closed points) K mod M
static bool assigned = false;
static long splitCtr = 0;  // --first: stop at the first state reaching the target
static bool countOnly = false;  // root-count prepass (2026-12-03): walk to the subtree roots only, for done/total + ETA
static long splitTotal = 0;

struct S {
  int p[24];       // -1 unknown
  bool used[24];
  int closedNeed, closedOdd, nClosed;  // over closed cycles
  int closedPts[24], nPts;
};

// need contribution of a permutation restricted to a point set (closed under it)
static int needOn(const int *q, const int *pts, int n) {
  bool sn[24] = {};
  int odd = 0;
  for (int i = 0; i < n; i++) {
    const int x = pts[i];
    if (sn[x]) continue;
    int l = 0;
    for (int j = x; !sn[j]; j = q[j]) sn[j] = true, l++;
    odd += l & 1;
  }
  return (n - odd) / 2;
}

static void dfs(S &s, int target);

// after closing the cycle containing the points newPts[0..nn): exact check of 3-cycles on closed points touching it
static bool closedOK(const S &s, const int *newPts, int nn) {
  bool inNew[24] = {}, closed[24] = {};
  for (int i = 0; i < nn; i++) inNew[newPts[i]] = true;
  for (int i = 0; i < s.nPts; i++) closed[s.closedPts[i]] = true;
  const int base = needOn(s.p, s.closedPts, s.nPts);
  for (int a = 0; a < 24; a++) {
    if (!closed[a]) continue;
    for (int b = 0; b < 24; b++) {
      if (b == a || !closed[b]) continue;
      for (int c = 0; c < 24; c++) {
        if (c == a || c == b || !closed[c]) continue;
        if (!(inNew[a] || inNew[b] || inNew[c])) continue;
        if (a > b || a > c) continue;  // rotation canonical: a smallest
        if (cost3[a][b][c] >= THR) continue;
        int q[24];
        for (int i = 0; i < s.nPts; i++) {
          const int x = s.closedPts[i];
          int y = s.p[x];
          y = y == a ? b : y == b ? c : y == c ? a : y;  // q = t o p
          q[x] = y;
        }
        if (needOn(q, s.closedPts, s.nPts) == base - 1) return false;
      }
    }
  }
  return true;
}

static void extend(S &s, int start, int prev2, int prev, int len, int target) {
  // path start -> ... -> prev2 -> prev (len points); choose p[prev]
  nodes++;
  if ((nodes & ((1 << 24) - 1)) == 0) {  // progress about every 16M nodes, at most once a minute
    static double last = 0;
    const double t = now();
    if (t - last > 60 && !countOnly) {
      last = t;
      if (splitTotal > 0 && splitCtr > 0) {
        const double el = t - tStart, fr = (double)splitCtr / splitTotal;
        fprintf(stderr, "  ... %ld nodes, %.0f nodes/s, split roots passed %ld of %ld (%.1f%%), %.1f h elapsed, ETA ~%.1f h (roots vary in size)\n",
                nodes.load(), nodes / el, splitCtr, splitTotal, 100 * fr, el / 3600, el * (1 - fr) / fr / 3600);
      } else fprintf(stderr, "  ... %ld nodes, %.0f nodes/s, split roots passed %ld, %.1f h elapsed\n", nodes.load(), nodes / (t - tStart), splitCtr, (t - tStart) / 3600);
    }
  }
  if (stopAtFirst && bestNeed >= target) return;
  if (splitM > 1 && !assigned) {  // subtree roots: the first node with >= 7 points placed
    int placed = 0;
    for (int x = 0; x < 24; x++) placed += s.used[x];
    if (placed >= 7) {
      if (countOnly) { splitCtr++; return; }
      if (splitCtr++ % splitM != splitK) return;
      assigned = true;
      extend(s, start, prev2, prev, len, target);
      assigned = false;
      return;
    }
  }
  int unusedCnt = 0;
  for (int x = 0; x < 24; x++) unusedCnt += !s.used[x];
  // bound: closed need + this cycle (at most (len + unused) / 2) + nothing more
  if (s.closedNeed + (len + unusedCnt) / 2 < target) return;
  // close
  if (len >= 2) {
    bool ok = true;
    if (len >= 3) {
      // triples prev2 -> prev -> start and prev -> start -> p[start]
      ok = cost3[prev][prev2][start] >= THR && cost3[start][prev][s.p[start]] >= THR;
    }
    if (ok) {
      s.p[prev] = start;
      int pts[24], n = 0;
      for (int j = start;; j = s.p[j]) { pts[n++] = j; if (s.p[j] == start) break; }
      const int sn = s.nPts;
      for (int i = 0; i < n; i++) s.closedPts[s.nPts++] = pts[i];
      if (closedOK(s, pts, n)) {
        const int sv = s.closedNeed;
        s.closedNeed = needOn(s.p, s.closedPts, s.nPts);
        dfs(s, target);
        s.closedNeed = sv;
      }
      s.nPts = sn;
      s.p[prev] = -1;
    }
  }
  for (int y = start + 1; y < 24; y++) {
    if (s.used[y]) continue;
    if (len >= 2 && cost3[prev][prev2][y] < THR) continue;  // triple prev2 -> prev -> y
    s.p[prev] = y, s.used[y] = true;
    extend(s, start, prev, y, len + 1, target);
    s.p[prev] = -1, s.used[y] = false;
  }
}

static void dfs(S &s, int target) {
  if (stopAtFirst && bestNeed >= target) return;
  if (splitM > 1 && !assigned) {
    int placed = 0;
    for (int x = 0; x < 24; x++) placed += s.used[x];
    if (placed >= 7) {
      if (countOnly) { splitCtr++; return; }
      if (splitCtr++ % splitM != splitK) return;
      assigned = true;
      dfs(s, target);
      assigned = false;
      return;
    }
  }
  int start = -1;
  for (int x = 0; x < 24; x++) if (!s.used[x]) { start = x; break; }
  if (start < 0) {
    // complete: even permutation?
    bool sn[24] = {};
    int cyc = 0;
    for (int k = 0; k < 24; k++) if (!sn[k]) { cyc++; for (int j = k; !sn[j]; j = s.p[j]) sn[j] = true; }
    if ((24 - cyc) & 1) return;
    if (s.closedNeed >= target) {
      std::lock_guard<std::mutex> g(outM);
      if (s.closedNeed > bestNeed) { bestNeed = s.closedNeed; memcpy(bestP, s.p, sizeof bestP); }
    }
    return;
  }
  {
    int unusedCnt = 0;
    for (int x = 0; x < 24; x++) unusedCnt += !s.used[x];
    if (s.closedNeed + unusedCnt / 2 < target) return;
  }
  // fixed point (it can take part in lowering 3-cycles with other closed cycles: judged exactly)
  s.used[start] = true;
  s.p[start] = start;
  s.closedPts[s.nPts++] = start;
  { const int one[1] = {start}; if (closedOK(s, one, 1)) dfs(s, target); }
  s.nPts--;
  s.p[start] = -1;
  // a cycle start -> y -> ...
  for (int y = start + 1; y < 24; y++) {
    if (s.used[y]) continue;
    s.p[start] = y, s.used[y] = true;
    extend(s, start, start, y, 2, target);
    s.p[start] = -1, s.used[y] = false;
  }
  s.used[start] = false;
}

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  if (argc < 2) { fprintf(stderr, "usage: relneed RELCYCLES [--thr T] [--target J]\n"); return 1; }
  int target = -1;
  for (int i = 2; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--thr" && i + 1 < argc) THR = atoi(argv[++i]);
    else if (o == "--target" && i + 1 < argc) target = atoi(argv[++i]);
    else if (o == "--first") stopAtFirst = true;
    else if (o == "--split" && i + 1 < argc) { if (sscanf(argv[++i], "%d/%d", &splitK, &splitM) != 2 || splitM < 1 || splitK < 0 || splitK >= splitM) { fprintf(stderr, "--split K/M\n"); return 1; } }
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
  for (auto &x : cost3) for (auto &y : x) for (auto &z : y) z = 99;
  FILE *f = fopen(argv[1], "r");
  if (!f) { fprintf(stderr, "cannot open\n"); return 1; }
  char buf[4096];
  long n = 0;
  while (fgets(buf, sizeof buf, f)) {
    std::string l = buf;
    while (!l.empty() && l.back() == '\n') l.pop_back();
    std::vector<cc::Mv> mv;
    if (l.empty() || l[0] == '#' || !cc::parseMoves(l, mv)) continue;
    int W[24], G[24], Gi[24], R[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : mv) {
      for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
    }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
    int a = -1;
    for (int k = 0; k < 24; k++) if (R[k] != k) { a = k; break; }
    const int b = R[a], c = R[b];
    const int len = mv.size();
    for (int r = 0; r < 3; r++) {
      const int x[3] = {a, b, c};
      int &e = cost3[x[r]][x[(r + 1) % 3]][x[(r + 2) % 3]];
      e = std::min(e, len);
    }
    n++;
  }
  fclose(f);
  printf("%ld 3-cycles read; threshold: every lowering 3-cycle costs >= %d\n", n, THR);
  // sanity: the solver's convention q[x] = t[p[x]] and the consecutive-triple rule
  {
    int p[24];
    for (int k = 0; k < 24; k++) p[k] = k;
    // cycle 0->1->2->3->0, t = (2 1 3): 2->1, 1->3, 3->2
    p[0] = 1, p[1] = 2, p[2] = 3, p[3] = 0;
    int t[24];
    for (int k = 0; k < 24; k++) t[k] = k;
    t[2] = 1, t[1] = 3, t[3] = 2;
    int q[24], all[24];
    for (int k = 0; k < 24; k++) q[k] = t[p[k]], all[k] = k;
    if (needOn(q, all, 24) != needOn(p, all, 24) - 1) { fprintf(stderr, "triple rule self-test failed\n"); return 1; }
  }
  const double t0 = now();
  tStart = t0;
  const int lo = target > 0 ? target : 1;
  for (int tg = target > 0 ? target : 12; tg >= lo; tg--) {
    S s;
    for (int k = 0; k < 24; k++) s.p[k] = -1, s.used[k] = false;
    s.closedNeed = 0, s.nPts = 0;
    nodes = 0;
    if (splitM > 1) {  // prepass: count every subtree root (all parts), so progress lines give done/total
      const double tc = now();
      countOnly = true; splitCtr = 0;
      dfs(s, tg);
      splitTotal = splitCtr; splitCtr = 0; countOnly = false;
      fprintf(stderr, "target need %d: %ld subtree roots in all, ~%ld for this part (%ld nodes, %.1fs)\n", tg, splitTotal, splitTotal / splitM, nodes.load(), now() - tc);
      nodes = 0; tStart = now();
    }
    dfs(s, tg);
    printf("target need %d: %s (%ld nodes, %.0fs)\n", tg, bestNeed >= tg ? "FOUND" : "none", nodes.load(), now() - t0);
    fflush(stdout);
    if (bestNeed >= tg) {
      printf("state of need %d with every lowering 3-cycle >= %d:", bestNeed.load(), THR);
      bool sn[24] = {};
      for (int k = 0; k < 24; k++) {
        if (sn[k] || bestP[k] == k) { sn[k] = true; continue; }
        printf(" (");
        for (int j = k; !sn[j]; j = bestP[j]) sn[j] = true, printf("%d%s", j, sn[bestP[j]] ? "" : " ");
        printf(")");
      }
      printf("\n");
      break;
    }
  }
  return 0;
}
