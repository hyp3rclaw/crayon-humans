#ifdef __wasm_simd128__
#include <wasm_simd128.h>
#endif
typedef float f; typedef unsigned int u; typedef unsigned char b8;
#define EX __attribute__((visibility("default")))
#define I static inline __attribute__((always_inline))
#ifdef __wasm__
extern b8 __heap_base; static u top = 0; static b8 *base = 0;
static void *al(u n) { if (!top) top = (u)&__heap_base; top = (top + 15) & ~15u; void *p = (void *)top; top += n; u need = (top + 65535) >> 16, have = __builtin_wasm_memory_size(0); if (need > have) __builtin_wasm_memory_grow(0, need - have + 16); b8 *q = p; for (u i = 0; i < n; i++) q[i] = 0; return p; }
EX u mark(void) { if (!top) top = (u)&__heap_base; return top; } EX void release(u m) { top = m; }
void *memset(void *d, int c, unsigned long n) { b8 *q = d; while (n--) *q++ = c; return d; } void *memcpy(void *d, const void *s, unsigned long n) { b8 *q = d; const b8 *r = s; while (n--) *q++ = *r++; return d; }
#else
#include <stdlib.h>
#include <string.h>
static void *al(u n) { return calloc(n + 16, 1); }
#endif
I f sq(f a) { return __builtin_sqrtf(a); } I f ab(f a) { return __builtin_fabsf(a); } I f mn(f a, f b) { return a < b ? a : b; } I f mx(f a, f b) { return a > b ? a : b; }
I int fl(f a) { int i = (int)a; return i - (a < i); }
#define DOT(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])

enum { MAXC = 2, MAXG = 96 };
static u N, T, NE, BV, BT, NB, NP;
static f *x, *xp, *v, *w, *nr, *el, *ec, *bx, *bj, *bjw, *b0, *b1, *bn0, *bn1, *sm, *str, *fr, *pinK, *pinB, *pinS, *home, *thick, *area;
static u *ei, *tr, *bt, *pinI, *ringS, *ringT, *pinT; static b8 *gid, *bji, *cls, *kind;
static f *cs0, *cs1, *cn0, *cn1; static b8 *cok; static u *li; static f *ln_, *lb; static b8 *lok; static u *sp; static u nsp, capsp;
static f par[32]; static u gI[MAXG]; static f gO[MAXG * 3], gT[3], gP[3], gK[MAXG]; static u gN = 0; static f ball[8], ball0[8]; static f *fv, *fcol; static f hold = 0; static u *vE, *vEs;
#define GS 1.0f
static b8 *quad, *tight;  static u *hs, *hi; enum { HB = 1 << 14 };
enum { GRAV, DAMP, CALM, AIR, WX, WY, WZ, SELF, FRIC, REST, GAP, MAXV, GRABK, UNTIE, SPREAD, FADE, TETHER, STICK };

EX void *setup(u n, u t, u e, u bvn, u btn, u nb, u np) {
  N = n; T = t; NE = e; BV = bvn; BT = btn; NB = nb; NP = np; gN = 0; ball[3] = 0;
#define A(p, k) p = al((k) * 4)
  A(x, n * 3 + 4); A(xp, n * 3); A(v, n * 3); A(w, n); A(nr, n * 3); A(el, e); A(ec, e); A(ei, e * 2); A(tr, t * 3); A(str, n); A(fr, n); A(thick, n); A(area, n); A(home, n * 3);
  A(bx, bvn * 3); A(bjw, bvn * 4); bji = al(bvn * 4); cls = al(bvn); A(b0, bvn * 3); A(b1, bvn * 3); A(bn0, bvn * 3); A(bn1, bvn * 3); A(bt, btn * 3); A(sm, nb * 12); A(ringS, bvn + 1); A(ringT, btn * 3);
  gid = al(n); kind = al(e + 4); quad = al(e / 4 + 2); tight = al(n); A(pinI, np); A(pinK, np); A(pinT, np); A(pinB, np * 2); A(pinS, np * 6); A(cs0, n * 6); A(cs1, n * 6); A(cn0, n * 6); A(cn1, n * 6); cok = al(n * 2); A(li, n); A(ln_, n * 3); A(lb, n); lok = al(n); capsp = n * 10; A(sp, capsp * 2); A(hs, HB + 1); A(hi, n > bvn ? n : bvn); A(vE, e * 4); A(vEs, n + 1);
  par[GRAV] = 9.81f; par[DAMP] = .6f; par[CALM] = 1; par[AIR] = 1; par[SELF] = .008f; par[FRIC] = .45f; par[GAP] = .0045f; par[MAXV] = 14; par[GRABK] = .35f; par[UNTIE] = .3f; par[SPREAD] = .1f; par[FADE] = .03f; par[TETHER] = .09f; par[STICK] = 5e-6f; return 0; }
EX void *ptr(u k) { void *P[] = { x, v, w, nr, el, ec, ei, tr, bx, bji, bjw, bt, cls, sm, gid, kind, pinI, pinK, pinT, pinB, str, fr, par, b1, bn1, xp, home, thick, gI, gO, gT, ball, gK, area }; return P[k]; }

