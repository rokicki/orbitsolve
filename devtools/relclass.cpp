// relclass: bounds for solving a wing orbit relative to the frame with several classes of relative moves.
//
// Seeds: cores (sequences of depth-1/2 moves, leading/trailing outer turns stripped, under the 48 symmetries and
// inversion) read from files.  For each class K of relative effect (a conjugacy class of S24: 3-cycles, double
// transpositions 2.2, 5-cycles, double 3-cycles 3.3) a Dijkstra over the class with "prepend one outer turn"
// (R -> h^-1 R h, cost 1) gives the cheapest setup + core for every element.  If the Dijkstra reaches the whole
// class, every element of K is available at any frame, so K's worst cost cK applies to any step that uses K.
// Then a dynamic programme over the 793 cycle types of even permutations of 24:
//   B(identity) = 0,  B(t) = min over complete classes K and types t' reachable from a permutation of type t by
//   one element of K with need(t') < need(t): cK + B(t')
// (reachable types depend only on t and K since K is a conjugacy class).  B(t) bounds the moves to solve any
// orbit of relative type t; max_t B(t) is the per-orbit bound without the parity fix.
//
//   relclass FILE... [--classes 3,2.2,5,3.3] [--threads T] [--out DIR]
#include "certcube.h"
#include <algorithm>
#include <atomic>
#include <functional>
#include <chrono>
#include <map>
#include <mutex>
#include <queue>
#include <set>
#include <thread>
#include <unordered_map>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
typedef std::vector<cc::Mv> Seq;
typedef std::array<int8_t, 24> Perm;

