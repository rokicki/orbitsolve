// relwing: wing 3-cycles "relative to the frame".
//
// Model (one wing orbit, depth 2 on the 6x6x6 reference, depth 2 = any slice depth d): corners, midges and
// the other wing orbits are moved only by outer turns, so they form a frame that the outer turns carry as a
// legal 3x3x3 position; one 3x3x3 solve at the very end puts the frame (and every orbit solved relative to
// it) home.  For a sequence M of depth-1/2 moves let W = its permutation of the orbit's 24 wing slots and
// G = the permutation of the outer turns alone.  The relative effect is R = G^-1 W (dst form:
// R[k] = Ginv[W[k]]).  Outer turns at the end of M do not change R; outer turns h in front conjugate it
// (R(hM) = h^-1 R h).  So every algorithm can drop its trailing outer turns, and leading outer turns act as
// one-sided setups.
//
// Input: wing algorithm files (one sequence per line, optional leading move count, '#' comments).  Each
// line, its 48 symmetric images and their inverses are stripped of leading and trailing outer turns
// (the core keeps the centres colour-solved: outer turns at either end of a centre-keeping line only turn
// uniform faces).  Cores whose R is a 3-cycle seed a Dijkstra over the 4048 3-cycles with edges "prepend
// one outer turn" (cost 1).  Output: per 3-cycle the cheapest setup + core, its length distribution, and a
// check of every chosen sequence on N 6..MAXN, every depth: centres keep their colour, every facelet other
// than centres and depth-d wings ends where the outer turns alone take it, and the depth-d wings' relative
// effect is the reference R.
//
//   relwing FILE... [--maxn N] [--out FILE] [--keep-trailing]
#include "certcube.h"
#include <algorithm>
#include <chrono>
#include <map>
#include <queue>
#include <set>
#include <unordered_map>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
typedef std::vector<cc::Mv> Seq;
static std::string text(const Seq &s) {
  std::string t;
  for (auto &m : s) t += (t.empty() ? "" : " ") + cc::mvText(m);
  return t;
}

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  int maxN = 10;
  bool keepTrailing = false;
  std::string out;
  std::vector<std::string> files;
  for (int i = 1; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--maxn" && i + 1 < argc) maxN = atoi(argv[++i]);
    else if (o == "--out" && i + 1 < argc) out = argv[++i];
    else if (o == "--keep-trailing") keepTrailing = true;
    else if (o[0] == '-') { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
    else files.push_back(o);
  }
  if (files.empty()) { fprintf(stderr, "usage: relwing FILE... [--maxn N] [--out FILE] [--keep-trailing]\n"); return 1; }
  const double t0 = now();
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
  // the 48 symmetries as face maps (+ reflection flag)
  std::vector<std::pair<std::array<int, 6>, bool>> syms;
  {
    int perm[3] = {0, 1, 2};
    do {
      for (int sg = 0; sg < 8; sg++) {
        int M[3][3] = {};
        for (int r = 0; r < 3; r++) M[r][perm[r]] = (sg >> r & 1) ? -1 : 1;
        const int det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
        std::array<int, 6> fm;
        for (int f = 0; f < 6; f++) {
          const auto n = cc::Cube::normalOf(f);
          std::array<int, 3> v = {M[0][0] * n[0] + M[0][1] * n[1] + M[0][2] * n[2], M[1][0] * n[0] + M[1][1] * n[1] + M[1][2] * n[2],
                                  M[2][0] * n[0] + M[2][1] * n[1] + M[2][2] * n[2]};
          for (int g = 0; g < 6; g++) if (cc::Cube::normalOf(g) == v) fm[f] = g;
        }
        syms.push_back({fm, det < 0});
      }
    } while (std::next_permutation(perm, perm + 3));
  }
  auto rel = [&](const Seq &s, int *R) {
    int W[24], G[24], Gi[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : s) {
      for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
    }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
  };
  // read and expand
  std::set<std::string> seenCore;
  std::vector<Seq> cores;
  long lines = 0;
  for (auto &fn : files) {
    FILE *f = fopen(fn.c_str(), "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", fn.c_str()); return 1; }
    char buf[4096];
    while (fgets(buf, sizeof buf, f)) {
      std::string l = buf;
      while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
      if (l.empty() || l[0] == '#') continue;
      size_t q = 0;
      while (q < l.size() && isdigit((unsigned char)l[q])) q++;
      if (q > 0 && q < l.size() && (l[q] == ' ' || l[q] == '\t')) { while (q < l.size() && (l[q] == ' ' || l[q] == '\t')) q++; }
      else q = 0;
      Seq mv;
      if (!cc::parseMoves(l.substr(q), mv) || mv.empty()) continue;
      bool ok = true;
      for (auto &m : mv) ok &= m.depth == 1 || m.depth == 2;
      if (!ok) continue;
      lines++;
      for (auto &[fm, refl] : syms)
        for (int inv = 0; inv < 2; inv++) {
          Seq s;
          for (auto &m : mv) s.push_back({fm[m.face], m.depth, refl ? 4 - m.amt : m.amt});
          if (inv) {
            std::reverse(s.begin(), s.end());
            for (auto &m : s) m.amt = 4 - m.amt;
          }
          size_t a = 0, b = s.size();
          while (a < b && s[a].depth == 1) a++;
          if (!keepTrailing) while (b > a && s[b - 1].depth == 1) b--;
          if (a >= b) continue;
          Seq c(s.begin() + a, s.begin() + b);
          if (seenCore.insert(text(c)).second) cores.push_back(c);
        }
    }
    fclose(f);
  }
  printf("%ld lines read; %zu distinct cores (symmetries, inverses, outer turns stripped)\n", lines, cores.size());
  // classify cores by their relative effect
  std::map<int, long> typeCount;  // number of moved wings -> cores
  std::map<std::string, std::pair<int, std::string>> otherMin;  // cycle type -> shortest core
  std::unordered_map<std::string, int> idx;  // 3-cycle key -> node
  std::vector<std::array<int, 24>> node;
  std::vector<int> dist;
  std::vector<int> fromCore, fromNode, viaMove;  // provenance: core index (seed) or (prev node, prepended move)
  std::map<int, long> seedLen;
  auto key = [](const int *p) { return std::string((const char *)p, 24 * sizeof(int)); };
  auto getNode = [&](const int *p) {
    auto k = key(p);
    auto it = idx.find(k);
    if (it != idx.end()) return it->second;
    const int id = node.size();
    idx[k] = id;
    std::array<int, 24> a;
    std::copy(p, p + 24, a.begin());
    node.push_back(a);
    dist.push_back(1 << 30);
    fromCore.push_back(-1), fromNode.push_back(-1), viaMove.push_back(-1);
    return id;
  };
  for (size_t ci = 0; ci < cores.size(); ci++) {
    int R[24];
    rel(cores[ci], R);
    int moved = 0;
    for (int k = 0; k < 24; k++) moved += R[k] != k;
    typeCount[moved]++;
    if (moved != 3) {
      std::vector<int> cl;
      bool sn[24] = {};
      for (int k = 0; k < 24; k++) if (!sn[k] && R[k] != k) { int l = 0; for (int j = k; !sn[j]; j = R[j]) sn[j] = true, l++; cl.push_back(l); }
      std::sort(cl.begin(), cl.end());
      std::string t;
      for (int l : cl) t += std::to_string(l) + ".";
      auto &e = otherMin[t];
      if (e.first == 0 || (int)cores[ci].size() < e.first) e = {(int)cores[ci].size(), text(cores[ci])};
      continue;
    }
    int cl = 0;
    for (int k = 0; k < 24; k++) if (R[k] != k) { cl = 1; for (int j = R[k]; j != k; j = R[j]) cl++; break; }
    if (cl != 3) continue;
    const int id = getNode(R);
    const int len = cores[ci].size();
    if (len < dist[id]) dist[id] = len, fromCore[id] = ci, fromNode[id] = -1;
  }
  printf("cores by number of wings moved relative to the frame:");
  for (auto &[m, c] : typeCount) printf(" %d:%ld", m, c);
  printf("\n");
  for (auto &[t, e] : otherMin) printf("  other relative cycle type %s shortest core %d: %s\n", t.c_str(), e.first, e.second.c_str());
  {
    std::map<int, long> h;
    for (size_t i = 0; i < node.size(); i++) h[dist[i]]++;
    printf("3-cycles given directly by a core: %zu of 4048; by core length:", node.size());
    for (auto &[l, c] : h) printf(" %d:%ld", l, c);
    printf("\n");
  }
  // Dijkstra: prepend an outer turn h: R -> h^-1 R h
  using QE = std::pair<int, int>;
  std::priority_queue<QE, std::vector<QE>, std::greater<QE>> pq;
  for (size_t i = 0; i < node.size(); i++) pq.push({dist[i], (int)i});
  while (!pq.empty()) {
    auto [d, u] = pq.top();
    pq.pop();
    if (d != dist[u]) continue;
    for (int f = 0; f < 6; f++)
      for (int a = 1; a <= 3; a++) {
        const int *h = mw[f][1][a];
        int hi[24], R2[24];
        for (int k = 0; k < 24; k++) hi[h[k]] = k;
        const auto R = node[u];
        for (int k = 0; k < 24; k++) R2[k] = hi[R[h[k]]];
        const int v = getNode(R2);
        if (d + 1 < dist[v]) { dist[v] = d + 1, fromNode[v] = u, viaMove[v] = f * 4 + a, fromCore[v] = -1; pq.push({d + 1, v}); }
      }
  }
  std::map<int, long> h;
  int worst = 0;
  for (size_t i = 0; i < node.size(); i++) h[dist[i]]++, worst = std::max(worst, dist[i]);
  printf("all 3-cycles with setups: %zu of 4048; worst %d; by length:", node.size(), worst);
  for (auto &[l, c] : h) printf(" %d:%ld", l, c);
  double avg = 0;
  for (auto &[l, c] : h) avg += (double)l * c;
  printf("; mean %.2f\n", avg / node.size());
  // sequences, and the check on N 6..MAXN
  auto seqOf = [&](int v) {
    Seq pre;
    while (fromCore[v] < 0) { pre.push_back({viaMove[v] / 4, 1, viaMove[v] % 4}); v = fromNode[v]; }
    Seq s = pre;
    for (auto &m : cores[fromCore[v]]) s.push_back(m);
    return s;
  };
  long bad = 0;
  std::vector<std::string> outLines;
  for (int N = 6; N <= maxN; N++) {
    cc::Cube C(N);
    const int M = N - 1, F = C.pos.size();
    for (int d = 2; d <= N / 2; d++) {
      std::vector<int> cls(F, 1);  // 0 centre, 2 depth-d wing, 1 other
      for (int f = 0; f < 6; f++)
        for (int r = 0; r < N; r++)
          for (int c = 0; c < N; c++) {
            const int i = C.index(f, r, c);
            if (r > 0 && r < M && c > 0 && c < M) { cls[i] = 0; continue; }
            const bool er = r == 0 || r == M, ec = c == 0 || c == M;
            const int along = er ? c : r;
            if (!(er && ec) && (along == d - 1 || along == N - d)) cls[i] = 2;
          }
      const auto wf = cc::wingFacelets(C, d);
      std::vector<int> at(F, -1);
      for (int k = 0; k < 24; k++) at[wf[k]] = k;
      std::vector<int> a(F), g(F), tmp;
      for (size_t v = 0; v < node.size(); v++) {
        Seq s = seqOf(v);
        for (int i = 0; i < F; i++) a[i] = g[i] = i;
        for (auto m : s) {
          if (m.depth == 2) m.depth = d;
          C.apply(a, m, tmp);
          if (m.depth == 1) C.apply(g, m, tmp);
        }
        bool ok = true;
        for (int j = 0; j < F && ok; j++) {
          if (cls[j] == 0) ok = C.faceOf[a[j]] == C.faceOf[j];
          else if (cls[j] == 1) ok = a[j] == g[j];
        }
        // relative effect from the facelets: W[k] = slot of wing k, G[k] = slot of frame position k
        int W[24], G[24], Gi[24];
        for (int j = 0; j < 24 && ok; j++) { W[at[a[wf[j]]] < 0 ? 0 : at[a[wf[j]]]] = j; G[at[g[wf[j]]] < 0 ? 0 : at[g[wf[j]]]] = j; }
        if (ok) {
          for (int k = 0; k < 24; k++) Gi[G[k]] = k;
          for (int k = 0; k < 24; k++) ok &= Gi[W[k]] == node[v][k];
        }
        if (!ok && bad++ < 5) printf("  check fails on %dx%dx%d depth %d: %s\n", N, N, N, d, text(s).c_str());
        if (N == 6 && d == 2) outLines.push_back(text(s));
      }
    }
  }
  printf("check of the %zu chosen sequences on N 6..%d, every depth: %ld fail\n", node.size(), maxN, bad);
  if (!out.empty()) {
    FILE *f = fopen(out.c_str(), "w");
    std::sort(outLines.begin(), outLines.end(), [](const std::string &x, const std::string &y) {
      const long cx = std::count(x.begin(), x.end(), ' '), cy = std::count(y.begin(), y.end(), ' ');
      return cx != cy ? cx < cy : x < y;
    });
    for (auto &l : outLines) fprintf(f, "%s\n", l.c_str());
    fclose(f);
  }
  printf("(%.0fs)\n", now() - t0);
  return bad ? 1 : 0;
}