static void skin(f *P, f *Q) {
  for (u i = 0; i < BV; i++) { f X = 0, Y = 0, Z = 0, *a = bx + i * 3; for (u k = 0; k < 4; k++) { f h = bjw[i * 4 + k]; if (h <= 0) continue; f *m = sm + bji[i * 4 + k] * 12; X += h * (m[0] * a[0] + m[1] * a[1] + m[2] * a[2] + m[3]); Y += h * (m[4] * a[0] + m[5] * a[1] + m[6] * a[2] + m[7]); Z += h * (m[8] * a[0] + m[9] * a[1] + m[10] * a[2] + m[11]); } P[i * 3] = X; P[i * 3 + 1] = Y; P[i * 3 + 2] = Z; }
  for (u i = 0; i < BV * 3; i++) Q[i] = 0;
  for (u t = 0; t < BT; t++) { f *a = P + bt[t * 3] * 3, *b = P + bt[t * 3 + 1] * 3, *c = P + bt[t * 3 + 2] * 3, p[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, q[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, n[3] = { p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0] }; for (u k = 0; k < 3; k++) { f *o = Q + bt[t * 3 + k] * 3; o[0] += n[0]; o[1] += n[1]; o[2] += n[2]; } }
  for (u i = 0; i < BV; i++) { f *o = Q + i * 3, l = 1 / sq(DOT(o, o) + 1e-20f); o[0] *= l; o[1] *= l; o[2] *= l; }
}
EX void normals(void) {
  for (u i = 0; i < N * 3; i++) nr[i] = 0;
  for (u t = 0; t < T; t++) { u i = tr[t * 3] * 3, j = tr[t * 3 + 1] * 3, k = tr[t * 3 + 2] * 3; f *a = x + i, *b = x + j, *c = x + k, p[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, q[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] }, n[3] = { p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0] }; for (u e = 0; e < 3; e++) { nr[i + e] += n[e]; nr[j + e] += n[e]; nr[k + e] += n[e]; } }
  for (u i = 0; i < N; i++) { f *o = nr + i * 3, l = 1 / sq(DOT(o, o) + 1e-20f); o[0] *= l; o[1] *= l; o[2] *= l; }
}
EX void prepare(void) {
  for (u z = 0; z + 4 <= NE; z += 4) { u ok = 1; for (u a = 0; a < 8; a++) for (u b = 0; b < a; b++) if (ei[z * 2 + a] == ei[z * 2 + b]) ok = 0; quad[z >> 2] = ok; }
  for (u i = 0; i <= BV; i++) ringS[i] = 0; for (u i = 0; i < BT * 3; i++) ringS[bt[i] + 1]++; for (u i = 0; i < BV; i++) ringS[i + 1] += ringS[i]; { u *c = al(BV * 4); for (u t = 0; t < BT; t++) for (u k = 0; k < 3; k++) { u i = bt[t * 3 + k]; ringT[ringS[i] + c[i]++] = t; } }
  for (u i = 0; i <= N; i++) vEs[i] = 0; for (u e = 0; e < NE; e++) if (kind[e] == 0) { vEs[ei[e * 2] + 1]++; vEs[ei[e * 2 + 1] + 1]++; } for (u i = 0; i < N; i++) vEs[i + 1] += vEs[i]; { u *c = al(N * 4); for (u e = 0; e < NE; e++) if (kind[e] == 0) { u a = ei[e * 2], b = ei[e * 2 + 1]; vE[vEs[a] + c[a]++] = b; vE[vEs[b] + c[b]++] = a; } }
  skin(b1, bn1); for (u i = 0; i < BV * 3; i++) { b0[i] = b1[i]; bn0[i] = bn1[i]; } for (u i = 0; i < N * 3; i++) { xp[i] = x[i]; home[i] = x[i]; } normals();
}
I u hash(int a, int b, int c) { return ((u)(a * 73856093) ^ (u)(b * 19349663) ^ (u)(c * 83492791)) & (HB - 1); }
static void fill(f *P, u n, f cell) { f s = 1 / cell; for (u i = 0; i <= HB; i++) hs[i] = 0; for (u i = 0; i < n; i++) hs[hash(fl(P[i * 3] * s), fl(P[i * 3 + 1] * s), fl(P[i * 3 + 2] * s)) + 1]++; for (u i = 0; i < HB; i++) hs[i + 1] += hs[i]; static u at[HB]; for (u i = 0; i < HB; i++) at[i] = hs[i]; for (u i = 0; i < n; i++) hi[at[hash(fl(P[i * 3] * s), fl(P[i * 3 + 1] * s), fl(P[i * 3 + 2] * s))]++] = i; }
static f near3(const f *p, const f *a, const f *b, const f *c, f *o) {
  f e0[3], e1[3], d[3]; for (u k = 0; k < 3; k++) { e0[k] = b[k] - a[k]; e1[k] = c[k] - a[k]; d[k] = p[k] - a[k]; } f d1 = DOT(e0, d), d2 = DOT(e1, d), s, t;
  if (d1 <= 0 && d2 <= 0) { s = t = 0; } else { f q[3] = { p[0] - b[0], p[1] - b[1], p[2] - b[2] }, d3 = DOT(e0, q), d4 = DOT(e1, q); if (d3 >= 0 && d4 <= d3) { s = 1; t = 0; } else { f vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { s = d1 / (d1 - d3); t = 0; } else { f r[3] = { p[0] - c[0], p[1] - c[1], p[2] - c[2] }, d5 = DOT(e0, r), d6 = DOT(e1, r); if (d6 >= 0 && d5 <= d6) { s = 0; t = 1; } else { f vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { s = 0; t = d2 / (d2 - d6); } else { f va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { t = (d4 - d3) / ((d4 - d3) + (d5 - d6)); s = 1 - t; } else { f m = 1 / (va + vb + vc); s = vb * m; t = vc * m; } } } } } }
  o[1] = s; o[2] = t; o[0] = 1 - s - t; f r = 0; for (u k = 0; k < 3; k++) { f h = d[k] - e0[k] * s - e1[k] * t; r += h * h; } return r; }
static f *L0, *L1;
static u *lastB;
static f *P0, *P1, *M0, *M1;
static f *cov, *cv; static u covN = 0, covOn = 0;
static void cover(void) { if (covN != BV) { covN = BV; cov = al(BV * 4); } for (u i = 0; i < BV; i++) cov[i] = 0; covOn = 0; if (!NP || gid[N - 1] == 0) return;
  for (u p = 0; p < NP; p++) if (gid[pinI[p]] == 0 && pinK[p] > .0015f) { f h = mn(.018f, pinS[p * 6] + .003f); for (u k = 0; k < 3; k++) { u j = bt[pinT[p] * 3 + k]; if (cov[j] < h) cov[j] = h; } covOn = 1; } }
static b8 *under;
static u *lastT;
I f gap3(const f *p, u t, f *o) { t *= 3; return near3(p, P0 + bt[t] * 3, P0 + bt[t + 1] * 3, P0 + bt[t + 2] * 3, o); }
I void settle(u i, u c, u t, const f *bo, f g, u keep) { f *p = x + i * 3; u z = i * 6 + c * 3, bT = t * 3; f S0[3] = { 0, 0, 0 }, S1[3] = { 0, 0, 0 }, N0[3] = { 0, 0, 0 }, N1[3] = { 0, 0, 0 }; for (u q = 0; q < 3; q++) { const u h = bt[bT + q] * 3; const f b = bo[q]; for (u e = 0; e < 3; e++) { S0[e] += b * P0[h + e]; S1[e] += b * P1[h + e]; N0[e] += b * M0[h + e]; N1[e] += b * M1[h + e]; } } for (u e = 0; e < 3; e++) { cs0[z + e] = S0[e]; cs1[z + e] = S1[e]; cn0[z + e] = N0[e]; cn1[z + e] = N1[e]; }
  f r[3] = { p[0] - S0[0], p[1] - S0[1], p[2] - S0[2] }, d = DOT(r, N0); u k = i * 2 + c; cv[k] = covOn ? bo[0] * cov[bt[bT]] + bo[1] * cov[bt[bT + 1]] + bo[2] * cov[bt[bT + 2]] : 0; f lat = g - d * d; cok[k] = d > (keep ? -.14f : -.05f) && lat < .02f * .02f + (keep ? 1.f : .25f) * d * d; lastT[k] = t; lastB[k] = bt[bT + (bo[1] > bo[0] ? (bo[2] > bo[1] ? 2 : 1) : (bo[2] > bo[0] ? 2 : 0))]; under[k] = d < -.002f && cok[k]; }
