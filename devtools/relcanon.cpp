// relcanon: reduce wing cores to one line per class under the 48 cube symmetries and inversion (the
// lexicographically smallest text of the 96 images, leading/trailing outer turns stripped), keeping only those
// whose relative effect R = G^-1 W (see relwing.cpp) moves wings and is not a 3-cycle (with --all: every type).
// Prints per type the count of classes; writes the canonical lines, shortest first.
//
//   relcanon IN OUT [--all]
#include "certcube.h"
#include <algorithm>
#include <map>
#include <set>
typedef std::vector<cc::Mv> Seq;
static std::string text(const Seq &s) { std::string t; for (auto &m : s) t += (t.empty() ? "" : " ") + cc::mvText(m); return t; }
int main(int argc, char **argv) {
  printf("#"); for (int i = 0; i < argc; i++) printf(" %s", argv[i]); printf("\n");
  if (argc < 3) { fprintf(stderr, "usage: relcanon IN OUT [--all]\n"); return 1; }
  const bool all = argc > 3 && std::string(argv[3]) == "--all";
  cc::Cube C6(6);
  const auto wf6 = cc::wingFacelets(C6, 2);
  std::vector<int> in6(C6.pos.size(), -1);
  for (int k = 0; k < 24; k++) in6[wf6[k]] = k;
  int mw[6][3][4][24];
  for (int f = 0; f < 6; f++) for (int dp = 1; dp <= 2; dp++) for (int a = 1; a <= 3; a++) for (int k = 0; k < 24; k++) {
    int i = wf6[k]; for (int q = 0; q < a; q++) i = C6.perms[f][dp - 1][i]; mw[f][dp][a][k] = in6[i]; }
  std::vector<std::pair<std::array<int, 6>, bool>> syms;
  int perm[3] = {0, 1, 2};
  do for (int sg = 0; sg < 8; sg++) {
    int M[3][3] = {};
    for (int r = 0; r < 3; r++) M[r][perm[r]] = (sg >> r & 1) ? -1 : 1;
    const int det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
    std::array<int, 6> fm;
    for (int f = 0; f < 6; f++) {
      const auto n = cc::Cube::normalOf(f);
      std::array<int, 3> v = {M[0][0] * n[0] + M[0][1] * n[1] + M[0][2] * n[2], M[1][0] * n[0] + M[1][1] * n[1] + M[1][2] * n[2], M[2][0] * n[0] + M[2][1] * n[1] + M[2][2] * n[2]};
      for (int g = 0; g < 6; g++) if (cc::Cube::normalOf(g) == v) fm[f] = g;
    }
    syms.push_back({fm, det < 0});
  } while (std::next_permutation(perm, perm + 3));
  FILE *f = fopen(argv[1], "r");
  if (!f) { fprintf(stderr, "cannot open\n"); return 1; }
  std::set<std::pair<size_t, std::string>> reps;
  std::map<std::string, long> types;
  char buf[4096];
  long lines = 0;
  while (fgets(buf, sizeof buf, f)) {
    std::string l = buf; while (!l.empty() && l.back() == '\n') l.pop_back();
    Seq mv;
    if (l.empty() || l[0] == '#' || !cc::parseMoves(l, mv) || mv.empty()) continue;
    lines++;
    std::string best; Seq bestS;
    for (auto &[fm, refl] : syms) for (int inv = 0; inv < 2; inv++) {
      Seq s;
      for (auto &m : mv) s.push_back({fm[m.face], m.depth, refl ? 4 - m.amt : m.amt});
      if (inv) { std::reverse(s.begin(), s.end()); for (auto &m : s) m.amt = 4 - m.amt; }
      size_t a = 0, b = s.size();
      while (a < b && s[a].depth == 1) a++;
      while (b > a && s[b - 1].depth == 1) b--;
      Seq c(s.begin() + a, s.begin() + b);
      const std::string t = text(c);
      if (best.empty() || t < best) best = t, bestS = c;
    }
    if (bestS.empty()) continue;
    int W[24], G[24], Gi[24], R[24];
    for (int k = 0; k < 24; k++) W[k] = G[k] = k;
    for (auto &m : bestS) { for (int k = 0; k < 24; k++) W[k] = mw[m.face][m.depth][m.amt][W[k]]; if (m.depth == 1) for (int k = 0; k < 24; k++) G[k] = mw[m.face][1][m.amt][G[k]]; }
    for (int k = 0; k < 24; k++) Gi[G[k]] = k;
    for (int k = 0; k < 24; k++) R[k] = Gi[W[k]];
    std::vector<int> cl; bool sn[24] = {};
    for (int k = 0; k < 24; k++) if (!sn[k]) { int n = 0; for (int j = k; !sn[j]; j = R[j]) sn[j] = true, n++; if (n > 1) cl.push_back(n); }
    std::sort(cl.begin(), cl.end());
    std::string t; for (int n : cl) t += std::to_string(n) + ".";
    if (t.empty() || (!all && t == "3.")) continue;
    if (reps.insert({bestS.size(), best}).second) types[t]++;
  }
  fclose(f);
  FILE *o = fopen(argv[2], "w");
  for (auto &[n, t] : reps) fprintf(o, "%s\n", t.c_str());
  fclose(o);
  printf("%ld lines -> %zu classes;", lines, reps.size());
  for (auto &[t, c] : types) printf(" %s%ld", t.c_str(), c);
  printf("\n");
}
