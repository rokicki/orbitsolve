// relbrute: exhaustive search for short "relative" wing cores on the 6x6x6 reference (moves of depth 1 and 2;
// depth 2 = the orbit's slice depth): sequences that start and end with a slice turn, keep every centre
// colour-solved (checked here on the 6x6x6 only; relwing re-checks on every N), and whose effect on the
// orbit's wings relative to the frame of outer turns (R = G^-1 W, see relwing.cpp) is not the identity.
// Canonical: no two consecutive turns of one layer; consecutive turns on one axis in increasing layer order.
// Prints per relative cycle type the count and the shortest, and writes every core whose R is a 3-cycle or
// a double 3-cycle (or any type with --all) to OUT, one per line.
//
//   relbrute MAXLEN OUT [--threads T] [--all]
#include "certcube.h"
#include <algorithm>
#include <atomic>
#include <functional>
#include <chrono>
#include <map>
#include <mutex>
#include <thread>

static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char **argv) {
  printf("#");
  for (int i = 0; i < argc; i++) printf(" %s", argv[i]);
  printf("\n");
  if (argc < 3) { fprintf(stderr, "usage: relbrute MAXLEN OUT [--threads T] [--all]\n"); return 1; }
  const int maxLen = atoi(argv[1]);
  if (maxLen < 2 || maxLen > 15) { fprintf(stderr, "MAXLEN must be 2..15\n"); return 1; }
  const std::string outFn = argv[2];
  int threads = std::max(1u, std::thread::hardware_concurrency());
  bool all = false;
  for (int i = 3; i < argc; i++) {
    std::string o = argv[i];
    if (o == "--threads" && i + 1 < argc) threads = atoi(argv[++i]);
    else if (o == "--all") all = true;
    else { fprintf(stderr, "unknown option %s\n", o.c_str()); return 1; }
  }
  cc::Cube C(6);
  const int N = 6, M = 5, F = C.pos.size();
  // tracked elements: 96 centre facelets (colour = face), 24 orbit wings (wingFacelets), 24 frame slots
  std::vector<int> ctr;
  for (int f = 0; f < 6; f++)
    for (int r = 1; r < M; r++)
      for (int c = 1; c < M; c++) ctr.push_back(C.index(f, r, c));
  const auto wf = cc::wingFacelets(C, 2);
  std::vector<int> elemOf(F, -1);
  for (int i = 0; i < 96; i++) elemOf[ctr[i]] = i;
  for (int k = 0; k < 24; k++) elemOf[wf[k]] = 96 + k;
  const int E = 120;
  // moves: 6 faces x depth 1,2 x amt 1..3 -> dst perm on the 120 elements; frame perm on 24 (outer only)
  struct Mv { int face, depth, amt, layer, axis; uint8_t p[120]; uint8_t g[24]; };
  std::vector<Mv> mvs;
  const int axisOf[6] = {0, 1, 2, 1, 2, 0};
  for (int f = 0; f < 6; f++)
    for (int d = 1; d <= 2; d++)
      for (int a = 1; a <= 3; a++) {
        Mv m;
        m.face = f, m.depth = d, m.amt = a, m.layer = f * 2 + d - 1, m.axis = axisOf[f];
        for (int e = 0; e < E; e++) {
          int i = e < 96 ? ctr[e] : wf[e - 96];
          for (int q = 0; q < a; q++) i = C.perms[f][d - 1][i];
          if (elemOf[i] < 0) { fprintf(stderr, "element leaves the tracked set\n"); return 1; }
          m.p[e] = elemOf[i];
        }
        for (int k = 0; k < 24; k++) m.g[k] = d == 1 ? m.p[96 + k] - 96 : k;
        mvs.push_back(m);
      }
  const int NM = mvs.size();
  std::vector<int> slices;
  for (int i = 0; i < NM; i++) if (mvs[i].depth == 2) slices.push_back(i);
  auto ok2 = [&](int prev, int cur) {
    if (prev < 0) return true;
    const auto &a = mvs[prev], &b = mvs[cur];
    if (a.layer == b.layer) return false;
    if (a.axis == b.axis && a.layer > b.layer) return false;
    return true;
  };
  // state: content arrays. pos[e] = where element e is now (dst form); frame gpos[k] = frame slot k now
  std::mutex om;
  FILE *out = fopen(outFn.c_str(), "w");
  if (!out) { fprintf(stderr, "cannot write %s\n", outFn.c_str()); return 1; }
  std::map<std::string, std::pair<long, std::string>> types;  // cycle type -> count, shortest
  std::map<int, long> found3;
  std::atomic<long> leaves{0};
  const double t0 = now();
  std::vector<std::pair<int, int>> roots;
  for (int s : slices)
    for (int b = 0; b < NM; b++) if (ok2(s, b)) roots.push_back({s, b});
  std::atomic<size_t> next{0};
  auto work = [&] {
    uint8_t pos[16][120], gp[16][24];  // index up to maxLen (<= 15)
    int seq[16];
    std::map<std::string, std::pair<long, std::string>> myTypes;
    std::vector<std::string> myOut;
    long myLeaves = 0;
    auto leaf = [&](int len) {
      myLeaves++;
      const uint8_t *P = pos[len], *G = gp[len];
      // centres: the element now at slot j... P is dst: element e is at P[e]; colour check: e's face == slot's face
      for (int e = 0; e < 96; e++) if (ctr[e] / 36 != ctr[P[e]] / 36) return;
      int W[24], Gi[24], R[24];
      for (int k = 0; k < 24; k++) W[k] = P[96 + k] - 96, Gi[G[k]] = k;
      int moved = 0;
      for (int k = 0; k < 24; k++) R[k] = Gi[W[k]], moved += R[k] != k;
      if (!moved) return;
      std::vector<int> cl;
      bool sn[24] = {};
      for (int k = 0; k < 24; k++) if (!sn[k] && R[k] != k) { int l = 0; for (int j = k; !sn[j]; j = R[j]) sn[j] = true, l++; cl.push_back(l); }
      std::sort(cl.begin(), cl.end());
      std::string t;
      for (int l : cl) t += std::to_string(l) + ".";
      std::string txt;
      for (int i = 0; i < len; i++) txt += (i ? " " : "") + cc::mvText({mvs[seq[i]].face, mvs[seq[i]].depth, mvs[seq[i]].amt});
      auto &e = myTypes[t];
      if (e.first == 0 || std::count(txt.begin(), txt.end(), ' ') < std::count(e.second.begin(), e.second.end(), ' ')) e.second = txt;
      e.first++;
      if (all || t == "3." || t == "3.3.") myOut.push_back(txt);
    };
    std::function<void(int)> dfs = [&](int len) {
      // len moves played; try ending with a slice (len+1 <= maxLen) and extending
      const int prev = seq[len - 1];
      for (int i = 0; i < NM; i++) {
        if (!ok2(prev, i)) continue;
        const auto &m = mvs[i];
        if (len + 1 > maxLen) break;
        for (int e = 0; e < 120; e++) pos[len + 1][e] = m.p[pos[len][e]];
        for (int k = 0; k < 24; k++) gp[len + 1][k] = m.g[gp[len][k]];
        seq[len] = i;
        if (m.depth == 2 && len + 1 >= 3) leaf(len + 1);
        if (len + 1 < maxLen) dfs(len + 1);
      }
    };
    for (size_t ri; (ri = next.fetch_add(1)) < roots.size();) {
      auto [s, b] = roots[ri];
      for (int e = 0; e < 120; e++) pos[0][e] = e;
      for (int k = 0; k < 24; k++) gp[0][k] = k;
      for (int step = 0; step < 2; step++) {
        const auto &m = mvs[step ? b : s];
        for (int e = 0; e < 120; e++) pos[step + 1][e] = m.p[pos[step][e]];
        for (int k = 0; k < 24; k++) gp[step + 1][k] = m.g[gp[step][k]];
        seq[step] = step ? b : s;
      }
      if (mvs[b].depth == 2) leaf(2);
      if (maxLen > 2) dfs(2);
    }
    std::lock_guard<std::mutex> g(om);
    leaves += myLeaves;
    for (auto &[t, e] : myTypes) {
      auto &x = types[t];
      if (x.first == 0 || std::count(e.second.begin(), e.second.end(), ' ') < std::count(x.second.begin(), x.second.end(), ' ')) x.second = e.second;
      x.first += e.first;
    }
    for (auto &l : myOut) fprintf(out, "%s\n", l.c_str());
  };
  std::vector<std::thread> th;
  for (int t = 0; t < threads; t++) th.emplace_back(work);
  for (auto &t : th) t.join();
  fclose(out);
  printf("max length %d: %ld sequences ending in a slice examined (%.0fs)\n", maxLen, leaves.load(), now() - t0);
  for (auto &[t, e] : types) printf("  relative type %-12s %8ld cores, shortest: %s\n", t.c_str(), e.first, e.second.c_str());
  return 0;
}