I void touchAt(u i, u c, u j, u keep) { f *p = x + i * 3; f g = 9, bo[3] = { 1, 0, 0 }, o[3]; u bT = 0; for (u q = ringS[j]; q < ringS[j + 1]; q++) { f d = gap3(p, ringT[q], o); if (d < g) { g = d; bT = ringT[q]; bo[0] = o[0]; bo[1] = o[1]; bo[2] = o[2]; } } settle(i, c, bT, bo, g, keep); }
I u walk(u i, u j) { f *p = x + i * 3, g = 9; u k = j; for (u n = 0; n < 6; n++) { for (u q = ringS[j]; q < ringS[j + 1]; q++) for (u e = 0; e < 3; e++) { u h = bt[ringT[q] * 3 + e]; f *o = P0 + h * 3, a = p[0] - o[0], b = p[1] - o[1], d = p[2] - o[2], l = a * a + b * b + d * d; if (l < g) { g = l; k = h; } } if (k == j) break; j = k; } return k; }
__attribute__((noinline)) static void contacts(f u0, f u1, u full) {
  static u had = 0; if (had != BV) { had = BV; P0 = al(BV * 12); P1 = al(BV * 12); M0 = al(BV * 12); M1 = al(BV * 12); } static u hadN = 0; if (hadN != N) { hadN = N; lastB = al(N * 8); under = al(N * 2); cv = al(N * 8); lastT = al(N * 8); full = 2; for (u i = 0; i < N * 2; i++) lastB[i] = ~0u; } static u turn = 0; turn++;
  for (u i = 0; i < BV * 3; i++) { f d = b1[i] - b0[i], e = bn1[i] - bn0[i]; P0[i] = b0[i] + d * u0; P1[i] = b0[i] + d * u1; M0[i] = bn0[i] + e * u0; M1[i] = bn0[i] + e * u1; }
#define FOLLOW(i) for (u c = 0; c < MAXC; c++) { const u k = (i) * 2 + c; if (lastB[k] == ~0u) { cok[k] = 0; continue; } f o[3], g = gap3(x + (i) * 3, lastT[k], o); if (!full || (o[0] > 0 && o[1] > 0 && o[2] > 0)) settle(i, c, lastT[k], o, g, under[k]); else touchAt(i, c, walk(i, lastB[k]), under[k]); }
  if (!full) { for (u i = 0; i < N; i++) FOLLOW(i) return; }
  const f cell = .05f, s = 1 / cell; fill(P0, BV, cell); const f R2 = .065f * .065f;
  for (u i = 0; i < N; i++) { if (full < 2 && (i + turn) & 1 && (gid[i] == 0 || cv[i * 2] < .002f) && !cok[i * 2 + 1]) { FOLLOW(i) continue; } f *p = x + i * 3; f bd[8]; u bi[8]; for (u k = 0; k < 8; k++) bd[k] = R2; int X = fl(p[0] * s - .5f), Y = fl(p[1] * s - .5f), Z = fl(p[2] * s - .5f); u had2 = 0; for (u c = 0; c < 2; c++) if (under[i * 2 + c] && lastB[i * 2 + c] != ~0u) { touchAt(i, c, walk(i, lastB[i * 2 + c]), 1); had2 |= 1u << cls[lastB[i * 2 + c]]; } for (u c = 0; c < 2; c++) if (!under[i * 2 + c]) { cok[i * 2 + c] = 0; lastB[i * 2 + c] = ~0u; } if (under[i * 2] && under[i * 2 + 1]) continue;
    for (int a = X; a < X + 2; a++) for (int b = Y; b < Y + 2; b++) for (int c = Z; c < Z + 2; c++) { u h = hash(a, b, c); for (u q = hs[h]; q < hs[h + 1]; q++) { u j = hi[q]; f *o = P0 + j * 3, dx = p[0] - o[0], dy = p[1] - o[1], dz = p[2] - o[2], d = dx * dx + dy * dy + dz * dz; u k = cls[j]; if (d < bd[k]) { bd[k] = d; bi[k] = j; } } }
    for (u c = 0; c < MAXC; c++) { if (under[i * 2 + c]) continue; u k = 8; f m = R2; for (u q = 0; q < 8; q++) if (bd[q] < m && !(had2 >> q & 1)) { m = bd[q]; k = q; } if (k == 8) break; bd[k] = R2; touchAt(i, c, bi[k], 0); } }
  const f r = par[SELF], r2 = r * r * 3.2f, R3 = .026f * .026f; u low = 0; while (low < N && gid[low] == 0) low++;
  if (low < N) { const f cc = .053f, cs = 1 / cc; fill(x, low, cc); for (u i = 0; i < low; i++) lok[i] = 0; for (u i = low; i < N; i++) { f *p = x + i * 3; int X = fl(p[0] * cs - .5f), Y = fl(p[1] * cs - .5f), Z = fl(p[2] * cs - .5f); f bd = R3; lok[i] = 0; for (int a = X; a < X + 2; a++) for (int b = Y; b < Y + 2; b++) for (int c = Z; c < Z + 2; c++) { u h = hash(a, b, c); for (u q = hs[h]; q < hs[h + 1]; q++) { u j = hi[q]; f *o = x + j * 3, dx = p[0] - o[0], dy = p[1] - o[1], dz = p[2] - o[2], d = dx * dx + dy * dy + dz * dz; if (d < bd) { bd = d; li[i] = j; lok[i] = 1; } } } } }
  if (r <= 0) nsp = 0; if (r > 0 && (full > 1 || turn & 1)) { nsp = 0; const f cc = .0146f, cs = 1 / cc; static signed char H[13][3]; static u ready = 0; if (!ready) { int m = 0; for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) for (int c = -1; c < 2; c++) if (a * 9 + b * 3 + c > 0) { H[m][0] = a; H[m][1] = b; H[m][2] = c; m++; } ready = 1; } fill(x, N, cc);
#define PAIR(j) { f *o = x + (j) * 3, dx = p[0] - o[0], dy = p[1] - o[1], dz = p[2] - o[2]; if (dx * dx + dy * dy + dz * dz < r2 && gid[j] == gid[i] && nsp < capsp) { f *s0 = home + i * 3, *s1 = home + (j) * 3, e0 = s0[0] - s1[0], e1 = s0[1] - s1[1], e2 = s0[2] - s1[2]; if (e0 * e0 + e1 * e1 + e2 * e2 > r * r * 4.5f) { sp[nsp * 2] = i; sp[nsp * 2 + 1] = j; nsp++; } } }
    for (u i = 0; i < N; i++) { f *p = x + i * 3; int X = fl(p[0] * cs), Y = fl(p[1] * cs), Z = fl(p[2] * cs); u h = hash(X, Y, Z); for (u q = hs[h]; q < hs[h + 1]; q++) { u j = hi[q]; if (j > i) PAIR(j) } for (u m = 0; m < 13; m++) { h = hash(X + H[m][0], Y + H[m][1], Z + H[m][2]); for (u q = hs[h]; q < hs[h + 1]; q++) { u j = hi[q]; PAIR(j) } } } }
}
 static f *knot, *kn2, *hw; static b8 *hb, *old; static u knotN = 0; enum { HK = 6, STUCK = 6 };
static u *hemA, *hemB; static b8 *ring; static f *homeN, *turned; static u hemN = 0; static u *upto, *order, nOrd; static b8 *flip;
EX void hems(void) { if (hemN != N) { hemN = N; hemA = al(N * 4); hemB = al(N * 4); ring = al(N); homeN = al(N * 12); turned = al(N * 4); upto = al(N * 4); order = al(N * 4); flip = al(N); }
  for (u i = 0; i < N; i++) { hemA[i] = hemB[i] = ~0u; ring[i] = 9; turned[i] = 0; } for (u i = 0; i < N * 3; i++) homeN[i] = nr[i];
  u *at = al(N * 4 + 4), *to = al(T * 12), *c = al(N * 4); for (u i = 0; i < T * 3; i++) at[tr[i] + 1]++; for (u i = 0; i < N; i++) at[i + 1] += at[i]; for (u t = 0; t < T; t++) for (u k = 0; k < 3; k++) { u i = tr[t * 3 + k]; to[at[i] + c[i]++] = tr[t * 3 + (k + 1) % 3]; }
  for (u i = 0; i < N; i++) for (u q = at[i]; q < at[i + 1]; q++) { u j = to[q], two = 0; for (u z = at[j]; z < at[j + 1]; z++) two |= to[z] == i; if (!two) { hemB[i] = j; hemA[j] = i; ring[i] = ring[j] = 0; } }
  for (u s = 1; s < 9; s++) for (u i = 0; i < N; i++) if (ring[i] == 9) for (u q = vEs[i]; q < vEs[i + 1]; q++) if (ring[vE[q]] == s - 1) { ring[i] = s; break; }
  nOrd = 0; for (int s = 5; s >= 0; s--) for (u i = 0; i < N; i++) { if (ring[i] != s || gid[i] == 0) continue; f g = 9; upto[i] = ~0u; for (u q = vEs[i]; q < vEs[i + 1]; q++) { u j = vE[q]; if (ring[j] <= s) continue; f d = 0; for (u e = 0; e < 3; e++) { f t = home[i * 3 + e] - home[j * 3 + e]; d += t * t; } if (d < g) { g = d; upto[i] = j; } } if (upto[i] != ~0u) order[nOrd++] = i; } }