static std::string typeOf(const int8_t *p) {
  std::vector<int> cl;
  bool sn[24] = {};
  for (int k = 0; k < 24; k++)
    if (!sn[k]) { int l = 0; for (int j = k; !sn[j]; j = p[j]) sn[j] = true, l++; if (l > 1) cl.push_back(l); }
  std::sort(cl.begin(), cl.end());
  std::string t;
  for (int l : cl) t += std::to_string(l) + ".";
  return t.empty() ? "id" : t;
}
static int needOf(const int8_t *p) {
  bool sn[24] = {};
  int odd = 0;
  for (int k = 0; k < 24; k++)
    if (!sn[k]) { int l = 0; for (int j = k; !sn[j]; j = p[j]) sn[j] = true, l++; odd += l & 1; }
  return (24 - odd) / 2;
}
// key: the moved points and their images, 10 bits per point (up to 6 points)
static uint64_t keyOf(const int8_t *p) {
  uint64_t k = 0;
  int n = 0;
  for (int i = 0; i < 24; i++) if (p[i] != i) { k = k << 10 | (uint64_t)i << 5 | p[i]; n++; }
  return k << 4 | n;
}

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  std::vector<std::string> files, classes = {"3.", "2.2.", "5.", "3.3."};
  int threads = std::max(1u, std::thread::hardware_concurrency());
  std::string outDir;
  for (int i = 1; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--classes" && i + 1 < argc) {
      classes.clear();
      std::string v = argv[++i];
      size_t a = 0;
      while (a <= v.size()) { size_t b = v.find(',', a); if (b == std::string::npos) b = v.size(); classes.push_back(v.substr(a, b - a) + "."); a = b + 1; }
    } else if (o == "--threads" && i + 1 < argc) threads = atoi(argv[++i]);
    else if (o == "--out" && i + 1 < argc) outDir = argv[++i];
    else if (o[0] == '-') { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
    else files.push_back(o);
  }
  if (files.empty()) { fprintf(stderr, "usage: relclass FILE... [--classes 3,2.2,5,3.3] [--threads T] [--out DIR]\n"); return 1; }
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
  auto rel = [&](const Seq &s, int8_t *R) {
    int W[24], G[24], Gi[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : s) {
      for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]];
      if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]];
    }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
  };
  // seeds per class: key -> (length, core index)
  std::vector<Seq> cores;
  std::set<std::string> seenCore;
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
      for (auto &[fm, refl] : syms)
        for (int inv = 0; inv < 2; inv++) {
          Seq s;
          for (auto &m : mv) s.push_back({fm[m.face], m.depth, refl ? 4 - m.amt : m.amt});
          if (inv) { std::reverse(s.begin(), s.end()); for (auto &m : s) m.amt = 4 - m.amt; }
          size_t a = 0, b = s.size();
          while (a < b && s[a].depth == 1) a++;
          while (b > a && s[b - 1].depth == 1) b--;
          if (a >= b) continue;
          Seq c(s.begin() + a, s.begin() + b);
          std::string t;
          for (auto &m : c) t += cc::mvText(m) + " ";
          if (seenCore.insert(t).second) cores.push_back(c);
        }
    }
    fclose(f);
  }
  printf("%zu distinct cores\n", cores.size());
  // outer turns on wing slots, and inverses
  int H[18][24], Hi[18][24];
  for (int f = 0; f < 6; f++)
    for (int a = 1; a <= 3; a++)
      for (int k = 0; k < 24; k++) H[f * 3 + a - 1][k] = mw[f][1][a][k], Hi[f * 3 + a - 1][mw[f][1][a][k]] = k;
  std::map<std::string, int> classMax;
  std::map<std::string, std::vector<Perm>> classElems;
  std::map<std::string, std::unordered_map<uint64_t, std::pair<uint8_t, int>>> classDist;  // key -> (dist, core or -1-prevMove)
  for (auto &K : classes) {
    auto &dist = classDist[K];
    std::unordered_map<uint64_t, Perm> perm;
    for (size_t ci = 0; ci < cores.size(); ci++) {
      int8_t R[24];
      rel(cores[ci], R);
      if (typeOf(R) != K) continue;
      const uint64_t k = keyOf(R);
      auto it = dist.find(k);
      const int len = cores[ci].size();
      if (it == dist.end() || len < it->second.first) { dist[k] = {(uint8_t)len, (int)ci}; Perm p; std::copy(R, R + 24, p.begin()); perm[k] = p; }
    }
    const size_t seeds = dist.size();
    using QE = std::pair<int, uint64_t>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> pq;
    for (auto &[k, d] : dist) pq.push({d.first, k});
    while (!pq.empty()) {
      auto [d, k] = pq.top();
      pq.pop();
      if (d != dist[k].first) continue;
      const Perm R = perm[k];
      for (int h = 0; h < 18; h++) {
        int8_t R2[24];
        for (int x = 0; x < 24; x++) R2[x] = Hi[h][R[H[h][x]]];
        const uint64_t k2 = keyOf(R2);
        auto it = dist.find(k2);
        if (it == dist.end() || d + 1 < it->second.first) {
          dist[k2] = {(uint8_t)(d + 1), -1 - h};
          Perm p;
          std::copy(R2, R2 + 24, p.begin());
          perm[k2] = p;
          pq.push({d + 1, k2});
        }
      }
    }
    // class size
    std::vector<int> parts;
    for (size_t a = 0; a < K.size();) { size_t b = K.find('.', a); parts.push_back(atoi(K.substr(a, b - a).c_str())); a = b + 1; }
    double size = 1;
    {
      int used = 0;
      std::map<int, int> mult;
      for (int c : parts) {
        double ways = 1;
        for (int i = 0; i < c; i++) ways *= 24 - used - i;
        ways /= c;
        size *= ways;
        used += c;
        mult[c]++;
      }
      for (auto &[c, m] : mult) for (int i = 2; i <= m; i++) size /= i;
    }
    std::map<int, long> h;
    int mx = 0;
    for (auto &[k, d] : dist) h[d.first]++, mx = std::max(mx, (int)d.first);
    const bool complete = (double)dist.size() == size;
    printf("class %-6s seeds %zu, reached %zu of %.0f%s; worst %d; by cost:", K.c_str(), seeds, dist.size(), size, complete ? " (complete)" : " (INCOMPLETE)", mx);
    for (auto &[l, c] : h) printf(" %d:%ld", l, c);
    printf(" (%.0fs)\n", now() - t0);
    fflush(stdout);
    if (complete) {
      classMax[K] = mx;
      auto &v = classElems[K];
      v.reserve(perm.size());
      for (auto &[k, p] : perm) v.push_back(p);
    }
  }
  // dynamic programme over cycle types
  std::vector<std::vector<int>> parts;
  {
    std::vector<int> cur;
    std::function<void(int, int)> rec = [&](int left, int mx) {
      if (!left) { parts.push_back(cur); return; }
      for (int p = std::min(left, mx); p >= 1; p--) { cur.push_back(p); rec(left - p, p); cur.pop_back(); }
    };
    rec(24, 24);
  }
  struct T { std::string name; Perm rep; int need; };
  std::vector<T> types;
  std::map<std::string, int> tidx;
  for (auto &pt : parts) {
    int ev = 0;
    for (int c : pt) ev += (c - 1) & 1;
    if (ev & 1) continue;
    T t;
    int k = 0;
    for (int c : pt) { for (int i = 0; i < c; i++) t.rep[k + i] = k + (i + 1) % c; k += c; }
    t.name = typeOf(t.rep.data());
    t.need = needOf(t.rep.data());
    tidx[t.name] = types.size();
    types.push_back(t);
  }
  // transitions: for each type and complete class, the set of reachable types with lower need
  std::vector<std::vector<std::pair<int, int>>> trans(types.size());  // (target type, cost)
  {
    std::atomic<size_t> next{0};
    std::mutex mu;
    auto work = [&] {
      for (size_t ti; (ti = next.fetch_add(1)) < types.size();) {
        const auto &t = types[ti];
        if (t.need == 0) continue;
        std::vector<std::pair<int, int>> out;
        for (auto &[K, elems] : classElems) {
          std::set<int> reach;
          for (auto &c : elems) {
            int8_t q[24];
            for (int x = 0; x < 24; x++) q[x] = c[t.rep[x]];
            const int nq = needOf(q);
            if (nq >= t.need) continue;
            auto it = tidx.find(typeOf(q));
            if (it != tidx.end()) reach.insert(it->second);
          }
          for (int r : reach) out.push_back({r, classMax[K]});
        }
        std::lock_guard<std::mutex> g(mu);
        trans[ti] = out;
      }
    };
    std::vector<std::thread> th;
    for (int i = 0; i < threads; i++) th.emplace_back(work);
    for (auto &x : th) x.join();
  }
  std::vector<int> order(types.size());
  for (size_t i = 0; i < types.size(); i++) order[i] = i;
  std::sort(order.begin(), order.end(), [&](int a, int b) { return types[a].need < types[b].need; });
  std::vector<int> B(types.size(), 1 << 20);
  for (int ti : order) {
    if (types[ti].need == 0) { B[ti] = 0; continue; }
    for (auto &[r, c] : trans[ti]) B[ti] = std::min(B[ti], c + B[r]);
  }
  int worst = 0;
  std::string wt;
  std::map<int, int> byNeed;
  for (size_t i = 0; i < types.size(); i++) {
    if (B[i] > worst) worst = B[i], wt = types[i].name;
    byNeed[types[i].need] = std::max(byNeed[types[i].need], B[i]);
  }
  printf("per-orbit bound (without the parity fix): %d, worst type %s; worst by need:", worst, wt.c_str());
  for (auto &[n, b] : byNeed) printf(" %d:%d", n, b);
  printf("\nclasses used, worst cost:");
  for (auto &[K, m] : classMax) printf(" %s %d", K.c_str(), m);
  printf("  (%.0fs)\n", now() - t0);
  return 0;
}