I void bent(u i, const f *h, f *n) { n[0] = n[1] = n[2] = 0; for (u q = 0; q < HK; q++) { f k = hw[i * HK + q]; if (k <= 0) continue; f *M = sm + hb[i * HK + q] * 12; for (u e = 0; e < 3; e++) n[e] += k * (M[e * 4] * h[0] + M[e * 4 + 1] * h[1] + M[e * 4 + 2] * h[2]); } }
__attribute__((noinline)) static void unroll(f k) { if (hemN != N) return; for (u q = 0; q < nOrd; q++) { u i = order[q], j = upto[i]; if (!flip[i]) continue; f h[3], d[3]; for (u e = 0; e < 3; e++) h[e] = home[i * 3 + e] - home[j * 3 + e]; bent(i, h, d); for (u c = 0; c < 2; c++) if (cok[i * 2 + c]) { f *n = cn1 + i * 6 + c * 3, t = DOT(d, n); if (t < 0) for (u e = 0; e < 3; e++) d[e] -= n[e] * t; } f l = 0; for (u e = 0; e < 3; e++) { d[e] += x[j * 3 + e] - x[i * 3 + e]; l += d[e] * d[e]; } l = sq(l) + 1e-9f; f m = mn(k, .02f / l); for (u e = 0; e < 3; e++) { x[i * 3 + e] += d[e] * m; xp[i * 3 + e] += d[e] * m; } } }
EX b8 *rings(void) { return ring; } EX u *hemOf(u k) { return k ? hemB : hemA; }
__attribute__((noinline)) static void hangs(void) {
  static u *hang; hang = al(N * 4); hw = al(N * HK * 4); hb = al(N * HK); f *a = al(N * 4), *b = al(N * 4); for (u i = 0; i < N * HK; i++) { hw[i] = 0; hb[i] = 0; }
  for (u i = 0; i < N; i++) { f g = 1e9f; hang[i] = 0; if (gid[i] == 0) continue; for (u j = 0; j < BV; j++) { f *p = home + i * 3, *q = bx + j * 3, d0 = p[0] - q[0], d1 = p[1] - q[1], d2 = p[2] - q[2], d = d0 * d0 + d1 * d1 + d2 * d2; if (d < g) { g = d; hang[i] = j; } } }
  for (u m = 0; m < NB; m++) { f any = 0; for (u i = 0; i < N; i++) { a[i] = 0; if (gid[i] == 0) continue; for (u q = 0; q < 4; q++) if (bji[hang[i] * 4 + q] == m) a[i] += bjw[hang[i] * 4 + q]; any += a[i]; } if (any <= 0) continue;
    for (u s = 0; s < 40; s++) { for (u i = 0; i < N; i++) { u s0 = vEs[i], s1 = vEs[i + 1]; f t = a[i]; for (u q = s0; q < s1; q++) t += a[vE[q]]; b[i] = t / (s1 - s0 + 1); } f *t = a; a = b; b = t; }
    for (u i = 0; i < N; i++) { if (gid[i] == 0) continue; u k = 0; for (u q = 1; q < HK; q++) if (hw[i * HK + q] < hw[i * HK + k]) k = q; if (a[i] > hw[i * HK + k]) { hw[i * HK + k] = a[i]; hb[i * HK + k] = m; } } }
  for (u i = 0; i < N; i++) { f t = 1e-9f; for (u q = 0; q < HK; q++) t += hw[i * HK + q]; for (u q = 0; q < HK; q++) hw[i * HK + q] /= t; } }
__attribute__((noinline)) static void knots(void) {
  if (knotN != N) { knotN = N; knot = al(N * 4); kn2 = al(N * 4); old = al(N); for (u i = 0; i < N; i++) old[i] = 0; hangs(); }
  for (u i = 0; i < N; i++) { kn2[i] = 0; if (gid[i] == 0) continue; f *a = nr + i * 3; u c = 0; for (u q = vEs[i]; q < vEs[i + 1]; q++) { f *b = nr + vE[q] * 3; c += DOT(a, b) < -.1f; } if (c > 0) kn2[i] = 1; }
  if (hemN == N) for (u q = 0; q < nOrd; q++) { u i = order[q], j = upto[i]; f n[3]; bent(i, homeN + i * 3, n); if (DOT(nr + i * 3, n) < -.1f) { if (turned[i] < 90) turned[i] += 1; } else turned[i] = mx(0, turned[i] - .25f); { f h[3], d[3]; for (u e = 0; e < 3; e++) h[e] = home[i * 3 + e] - home[j * 3 + e]; bent(i, h, d); flip[i] = turned[i] > 0 && turned[i] < 90 && d[1] < 0; } if (ring[j] < 6 && flip[j]) flip[i] = 1; if (flip[i]) kn2[i] = 1; }
  for (u s = 0; s < 4; s++) for (u i = 0; i < N; i++) { f m = kn2[i]; for (u q = vEs[i]; q < vEs[i + 1]; q++) m = mx(m, kn2[vE[q]] - par[SPREAD]); kn2[i] = m; }
  for (u i = 0; i < N; i++) knot[i] = kn2[i] > knot[i] ? mn(kn2[i], knot[i] + .2f) : mx(kn2[i], knot[i] - par[FADE]);
  for (u i = 0; i < N; i++) { if (knot[i] > .5f) { if (old[i] < 200 && !gN && ball[3] <= 0) old[i]++; } else old[i] = 0; } }
__attribute__((noinline)) static void untie(f k) { for (u i = 0; i < N; i++) { if (w[i] <= 0 || gid[i] == 0 || flip && flip[i]) continue; f d[3], l = 0; f *p = home + i * 3; for (u e = 0; e < 3; e++) { f t = 0; for (u q = 0; q < HK; q++) { f a = hw[i * HK + q]; if (a <= 0) continue; f *M = sm + hb[i * HK + q] * 12 + e * 4; t += a * (M[0] * p[0] + M[1] * p[1] + M[2] * p[2] + M[3]); } d[e] = t - x[i * 3 + e]; l += d[e] * d[e]; } l = sq(l) + 1e-9f; f m = k * knot[i]; if (l > par[TETHER]) m = mx(m, (l - par[TETHER]) * .3f / l); if (m <= 0) continue; if (m * l > .015f) m = .015f / l; for (u e = 0; e < 3; e++) { x[i * 3 + e] += d[e] * m; xp[i * 3 + e] += d[e] * m; } } }
__attribute__((noinline)) static void loosen(void) { if (par[UNTIE] > 0 && !gN && ball[3] <= 0) { u o = 0; for (u k = 0; k < nsp; k++) { u a = sp[k * 2], b = sp[k * 2 + 1]; if (knot[a] > 0 || knot[b] > 0) continue; sp[o * 2] = a; sp[o * 2 + 1] = b; o++; } nsp = o; for (u i = 0; i < N; i++) if (old[i] > STUCK) { under[i * 2] = under[i * 2 + 1] = 0; } untie(par[UNTIE]); unroll(.6f); } }
__attribute__((noinline)) static void calm(f dt) {
    f c = par[CALM]; if (c > 0) { static f *vv; static u hv = 0; if (hv != N) { hv = N; vv = al(N * 12); } f a = mn(.9f, c * 14 * dt); for (u i = 0; i < N; i++) { u s0 = vEs[i], s1 = vEs[i + 1]; f m[3] = { 0, 0, 0 }; for (u q = s0; q < s1; q++) { f *o = v + vE[q] * 3; m[0] += o[0]; m[1] += o[1]; m[2] += o[2]; } f k = s1 > s0 ? 1.f / (s1 - s0) : 0; for (u e = 0; e < 3; e++) vv[i * 3 + e] = v[i * 3 + e] + (k ? (m[e] * k - v[i * 3 + e]) * a : 0); } for (u k = 0; k < N * 3; k++) v[k] = vv[k]; } }
__attribute__((noinline)) static void strain(void) {
  for (u i = 0; i < N; i++) str[i] *= .7f; for (u e = 0; e < NE; e++) if (kind[e] == 0) { u a = ei[e * 2], b = ei[e * 2 + 1]; f dx = x[b * 3] - x[a * 3], dy = x[b * 3 + 1] - x[a * 3 + 1], dz = x[b * 3 + 2] - x[a * 3 + 2], s = (sq(dx * dx + dy * dy + dz * dz) / el[e] - 1) * .3f; if (s > 0) { f k = .5f; str[a] += s * k * .33f; str[b] += s * k * .33f; } } }
__attribute__((noinline)) static void pins(f ut) {
      for (u p = 0; p < NP; p++) { u i = pinI[p]; if (pinK[p] <= 0) continue; u bT = pinT[p] * 3; f a = pinB[p * 2], b = pinB[p * 2 + 1], c = 1 - a - b, kk = pinK[p], o = pinS[p * 6], D[3], Nn[3], l = 0; for (u e = 0; e < 3; e++) { f P = 0, M = 0; const f W[3] = { c, a, b }; for (u k = 0; k < 3; k++) { u j = bt[bT + k] * 3 + e; P += W[k] * (b0[j] + (b1[j] - b0[j]) * ut); M += W[k] * (bn0[j] + (bn1[j] - bn0[j]) * ut); } Nn[e] = M; D[e] = P + M * o - x[i * 3 + e]; l += D[e] * D[e]; } if (kk < .045f) { f hi = -DOT(D, Nn) - (.006f + (.026f - mn(kk, .026f)) * .25f); if (kk > .0015f && hi > 0) { hi = mn(hi * .5f, .006f); for (u e = 0; e < 3; e++) { x[i * 3 + e] -= Nn[e] * hi; xp[i * 3 + e] -= Nn[e] * hi; D[e] += Nn[e] * hi; } l = DOT(D, D); } f lim = .01f + mx(0, .026f - kk) * 1.6f; if (kk < .00098f) { lim = .06f + (.001f - kk) * 220; if (D[1] < -lim) x[i * 3 + 1] -= mn(.006f, -D[1] - lim); continue; } if (kk < .0015f) { lim = .075f; kk = 0; } l = sq(l); if (l > lim) kk = mx(kk, mn((l - lim) * .5f, .008f) / l); } for (u e = 0; e < 3; e++) x[i * 3 + e] += D[e] * kk; } }
__attribute__((noinline)) static void apart(void) {
      { const f r = par[SELF]; for (u k = 0; k < nsp; k++) { u a = sp[k * 2] * 3, b = sp[k * 2 + 1] * 3; f dx = x[b] - x[a], dy = x[b + 1] - x[a + 1], dz = x[b + 2] - x[a + 2], d = dx * dx + dy * dy + dz * dz; if (d >= r * r || d < 1e-12f) continue; f l = sq(d), wa = w[a / 3], wb = w[b / 3], m = .5f * (r - l) / (l * (wa + wb + 1e-9f)), A_ = m * wa, B_ = m * wb; x[a] -= dx * A_; x[a + 1] -= dy * A_; x[a + 2] -= dz * A_; x[b] += dx * B_; x[b + 1] += dy * B_; x[b + 2] += dz * B_;
          f rx = (x[b] - xp[b] - x[a] + xp[a]) * .12f, ry = (x[b + 1] - xp[b + 1] - x[a + 1] + xp[a + 1]) * .12f, rz = (x[b + 2] - xp[b + 2] - x[a + 2] + xp[a + 2]) * .12f; x[a] += rx; x[a + 1] += ry; x[a + 2] += rz; x[b] -= rx; x[b + 1] -= ry; x[b + 2] -= rz; } } }
EX void step(f dt, u blocks, u subs) {
  f *q = b0; b0 = b1; b1 = q; q = bn0; bn0 = bn1; bn1 = q; skin(b1, bn1); const f h = dt / (blocks * subs), h2 = h * h, ih = 1 / h; const f damp = 1 - mn(.5f, par[DAMP] * h), mv = par[MAXV] * h;
  cover(); normals(); knots(); f gp0[3] = { gP[0], gP[1], gP[2] }; if (!gN) { gp0[0] = gT[0]; gp0[1] = gT[1]; gp0[2] = gT[2]; }
  for (u B = 0; B < blocks; B++) { f u0 = (f)B / blocks, u1 = (f)(B + 1) / blocks; contacts(u0, u1, !B); loosen();
    for (u s = 0; s < subs; s++) { f t = (f)(s + 1) / subs, ut = u0 + (u1 - u0) * t, tb = (f)s / subs;
      const f air = par[AIR], wx = par[WX], wy = par[WY], wz = par[WZ], g = par[GRAV];
      for (u i = 0, k = 0; i < N; i++, k += 3) { if (w[i] <= 0) { xp[k] = x[k]; xp[k + 1] = x[k + 1]; xp[k + 2] = x[k + 2]; continue; } f rx = wx - v[k], ry = wy - v[k + 1], rz = wz - v[k + 2], n = rx * nr[k] + ry * nr[k + 1] + rz * nr[k + 2], a = air * .7f * area[i] * w[i] * (.25f + ab(n)) * h; if (a > .5f) a = .5f; n *= a;
        v[k] += nr[k] * n; v[k + 1] += nr[k + 1] * n - g * h; v[k + 2] += nr[k + 2] * n; for (u e = k; e < k + 3; e++) { xp[e] = x[e]; f d = v[e] * h; x[e] += d > mv ? mv : d < -mv ? -mv : d; } }
      const f ih2 = 1 / h2;
      for (u z = 0; z < NE;) {
#ifdef __wasm_simd128__
        if (quad[z >> 2] && !(z & 3)) {
          const u *E = ei + z * 2; f *pa[4], *pb[4]; v128_t A[4], Bv[4]; for (u k = 0; k < 4; k++) { pa[k] = x + E[k * 2] * 3; pb[k] = x + E[k * 2 + 1] * 3; A[k] = wasm_v128_load(pa[k]); Bv[k] = wasm_v128_load(pb[k]); }
          v128_t D0 = wasm_f32x4_sub(Bv[0], A[0]), D1 = wasm_f32x4_sub(Bv[1], A[1]), D2 = wasm_f32x4_sub(Bv[2], A[2]), D3 = wasm_f32x4_sub(Bv[3], A[3]);
          v128_t t0 = wasm_i32x4_shuffle(D0, D1, 0, 4, 1, 5), t1 = wasm_i32x4_shuffle(D2, D3, 0, 4, 1, 5), t2 = wasm_i32x4_shuffle(D0, D1, 2, 6, 3, 7), t3 = wasm_i32x4_shuffle(D2, D3, 2, 6, 3, 7), X = wasm_i64x2_shuffle(t0, t1, 0, 2), Y = wasm_i64x2_shuffle(t0, t1, 1, 3), Z = wasm_i64x2_shuffle(t2, t3, 0, 2);
          v128_t l = wasm_f32x4_sqrt(wasm_f32x4_add(wasm_f32x4_add(wasm_f32x4_mul(X, X), wasm_f32x4_mul(Y, Y)), wasm_f32x4_add(wasm_f32x4_mul(Z, Z), wasm_f32x4_splat(1e-14f)))), d = wasm_f32x4_sub(l, wasm_v128_load(el + z)), wa = wasm_f32x4_make(w[E[0]], w[E[2]], w[E[4]], w[E[6]]), wb = wasm_f32x4_make(w[E[1]], w[E[3]], w[E[5]], w[E[7]]), c = wasm_f32x4_mul(wasm_v128_load(ec + z), wasm_f32x4_splat(ih2)), sl = wasm_f32x4_add(wasm_f32x4_mul(c, wasm_f32x4_splat(4)), wasm_f32x4_splat(2e-6f * ih2));
          v128_t kd = wasm_i32x4_eq(wasm_i32x4_make(kind[z], kind[z + 1], kind[z + 2], kind[z + 3]), wasm_i32x4_splat(0)), m; c = wasm_v128_bitselect(sl, c, wasm_v128_and(kd, wasm_f32x4_lt(d, wasm_f32x4_splat(0)))); m = wasm_f32x4_div(d, wasm_f32x4_mul(l, wasm_f32x4_add(wasm_f32x4_add(wa, wb), wasm_f32x4_add(c, wasm_f32x4_splat(1e-9f))))); wa = wasm_f32x4_mul(wa, m); wb = wasm_f32x4_mul(wb, m);
#define ONE(k, D) { v128_t na = wasm_f32x4_add(A[k], wasm_f32x4_mul(D, wasm_i32x4_shuffle(wa, wa, k, k, k, k))), nb = wasm_f32x4_sub(Bv[k], wasm_f32x4_mul(D, wasm_i32x4_shuffle(wb, wb, k, k, k, k))); wasm_v128_store64_lane(pa[k], na, 0); wasm_v128_store32_lane(pa[k] + 2, na, 2); wasm_v128_store64_lane(pb[k], nb, 0); wasm_v128_store32_lane(pb[k] + 2, nb, 2); }
          ONE(0, D0) ONE(1, D1) ONE(2, D2) ONE(3, D3) z += 4; continue; }
#endif
        u e = z, a = ei[e * 2] * 3, b = ei[e * 2 + 1] * 3; f dx = x[b] - x[a], dy = x[b + 1] - x[a + 1], dz = x[b + 2] - x[a + 2], l2 = dx * dx + dy * dy + dz * dz, l = sq(l2 + 1e-14f), d = l - el[e], wa = w[a / 3], wb = w[b / 3], c = ec[e] * ih2, slack = c * 4 + 2e-6f * ih2; c = ((d < 0) & (kind[e] == 0)) ? slack : c; f m = d / ((wa + wb + c + 1e-9f) * l); f A_ = m * wa, B_ = m * wb; x[a] += dx * A_; x[a + 1] += dy * A_; x[a + 2] += dz * A_; x[b] -= dx * B_; x[b + 1] -= dy * B_; x[b + 2] -= dz * B_; z++; }
      pins(ut);
      if (gN) { for (u k = 0; k < gN; k++) { u i = gI[k]; f d[3], l = 0; for (u e = 0; e < 3; e++) { f tg = gp0[e] + (gT[e] - gp0[e]) * ut + gO[k * 3 + e]; d[e] = tg - x[i * 3 + e]; l += d[e] * d[e]; } l = sq(l); f m = par[GRABK] * gK[k]; f lim = .006f; if (l * m > lim) m = lim / l; for (u e = 0; e < 3; e++) x[i * 3 + e] += d[e] * m; } }
      if (s & 1 || subs < 3) apart();
      for (u i = 0, k = 0; i < N; i++, k += 3) { if (w[i] <= 0) continue;
        if (lok[i] && old[i] <= STUCK && !((cok[i * 2] && cv[i * 2] > .002f) || (cok[i * 2 + 1] && cv[i * 2 + 1] > .002f)) ) { u j = li[i] * 3; f *n = nr + j, r[3] = { x[k] - x[j], x[k + 1] - x[j + 1], x[k + 2] - x[j + 2] }, d = DOT(r, n), gp = par[GAP]; if (d < gp && d > -.03f) { f q = mn(.004f, gp - d), wa = w[i], wb = w[j / 3], a = q * wa / (wa + wb + 1e-9f), b = q - a; if (wa + wb > 0) { for (u e = 0; e < 3; e++) { x[k + e] += n[e] * a; x[j + e] -= n[e] * b; } f mu = .18f; for (u e = 0; e < 3; e++) { f rel = (x[k + e] - xp[k + e]) - (x[j + e] - xp[j + e]); x[k + e] -= rel * mu * .5f; if (wb > 0) x[j + e] += rel * mu * .5f; } } } }
        if (ball[3] > 0) { f c[3], d2 = 0, r[3]; for (u e = 0; e < 3; e++) { c[e] = ball0[e] + (ball[e] - ball0[e]) * ut; r[e] = x[k + e] - c[e]; d2 += r[e] * r[e]; } f R = ball[3]; if (d2 < R * R && d2 > 1e-10f) { f l = sq(d2), q = mn(.006f, R - l) / l; for (u e = 0; e < 3; e++) { x[k + e] += r[e] * q; f bm = (ball[e] - ball0[e]) / (blocks * subs); x[k + e] += (bm - (x[k + e] - xp[k + e])) * .5f; } } }
        const f tk0 = thick[i] + (lok[i] ? par[GAP] : 0);
        const u outer = gid[i] > 0; f tkc[2]; for (u c = 0; c < 2; c++) { f q = cok[i * 2 + c] ? cv[i * 2 + c] : 0; tkc[c] = outer && q > .002f ? mx(tk0, q + par[GAP]) : tk0; }
        f ease = 0;
        if (cok[i * 2] && cok[i * 2 + 1]) { u z = i * 6; f a[2], M2[2][3]; for (u c = 0; c < 2; c++) { f d = 0; for (u e = 0; e < 3; e++) { u y = z + c * 3 + e; M2[c][e] = cn0[y] + (cn1[y] - cn0[y]) * t; d += (x[k + e] - cs0[y] - (cs1[y] - cs0[y]) * t) * M2[c][e]; } a[c] = tkc[c] - d; } f o = -DOT(M2[0], M2[1]); if (o > .1f && a[0] + a[1] > 0) { ease = (a[0] + a[1]) * .5f * mn(1, o * 2); } }
        if ((tight[i] = ease > 0)) for (u e = k; e < k + 3; e++) { f bm = ((cs1[i * 6 + e - k] - cs0[i * 6 + e - k]) + (cs1[i * 6 + 3 + e - k] - cs0[i * 6 + 3 + e - k])) * .5f / subs; x[e] -= (x[e] - xp[e] - bm) * .3f; }
        for (u c = 0; c < MAXC; c++) { if (!cok[i * 2 + c]) continue; u z = i * 6 + c * 3; f S[3], M[3], r[3]; for (u e = 0; e < 3; e++) { S[e] = cs0[z + e] + (cs1[z + e] - cs0[z + e]) * t; M[e] = cn0[z + e] + (cn1[z + e] - cn0[z + e]) * t; r[e] = x[k + e] - S[e]; } f d = DOT(r, M) - tkc[c] + ease; if (d >= 0) { f q = d + tk0 - cv[i * 2 + c]; if (!outer && !c && ease == 0 && cv[i * 2] > .002f && q > 0 && w[i] > 0) { q = mn(q * .3f, .003f); for (u e = 0; e < 3; e++) { x[k + e] -= M[e] * q; xp[k + e] -= M[e] * q; } } continue; } f q = mn(-d, .006f); 
          f m[3], n = 0; for (u e = 0; e < 3; e++) { x[k + e] += M[e] * q; f bm = (cs1[z + e] - cs0[z + e]) / subs; m[e] = x[k + e] - xp[k + e] - bm; } n = DOT(m, M); f l = 0; for (u e = 0; e < 3; e++) { m[e] -= n * M[e]; l += m[e] * m[e]; } l = sq(l); f mu = ease > 0 ? .02f : par[FRIC] * fr[i], can = mu * (q + par[STICK]), kk = l > can ? can / l : 1; for (u e = 0; e < 3; e++) x[k + e] -= m[e] * kk; if (n > 0) for (u e = 0; e < 3; e++) xp[k + e] += M[e] * n; }
        if (x[k + 1] < .003f) { x[k + 1] = .003f; x[k] -= (x[k] - xp[k]) * .5f; x[k + 2] -= (x[k + 2] - xp[k + 2]) * .5f; } }
      for (u k = 0; k < N * 3; k++) v[k] = (x[k] - xp[k]) * ih * damp;
    }
    calm(dt / blocks);
  }
  for (u e = 0; e < 3; e++) gP[e] = gT[e]; for (u e = 0; e < 4; e++) ball0[e] = ball[e];
  strain();
}
EX void grab(u n) { gN = n; for (u e = 0; e < 3; e++) gP[e] = gT[e]; }
EX void press(void) { for (u e = 0; e < 4; e++) ball0[e] = ball[e]; }
EX void pinHere(f lo) { for (u p = 0; p < NP; p++) { f *P = x + pinI[p] * 3, g = 99, o[3]; for (u t = 0; t < BT; t++) { f d = near3(P, b1 + bt[t * 3] * 3, b1 + bt[t * 3 + 1] * 3, b1 + bt[t * 3 + 2] * 3, o); if (d < g) { g = d; pinT[p] = t; pinB[p * 2] = o[1]; pinB[p * 2 + 1] = o[2]; } } pinS[p * 6] = lo; if (pinK[p] < .045f) { u t = pinT[p] * 3; f h = 0; for (u e = 0; e < 3; e++) { f q = 0, M = 0; for (u k = 0; k < 3; k++) { f W = k == 0 ? 1 - pinB[p * 2] - pinB[p * 2 + 1] : pinB[p * 2 + k - 1]; q += W * b1[bt[t + k] * 3 + e]; M += W * bn1[bt[t + k] * 3 + e]; } h += (P[e] - q) * M; } pinS[p * 6] = mx(lo, mn(.03f, h)); } } }
EX void pinLift(f lo) { for (u p = 0; p < NP; p++) if (pinK[p] >= .045f) pinS[p * 6] = lo; }
EX void still(void) { skin(b1, bn1); for (u i = 0; i < BV * 3; i++) { b0[i] = b1[i]; bn0[i] = bn1[i]; } for (u i = 0; i < N * 3; i++) { v[i] = 0; xp[i] = x[i]; } normals(); }
static f *seen, *sv; static u seenN = 0;
EX f *watch(u fresh) { if (seenN != N) { seenN = N; seen = al(N * 12); sv = al(N * 12); fresh = 1; } for (u i = 0; i < N; i++) { f *s = seen + i * 3, *g = sv + i * 3, *p = x + i * 3, l = 0; if (fresh) { for (u e = 0; e < 3; e++) { s[e] = p[e]; g[e] = 0; } continue; } for (u e = 0; e < 3; e++) { g[e] += (p[e] - s[e] - g[e]) * .2f; l += g[e] * g[e]; } f a = mn(1, .2f + sq(l) * 220.f); for (u e = 0; e < 3; e++) { s[e] += g[e] * (1 - a) + (p[e] - s[e]) * a; if (ab(p[e] - s[e]) > .02f) s[e] = p[e]; } } return seen; }
static f *cvr, *cv2;
EX f *covered(void) { return cvr; }
static f *drw, *hide, *hq, *inn, *of; static u hideN = 0;
static f *iw, *ip, *dn, *was0;
__attribute__((noinline)) static void iron(void) {
  static u n0 = 0; if (n0 != N) { n0 = N; iw = al(N * 8); ip = al(N * 24); dn = al(N * 12); was0 = al(N * 4); for (u i = 0; i < N; i++) { f m = 1; if (hemN == N) for (u q = vEs[i]; q < vEs[i + 1]; q++) m = mn(m, DOT(homeN + i * 3, homeN + vE[q] * 3)); was0[i] = mn(.5f, m - .4f); } }
  f *w1 = iw + N; for (u i = 0; i < N; i++) { f m = 1; for (u q = vEs[i]; q < vEs[i + 1]; q++) m = mn(m, DOT(nr + i * 3, nr + vE[q] * 3)); w1[i] = mx(0, mn(.85f, (was0[i] - m) * 1.1f)); } for (u i = 0; i < N * 3; i++) dn[i] = nr[i];
  for (u i = 0; i < N; i++) { f m = w1[i]; for (u q = vEs[i]; q < vEs[i + 1]; q++) m = mx(m, w1[vE[q]] * .6f); iw[i] = was0[i] < -.5f ? 0 : m; }
  for (u s = 0; s < 3; s++) { for (u i = 0; i < N; i++) { if (iw[i] < .02f) continue; f *o = ip + i * 6, c = 0; for (u e = 0; e < 6; e++) o[e] = 0; const u edge = hemN == N && !ring[i]; for (u q = edge ? 0 : vEs[i]; q < (edge ? 2 : vEs[i + 1]); q++) { u j = edge ? (q ? hemB[i] : hemA[i]) : vE[q]; if (j == ~0u) continue; for (u e = 0; e < 3; e++) { o[e] += drw[j * 3 + e]; o[e + 3] += dn[j * 3 + e]; } c += 1; } if (c < 2) { iw[i] = 0; continue; } c = 1 / c; for (u e = 0; e < 6; e++) o[e] *= c; }
    for (u i = 0; i < N; i++) if (iw[i] >= .02f) { f *o = ip + i * 6, k = iw[i], l = 0; for (u e = 0; e < 3; e++) { drw[i * 3 + e] += (o[e] - drw[i * 3 + e]) * k; dn[i * 3 + e] += (o[e + 3] - dn[i * 3 + e]) * k; l += dn[i * 3 + e] * dn[i * 3 + e]; } l = 1 / sq(l + 1e-9f); for (u e = 0; e < 3; e++) dn[i * 3 + e] *= l; } } }
EX f *tuck(u fresh) {
  if (hideN != BV) { hideN = BV; hide = al(BV * 4); hq = al(BV * 8); inn = al(N * 12); of = al(N * 4); drw = al(N * 12); cvr = al(N * 4); cv2 = al(N * 4); fresh = 1; }
  for (u i = 0; i < N * 3; i++) drw[i] = seen[i];
  iron();
  f *a = hq, *b = hq + BV; for (u i = 0; i < BV; i++) a[i] = 0; for (u i = 0; i < N; i++) { inn[i] = 0; }
  for (u i = 0; i < N; i++) for (u c = 0; c < 2; c++) if (cok[i * 2 + c]) { u z = i * 6 + c * 3; f *p = drw + i * 3, r[3] = { p[0] - cs1[z], p[1] - cs1[z + 1], p[2] - cs1[z + 2] }, d = DOT(r, cn1 + z); if (d < .032f) { u t = lastT[i * 2 + c] * 3; a[bt[t]] = a[bt[t + 1]] = a[bt[t + 2]] = 1; } }
  for (u s = 0; s < 6; s++) { for (u v = 0; v < BV; v++) { f m = a[v], n = 1; for (u q = ringS[v]; q < ringS[v + 1]; q++) for (u e = 0; e < 3; e++) { f h = a[bt[ringT[q] * 3 + e]]; if (s < 2) m = mx(m, h); else if (s < 5) m = mn(m, h); else { m += h; n += 1; } } b[v] = s == 5 ? m / n : m; } f *t = a; a = b; b = t; }
  for (u v = 0; v < BV; v++) hide[v] += (a[v] - hide[v]) * (fresh ? 1.f : a[v] > hide[v] ? .5f : .25f);
  const f gp = par[GAP] + .001f; u low = 0; while (low < N && gid[low] == 0) low++;
  for (u i = 0; i < N; i++) { f *p = drw + i * 3; for (u c = 0; c < 2; c++) if (cok[i * 2 + c]) { u z = i * 6 + c * 3; f r[3] = { p[0] - cs1[z], p[1] - cs1[z + 1], p[2] - cs1[z + 2] }, d = DOT(r, cn1 + z), m = .0015f; if (d < m && d > -.03f) for (u e = 0; e < 3; e++) p[e] += cn1[z + e] * (m - d); } }
  for (u i = low; i < N; i++) { f q = 0; if (lok[i]) { u j = li[i], k = j; f *p = drw + i * 3, g = 9; { f *o = drw + j * 3, x_ = p[0] - o[0], y_ = p[1] - o[1], z_ = p[2] - o[2]; g = x_ * x_ + y_ * y_ + z_ * z_; } for (u w_ = vEs[j]; w_ < vEs[j + 1]; w_++) { u h = vE[w_]; f *o = drw + h * 3, x_ = p[0] - o[0], y_ = p[1] - o[1], z_ = p[2] - o[2], l = x_ * x_ + y_ * y_ + z_ * z_; if (l < g) { g = l; k = h; } } f *o = drw + k * 3, *n = nr + k * 3, r[3] = { p[0] - o[0], p[1] - o[1], p[2] - o[2] }, d = DOT(r, n); if (d < gp && d > (old[i] > STUCK ? -.03f : -.012f) && g < .02f * .02f) { q = gp - d; f t = mn(q, .006f); if (inn[k] < t) inn[k] = t; q -= t; for (u w_ = vEs[k]; w_ < vEs[k + 1]; w_++) if (inn[vE[w_]] < t * .8f) inn[vE[w_]] = t * .8f; } }
    of[i] += (q - of[i]) * (fresh ? 1.f : q > of[i] ? .7f : .2f); }
  for (u i = 0; i < low; i++) { of[i] += (inn[i] - of[i]) * (fresh ? 1.f : inn[i] > of[i] ? .7f : .2f); for (u e = 0; e < 3; e++) drw[i * 3 + e] -= nr[i * 3 + e] * of[i]; }
  for (u i = low; i < N; i++) if (of[i] > 1e-5f) { f *n = lok[i] ? nr + li[i] * 3 : nr + i * 3; for (u e = 0; e < 3; e++) drw[i * 3 + e] += n[e] * of[i]; }
  if (low < N) { for (u i = 0; i < low; i++) cv2[i] = 0; for (u i = low; i < N; i++) if (lok[i]) cv2[li[i]] = 1; for (u s = 0; s < 3; s++) for (u i = 0; i < low; i++) { f m = cv2[i]; for (u q = vEs[i]; q < vEs[i + 1]; q++) { f h = cv2[vE[q]] - .12f; if (h > m) m = h; } cv2[i] = m; } for (u i = 0; i < low; i++) cvr[i] += (cv2[i] - cvr[i]) * (fresh ? 1.f : .3f); }
  return hide; }
EX void trim(void) { static f *t; static u n = 0; if (n != N) { n = N; t = al(N * 12); } if (hemN != N) return; for (u s = 0; s < 2; s++) { for (u i = 0; i < N; i++) { if (ring[i]) continue; u a = hemA[i], b = hemB[i]; f k = 0; if (a != ~0u && b != ~0u) { f p[3], q[3]; for (u e = 0; e < 3; e++) { p[e] = home[a * 3 + e] - home[i * 3 + e]; q[e] = home[b * 3 + e] - home[i * 3 + e]; } if (DOT(p, q) < -.75f * sq(DOT(p, p) * DOT(q, q))) k = .5f; } for (u e = 0; e < 3; e++) t[i * 3 + e] = k > 0 ? ((drw[a * 3 + e] + drw[b * 3 + e]) * .5f - drw[i * 3 + e]) * k : 0; } for (u i = 0; i < N; i++) if (!ring[i]) for (u e = 0; e < 3; e++) drw[i * 3 + e] += t[i * 3 + e]; } }
EX void smooth(const u *ed, u ne, f *P, f *Q) { for (u i = 0; i < N * 3; i++) { P[i] = drw[i]; Q[i] = dn[i]; } for (u e = 0; e < ne; e++) { u a = ed[e * 2] * 3, b = ed[e * 2 + 1] * 3, o = (N + e) * 3; f d[3] = { P[b] - P[a], P[b + 1] - P[a + 1], P[b + 2] - P[a + 2] }, p = DOT(d, nr + a) * .25f, q = -DOT(d, nr + b) * .25f; f m[3], l = 0; for (u k = 0; k < 3; k++) { P[o + k] = (P[a + k] + P[b + k]) * .5f - (nr[a + k] * p + nr[b + k] * q) * .62f; m[k] = nr[a + k] + nr[b + k]; l += m[k] * m[k]; } l = 1 / sq(l + 1e-12f); for (u k = 0; k < 3; k++) Q[o + k] = m[k] * l; } }
EX void *space(u n) { return al(n); }
