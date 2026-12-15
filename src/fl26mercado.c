#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stddef.h>

static char g_log[4096];
static int g_log_len;
static void logf(const char* fmt, ...)
{
  char line[400];
  va_list ap; va_start(ap, fmt);
  int n = vsnprintf(line, sizeof line - 1, fmt, ap);
  va_end(ap);
  if (n < 0) return;
  if (n > (int)sizeof line - 2) n = (int)sizeof line - 2;
  line[n++] = '\n';
  if (g_log_len + n < (int)sizeof g_log) { memcpy(g_log + g_log_len, line, n); g_log_len += n; }
}

#define S_PRED      0xf97de5
#define S_GATHER    0xf9866a
#define S_SEARCH    0xfb555c
#define S_STAGE     0xf9ae1b
#define S_RANK      0xf2c17e
#define F_PRED      0xf98900
#define F_GATHER    0xf97c40
#define F_SEARCH    0xf98630
#define F_TEAM_REC  0x14bb580
#define F_LEAGUE    0x1510160
#define F_REG_CID   0x150b7d0
#define F_RANK_FIND 0xde2310
#define F_PLAYER    0x14bb2a0
#define G_ROOT      0x3705e10
#define F_MV        0x1569090

static const unsigned char SIG_PRED[5]   = { @LOCAL_16348133_5@ };
static const unsigned char SIG_GATHER[5] = { @LOCAL_2791818_5@ };
static const unsigned char SIG_SEARCH[5] = { @LOCAL_16468828_5@ };
static const unsigned char SIG_STAGE[5]  = { @LOCAL_16360475_5@ };
static const unsigned char SIG_RANK[3]   = { @LOCAL_188609_3@ };
static const unsigned char SIG_MV[14]    = { @LOCAL_22447760_14@ };

static const uint8_t PESO[3][3][3] = {
  { { 97, 3, 0 }, { 99, 1, 0 }, { 99, 1, 0 } },
  { { 75, 17, 8 }, { 85, 12, 3 }, { 92, 8, 0 } },
  { { 65, 22, 13 }, { 78, 17, 5 }, { 85, 15, 0 } },
};

static const uint8_t PLIVRE[3] = { 60, 40, 20 };

#define NP 512
#define K_CLUBE 40
struct perf { uint16_t w[3]; uint8_t grau, ok; char cf[4]; };
struct orig { uint16_t pais[8], s[8]; uint8_t n; };
struct clube { uint32_t tid; uint16_t dom, n; char cf[2]; };
static struct perf g_P[NP][5], g_Pconf[8][5], g_Pglob[5];
static struct orig g_O[NP][5];
static struct clube g_C[4096];
static int g_nC, g_perfil;
static uint8_t g_hasniv[NP];
static char g_logpath[MAX_PATH];
static FILE* g_lf;
static long long g_lsize;
#define LOG_TETO (256LL << 20)

typedef uint64_t (*fn2_t)(void*, void*);
typedef uint8_t (*pred_t)(void*, void*);
typedef uint8_t* (*team_rec_t)(void*, uint32_t);
typedef uint32_t (*league_t)(uint32_t*);
typedef int32_t* (*reg_cid_t)(int32_t*, uint16_t*);
typedef uint8_t* (*rank_find_t)(void*, uint32_t*);
typedef uint8_t* (*player_t)(void*, uint64_t);
typedef int (*eco_teto_t)(uint32_t, int32_t*, int32_t*);
typedef int (*eco_res_t)(uint32_t, int32_t);
static eco_res_t g_res;
static int g_res_tried;
typedef int32_t (*mv_t)(uint64_t);
static int32_t mv_de(uint64_t key, const uint8_t* rec);
static eco_teto_t g_eco;
static int g_eco_tried;

#define MAXC 4096
static uint16_t g_pais[MAXC];
#define MAXT (1 << 17)
static uint16_t g_tpais[MAXT];
static uint8_t g_conf[MAXC], g_div[MAXC], g_pconf[512];
static uint64_t B;
static int g_geo;

struct ctx {
  uint32_t h; int ok, grp, div, pais, conf, cls; int32_t cid, obs[3];
  int niv, fonte, topo;
  uint16_t w[3]; const char* cf;
  const struct orig* o;
};
static struct ctx C = { 0xffffffffu };

static struct {
  void* search; uint32_t buyer; int collect; uint8_t allow[4], tried, chosen, nonempty;
  uint32_t cnt[4], livres[4]; uint16_t* lv; size_t n, cap; uint8_t soliv, nolivre;
  uint8_t eco, so_eco; int32_t verba, folga;

  uint32_t cntc[2 * NP], livc[2 * NP];
  uint8_t fixL, inteiro;
  uint16_t pais;
  uint32_t grupo;
  uint8_t motivo;
} S;

static struct { uint64_t searches, passes2, passes3, chosen[4], empty, r11, mismatch, nolv, livre, eco, eco_refused, pais, recuo; } ST;
static uint32_t g_rng = 0x2545f491u, g_stage = 1;

static uint32_t rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }

static void* block(void)
{
  uint64_t r = *(uint64_t*)(uintptr_t)(B + G_ROOT);
  return r ? *(void**)(uintptr_t)(r + 0x48) : 0;
}

static int load_geo(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return -1;
  char ln[200]; int n = 0;
  while (fgets(ln, sizeof ln, f)) {
    int c, p, cf, d;
    if (ln[0] == 't') {
      if (sscanf(ln + 1, "%d %d", &c, &p) == 2 && c > 0 && c < MAXT && p > 0 && p < 512) g_tpais[c] = (uint16_t)p;
      continue;
    }
    if (ln[0] == '#' || sscanf(ln, "%d %d %d %d", &c, &p, &cf, &d) != 4) continue;
    if (c < 0 || c >= MAXC || p <= 0 || p >= 512) continue;
    g_pais[c] = (uint16_t)p; g_conf[c] = (uint8_t)cf; g_div[c] = (uint8_t)d; n++;
    if (d >= 1) g_hasniv[p] |= (uint8_t)(1 << (d > 4 ? 4 : d));
    if (!g_pconf[p]) g_pconf[p] = (uint8_t)cf;
  }
  fclose(f);
  return n;
}

static uint8_t g_sel[262144 / 8];
static int g_nsel;
static uint64_t g_sel_busca, g_sel_bloq;
static int selecao(uint32_t h)
{
  uint32_t t = h >> 14;
  return g_nsel && h != 0xffffffffu && (g_sel[t >> 3] >> (t & 7) & 1);
}
__declspec(dllexport) int fl26_mercado_selecao(uint32_t h) { return selecao(h); }
__declspec(dllexport) int fl26_mercado_selecao_stats(uint64_t* out, int cap)
{
  uint64_t v[3] = { (uint64_t)g_nsel, g_sel_busca, g_sel_bloq };
  int n = cap < 3 ? cap : 3;
  memcpy(out, v, 8 * (size_t)n);
  return n;
}
static int load_selecoes(const char* path)
{
  static const char A[] = "xline fl26_swiss_sr_filiacao ", P[] = "xline fl26_swiss_pais_lista ";
  FILE* f = fopen(path, "r");
  if (!f) return -1;
  char ln[256]; int inicio = 1; unsigned t, ano;
  while (fgets(ln, sizeof ln, f)) {
    size_t k = strlen(ln);
    int ok = 0;
    if (inicio && !strncmp(ln, A, sizeof A - 1)) ok = sscanf(ln + sizeof A - 1, "%u", &t) == 1;
    else if (inicio && !strncmp(ln, P, sizeof P - 1)) ok = sscanf(ln + sizeof P - 1, "%u %u", &ano, &t) == 2;
    if (ok && t >= 100 && t < 262144 && !(g_sel[t >> 3] >> (t & 7) & 1)) { g_sel[t >> 3] |= (uint8_t)(1 << (t & 7)); g_nsel++; }
    inicio = k > 0 && ln[k - 1] == '\n';
  }
  fclose(f);
  return g_nsel;
}

static int cmp_clube(const void* a, const void* b)
{
  uint32_t x = ((const struct clube*)a)->tid, y = ((const struct clube*)b)->tid;
  return x < y ? -1 : x > y;
}

static uint16_t x10k(double v) { return v <= 0 ? 0 : v >= 1 ? 10000 : (uint16_t)(v * 10000 + 0.5); }

static int load_perfil(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return 0;
  static char ln[1024];
  int nP = 0, nO = 0;
  double acc[8][5][4] = { { { 0 } } }, glob[5][4] = { { 0 } };
  while (fgets(ln, sizeof ln, f)) {
    int p, L, nn; double v[12]; char cf[8] = "";
    if (ln[0] == 'P' && sscanf(ln + 1, "%d %d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %d %7s", &p, &L,
                               &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &nn, cf) == 16) {
      if (p <= 0 || p >= NP || L < 1 || L > 4) continue;
      struct perf* q = &g_P[p][L];
      for (int k = 0; k < 3; k++) q->w[k] = x10k(v[4 + k]);
      q->grau = (uint8_t)(cf[0] == 'F' ? atoi(cf + 1) : 0); q->ok = 1; memcpy(q->cf, cf, 3);
      int c = g_pconf[p];
      if (!q->grau) {
        for (int k = 0; k < 3; k++) { if (c > 0 && c < 8) acc[c][L][k] += v[4 + k]; glob[L][k] += v[4 + k]; }
        if (c > 0 && c < 8) acc[c][L][3]++;
        glob[L][3]++;
      }
      nP++;
    } else if (ln[0] == 'O' && sscanf(ln + 1, "%d %d %n", &p, &L, &nn) == 2) {
      if (p <= 0 || p >= NP || L < 1 || L > 4) continue;
      struct orig* o = &g_O[p][L]; char* t = ln + 1 + nn;
      int c; double sh; int used;
      while (o->n < 8 && sscanf(t, "%d:%lf%n", &c, &sh, &used) == 2) {
        if (c > 0 && c < NP) { o->pais[o->n] = (uint16_t)c; o->s[o->n] = x10k(sh); o->n++; }
        t += used; if (*t == ';') t++;
      }
      nO++;
    } else if (ln[0] == 'C' && ln[1] == '\t' && g_nC < (int)(sizeof g_C / sizeof g_C[0])) {

      char* fl[8]; int k = 0;
      for (char* t = ln + 2; k < 8; t++) { fl[k++] = t; t = strchr(t, '\t'); if (!t) break; }
      if (k < 7) continue;
      int tid = atoi(fl[0]); nn = atoi(fl[5]);
      if (tid <= 0 || nn <= 0) continue;
      g_C[g_nC].tid = (uint32_t)tid; g_C[g_nC].dom = x10k(atof(fl[2])); g_C[g_nC].n = (uint16_t)(nn > 65535 ? 65535 : nn);
      g_C[g_nC].cf[0] = fl[6][0]; g_nC++;
    }
  }
  fclose(f);
  qsort(g_C, g_nC, sizeof g_C[0], cmp_clube);
  for (int L = 1; L <= 4; L++) {
    for (int c = 1; c < 8; c++)
      if (acc[c][L][3] > 0) {
        for (int k = 0; k < 3; k++) g_Pconf[c][L].w[k] = x10k(acc[c][L][k] / acc[c][L][3]);
        g_Pconf[c][L].ok = 1; g_Pconf[c][L].grau = 9; memcpy(g_Pconf[c][L].cf, "CF", 3);
      }
    if (glob[L][3] > 0) {
      for (int k = 0; k < 3; k++) g_Pglob[L].w[k] = x10k(glob[L][k] / glob[L][3]);
      g_Pglob[L].ok = 1; g_Pglob[L].grau = 10; memcpy(g_Pglob[L].cf, "GL", 3);
    }
  }
  logf("fl26mercado: transfer profiles: %d country x level, %d origin lists, %d clubs", nP, nO, g_nC);
  return nP;
}

static int class_of(void* blk, uint32_t h)
{
  int32_t disp = *(int32_t*)(uintptr_t)(B + S_RANK + 3);
  uint8_t* tab = (uint8_t*)blk + disp;
  uint32_t hh = h;
  uint8_t* r = ((rank_find_t)(uintptr_t)(B + F_RANK_FIND))(tab, &hh);
  if (!r || *(uint32_t*)r != h) return 0;
  return r[0xe] > 9 ? 9 : r[0xe];
}

static void ajuste_p8(struct ctx* c) { (void)c; }

static void perfil(struct ctx* c)
{
  const struct perf* p = 0;
  c->fonte = 0; c->o = 0; c->topo = 0;
  if (!g_perfil) return;
  if (g_P[c->pais][c->niv].ok) { p = &g_P[c->pais][c->niv]; c->fonte = 2; }
  else if (c->conf > 0 && c->conf < 8 && g_Pconf[c->conf][c->niv].ok) { p = &g_Pconf[c->conf][c->niv]; c->fonte = 3; }
  else if (g_Pglob[c->niv].ok) { p = &g_Pglob[c->niv]; c->fonte = 4; }
  if (!p) return;
  memcpy(c->w, p->w, sizeof c->w); c->cf = p->cf;
  if (c->fonte == 2 && p->grau <= 2 && g_O[c->pais][c->niv].n) c->o = &g_O[c->pais][c->niv];
  struct clube key = { c->h >> 14 }, *k = (struct clube*)bsearch(&key, g_C, g_nC, sizeof g_C[0], cmp_clube);
  if (k) {
    uint32_t d = ((uint32_t)k->n * k->dom + K_CLUBE * (uint32_t)c->w[0]) / ((uint32_t)k->n + K_CLUBE), rest = 10000 - c->w[0];
    if (rest) { c->w[1] = (uint16_t)((uint32_t)c->w[1] * (10000 - d) / rest); c->w[2] = (uint16_t)((uint32_t)c->w[2] * (10000 - d) / rest); }
    c->w[0] = (uint16_t)d; c->fonte = 1; c->cf = k->cf;
  }
  ajuste_p8(c);
}

static struct ctx* context(uint32_t h)
{
  if (C.h == h) return &C;
  memset(&C, 0, sizeof C); C.h = h; C.cid = -1;
  void* blk = block();
  if (!blk) return &C;
  uint32_t hh = h;
  uint16_t reg = (uint16_t)((league_t)(uintptr_t)(B + F_LEAGUE))(&hh);
  int32_t cid = -1;
  ((reg_cid_t)(uintptr_t)(B + F_REG_CID))(&cid, &reg);
  C.cid = cid;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, h);
  for (int k = 0; k < 3; k++) C.obs[k] = t ? *(int32_t*)(t + 0x66c + 4 * k) : -1;
  if (cid >= 0 && cid < MAXC && g_pais[cid]) {
    C.pais = g_pais[cid]; C.conf = g_conf[cid];
    C.div = g_div[cid] < 1 ? 0 : g_div[cid] > 3 ? 2 : g_div[cid] - 1;
    C.niv = g_div[cid] < 1 ? 1 : g_div[cid] > 4 ? 4 : g_div[cid];
  } else {
    C.pais = (h >> 14) < MAXT ? g_tpais[h >> 14] : 0;
    if (!C.pais) return &C;
    C.conf = g_pconf[C.pais]; C.div = 2;

    C.niv = 1; while (C.niv < 4 && (g_hasniv[C.pais] >> C.niv & 1)) C.niv++;
  }
  C.cls = class_of(blk, h);
  perfil(&C);
  C.grp = C.cls <= 2 ? 0 : C.cls <= 5 ? 1 : C.cls <= 7 ? 2 : 3;
  C.ok = 1;
  return &C;
}

static int level(uint8_t* e, int* pp)
{
  int32_t cid = *(int32_t*)(e + 0xc);
  int p, cf;
  if (cid >= 0 && cid < MAXC && g_pais[cid]) {
    for (int k = 0; k < 3; k++)
      if (C.obs[k] > 0 && cid == C.obs[k] && g_conf[cid] == C.conf) { *pp = g_pais[cid]; return 1; }
    p = g_pais[cid]; cf = g_conf[cid];
  } else if (*(uint32_t*)(e + 8) != 0xffffffffu && (*(uint32_t*)(e + 8) >> 14) < MAXT && g_tpais[*(uint32_t*)(e + 8) >> 14]) {
    p = g_tpais[*(uint32_t*)(e + 8) >> 14]; cf = g_pconf[p];
  } else {
    uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(block(), *(uint64_t*)e);
    p = rec ? (*(uint16_t*)(rec + 0x144) & 0x1ff) : 0;
    cf = g_pconf[p];
  }
  *pp = p;
  return p == C.pais ? 1 : (cf && cf == C.conf) ? 2 : 3;
}

static void eco_limits(uint32_t buyer)
{
  if (!g_eco_tried) {
    g_eco_tried = 1;
    HMODULE h = GetModuleHandleA("fl26economia.dll");
    g_eco = h ? (eco_teto_t)(uintptr_t)GetProcAddress(h, "fl26_economia_teto") : 0;
    if (g_eco && memcmp((const void*)(uintptr_t)(B + F_MV), SIG_MV, sizeof SIG_MV)) {
      g_eco = 0; logf("fl26mercado: 0x141569090 is not the market value expected -- AI budget not used");
    } else if (g_eco) logf("fl26mercado: AI budget of fl26economia in the source predicate (fee and wage limits)");
  }
  S.eco = g_eco && g_eco(buyer, &S.verba, &S.folga) ? 1 : 0;
  if (S.eco) ST.eco++;
}

static int affordable(uint8_t* e)
{
  uint32_t club = *(uint32_t*)(e + 8);
  if (club == S.buyer) return 1;
  uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(block(), *(uint64_t*)e);
  int ok = !rec || *(int32_t*)(rec + 0x15c) <= S.folga;
  if (ok && club != 0xffffffffu) ok = mv_de(*(uint64_t*)e, rec) <= S.verba;
  if (!ok) ST.eco_refused++;
  return ok;
}

uint8_t mercado_pred(void* search, void* entry)
{
  uint8_t r = ((pred_t)(uintptr_t)(B + F_PRED))(search, entry);
  if (!r || search != S.search) return r;
  if (!S.collect) return S.eco && !affordable((uint8_t*)entry) ? 0 : r;
  int pais, l = level((uint8_t*)entry, &pais);
  if (!S.allow[l]) return 0;
  if (S.eco && !affordable((uint8_t*)entry)) return 0;
  if (*(uint32_t*)((uint8_t*)entry + 8) != S.buyer) {
    if (S.n == S.cap) {
      size_t nc = S.cap ? 2 * S.cap : 4096;
      uint16_t* p = (uint16_t*)realloc(S.lv, nc * sizeof *p);
      if (!p) { S.collect = 0; ST.nolv++; return 1; }
      S.lv = p; S.cap = nc;
    }
    int livre = *(uint32_t*)((uint8_t*)entry + 8) == 0xffffffffu;

    S.lv[S.n++] = (uint16_t)((livre ? 0x8000 : 0) | l << 9 | (pais & 0x1ff)); S.cnt[l]++; if (livre) S.livres[l]++;
    if (l > 1) { int i = (l - 2) * NP + (pais & 0x1ff); S.cntc[i]++; if (livre) S.livc[i]++; }
  }
  return 1;
}

static int draw_country(int L, int soliv)
{
  const uint32_t* cnt = (soliv ? S.livc : S.cntc) + (L - 2) * NP;
  uint64_t wl = C.w[L - 1], top = 0, wtop[8] = { 0 }, ttop = 0, rest = 0;
  uint8_t is_top[NP / 8] = { 0 };
  for (int i = 0; C.o && i < C.o->n; i++) {
    int c = C.o->pais[i];
    if (c == C.pais || ((g_pconf[c] && g_pconf[c] == C.conf) ? 2 : 3) != L) continue;
    top += C.o->s[i]; is_top[c >> 3] |= (uint8_t)(1 << (c & 7));
    if (cnt[c]) { wtop[i] = C.o->s[i]; ttop += wtop[i]; }
  }
  for (int c = 0; c < NP; c++) if (cnt[c] && !(is_top[c >> 3] >> (c & 7) & 1)) rest += cnt[c];

  uint64_t tail = wl > top ? wl - top : 0;
  if (tail * 20 < wl) tail = wl / 20;
  if (!tail) tail = 1;

  uint64_t tot = ttop * (rest ? rest : 1) + tail * rest;
  if (!tot) return 0;
  uint64_t r = (((uint64_t)rnd() << 32) | rnd()) % tot;
  for (int i = 0; C.o && i < C.o->n; i++) {
    uint64_t w = wtop[i] * (rest ? rest : 1);
    if (r < w) return C.o->pais[i];
    r -= w;
  }
  for (int c = 0; c < NP; c++)
    if (cnt[c] && !(is_top[c >> 3] >> (c & 7) & 1)) {
      uint64_t w = tail * cnt[c];
      if (r < w) return c;
      r -= w;
    }
  return 0;
}

uint64_t mercado_gather(void* search, void* vec)
{
  if (search != S.search || S.so_eco) return ((fn2_t)(uintptr_t)(B + F_GATHER))(search, vec);
  S.n = 0; memset(S.cnt, 0, sizeof S.cnt); memset(S.livres, 0, sizeof S.livres); S.collect = 1; S.chosen = 0; S.nonempty = 0;
  memset(S.cntc, 0, sizeof S.cntc); memset(S.livc, 0, sizeof S.livc); S.pais = 0; S.grupo = 0; S.soliv = 0;
  uint64_t ret = ((fn2_t)(uintptr_t)(B + F_GATHER))(search, vec);
  int ok = S.collect; S.collect = 0;
  uint8_t** v = (uint8_t**)vec;
  size_t items = (size_t)(v[1] - v[0]) / 12;
  if (!ok || items != S.n) { ST.mismatch++; return ret; }
  uint32_t w[4] = { 0 }, tot = 0;
  for (int l = 1; l <= 3; l++)
    if (S.cnt[l]) {
      S.nonempty |= (uint8_t)(1 << l);
      if (!(S.tried & (1 << l)) && (!S.fixL || S.fixL == l)) {
        w[l] = C.fonte ? C.w[l - 1] : PESO[C.grp][C.div][l - 1]; tot += w[l];
      }
    }
  if (!tot) { v[1] = v[0]; ST.empty++; return ret; }
  uint32_t r = rnd() % tot; int L = 1;
  while (r >= w[L]) { r -= w[L]; L++; }

  if (!S.nolivre && S.livres[L] && rnd() % 100 < PLIVRE[C.grp]) { S.soliv = 1; ST.livre++; }
  if (L > 1 && !S.inteiro && C.fonte) { S.pais = (uint16_t)draw_country(L, S.soliv); if (S.pais) ST.pais++; }
  size_t j = 0;
  for (size_t i = 0; i < items; i++) {
    uint16_t t = S.lv[i];
    if ((t >> 9 & 3) != L || (S.soliv && !(t & 0x8000)) || (S.pais && (t & 0x1ff) != S.pais)) continue;
    if (j != i) memmove(v[0] + 12 * j, v[0] + 12 * i, 12);
    j++;
  }
  v[1] = v[0] + 12 * j;
  S.grupo = (uint32_t)j;
  S.chosen = (uint8_t)L; ST.chosen[L]++;
  return ret;
}

static size_t count_out(uint8_t* out)
{
  size_t n = 0;
  for (int i = 0; i < 14; i++) {
    uint8_t** q = (uint8_t**)(out + 0x40 + 0x18 * i);
    n += (size_t)(q[1] - q[0]) >> 4;
  }
  return n;
}

static uint64_t budget_only(fn2_t f, void* search, void* out, uint32_t buyer)
{
  S.search = search; S.buyer = buyer; S.so_eco = 1; S.collect = 0;
  uint64_t ret = f(search, out);
  S.search = 0; S.so_eco = 0;
  return ret;
}

static uint32_t g_oday;
static void hoje(int* y, int* d)
{
  *y = *d = 0;
  if (!g_oday) {
    uint32_t a = *(uint32_t*)(uintptr_t)(B + 0xed4e21);
    g_oday = a >= 0x1000 && a < 0x8000000 && a == *(uint32_t*)(uintptr_t)(B + 0xfd79f4) &&
             a == *(uint32_t*)(uintptr_t)(B + 0x126961d) ? a - 8 : 0x19115e4;
  }
  uint8_t* b = (uint8_t*)block();
  if (b) { *d = *(uint16_t*)(b + g_oday); *y = *(uint16_t*)(b + g_oday + 8); }
}

static void log_compra(int src, int pass, int comprou)
{
  static const char* FONTE[5] = { "fixo", "clube", "pais-nivel", "conf", "global" };
  static const char* MOTIVO[4] = { "sorteio", "livres-recusados", "pais-recusado", "categoria-recusada" };
  static int dia = -1;
  if (!g_logpath[0]) return;
  if (!g_lf) {
    g_lf = fopen(g_logpath, "ab");
    if (!g_lf) { g_logpath[0] = 0; return; }
    setvbuf(g_lf, 0, _IOFBF, 1 << 16);
    fseek(g_lf, 0, SEEK_END); g_lsize = ftell(g_lf);
    if (!g_lsize) g_lsize += fprintf(g_lf, "data\tcomprador\tclasse\tpais\tnivel\tperfil\tconfianca\tw_dom\tw_conf\tw_out\t"
                                           "fonte\tpassada\tcategoria\tpais_origem\tlivre\tcandidatos\tmotivo\n");
  }
  if (g_lsize > LOG_TETO) return;
  int y, d; hoje(&y, &d);
  if (d != dia) { if (dia >= 0) fflush(g_lf); dia = d; }
  int w[3];
  for (int k = 0; k < 3; k++) w[k] = C.fonte ? C.w[k] : PESO[C.grp][C.div][k] * 100;
  int n = fprintf(g_lf, "%d-%03d\t%u\t%d\t%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%s\n", y, d + 1, C.h >> 14,
                  C.cls, C.pais, C.niv, FONTE[C.fonte], C.fonte ? C.cf : "-", w[0], w[1], w[2], src,
                  pass + 1, S.chosen, S.chosen == 1 ? C.pais : S.pais, S.soliv, S.grupo, comprou ? MOTIVO[S.motivo] : "recusada");
  if (n > 0) g_lsize += n;
}

static uint64_t busca(void* search, void* out)
{
  fn2_t f = (fn2_t)(uintptr_t)(B + F_SEARCH);
  uint8_t* s = (uint8_t*)search;
  int32_t src = *(int32_t*)(s + 0x690);
  uint32_t buyer = *(uint32_t*)(s + 0x6a0);
  if (!g_geo) return f(search, out);
  if (src == 11 && *(int32_t*)(s + 0x698) == -1) {
    struct ctx* c = context(buyer);
    if (c->cid >= 0) { *(int32_t*)(s + 0x698) = c->cid; ST.r11++; }
  }
  eco_limits(buyer);
  if (src < 1 || src >= 8) return S.eco ? budget_only(f, search, out, buyer) : f(search, out);
  struct ctx* c = context(buyer);
  if (!c->ok || c->grp == 3 || *(uint16_t*)(s + 0x6ca) != 0xffff) return S.eco ? budget_only(f, search, out, buyer) : f(search, out);
  S.search = search; S.buyer = buyer; S.tried = 0; S.nolivre = 0; S.so_eco = 0; S.fixL = 0; S.inteiro = 0; S.motivo = 0;
  for (int l = 1; l <= 3; l++) S.allow[l] = (c->fonte ? c->w[l - 1] : PESO[c->grp][c->div][l - 1]) != 0;
  if (*(int32_t*)(s + 0x6d4) != 0) S.allow[3] = 0;
  ST.searches++;
  uint64_t ret = 0;
  int pass, comprou = 0;
  for (pass = 0; pass < 6; pass++) {
    if (pass == 1) ST.passes2++; else if (pass >= 2) ST.passes3++;
    size_t n0 = count_out((uint8_t*)out);
    S.chosen = 0;
    ret = f(search, out);
    if (count_out((uint8_t*)out) != n0) { comprou = 1; break; }
    if (!S.chosen) break;
    if (S.soliv) { S.nolivre = 1; S.fixL = S.chosen; S.motivo = 1; continue; }
    if (S.pais) { S.inteiro = 1; S.fixL = S.chosen; S.motivo = 2; ST.recuo++; continue; }
    S.tried |= (uint8_t)(1 << S.chosen); S.fixL = 0; S.inteiro = 1; S.motivo = 3;
    if (!(S.nonempty & ~S.tried & 0xe)) break;
  }
  if (comprou || S.nonempty) log_compra(src, pass > 5 ? 5 : pass, comprou);
  S.search = 0;
  return ret;
}

static const uint8_t LINHA[13] = { 0, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3 };
static const uint16_t FRL[5][4] = { { 0, 365, 351, 283 }, { 0, 370, 336, 294 }, { 0, 343, 337, 320 }, { 0, 353, 357, 290 },
                                    { 0, 381, 382, 238 } };
static const uint16_t FRP[13] = { 1000, 563, 215, 222, 248, 485, 46, 50, 171, 250, 206, 36, 508 };
#define GK_MAX  4
#define POS_MAX 5
static int g_pos = 1;

#define CAROUT 9

static struct { int pos_duro, linha_dura, upg, pen, exc, opo, opo_dia, p1_dia; } PW = { 8, 45, 3, 10, 4, 1, 600, 120 };
static int g_m2_ativo;
#define CAR2 10
static int carencia(const uint8_t* c, int niv, int* out);

__declspec(dllexport) int fl26_mercado_carencia(const uint8_t* c, int niv, int* out)
{
  int o[CAR2], r = carencia(c, niv, o);
  o[3] |= o[9];
  memcpy(out, o, CAROUT * sizeof *out);
  return r;
}
__declspec(dllexport) int fl26_mercado_carencia2(const uint8_t* c, int niv, int* out) { return carencia(c, niv, out); }
static int carencia(const uint8_t* c, int niv, int* out)
{
  int n = 0, L[4] = { 0 }, t[4], d[4], mx = -1000;
  for (int p = 0; p < 13; p++) { n += c[p]; L[LINHA[p]] += c[p]; }
  if (niv < 0 || niv > 4) niv = 0;
  int N = n + 1, tg = N >= 21 ? 3 : 2, sf = FRL[niv][1] + FRL[niv][2] + FRL[niv][3];
  t[0] = 10 * tg;
  for (int l = 1; l < 4; l++) t[l] = (10 * (N - tg) * FRL[niv][l] + sf / 2) / sf;
  for (int l = 0; l < 4; l++) { d[l] = t[l] - 10 * L[l]; out[4 + l] = d[l]; if (l && d[l] > mx) mx = d[l]; }

  if (c[0] >= 2 && d[0] > 0) { d[0] = 0; out[4] = 0; }
  int veto = c[0] >= GK_MAX;
  for (int p = 1; p < 13; p++) if (c[p] >= POS_MAX || (d[LINHA[p]] <= -5 && (mx >= 10 || d[0] >= 10))) veto |= 1 << p;
  int duro = c[0] >= GK_MAX;
  for (int p = 1; p < 13; p++) if (c[p] >= PW.pos_duro || d[LINHA[p]] <= -PW.linha_dura) duro |= 1 << p;
  veto |= duro;
  int ln = d[0] >= 10 ? 0 : -1, ps = 13, dd = 0;
  if (ln < 0) for (int l = 1; l < 4; l++) if (d[l] >= 10 && (ln < 0 || d[l] > d[ln])) ln = l;
  if (!ln) { ps = 0; dd = d[0]; }
  else if (ln > 0) {
    int best = -100000;
    for (int p = 1; p < 13; p++)
      if (LINHA[p] == ln && !(veto >> p & 1)) { int dp = FRP[p] * t[ln] / 1000 - 10 * c[p]; if (dp > best) { best = dp; ps = p; } }
    if (ps == 13) ln = -1; else dd = d[ln];
  }
  if (ln < 0 && (!c[2] || !c[3])) { ln = 1; ps = !c[2] ? 2 : 3; dd = 10; veto &= ~(1 << ps); duro &= ~(1 << ps); }
  out[0] = ln; out[1] = ps; out[2] = dd; out[3] = duro; out[8] = n; out[9] = veto & ~duro;
  return ln >= 0;
}

static int g_n2_suave, g_n2_up;
static int nota_pos2(const uint8_t* c, int niv, int pos, int ovr, const uint8_t* bp)
{
  int o[CAR2];
  g_n2_suave = g_n2_up = 0;
  carencia(c, niv, o);
  if (pos < 0 || pos > 12) return 0;
  if (o[3] >> pos & 1) return -0x7fffffff;
  int v = o[4 + LINHA[pos]], g = PW.upg && bp && c[pos] ? ovr - bp[pos] : -100;
  v = v > 30 ? 30 : v < -30 ? -30 : v;
  if (o[9] >> pos & 1) { if (g < PW.upg || !PW.upg) return -0x7fffffff; v -= PW.pen; g_n2_suave = 1; }
  if (g > 0) { v += g > 10 ? 10 : g; g_n2_up = 1; }
  return v + (pos == o[1] ? 10 : 0);
}
static int nota_pos(const uint8_t* c, int niv, int pos) { return nota_pos2(c, niv, pos, 0, 0); }
__declspec(dllexport) int fl26_mercado_p8_nota(const uint8_t* c, int niv, int pos) { return nota_pos(c, niv, pos); }
__declspec(dllexport) int fl26_mercado_p8_nota2(const uint8_t* c, int niv, int pos, int ovr, const uint8_t* bp) { return nota_pos2(c, niv, pos, ovr, bp); }

#define F_OVR_POS 0x15130f0
#define T_FAIXA   0x27f5a68
#define F_OVR_BODY 0x14e2120
static const unsigned char SIG_OVR[5] = { @LOCAL_22095600_5@ }, SIG_OVR_BODY[8] = { @LOCAL_21894944_8@ };
typedef uint8_t (*ovr_t)(void*, int*, int);
enum { L_NENHUMA, L_VAGA, L_GOLEIRO, L_FRACO, L_SUCESSOR, L_LINHA };
static const char* LACUNA[6] = { "nenhuma", "vaga-xi", "sem-goleiro", "titular-fraco", "sucessor", "linha-carente" };
static const char* POS[14] = { "GK","CB","LB","RB","DMF","CMF","LMF","RMF","AMF","LWF","RWF","SS","CF","-" };
#define P3J 64
static int g_p3;
static char g_p3path[MAX_PATH];
static FILE* g_p3f;
static long long g_p3size;

#define P3OUT 22
static struct { uint32_t h; int dia, m, cls; int o[P3OUT], car[CAR2]; uint8_t top[13]; } P3 = { 0xffffffffu, -1 };
#define P3_BONUS 1000
static struct { uint64_t clubes, buscas, alvo, recuo, compl, lac[6], fecha, veto, opo, semopo, escal; double us; } ST3;

static void hungaro(int n, int m, int a[12][P3J + 1], int* p)
{
  int u[12] = { 0 }, v[P3J + 1] = { 0 }, way[P3J + 1], minv[P3J + 1];
  uint8_t used[P3J + 1];
  for (int j = 0; j <= m; j++) p[j] = 0;
  for (int i = 1; i <= n; i++) {
    p[0] = i; int j0 = 0;
    for (int j = 0; j <= m; j++) { minv[j] = 1 << 30; used[j] = 0; }
    do {
      used[j0] = 1; int i0 = p[j0], delta = 1 << 30, j1 = 0;
      for (int j = 1; j <= m; j++)
        if (!used[j]) {
          int cur = a[i0][j] - u[i0] - v[j];
          if (cur < minv[j]) { minv[j] = cur; way[j] = j0; }
          if (minv[j] < delta) { delta = minv[j]; j1 = j; }
        }
      for (int j = 0; j <= m; j++)
        if (used[j]) { u[p[j]] += delta; v[j] -= delta; } else minv[j] -= delta;
      j0 = j1;
    } while (p[j0]);
    do { int j1 = way[j0]; p[j0] = p[j1]; j0 = j1; } while (j0);
  }
}

static int p3_avaliar(int m, const uint8_t* r, const uint8_t* idade, const uint8_t* reg, const uint8_t* form, int lo, int niv,
                      int* out, int* car);
__declspec(dllexport) int fl26_mercado_p3_avaliar(int m, const uint8_t* r, const uint8_t* idade, const uint8_t* reg,
                                                  const uint8_t* form, int lo, int* out)
{
  return p3_avaliar(m, r, idade, reg, form, lo, -1, out, 0);
}
__declspec(dllexport) int fl26_mercado_p3_avaliar2(int m, const uint8_t* r, const uint8_t* idade, const uint8_t* reg,
                                                   const uint8_t* form, int lo, int niv, int* out, int* car)
{
  int c2[CAR2], g = p3_avaliar(m, r, idade, reg, form, lo, niv, out, c2);
  c2[3] |= c2[9];
  if (car) memcpy(car, c2, CAROUT * sizeof *car);
  return g;
}
static int p3_avaliar(int m, const uint8_t* r, const uint8_t* idade, const uint8_t* reg, const uint8_t* form, int lo, int niv,
                      int* out, int* car)
{
  int sp[11], k = 0, a[12][P3J + 1], p[P3J + 1], tit[P3J] = { 0 }, as[11];
  memset(out, 0, P3OUT * sizeof *out); out[1] = 13;
  if (m > P3J) m = P3J;
  uint8_t cnt[13] = { 0 }; int cr[CAR2];
  for (int j = 0; j < m; j++) cnt[reg[j] > 12 ? 12 : reg[j]]++;
  carencia(cnt, niv, cr);
  if (niv < 0) { cr[0] = -1; cr[3] = 0; cr[9] = 0; }
  if (car) memcpy(car, cr, sizeof cr);
  for (int q = 0; q < 13; q++) for (int c = 0; c < form[q] && k < 11; c++) sp[k++] = q;
  out[10] = k;
  if (!k) return 0;
  int M = m > k ? m : k;
  for (int i = 0; i < k; i++) for (int j = 0; j < M; j++) a[i + 1][j + 1] = 200 - (j < m ? r[j * 13 + sp[i]] : 0);
  hungaro(k, M, a, p);
  int soma = 0, vaga = -1;
  for (int i = 0; i < k; i++) as[i] = -1;
  for (int j = 1; j <= M; j++) if (p[j]) as[p[j] - 1] = j - 1 < m ? j - 1 : -1;
  for (int i = 0; i < k; i++) {
    out[11 + i] = as[i];
    if (as[i] < 0) { if (vaga < 0) vaga = i; continue; }
    tit[as[i]] = 1; soma += r[as[i] * 13 + sp[i]];
  }
  int nt = 0;
  for (int i = 0; i < k; i++) nt += as[i] >= 0;
  int media = nt ? soma / nt : 0;
  out[5] = media;

  int gk_res = 0;
  for (int j = 0; j < m; j++) {
    if (tit[j]) continue;
    if (reg[j] == 0) gk_res = 1;
    int dist = 1 << 30;
    for (int i = 0; i < k; i++) if (as[i] >= 0) { int d = r[as[i] * 13 + sp[i]] - r[j * 13 + sp[i]]; if (d < dist) dist = d; }
    if (dist <= 5) out[6]++; else if (idade[j] <= 21 && dist <= 12) out[7]++; else out[8]++;
  }
  int best = 0, lac = 0, pos = 13, ovr = 0, age = 0, def = 0;
#define GAP(sc, l, i, d) do { if ((sc) > best) { best = (sc); lac = (l); pos = sp[i]; ovr = as[i] >= 0 ? r[as[i] * 13 + sp[i]] : 0; \
                              age = as[i] >= 0 ? idade[as[i]] : 0; def = (d); } } while (0)
  if (vaga >= 0) GAP(1000, L_VAGA, vaga, 0);
  for (int i = 0; i < k; i++) {
    if (as[i] < 0) continue;
    int rt = r[as[i] * 13 + sp[i]], at = idade[as[i]];
    if (sp[i] == 0 && !gk_res) GAP(300, L_GOLEIRO, i, 0);

    int vet = (cr[3] | (PW.upg ? 0 : cr[9])) >> sp[i] & 1, pen = cr[9] >> sp[i] & 1 ? 15 : 0;
    int d = lo - rt > media - 6 - rt ? lo - rt : media - 6 - rt;
    if (d > 0 && !vet) GAP(50 + 5 * d - pen, L_FRACO, i, d);
    if (at >= 31) {
      int suc = 0;
      for (int j = 0; j < m && !suc; j++) suc = !tit[j] && idade[j] <= 28 && r[j * 13 + sp[i]] >= rt - 6;
      if (suc) out[9]++; else if (!vet) GAP(30 + 5 * (at - 31) - pen, L_SUCESSOR, i, 0);
    }
  }
#undef GAP
  if (cr[0] >= 0) {
    int sc = cr[0] == 0 ? 54 : 40 + (cr[2] / 10 > 14 ? 14 : cr[2] / 10);
    if (sc > best) { best = sc; lac = L_LINHA; pos = cr[1]; ovr = 0; age = 0; def = cr[2] / 10; }
  }
  out[0] = lac; out[1] = pos; out[2] = ovr; out[3] = age; out[4] = def;
  return lac;
}

static void p3_ficha(uint8_t* ficha)
{
  static uint8_t r[P3J * 13], idade[P3J], reg[P3J];
  uint8_t* b = *(uint8_t**)(ficha + 8), *form = ficha + 0x188;
  int m = (int)((*(uint8_t**)(ficha + 0x10) - b) >> 5), cls = ficha[4] > 9 ? 9 : ficha[4];
  if (m > P3J) m = P3J;
  void* blk = block();
  memset(r, 0, sizeof r);
  for (int j = 0; j < m; j++) {
    uint8_t* e = b + 0x20 * j;
    idade[j] = e[0x18]; reg[j] = e[0x10];
    uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)e);
    for (int q = 0; rec && q < 13; q++)
      if (form[q]) { int pos = q; r[j * 13 + q] = ((ovr_t)(uintptr_t)(B + F_OVR_POS))(rec, &pos, 2); }
  }
  P3.m = m; P3.cls = cls;
  memset(P3.top, 0, 13);
  for (int j = 0; j < m; j++) for (int q = 0; q < 13; q++) if (form[q] && r[j * 13 + q] > P3.top[q]) P3.top[q] = r[j * 13 + q];
  p3_avaliar(m, r, idade, reg, form, *(uint8_t*)(uintptr_t)(B + T_FAIXA + 2 * cls), g_pos ? context(P3.h)->niv : -1, P3.o, P3.car);
}

static FILE* abrir_tsv(FILE** f, char* path, long long* size, const char* cab)
{
  if (*f || !path[0]) return *f;
  *f = fopen(path, "ab");
  if (!*f) { path[0] = 0; return 0; }
  setvbuf(*f, 0, _IOFBF, 1 << 16);
  fseek(*f, 0, SEEK_END); *size = ftell(*f);
  if (!*size) *size += fprintf(*f, "%s", cab);
  return *f;
}

static void log_p3(uint32_t buyer, int src, int vagas, const char* res)
{
  if (!abrir_tsv(&g_p3f, g_p3path, &g_p3size, "data\tcomprador\tclasse\tfonte\tvagas\telenco\txi_media\tlacuna\tposicao\t"
                 "tit_ovr\ttit_idade\tdeficit\trotacao\tpromessas\temergencia\tsucessores\tresultado\n") || g_p3size > LOG_TETO) return;
  static int dia = -1;
  int y, d; hoje(&y, &d);
  if (d != dia) { if (dia >= 0) fflush(g_p3f); dia = d; }
  const int* o = P3.o;
  int n = fprintf(g_p3f, "%d-%03d\t%u\t%d\t%d\t%d\t%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n", y, d + 1, buyer >> 14,
                  P3.cls, src, vagas, P3.m, o[5], LACUNA[o[0]], POS[o[1]], o[2], o[3], o[4], o[6], o[7],
                  o[8], o[9], res);
  if (n > 0) g_p3size += n;
}

static size_t any_count(void* out)
{
  uint8_t** q = (uint8_t**)((uint8_t*)out + 0x178);
  return (size_t)(q[1] - q[0]) >> 4;
}

#define P3_FECHA 24
static int veta(uint8_t* s)
{
  int v = (P3.car[3] | P3.car[9]) & 0x1fff, h = PW.upg ? P3.car[3] & 0x1fff : v;
  if (!v) return 0;
  ST3.veto++;
  if (h == 0x1fff) return 2;
  for (int i = 0; i < 13; i++) {
    if (!(v >> i & 1)) continue;
    if (h >> i & 1 || !P3.top[i]) { s[0x6a8 + 2 * i] = 0x7f; s[0x6a9 + 2 * i] = 0x80; continue; }

    int lo = P3.top[i] + PW.upg;
    if (lo > (int8_t)s[0x6a8 + 2 * i]) s[0x6a8 + 2 * i] = (uint8_t)(lo > 127 ? 127 : lo);
  }
  return 1;
}

#define P3_OPO_MAX 30
static int g_opo_dia = -1, g_opo_n;
static uint32_t g_opo_h; static int g_opo_hd = -1;

#define P1_BASE 20
#define NP1 16384
static struct { uint32_t h; int dia; } g_p1[NP1];
static int g_p1_jan = -1, g_p1_d = -1, g_p1_n;
static int p1_admite(uint32_t h, int y, int d)
{
  int jan = d >= 300 ? 2 * (y + 1) : d <= 150 ? 2 * y : 2 * y + 1, hoje_ = y * 512 + d;
  if (jan != g_p1_jan) { memset(g_p1, 0, sizeof g_p1); g_p1_jan = jan; }
  if (hoje_ != g_p1_d) { g_p1_d = hoje_; g_p1_n = 0; }
  uint32_t i = (h * 2654435761u) >> 18;
  for (int k = 0; k < NP1; k++, i = (i + 1) & (NP1 - 1)) {
    if (g_p1[i].h == h) return g_p1[i].dia == hoje_;
    if (!g_p1[i].h) {
      if (g_p1_n >= PW.p1_dia) return 0;
      g_p1[i].h = h; g_p1[i].dia = hoje_; g_p1_n++; return 1;
    }
  }
  return 0;
}
static uint64_t oportunidade(void* search, void* out, uint8_t* s, int* achou)
{
  uint8_t** q = (uint8_t**)((uint8_t*)out + 0x178);
  size_t n0 = any_count(out);
  for (size_t i = 0; i < n0; i++) if (*(int32_t*)(q[0] + 16 * i + 8) >= P3_BONUS) { *achou = 2; return 0; }
  int hi = *(uint8_t*)(uintptr_t)(B + T_FAIXA + 2 * P3.cls + 1);
  for (int i = 0; i < 13; i++) {
    int lo = P3.top[i] + PW.upg;
    if (!P3.top[i] || P3.car[3] >> i & 1 || lo > hi) { s[0x6a8 + 2 * i] = 0x7f; s[0x6a9 + 2 * i] = 0x80; }
    else { s[0x6a8 + 2 * i] = (uint8_t)lo; s[0x6a9 + 2 * i] = (uint8_t)hi; }
  }
  uint64_t ret = busca(search, out);
  *achou = any_count(out) > n0;
  if (*achou) *(int32_t*)(q[0] + 16 * n0 + 8) += P3_BONUS;
  q[1] = q[0] + 16 * (n0 + *achou);
  return ret;
}

uint64_t mercado_search(void* search, void* out)
{
  uint8_t* s = (uint8_t*)search;
  uint32_t buyer = *(uint32_t*)(s + 0x6a0);
  if (selecao(buyer)) { g_sel_busca++; return 0; }
  int vagas = *(int32_t*)((uint8_t*)out + 0x38);
  if (!g_p3 || vagas <= 0) return busca(search, out);
  uint8_t* ficha = *(uint8_t**)((uint8_t*)out - 0x18 + 8);
  if (!ficha || *(uint32_t*)ficha != buyer) return busca(search, out);
  int y, d; hoje(&y, &d);
  if (P3.h != buyer || P3.dia != y * 512 + d) {
    LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0);
    P3.h = buyer; P3.dia = y * 512 + d; p3_ficha(ficha);
    QueryPerformanceCounter(&t1); QueryPerformanceFrequency(&fq);
    ST3.clubes++; ST3.lac[P3.o[0]]++; ST3.us += (double)(t1.QuadPart - t0.QuadPart) * 1e6 / (double)fq.QuadPart;
  }
  ST3.buscas++;
  int src = *(int32_t*)(s + 0x690);
  uint8_t par[26], age = s[0x6c3];
  memcpy(par, s + 0x6a8, sizeof par);
  if (g_pos && PW.p1_dia && P3.m >= P1_BASE && P3.m < P3_OPO_MAX && P3.car[0] != 0 && !p1_admite(buyer, y, d)) {
    ST3.fecha++; ST3.escal++; log_p3(buyer, src, vagas, "p1-escalonado"); return 0;
  }
  if (!P3.o[0]) {

    if (g_pos && P3.m >= P3_FECHA) {
      if (!PW.opo || !PW.upg || P3.m >= P3_OPO_MAX) { ST3.fecha++; log_p3(buyer, src, vagas, "sem-carencia"); return 0; }
      if (g_m2_ativo) { ST3.fecha++; log_p3(buyer, src, vagas, "oportunidade-m2"); return 0; }
      if (g_opo_dia != P3.dia) { g_opo_dia = P3.dia; g_opo_n = 0; }
      if (g_opo_h == buyer && g_opo_hd == P3.dia) { log_p3(buyer, src, vagas, "oportunidade-ja"); return 0; }
      if (g_opo_n >= PW.opo_dia) { ST3.fecha++; log_p3(buyer, src, vagas, "oportunidade-teto"); return 0; }
      int achou = 0;
      uint64_t r0 = oportunidade(search, out, s, &achou);
      memcpy(s + 0x6a8, par, sizeof par);
      g_opo_n++; g_opo_h = buyer; g_opo_hd = P3.dia;
      if (achou == 1) ST3.opo++; else if (!achou) ST3.semopo++;
      log_p3(buyer, src, vagas, achou == 1 ? "oportunidade" : achou ? "oportunidade-ja" : "sem-oportunidade");
      return r0;
    }
    int v = veta(s);
    log_p3(buyer, src, vagas, v ? "nativa-veto" : "nativa");
    uint64_t r0 = v == 2 ? 0 : busca(search, out);
    memcpy(s + 0x6a8, par, sizeof par);
    return r0;
  }
  for (int i = 0; i < 13; i++) if (i != P3.o[1]) { s[0x6a8 + 2 * i] = 0x7f; s[0x6a9 + 2 * i] = 0x80; }
  if (P3.o[0] == L_SUCESSOR && (int8_t)age > 27 && (int8_t)s[0x6c2] <= 27) s[0x6c3] = 27;
  uint8_t** q = (uint8_t**)((uint8_t*)out + 0x178);
  size_t n0 = any_count(out);
  int marcado = 0;
  for (size_t i = 0; i < n0 && !marcado; i++) marcado = *(int32_t*)(q[0] + 16 * i + 8) >= P3_BONUS;
  uint64_t ret = busca(search, out);
  memcpy(s + 0x6a8, par, sizeof par); s[0x6c3] = age;
  size_t n1 = any_count(out);
  int achou = n1 > n0;

  if (achou && !marcado) *(int32_t*)(q[0] + 16 * n0 + 8) += P3_BONUS;
  if (vagas > 1) { n1 = n0 + (achou && !marcado); q[1] = q[0] + 16 * n1; }
  if (achou) ST3.alvo++; else ST3.recuo++;
  const char* res = achou ? "alvo" : n0 ? "vetor-cheio" : "recuo-nativo";
  if (vagas > 1 || !n1) {
    if (achou) { ST3.compl++; res = "alvo+nativa"; }
    int v = veta(s);
    if (v != 2) ret = busca(search, out);
    memcpy(s + 0x6a8, par, sizeof par);
    size_t n2 = any_count(out), w = n1;
    for (size_t i = n1; i < n2; i++) {
      uint64_t key = *(uint64_t*)(q[0] + 16 * i); int dup = 0;
      for (size_t k = n0; k < n1 && !dup; k++) dup = *(uint64_t*)(q[0] + 16 * k) == key;
      if (!dup) { if (w != i) memmove(q[0] + 16 * w, q[0] + 16 * i, 16); w++; }
    }
    q[1] = q[0] + 16 * w;
  }
  log_p3(buyer, src, vagas, res);
  return ret;
}

__declspec(dllexport) int fl26_mercado_p3_stats(uint64_t* out, int cap)
{
  uint64_t v[17] = { ST3.clubes, ST3.buscas, ST3.alvo, ST3.recuo, ST3.lac[0], ST3.lac[1], ST3.lac[2], ST3.lac[3], ST3.lac[4],
                     (uint64_t)ST3.us, ST3.compl, ST3.lac[5], ST3.fecha, ST3.veto, ST3.opo, ST3.semopo, ST3.escal };
  int n = cap < 17 ? cap : 17;
  memcpy(out, v, 8 * n);
  return n;
}

#define S_DIA       0xf2e217
#define F_FILA      0xf28240
#define F_PROPOSTA  0xf29a50
#define F_HOJE      0x15765e0
#define F_JANELA    0x151e340
#define O_INDICE    0x400

#define F_TAXA      0xeec060
#define F_PEMP      0xf2c110
#define T_LIM       0x27ed588
#define TAXA_TETO   0x30d400
static const unsigned char SIG_TAXA[14] = { @LOCAL_15644256_14@ };
typedef int32_t (*taxa_t)(uint64_t, uint32_t, uint32_t, uint8_t, uint8_t);

#define F_OVR_K       0x1513110
#define T_FORCA     0x27f5a80
static const unsigned char SIG_OVR_K[5] = { @LOCAL_22095632_5@ };
typedef uint8_t (*ovrk_t)(uint64_t*, int32_t*, int);
static const unsigned char SIG_DIA[5]   = { @LOCAL_15915031_5@ };
static const unsigned char SIG_FILA[12] = { @LOCAL_2442272_12@ };
static const unsigned char SIG_PROP[16] = { @LOCAL_2464560_16@ };
static const unsigned char SIG_HOJE[9]  = { @LOCAL_1779456_9@ };
static const unsigned char SIG_JAN[14]  = { @LOCAL_22141248_14@ };
typedef void (*prop_t)(void*, void*, int);
typedef uint32_t* (*hoje_t)(uint32_t*);
typedef uint8_t (*janela_t)(uint32_t*);
typedef int (*estado_t)(uint64_t, int32_t*);
double pow(double, double), sqrt(double);

static struct {
  int on;
  double p[5], fl[5][5], verao, dom;
  int min_vend, max_el, alvo, teto_ms, pend_dias, taxa_off;
  uint64_t npaga;
  double kmax;
  uint64_t np8;

  double pp[5], pe[5][3], pw[5][3], pwmax[5], perf_alto, perf_medio, fim_frac[5];
  int pp_on, pe_on, pw_on, fim_on, fim_dias, revenda, memo_mv, pref, crit_el;
  uint64_t n_paga, n_emp, n_fim, n_pref, n_emerg, n_rev, x_paga, x_emp, memo_hit, memo_miss, memo_dif, us_livres;
  uint64_t n_posveto, n_gkexc, us_pos;
  uint64_t n_suave, n_up, n_exc;
} V = { 0, { 0, 0.355, 0.446, 0.544, 0.25 },
        { { 0 }, { 0, 0.671, 0.258, 0.054, 0.017 }, { 0, 0.20, 0.55, 0.20, 0.05 }, { 0, 0.05, 0.25, 0.50, 0.20 },
          { 0, 0.02, 0.08, 0.30, 0.60 } }, 0.65, 0.65, 20, 35, 26, 1500, 0, 0, 0, 1, 0 };
static char g_vpath[MAX_PATH];
static FILE* g_vf;
static long long g_vsize;
static estado_t g_estado;
static int g_vdia = -1, g_vteste;

static uint32_t g_vuser;
static int g_vusig;

#define S_JOGBL1 0xf284b1
#define S_JOGBL2 0xf2cb29
static uint32_t o_jogbl, g_vbl;
static uint32_t usuario_agora(void* blk);

static double g_k[5] = { 1, 1, 1, 1, 1 };

static uint64_t g_kx[5], g_kn0[5];

static double g_ke[5] = { 1, 1, 1, 1, 1 };
static uint64_t g_kxe[5], g_kn0b[5][3];

static volatile uint64_t g_emp_key = ~0ull;
typedef int (*aceita_t)(uint64_t, uint32_t, int, int32_t, int32_t, int32_t*);
typedef int (*livres_t)(uint8_t*);
static aceita_t g_aceita; static livres_t g_livres; static int g_aceita_dia = -1, g_livres_dia = -1, g_aceita_teste, g_livres_teste;
static aceita_t aceita_fn(int dia)
{
  if (!g_aceita && !g_aceita_teste && dia != g_aceita_dia) {
    g_aceita_dia = dia;
    HMODULE h = GetModuleHandleA("fl26jogador.dll");
    g_aceita = h ? (aceita_t)(uintptr_t)GetProcAddress(h, "fl26_jogador_aceita") : 0;
  }
  return g_aceita;
}

#define NMEMO (1 << 17)
static struct memo { uint64_t key; uint32_t gen, clube, fim, flags; int32_t sal, mv; uint8_t idade; } g_memo[NMEMO];
static uint32_t g_mgen = 1; static int g_in_dia;
static int32_t mv_de(uint64_t key, const uint8_t* rec)
{
  mv_t f = (mv_t)(uintptr_t)(B + F_MV);
  if (!V.memo_mv || !g_in_dia || !rec) return f(key);
  struct memo* m = &g_memo[(uint32_t)((key * 0x9e3779b97f4a7c15ull) >> 47)];
  uint32_t cl = *(const uint32_t*)(rec + 0x12c), fim = *(const uint32_t*)(rec + 0x138), fl = *(const uint32_t*)(rec + 0x148);
  int32_t sal = *(const int32_t*)(rec + 0x15c); uint8_t id = rec[0x1c];
  int ok = m->gen == g_mgen && m->key == key && m->clube == cl && m->fim == fim && m->flags == fl && m->sal == sal && m->idade == id;
  if (ok && V.memo_mv == 1) { V.memo_hit++; return m->mv; }
  int32_t v = f(key);
  if (ok) { V.memo_hit++; if (v != m->mv) V.memo_dif++; }
  else V.memo_miss++;
  *m = (struct memo){ key, g_mgen, cl, fim, fl, sal, v, id };
  return v;
}

static struct { uint32_t h; int jan; uint8_t p; } g_perf[16384];
static int g_jan_cur;
static int dia_n(uint32_t d)
{
  int y = (int)(d & 0xffff), m = (int)((d >> 16) & 0xff), dd = (int)(d >> 24);
  if (m < 3) { y--; m += 12; }
  return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + dd;
}

static int g_inicio_ok = -1;
static uint32_t g_inicio_off;
static int inicio_n(void* blk)
{
  if (g_inicio_ok < 0) {
    const uint8_t* a = (const uint8_t*)(uintptr_t)(B + 0x126973a);
    const uint8_t* b = (const uint8_t*)(uintptr_t)(B + 0x1269790);
    const uint8_t* t = (const uint8_t*)(uintptr_t)(B + 0x14b6f72);
    uint32_t da, db, tam = 0;
    memcpy(&da, a + 2, 4); memcpy(&db, b + 2, 4);
    if (t[0] == 0xba) memcpy(&tam, t + 1, 4);
    g_inicio_ok = a[0] == 0xc7 && a[1] == 0x86 && b[0] == 0xc7 && b[1] == 0x86 && da == db && da >= 0x1000 &&
                  (tam ? (uint64_t)da + 4 <= tam : da < 0x20000000u);
    g_inicio_off = g_inicio_ok ? da : 0;
    uint32_t d = g_inicio_ok ? *(uint32_t*)((uint8_t*)blk + g_inicio_off) : 0;
    if (g_inicio_ok)
      logf("fl26mercado: anti-revenda -- inicio da carreira %u-%02u-%02u (bloco +0x%x, lido da instrucao 0x14126973a/0x141269790); "
           "joined ate essa data e dado inicial", d & 0xffff, (d >> 16) & 0xff, d >> 24, g_inicio_off);
    else
      logf("fl26mercado: anti-revenda -- inicio da carreira indisponivel (0x14126973a %02x %02x +0x%x, 0x141269790 %02x %02x +0x%x, "
           "bloco 0x%x): joined conta como chegada", a[0], a[1], da, b[0], b[1], db, tam);
  }
  uint32_t d = g_inicio_ok ? *(uint32_t*)((uint8_t*)blk + g_inicio_off) : 0;
  return d ? dia_n(d) : -0x7fffffff;
}
static int g_kjan, g_kord0;

#define NSLOT 16384
static struct vc { int dia; uint32_t h; uint8_t niv, ok, nrec, pad_; uint16_t pais; int16_t el, sai, entra; int32_t cid, verba, folga, lim, fee; uint8_t fok, fn, fmin, ftop[12]; uint8_t pe[13], pb[13], exok; uint16_t exm; uint8_t xn, lmin[4], trava; uint16_t xs; } g_vc[NSLOT];
static uint16_t g_vord[NSLOT];
static int g_nvo;
static struct { uint64_t dias, sorteadas, propostas, vend_min, sem_comprador, emprestado, teto, us_prop, us_dia, us_max,
                executadas, falhas, expiradas, pendente; } VS;

#define NPEND 32768
#define NPH (1 << 16)
static struct pend { uint64_t key; uint32_t vend, comp; int32_t vcid, ccid; int ord, jan; uint8_t st, niv, tp, pos, ovr; } g_pd[NPEND];
static int g_npd;
static uint32_t g_ph[NPH];

#define NCAND 65536
static struct cand { uint64_t key; uint32_t i; uint16_t b; uint8_t tp; } g_cand[NCAND];

static uint16_t g_crit[4096]; static int g_ncrit;
static uint32_t ph_slot(uint64_t key) { return (uint32_t)((key * 0x9e3779b97f4a7c15ull) >> 48); }
static int pd_find(uint64_t key)
{
  for (uint32_t i = ph_slot(key); g_ph[i]; i = (i + 1) & (NPH - 1)) if (g_pd[g_ph[i] - 1].key == key) return (int)g_ph[i] - 1;
  return -1;
}
static void pd_put(int j)
{
  uint32_t i = ph_slot(g_pd[j].key);
  while (g_ph[i]) i = (i + 1) & (NPH - 1);
  g_ph[i] = (uint32_t)j + 1;
}

static void pd_compact(uint8_t keep)
{
  int n = 0;
  for (int j = 0; j < g_npd; j++) if (g_pd[j].st == keep) g_pd[n++] = g_pd[j];
  g_npd = n; memset(g_ph, 0, sizeof g_ph);
  for (int j = 0; j < n; j++) pd_put(j);
}

static int load_volume(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return 0;
  char ln[200]; int n = 0;
  for (int k = 0; k < 5; k++) V.fim_frac[k] = 1; V.fim_dias = 365; V.perf_alto = 500000; V.perf_medio = 50000; V.crit_el = 19;
  while (fgets(ln, sizeof ln, f)) {
    int a; double x[4];
    if (ln[0] == '#') continue;

    if (sscanf(ln, "p_paga %d %lf", &a, x) == 2 && a >= 1 && a <= 4 && x[0] >= 0 && x[0] < 1) { V.pp[a] = x[0]; V.pp_on = 1; n++; continue; }
    if (sscanf(ln, "p_emp %d %lf %lf %lf", &a, x, x + 1, x + 2) == 4 && a >= 1 && a <= 4) {
      for (int k = 0; k < 3; k++) V.pe[a][k] = x[k] >= 0 && x[k] < 1 ? x[k] : 0;
      V.pe_on = 1; continue;
    }
    if (sscanf(ln, "peso_comprador %d %lf %lf %lf", &a, x, x + 1, x + 2) == 4 && a >= 1 && a <= 4) {
      V.pwmax[a] = 0;
      for (int k = 0; k < 3; k++) { V.pw[a][k] = x[k] > 0 ? x[k] : 0; if (V.pw[a][k] > V.pwmax[a]) V.pwmax[a] = V.pw[a][k]; }
      V.pw_on = 1; continue;
    }
    if (sscanf(ln, "perfil_eur %lf %lf", x, x + 1) == 2 && x[0] > x[1] && x[1] > 0) { V.perf_alto = x[0] / 100; V.perf_medio = x[1] / 100; continue; }
    { int nv;
      if (sscanf(ln, "fim_contrato_paga %d %lf %d", &nv, x, &a) == 3 && nv >= 1 && nv <= 4 && x[0] >= 0 && x[0] <= 1 && a > 0) { V.fim_frac[nv] = x[0]; V.fim_dias = a; V.fim_on = 1; continue; } }
    if (sscanf(ln, "revenda_dias %d", &a) == 1 && a >= 0) { V.revenda = a; continue; }
    if (sscanf(ln, "memo_mv %d", &a) == 1 && a >= 0 && a <= 2) { V.memo_mv = a; continue; }
    if (sscanf(ln, "aceita_prefiltro %d", &a) == 1 && a >= 0) { V.pref = a; continue; }
    if (sscanf(ln, "emergencia_elenco %d", &a) == 1 && a >= 0 && a < 60) { V.crit_el = a; continue; }
    if (sscanf(ln, "p %d %lf", &a, x) == 2 && a >= 1 && a <= 4 && x[0] >= 0 && x[0] < 1) { V.p[a] = x[0]; n++; }
    else if (sscanf(ln, "fluxo %d %lf %lf %lf %lf", &a, x, x + 1, x + 2, x + 3) == 5 && a >= 1 && a <= 4) {
      double s = x[0] + x[1] + x[2] + x[3];
      if (s > 0) for (int k = 0; k < 4; k++) V.fl[a][k + 1] = x[k] / s;
      n++;
    }
    else if (sscanf(ln, "verao %lf", x) == 1 && x[0] >= 0 && x[0] <= 1) V.verao = x[0];
    else if (sscanf(ln, "dom %lf", x) == 1 && x[0] >= 0 && x[0] <= 1) V.dom = x[0];
    else if (sscanf(ln, "min_vendedor %d", &a) == 1 && a >= 11) V.min_vend = a;
    else if (sscanf(ln, "max_elenco %d", &a) == 1 && a > 11 && a < 127) V.max_el = a;
    else if (sscanf(ln, "alvo %d", &a) == 1 && a > 11 && a < 127) V.alvo = a;
    else if (sscanf(ln, "teto_ms %d", &a) == 1 && a > 0) V.teto_ms = a;
    else if (sscanf(ln, "pendente_dias %d", &a) == 1 && a >= 0) V.pend_dias = a;
    else if (sscanf(ln, "limite_nativo %d", &a) == 1) V.taxa_off = !a;
    else if (sscanf(ln, "ajuste_max %lf", x) == 1 && x[0] >= 1 && x[0] <= 10) V.kmax = x[0];
  }
  fclose(f);
  return n;
}

static double urand(void) { return rnd() * (1.0 / 4294967296.0); }

static struct vc* vclube(void* blk, uint32_t h, int32_t cid, int dia)
{
  struct vc* c = &g_vc[h & (NSLOT - 1)];
  if (c->dia == dia && c->h == h) return c;
  memset(c, 0, sizeof *c); c->dia = dia; c->h = h;
  int d = cid >= 0 && cid < MAXC ? g_div[cid] : 0;
  if (!d) return c;
  c->niv = (uint8_t)(d > 4 ? 4 : d); c->pais = g_pais[cid]; c->cid = cid;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, h);
  if (!t) return c;
  c->el = (int16_t)(*(uint16_t*)(t + 0x426) & 0x7f);
  c->ok = h != g_vuser && g_eco(h, &c->verba, &c->folga) ? 1 : 0;
  if (c->ok) g_vord[g_nvo++] = (uint16_t)(h & (NSLOT - 1));
  return c;
}

static int cmp_vo(const void* a, const void* b)
{
  const struct vc *x = &g_vc[*(const uint16_t*)a], *y = &g_vc[*(const uint16_t*)b];
  return x->niv != y->niv ? x->niv - y->niv : x->pais != y->pais ? x->pais - y->pais : (int)(x->h >> 14) - (int)(y->h >> 14);
}

static int faixa(int niv, int pais, int* lo)
{
  int a = 0, b = g_nvo;
  while (a < b) { int m = (a + b) / 2; struct vc* c = &g_vc[g_vord[m]]; if (c->niv < niv || (c->niv == niv && pais && c->pais < pais)) a = m + 1; else b = m; }
  *lo = a;
  int e = a;
  while (e < g_nvo && g_vc[g_vord[e]].niv == niv && (!pais || g_vc[g_vord[e]].pais == pais)) e++;
  return e - a;
}

static int32_t limite(void* blk, struct vc* c)
{
  if (c->lim) return c->lim;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, c->h);
  int32_t b = t ? *(int32_t*)(t + 0x648) : 0;
  c->lim = b ? (int32_t)((float)b * 1.1f) : ((const int32_t*)(uintptr_t)(B + T_LIM))[class_of(blk, c->h)];
  return c->lim ? c->lim : 1;
}

static int paga(void* blk, uint64_t key, struct vc* c, uint32_t vend, int emp)
{
  int32_t fee = c->fee = ((taxa_t)(uintptr_t)(B + F_TAXA))(key, c->h, vend, (uint8_t)emp, 1);
  if (V.taxa_off) return 1;
  return fee <= TAXA_TETO && fee <= limite(blk, c);
}

static int forte(void* blk, struct vc* c, uint64_t key)
{
  if (V.taxa_off) return 1;
  int32_t treze = 13;
  if (!c->fok) {
    c->fok = 1; c->fn = 0; c->fmin = ((const uint8_t*)(uintptr_t)(B + T_FORCA))[class_of(blk, c->h)];
    uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, c->h);
    int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
    for (int i = 0; i < n; i++) {
      uint64_t k = *(uint64_t*)(t + 0x14c + 8 * (size_t)i);
      int o = ((ovrk_t)(uintptr_t)(B + F_OVR_K))(&k, &treze, 2), j = c->fn < 12 ? c->fn++ : 12;
      if (j == 12 && o <= c->ftop[11]) continue;
      if (j == 12) j = 11;
      while (j > 0 && c->ftop[j - 1] < o) { c->ftop[j] = c->ftop[j - 1]; j--; }
      c->ftop[j] = (uint8_t)o;
    }
  }
  uint64_t k = key;
  int o = ((ovrk_t)(uintptr_t)(B + F_OVR_K))(&k, &treze, 2), s = 0, fora = 0;
  for (int i = 0; i < c->fn && i - fora < 11; i++) {
    if (!fora && c->ftop[i] == o) { fora = 1; continue; }
    s += c->ftop[i];
  }
  int m = s / 11;
  m = m >= 99 ? 99 : m < 40 ? 40 : m;
  return m >= c->fmin;
}

static int perfil_fin(void* blk, struct vc* c)
{
  int i = (int)(c->h & 16383);
  if (g_perf[i].h == c->h && g_perf[i].jan == g_jan_cur) return g_perf[i].p;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, c->h);
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0; double s = 0;
  for (int k = 0; k < n; k++) {
    uint64_t key = *(uint64_t*)(t + 0x14c + 8 * (size_t)k);
    s += mv_de(key, ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key));
    t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, c->h);
    if (!t) break;
  }
  g_perf[i].h = c->h; g_perf[i].jan = g_jan_cur; g_perf[i].p = (uint8_t)(s >= V.perf_alto ? 0 : s >= V.perf_medio ? 1 : 2);
  return g_perf[i].p;
}

#define POS_PESO 3
#define GK_EXC 4
static int g_pos_ok, g_vpos;
static int g_cdia;
static const uint8_t* comp_pos(void* blk, uint32_t h, int dia);
static int comp_bp(void* blk, uint32_t h, const uint8_t* p, int pos);
static int pos_de(const uint8_t* r);
static int linha_de(const uint8_t* r);
static int nota_comprador(void* blk, struct vc* c, int pos, int ovr)
{
  const uint8_t* p = comp_pos(blk, c->h, g_cdia);
  if (!p) return 0;
  uint8_t q[13], bp[13] = { 0 };
  for (int i = 0; i < 13; i++) { int x = p[i] + c->pe[i]; q[i] = (uint8_t)(x > 255 ? 255 : x); }
  if (ovr && pos >= 0 && pos < 13) { int b = comp_bp(blk, c->h, p, pos); bp[pos] = (uint8_t)(b > c->pb[pos] ? b : c->pb[pos]); }
  return nota_pos2(q, c->niv, pos, ovr, ovr ? bp : 0);
}

static int ovr_de(uint64_t key)
{
  static uint64_t ck; static int cd = -1, co;
  if (!PW.upg || !g_vpos) return 0;
  if (key == ck && cd == g_cdia) return co;
  int32_t treze = 13; uint64_t k = key;
  co = ((ovrk_t)(uintptr_t)(B + F_OVR_K))(&k, &treze, 2); ck = key; cd = g_cdia;
  return co;
}

static struct vc* comprador(void* blk, struct vc* v, uint64_t key, uint8_t* rec, int tp, int pos)
{
  int32_t sal = rec ? *(int32_t*)(rec + 0x15c) : 0, mv = -1, nd = 4, ovr = pos >= 0 ? ovr_de(key) : 0;

  for (int tent = 0; tent < 3; tent++) {
    if (tent != 1) {
      double u = urand(), acc = 0; nd = 4;
      for (int k = 1; k <= 4; k++) { acc += V.fl[v->niv][k]; if (u < acc) { nd = k; break; } }
    }
    int lo, n = faixa(nd, tent == 0 && urand() < V.dom ? v->pais : 0, &lo);
    struct vc* best = 0; int bd = -0x7fffffff, bsu = 0, bup = 0;
    for (int i = 0, tr = 0; i < 12 && n > 0 && tr < 48; tr++) {
      struct vc* c = &g_vc[g_vord[lo + (int)(rnd() % (uint32_t)n)]];
      if (V.pw_on && tp == 1 && V.pwmax[nd] > 0 && urand() * V.pwmax[nd] >= V.pw[nd][perfil_fin(blk, c)]) continue;
      i++;
      if (c == v || c->el + c->entra >= V.max_el || sal > c->folga) continue;
      if (V.pref && c->nrec >= V.pref) continue;
      int def = V.alvo - (c->el + c->entra - c->sai), su = 0, up = 0;
      if (g_vpos && pos >= 0) {
        int nt = nota_comprador(blk, c, pos, ovr);
        if (nt == -0x7fffffff) { V.n_posveto++; continue; }
        def = 10 * def + POS_PESO * nt; su = g_n2_suave; up = g_n2_up;
      } else def *= 10;
      if (def <= bd) continue;
      if (tp == 1) {
        if (mv < 0) mv = mv_de(key, rec);
        if (mv > c->verba) { V.np8++; continue; }
      }
      if (!paga(blk, key, c, v->h, tp == 2)) { V.npaga++; continue; }
      if (tp == 2 && c->fee > c->verba) { V.np8++; continue; }
      best = c; bd = def; bsu = su; bup = up;
    }
    if (best) { V.n_suave += bsu; V.n_up += bup; return best; }
  }
  return 0;
}

static struct vc* comprador_emp(void* blk, struct vc* v, uint64_t key, uint8_t* rec, int pos)
{
  int32_t sal = rec ? *(int32_t*)(rec + 0x15c) : 0, ovr = pos >= 0 ? ovr_de(key) : 0;
  struct vc* best = 0; int bd = 0;
  for (int i = 0; i < g_ncrit; i++) {
    struct vc* c = &g_vc[g_crit[i]];
    if (c == v || c->pais != v->pais || c->niv < v->niv || sal > c->folga || (V.pref && c->nrec >= V.pref)) continue;
    int def = V.crit_el - (c->el + c->entra - c->sai);
    if (def <= bd) continue;
    if (g_vpos && pos >= 0 && nota_comprador(blk, c, pos, ovr) == -0x7fffffff) { V.n_posveto++; continue; }
    if (!paga(blk, key, c, v->h, 1) || c->fee > c->verba) continue;
    best = c; bd = def;
  }
  if (best) { V.n_emerg++; return best; }
  return comprador(blk, v, key, rec, 2, pos);
}

static void log_volume(const char* fmt, ...)
{
  if (!abrir_tsv(&g_vf, g_vpath, &g_vsize, "data\ttipo\tchave\tvendedor\tcomprador\tniv_de\tniv_para\tmesmo_pais\tus\t"
                 "sorteadas\tpropostas\tvendedor_min\tsem_comprador\temprestado\tteto\tus_dia\t"
                 "executadas\tfalhas\texpiradas\tpendentes\tfora_do_indice\tsem_limite_nativo\tvendedor_forca\tajuste\t"
                 "sem_verba_p8\toverride_648\n") || g_vsize > LOG_TETO) return;
  va_list ap; va_start(ap, fmt);
  int n = vfprintf(g_vf, fmt, ap);
  va_end(ap);
  if (n > 0) g_vsize += n;
}

static int guarda_ok(void* blk, uint64_t key, uint32_t s, uint32_t b, int reg);

static struct { int on, alcance, ja, up, passo, tenta, forca_min, ciclo; } M2 = { 0, 1, 6, 1, 3, 8, 40, 0 };
static struct { uint64_t dias, listados, nlist, vaga, upg, emp, top3, xi, cat[3], semv, semu, us, nb, forca; } M2S;
#define NSUP (1 << 18)
static struct sup { uint64_t key; uint32_t i; int32_t mv; uint16_t slot, pais; uint8_t b, lin, ovr, idade, tipo, rank, fat, usado, fj; } g_sup[NSUP];
static int g_nsup;
static struct { uint16_t p, n; } g_spa[512]; static int g_nspa;
static struct m2w { uint32_t h; int jan; uint8_t ja, up, em, tm; } g_m2w[NSLOT];
static int g_m2kt;
static struct m2w* m2w_de(int slot, uint32_t h, int jan)
{
  struct m2w* w = &g_m2w[slot];
  if (w->h != h || w->jan != jan) { memset(w, 0, sizeof *w); w->h = h; w->jan = jan; }
  return w;
}

static int m2_lista(int rank, int el, int alvo, int idade, int ovr, int forca, int fim_dias, int* fat)
{
  if (rank >= alvo) { *fat = 0; return idade <= 23 ? 2 : 3; }
  if (fim_dias >= 0 && fim_dias <= 240 && rank >= 11) { *fat = 0; return 3; }
  if (idade <= 22 && rank >= 16 && ovr >= forca - 14) { *fat = 30; return 2; }
  if (rank >= 16 && idade >= 24) { *fat = 85; return 1; }

  if (rank >= 11 && rank < 16 && idade <= 25 && (!M2.ciclo || el >= alvo - 2)) { *fat = 30; return 2; }
  *fat = rank == 0 ? 130 : rank < 3 ? 115 : rank < 11 ? 100 : 90;
  return 0;
}

static int m2_aceita(int tipo, int rank, int idade, int ovr, int forca_c, int forca_v)
{
  if (tipo == 2) return forca_c <= forca_v + 2 && (rank >= 16 || ovr >= forca_c - 2);
  if (tipo == 3) return forca_c <= forca_v + 4;
  if (rank < 11 && forca_c < forca_v - 1 && idade < 30) return 0;
  return 1;
}
static int m2_valor(int ovr, int idade, int32_t preco, int32_t verba, int dom)
{
  double r = verba > 0 ? (double)preco / verba : preco > 0 ? 50 : 0;
  return ovr * 10 - (int)(20 * (r > 50 ? 50 : r)) + (dom ? 6 : 0) - (idade > 29 ? 3 * (idade - 29) : 0);
}

static void m2_alcance(int pais, int niv, int perf, uint16_t* w)
{
  const struct perf* p = 0;
  int cf = pais > 0 && pais < 512 ? g_pconf[pais] : 0;
  niv = niv < 1 ? 1 : niv > 4 ? 4 : niv;
  if (M2.alcance && g_perfil && pais > 0 && pais < NP) {
    if (g_P[pais][niv].ok) p = &g_P[pais][niv];
    else if (cf > 0 && cf < 8 && g_Pconf[cf][niv].ok) p = &g_Pconf[cf][niv];
    else if (g_Pglob[niv].ok) p = &g_Pglob[niv];
  }
  if (!p) { w[0] = x10k(V.dom); w[1] = 0; w[2] = (uint16_t)(10000 - w[0]); return; }
  double f = perf == 0 ? 1.5 : perf == 2 ? 0.5 : 1, a = p->w[0], b = p->w[1] * f, c = p->w[2] * f, s = a + b + c;
  if (s <= 0) { w[0] = 10000; w[1] = w[2] = 0; return; }
  w[0] = x10k(a / s); w[1] = x10k(b / s); w[2] = (uint16_t)(w[0] + w[1] >= 10000 ? 0 : 10000 - w[0] - w[1]);
}
__declspec(dllexport) int fl26_mercado_m2_lista(int rank, int el, int alvo, int idade, int ovr, int forca, int fim_dias, int* fat)
{ return m2_lista(rank, el, alvo, idade, ovr, forca, fim_dias, fat); }
__declspec(dllexport) int fl26_mercado_m2_aceita(int tipo, int rank, int idade, int ovr, int forca_c, int forca_v)
{ return m2_aceita(tipo, rank, idade, ovr, forca_c, forca_v); }
__declspec(dllexport) int fl26_mercado_m2_valor(int ovr, int idade, int32_t preco, int32_t verba, int dom) { return m2_valor(ovr, idade, preco, verba, dom); }
__declspec(dllexport) void fl26_mercado_m2_alcance(int pais, int niv, int perf, uint16_t* w) { m2_alcance(pais, niv, perf, w); }

__declspec(dllexport) int fl26_mercado_m2_config(int32_t* out, int cap)
{
  int32_t v[8] = { M2.on, M2.alcance, M2.ja, M2.up, M2.passo, M2.tenta, M2.on ? M2.forca_min : 0, PW.upg };
  int n = cap < 8 ? cap : 8;
  memcpy(out, v, 4 * (size_t)n);
  return n;
}

__declspec(dllexport) int fl26_mercado_m3(void) { return g_m2_ativo && M2.forca_min >= 40 && M2.forca_min < 60 ? M2.forca_min : 0; }
static int load_guarda(const char* path);
static int load_perfil(const char* path);

__declspec(dllexport) int fl26_mercado_m2_carrega(const char* geo, const char* perfil, const char* guarda)
{
  int n = geo ? load_geo(geo) : 0;
  if (perfil) g_perfil = load_perfil(perfil) > 0;
  if (guarda) load_guarda(guarda);
  return n;
}
static int put_bytes(unsigned char* at, const void* b, int len);

static void m3_desfaz(void)
{
  uint8_t* t = (uint8_t*)(uintptr_t)(B + T_FORCA);
  int v = M2.forca_min;
  if (g_m2_ativo && v && t[0] == v && t[1] == v && t[2] == v && put_bytes(t, "<<<", 3))
    logf("fl26mercado: MERC-OFERTA-01 M3 undone -- FORCA_MIN of classes 0-2 back to 60 (the batch is off)");
  g_m2_ativo = 0;
}
__declspec(dllexport) int fl26_mercado_m2_stats(uint64_t* out, int cap)
{
  uint64_t v[16] = { M2S.dias, M2S.listados, M2S.nlist, M2S.vaga, M2S.upg, M2S.emp, M2S.top3, M2S.xi, M2S.cat[0], M2S.cat[1], M2S.cat[2],
                     M2S.semv, M2S.semu, M2S.us, M2S.nb, M2S.forca };
  int n = cap < 16 ? cap : 16;
  memcpy(out, v, 8 * (size_t)n);
  return n;
}

static int cmp_sup(const void* a, const void* b)
{
  const struct sup *x = a, *y = b;
  if (x->pais != y->pais) return x->pais - y->pais;
  if (x->lin != y->lin) return x->lin - y->lin;
  if (x->ovr != y->ovr) return y->ovr - x->ovr;
  return x->key < y->key ? -1 : x->key > y->key;
}

static int sup_lb(int pais, int lin, int hi)
{
  int a = 0, b = g_nsup;
  while (a < b) { int m = (a + b) / 2; struct sup* s = &g_sup[m];
    if (s->pais < pais || (s->pais == pais && (s->lin < lin || (s->lin == lin && s->ovr > hi)))) a = m + 1; else b = m; }
  return a;
}

static int sup_faixa(int pais, int lin, int hi, int* e)
{
  int a = sup_lb(pais, lin, hi);
  int z = a;
  while (z < g_nsup && g_sup[z].pais == pais && g_sup[z].lin == lin) z++;
  *e = z;
  return a;
}
static int forca_de(const struct vc* c) { return c->xn ? c->xs / (c->xn < 11 ? c->xn : 11) : 0; }

static void m2_oferta(void* blk, uint8_t* idx, int chave, int hoje_n, int ini_n)
{
  g_nsup = 0;
  for (int b = 69; b >= 0; b--) {
    uint8_t** v = (uint8_t**)(idx + 0x18 * b);
    for (uint8_t* e = v[0]; e && e < v[1]; e += 0x18) {
      uint32_t h = *(uint32_t*)(e + 8);
      if (h == 0xffffffffu) continue;
      struct vc* c = &g_vc[h & (NSLOT - 1)];
      if (c->dia != chave || c->h != h || !c->ok) continue;
      int rank = c->xn, ovr = 40 + b;
      if (c->xn < 255) c->xn++;
      if (rank < 11) c->xs = (uint16_t)(c->xs + ovr);
      int av = *(uint32_t*)(e + 0x10) != 0, top = rank < 11;
      if (!av && !top) continue;
      uint64_t key = *(uint64_t*)e;
      uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key);
      if (!rec) continue;
      int lin = linha_de(rec);
      if (top) c->lmin[lin] = (uint8_t)ovr;
      if (!av || g_nsup >= NSUP || *(uint32_t*)(rec + 0x12c) != h || (*(uint32_t*)(rec + 0x148) & 0x10000)) continue;
      if (g_vbl && (uint32_t)(key >> 32) == g_vbl) continue;
      if (g_npd && pd_find(key) >= 0) continue;
      uint32_t jn = *(uint32_t*)(rec + 0x168);
      if (V.revenda && jn && dia_n(jn) > ini_n && hoje_n - dia_n(jn) < V.revenda) continue;
      int idade = rec[0x1c] & 0x3f, fat, forca = c->xn > 11 ? c->xs / 11 : ovr, fim = dia_n(*(uint32_t*)(rec + 0x138)) - hoje_n;
      int tipo = m2_lista(rank, c->el, V.alvo, idade, ovr, forca, fim, &fat);
      if (M2.ciclo) {

        if (!tipo && fim >= 0 && fim <= 62 && g_m2kt > 0) { tipo = 3; fat = 0; }
        struct m2w* w = &g_m2w[h & (NSLOT - 1)];
        if (tipo == 2 && w->h == h && w->jan == g_jan_cur && w->tm) { tipo = 0; fat = 100; }
      }
      g_sup[g_nsup++] = (struct sup){ key, (uint32_t)((e - v[0]) / 0x18), -1, (uint16_t)(h & (NSLOT - 1)), c->pais, (uint8_t)b, (uint8_t)lin,
                                      (uint8_t)ovr, (uint8_t)idade, (uint8_t)tipo, (uint8_t)(rank > 255 ? 255 : rank), (uint8_t)fat, 0,
                                      (uint8_t)(M2.ciclo && tipo == 3 && fim >= 0 && fim <= 62 && g_m2kt > 0) };
      if (tipo) M2S.listados++; else M2S.nlist++;
    }
  }
  qsort(g_sup, g_nsup, sizeof g_sup[0], cmp_sup);
  g_nspa = 0;
  for (int i = 0; i < g_nsup; i++) {
    if (!g_nspa || g_spa[g_nspa - 1].p != g_sup[i].pais) { if (g_nspa == 512) break; g_spa[g_nspa].p = g_sup[i].pais; g_spa[g_nspa++].n = 0; }
    if (g_spa[g_nspa - 1].n < 65535) g_spa[g_nspa - 1].n++;
  }
}

static int m2_paises(int pais, int conf, int cat, int lin, int lo, int hi, uint16_t* out, int k)
{
  static uint16_t q[512];
  uint32_t tot = 0;
  for (int i = 0; i < g_nspa; i++) { int p = g_spa[i].p, cf = g_pconf[p]; q[i] = 0;
    if (p == pais || (cat == 1 ? !(cf && cf == conf) : cf && cf == conf)) continue;
    int n = sup_lb(p, lin, lo - 1) - sup_lb(p, lin, hi); q[i] = (uint16_t)(n > 65535 ? 65535 : n); tot += q[i]; }
  int n = 0;
  for (int t = 0; t < 2 * k && n < k && tot; t++) {
    uint32_t u = rnd() % tot;
    for (int i = 0; i < g_nspa; i++) {
      if (u >= q[i]) { u -= q[i]; continue; }
      int p = g_spa[i].p, dup = 0; for (int j = 0; j < n; j++) dup |= out[j] == p;
      if (!dup) out[n++] = (uint16_t)p;
      break;
    }
  }
  return n;
}

static int m2_busca(void* blk, struct vc* d, int lin, int lo, int hi, int modo, int perf, int32_t* preco)
{
  uint16_t w[3], ps[4]; int ord[2] = { 0, 0 }, nord = 1;
  m2_alcance(d->pais, d->niv, perf, w);
  { uint32_t u = rnd() % 10000, acc = 0; int f = 2;
    for (int k = 0; k < 3; k++) { acc += w[k]; if (u < acc) { f = k; break; } }
    ord[0] = f; if (f) ord[nord++] = 0; }
  int fd = forca_de(d), conf = d->pais < 512 ? g_pconf[d->pais] : 0, best = -1, bv = -0x7fffffff, bc = 0; int32_t bp = 0;

  const struct m2w* wd = &g_m2w[d - g_vc];
  int cic = M2.ciclo && modo != 3, sem_emp = cic && wd->h == d->h && wd->jan == g_jan_cur && wd->em;
  for (int oc = 0; oc < nord; oc++) {
    int cat = ord[oc], np = 0;
    if (cat == 0) { ps[0] = d->pais; np = 1; } else np = m2_paises(d->pais, conf, cat, lin, lo, hi, ps, 3);
    for (int k = 0; k < np; k++) {
      int e, i = sup_faixa(ps[k], lin, hi, &e), vistos = 0, lidos = 0;

      for (; i < e && g_sup[i].ovr >= lo && vistos < M2.tenta && lidos < 8 * M2.tenta; i++) {
        struct sup* s = &g_sup[i];
        if (s->usado || (modo && !s->tipo) || (modo == 2 && s->tipo != 2) || (modo == 4 && !s->fj)) continue;
        if (cic && s->tipo == 2 && (sem_emp || (g_m2w[s->slot].h == g_vc[s->slot].h && g_m2w[s->slot].jan == g_jan_cur && g_m2w[s->slot].tm))) continue;
        int emp = s->tipo == 2 || modo == 3;
        struct vc* v = &g_vc[s->slot];
        if (v == d || !v->ok || v->trava || v->el - v->sai <= V.min_vend) continue;
        if (!m2_aceita(s->tipo, s->rank, s->idade, s->ovr, fd, forca_de(v))) continue;
        lidos++;
        uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, s->key);
        if (!rec || *(uint32_t*)(rec + 0x12c) != v->h || (*(uint32_t*)(rec + 0x148) & 0x10000) || *(int32_t*)(rec + 0x15c) > d->folga) continue;
        int32_t pr = 0;
        if (!emp && s->fat) { if (s->mv < 0) s->mv = mv_de(s->key, rec); pr = (int32_t)((int64_t)s->mv * s->fat / 100); if (pr > d->verba) continue; }
        vistos += modo != 3;
        int val = m2_valor(s->ovr, s->idade, pr, d->verba, v->pais == d->pais);
        if (val <= bv) continue;
        int P = pos_de(rec);
        if (nota_comprador(blk, d, P, ovr_de(s->key)) == -0x7fffffff) { V.n_posveto++; continue; }
        if (!forte(blk, v, s->key)) { M2S.forca++; if (s->rank >= 11) v->trava = 1; continue; }
        if (!paga(blk, s->key, d, v->h, emp)) { V.npaga++; continue; }
        if (emp && d->fee > d->verba) { V.np8++; continue; }
        vistos += modo == 3;
        if (!guarda_ok(blk, s->key, v->h, 0, 0)) continue;
        if (V.pref && aceita_fn(g_vdia) && !aceita_fn(g_vdia)(s->key, d->h, 2, 0, 0, 0)) { d->nrec++; V.n_pref++; continue; }
        best = i; bv = val; bp = pr; bc = cat;
        break;
      }
    }
  }
  if (best >= 0) { M2S.cat[bc]++; *preco = bp; if (modo == 3) g_sup[best].tipo = 2; }
  return best;
}

static int m2_dia(void* blk, uint8_t* comp, uint8_t* idx, int chave, int ord, int jan, int y, int mes, int dia,
                  LARGE_INTEGER f0, LARGE_INTEGER t0, double lim, uint64_t* us_p, uint64_t* semc, uint64_t* teto)
{
  static uint16_t ordem[NSLOT];
  int n = 0, pro = 0;
  for (int i = 0; i < g_nvo; i++) if (g_vc[g_vord[i]].ok) ordem[n++] = g_vord[i];
  for (int i = n - 1; i > 0; i--) { int j = (int)(rnd() % (uint32_t)(i + 1)); uint16_t x = ordem[i]; ordem[i] = ordem[j]; ordem[j] = x; }

  for (int i = 1; i < n; i++) { uint16_t x = ordem[i]; int f = forca_de(&g_vc[x]), j = i;
    while (j > 0 && forca_de(&g_vc[ordem[j - 1]]) < f) { ordem[j] = ordem[j - 1]; j--; }
    ordem[j] = x; }
  M2S.dias++;
  for (int oi = 0; oi < n && !*teto; oi++) {
    struct vc* d = &g_vc[ordem[oi]];
    int eff = d->el + d->entra - d->sai;

    if (((d->h * 2654435761u >> 16) + (uint32_t)ord) % (uint32_t)(eff < V.crit_el && M2.passo > 3 ? 3 : M2.passo)) continue;
    int wi = ordem[oi];
    m2w_de(wi, d->h, jan);
    int fd = forca_de(d);
    if (g_m2w[wi].ja >= M2.ja || eff >= V.max_el || eff < 11 || !fd) continue;
    int s = -1, upg = 0, perf = -1; int32_t preco = 0;
    if (eff < V.alvo) {
      const uint8_t* cp = comp_pos(blk, d->h, g_cdia);
      if (cp) {
        uint8_t q[13]; int o[CAR2];
        for (int i = 0; i < 13; i++) { int x = cp[i] + d->pe[i]; q[i] = (uint8_t)(x > 255 ? 255 : x); }
        carencia(q, d->niv, o);
        int lin = o[0];
        if (lin < 0) { lin = 1; for (int l = 2; l < 4; l++) if (o[4 + l] > o[4 + lin]) lin = l; }
        perf = perfil_fin(blk, d);
        int dl = eff < V.crit_el ? 16 : 10;

        if (M2.ciclo >= 2) s = m2_busca(blk, d, lin, fd - dl, fd + 4, 4, perf, &preco);
        if (s < 0 && !(M2.ciclo && g_m2w[wi].em)) s = m2_busca(blk, d, lin, fd - dl, fd + 4, 2, perf, &preco);
        if (s < 0) s = m2_busca(blk, d, lin, fd - dl + 2, fd + 6, 1, perf, &preco);

        if (s < 0 && eff < V.crit_el) {
          int ls[3], nl = 0, l1 = lin;
          for (int l = 1; l < 4; l++) if (l != l1) { int j = nl++; while (j > 0 && o[4 + ls[j - 1]] < o[4 + l]) { ls[j] = ls[j - 1]; j--; } ls[j] = l; }
          for (int t = 0; t < nl && s < 0; t++) {
            lin = ls[t];
            s = m2_busca(blk, d, lin, fd - dl, fd + 4, 2, perf, &preco);
            if (s < 0) s = m2_busca(blk, d, lin, fd - dl + 2, fd + 6, 1, perf, &preco);
          }
          for (int t = -1; t < nl && s < 0; t++) s = m2_busca(blk, d, lin = t < 0 ? l1 : ls[t], 40, fd + 6, 3, perf, &preco);
        }
        if (s < 0) M2S.semv++;
      }
    }
    if (s < 0 && d->verba > 0) {
      if (perf < 0) perf = perfil_fin(blk, d);
      int lin = 0;
      for (int l = 1; l < 4; l++) if (d->lmin[l] && (!lin || d->lmin[l] < d->lmin[lin])) lin = l;
      if (lin && g_m2w[wi].up < M2.up + (d->niv == 1 && perf == 0)) {
        int lo = d->lmin[lin] + (PW.upg ? PW.upg : 3);
        if (M2.ciclo >= 2) s = m2_busca(blk, d, lin, lo, fd + 9, 4, perf, &preco);
        if (s < 0 && !(M2.ciclo && g_m2w[wi].em)) s = m2_busca(blk, d, lin, lo, fd + 9, 2, perf, &preco);
        if (s < 0) s = m2_busca(blk, d, lin, lo, fd + 9, 0, perf, &preco);
        if (s >= 0) upg = 1; else M2S.semu++;
      }
    }
    if (s < 0) { (*semc)++; continue; }
    struct sup* x = &g_sup[s];
    struct vc* c = &g_vc[x->slot];
    uint8_t** v = (uint8_t**)(idx + 0x18 * x->b);
    uint8_t* e = v[0] + 0x18 * (size_t)x->i;
    if (!v[0] || e >= v[1] || *(uint64_t*)e != x->key || !*(uint32_t*)(e + 0x10)) { x->usado = 1; continue; }
    int tp = x->tipo == 2 ? 2 : 1, P = pos_de(((player_t)(uintptr_t)(B + F_PLAYER))(blk, x->key));
    struct { uint64_t key; uint32_t buyer, flag, src; } it = { x->key, d->h, 0, 0 };
    LARGE_INTEGER ta, tb;
    if (tp == 2) g_emp_key = x->key;
    QueryPerformanceCounter(&ta);
    ((prop_t)(uintptr_t)(B + F_PROPOSTA))(comp, &it, 1);
    QueryPerformanceCounter(&tb);
    g_emp_key = ~0ull;
    x->usado = 1;
    if (tp == 2) { V.n_emp++; M2S.emp++; g_m2w[wi].tm++; m2w_de(x->slot, c->h, jan)->em++; } else V.n_paga++;
    if (upg) { M2S.upg++; g_m2w[wi].up++; } else M2S.vaga++;
    M2S.top3 += x->rank < 3 && tp == 1; M2S.xi += x->rank < 11 && tp == 1;
    g_m2w[wi].ja++;
    *(uint32_t*)(e + 0x10) = 0;
    if (g_res && d->fee > 0 && g_res(d->h, d->fee)) { d->verba -= d->fee; d->lim = 0; }
    else if (preco > 0) d->verba -= preco > d->verba ? d->verba : preco;
    c->sai++; d->entra++; pro++;
    int ov = ovr_de(x->key);
    if (P >= 0 && P < 13) { d->pe[P]++; if (ov > d->pb[P]) d->pb[P] = (uint8_t)ov; }
    g_pd[g_npd] = (struct pend){ x->key, c->h, d->h, c->cid, d->cid, ord, jan, 1, c->niv, (uint8_t)tp, (uint8_t)(P < 0 || P > 12 ? 13 : P), (uint8_t)ov };
    pd_put(g_npd++);
    uint64_t us = (uint64_t)((tb.QuadPart - ta.QuadPart) * 1000000 / f0.QuadPart);
    *us_p += us; if (us > VS.us_max) VS.us_max = us;
    log_volume(tp == 2 ? "%d-%02d-%02d\temprestimo\t%llu\t%u\t%u\t%d\t%d\t%d\t%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
                       : "%d-%02d-%02d\toferta\t%llu\t%u\t%u\t%d\t%d\t%d\t%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n", y, mes, dia,
               (unsigned long long)(x->key >> 32), c->h >> 14, d->h >> 14, c->niv, d->niv, c->pais == d->pais, (unsigned long long)us);
    if (g_npd >= NPEND || tb.QuadPart - t0.QuadPart > lim) { *teto = 1; break; }
  }
  return pro;
}
static int volume_dia(uint8_t* comp)
{
  uint32_t dt = 0;
  uint32_t* hj = ((hoje_t)(uintptr_t)(B + F_HOJE))(&dt);
  if (!hj || !((janela_t)(uintptr_t)(B + F_JANELA))(hj)) return 0;
  int y = *hj & 0xffff, mes = (*hj >> 16) & 0xff, dia = (int)(*hj >> 24), chave = y * 400 + mes * 32 + dia;
  if (chave == g_vdia) return 0;
  g_vdia = chave;
  int ord = y * 372 + (mes - 1) * 31 + dia, jan = y * 2 + (mes >= 7);
  g_vpos = g_pos_ok; g_cdia = y * 512 + mes * 32 + dia;
  int hoje_n = dia_n(*hj); g_jan_cur = jan;
  void* blk = block();
  if (!blk || !comp) return 0;
  g_vuser = usuario_agora(blk); g_vbl = 0;
  if (o_jogbl) {
    void* mo = ((void* (*)(void))(uintptr_t)(B + 0x149a470))();
    if (mo && ((int (*)(void*))(uintptr_t)(B + 0x149f4f0))(mo) == 10) {
      g_vbl = (uint32_t)(*(uint64_t*)((uint8_t*)blk + o_jogbl) >> 32);
      if (g_vbl) g_vuser = 0;
    }
  }
  if (!g_eco) {
    HMODULE h = GetModuleHandleA("fl26economia.dll");
    g_eco = h ? (eco_teto_t)(uintptr_t)GetProcAddress(h, "fl26_economia_teto") : 0;
    if (!g_eco) { V.on = 0; logf("fl26mercado: volume batch off -- fl26economia.dll not loaded"); m3_desfaz(); return 0; }
  }
  if (!g_res_tried && !g_vteste) {
    g_res_tried = 1;
    HMODULE h = GetModuleHandleA("fl26economia.dll");
    g_res = h ? (eco_res_t)(uintptr_t)GetProcAddress(h, "fl26_economia_reservar") : 0;
    logf(g_res ? "fl26mercado: fin -- each batch offer reserves its fee in fl26economia (team+0x648 bridge; no budget override)"
               : "fl26mercado: fin -- fl26_economia_reservar ABSENT (fl26economia before ML-FIN-NATIVO): no reservation, no override");
  }
  if (!g_estado && !g_vteste) {
    HMODULE h = GetModuleHandleA("fl26jogador.dll");
    g_estado = h ? (estado_t)(uintptr_t)GetProcAddress(h, "fl26_jogador_estado") : 0;
  }
  LARGE_INTEGER f0, t0, t1, ta, tb; QueryPerformanceFrequency(&f0); QueryPerformanceCounter(&t0);
  int verao = mes >= 7;
  double fat = verao ? V.verao : 1 - V.verao, dias = verao ? 62 : 31, q[5];
#define PP(k) (V.pp_on ? V.pp[k] : V.p[k])
  double qe[5][3] = { { 0 } }, qem[5] = { 0 };
  for (int k = 1; k <= 4; k++) q[k] = 1 - pow(1 - PP(k), fat / dias);
  uint8_t* idx = comp + O_INDICE;
  g_nvo = 0;
  uint64_t exe = 0, fal = 0, expi = 0, np80 = V.np8;

  for (int pass = 0; pass < 2; pass++) {
    if (pass) {
      QueryPerformanceCounter(&ta); ((void (*)(void*))(uintptr_t)(B + F_FILA))(comp); QueryPerformanceCounter(&tb);
      t0.QuadPart += tb.QuadPart - ta.QuadPart;
    }
    for (int b = 0; b < 70; b++) {
      uint8_t** v = (uint8_t**)(idx + 0x18 * b);
      for (uint8_t* e = v[0]; e && e < v[1]; e += 0x18) {
        uint32_t h = *(uint32_t*)(e + 8);
        if (h != 0xffffffffu) vclube(blk, h, *(int32_t*)(e + 0xc), chave);
      }
    }
  }

  uint64_t x_paga0 = V.x_paga, x_emp0 = V.x_emp;
  for (int j = 0; j < g_npd; j++) {
    struct pend* r = &g_pd[j];
    uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, r->key);
    uint32_t cl = rec ? *(uint32_t*)(rec + 0x12c) : 0xffffffffu;
    if (cl == r->comp) { r->st = 2; exe++; if (r->tp == 2) { g_kxe[r->niv]++; V.x_emp++; } else { g_kx[r->niv]++; V.x_paga++; } }
    else if (cl != r->vend) { r->st = 2; fal++; }
    else if (r->jan != jan || (V.pend_dias && ord - r->ord >= V.pend_dias)) { r->st = 3; expi++; }
    else {
      r->st = 1;
      vclube(blk, r->vend, r->vcid, chave)->sai++;
      struct vc* cc = vclube(blk, r->comp, r->ccid, chave);
      cc->entra++; if (r->pos < 13) { cc->pe[r->pos]++; if (r->ovr > cc->pb[r->pos]) cc->pb[r->pos] = r->ovr; }
    }
  }
  pd_compact(1);
  if (jan != g_kjan) { g_kjan = jan; g_kord0 = ord; memset(g_kx, 0, sizeof g_kx); memset(g_kn0, 0, sizeof g_kn0);
                       memset(g_kxe, 0, sizeof g_kxe); memset(g_kn0b, 0, sizeof g_kn0b); }
  int kt = ord - g_kord0;
  for (int k = 1; k <= 4; k++) {
    if (kt >= 2 && g_kx[k] >= 30) {
      double a = g_k[k] * sqrt(g_kn0[k] * (1 - pow(1 - PP(k), fat * kt / dias)) / g_kx[k]);
      g_k[k] = a < 1 ? 1 : a > V.kmax ? V.kmax : a;
    }
    q[k] *= g_k[k];
    if (!V.pe_on) continue;
    if (kt >= 2 && g_kxe[k] >= 30) {
      double alvo = 0;
      for (int b = 0; b < 3; b++) alvo += g_kn0b[k][b] * (1 - pow(1 - V.pe[k][b], fat * kt / dias));
      double a = g_ke[k] * sqrt(alvo / g_kxe[k]);
      g_ke[k] = a < 1 ? 1 : a > V.kmax ? V.kmax : a;
    }
    for (int b = 0; b < 3; b++) { qe[k][b] = (1 - pow(1 - V.pe[k][b], fat / dias)) * g_ke[k]; if (qe[k][b] > qem[k]) qem[k] = qe[k][b]; }
  }
  qsort(g_vord, g_nvo, sizeof g_vord[0], cmp_vo);
  g_ncrit = 0;
  if (V.pe_on && V.crit_el)
    for (int i = 0; i < g_nvo && g_ncrit < 4096; i++) { struct vc* c = &g_vc[g_vord[i]]; if (c->el + c->entra - c->sai < V.crit_el) g_crit[g_ncrit++] = g_vord[i]; }
  uint64_t n_paga0 = V.n_paga, n_emp0 = V.n_emp, n_fim0 = V.n_fim, n_pref0 = V.n_pref, n_emerg0 = V.n_emerg, n_rev0 = V.n_rev, n_suave0 = V.n_suave, n_up0 = V.n_up, n_exc0 = V.n_exc;
  uint64_t sor = 0, pro = 0, vmin = 0, semc = 0, emp = 0, teto = 0, us_p = 0, fora = 0, fraco = 0, npaga0 = V.npaga;
  double lim = V.teto_ms * (double)f0.QuadPart / 1000.0;
  int ini_n = V.revenda ? inicio_n(blk) : 0;

  int nc = 0, m2 = M2.on && g_vpos;
  struct { uint64_t l, n, va, up, em, t3, xi, c0, c1, c2, sv, su; } m0 = { M2S.listados, M2S.nlist, M2S.vaga, M2S.upg, M2S.emp, M2S.top3, M2S.xi,
                                                                       M2S.cat[0], M2S.cat[1], M2S.cat[2], M2S.semv, M2S.semu };
  if (m2) {
    LARGE_INTEGER ma, mz; QueryPerformanceCounter(&ma);
    g_m2kt = kt;
    m2_oferta(blk, idx, chave, hoje_n, ini_n);
    QueryPerformanceCounter(&mz); M2S.nb += g_nsup; M2S.us += (uint64_t)((mz.QuadPart - ma.QuadPart) * 1000000 / f0.QuadPart);
    pro = (uint64_t)m2_dia(blk, comp, idx, chave, ord, jan, y, mes, dia, f0, t0, lim, &us_p, &semc, &teto);
  }
  if (!m2) {
  for (int b = 0; b < 70; b++) {
    uint8_t** v = (uint8_t**)(idx + 0x18 * b);
    for (uint8_t* e = v[0]; e && e < v[1]; e += 0x18) {
      uint32_t h = *(uint32_t*)(e + 8);
      if (h == 0xffffffffu || !*(uint32_t*)(e + 0x10)) continue;
      struct vc* c = &g_vc[h & (NSLOT - 1)];
      if (c->dia != chave || c->h != h || !c->ok) continue;
      if (!kt) {
        uint8_t* r0 = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)e);
        g_kn0[c->niv] += r0 && !(*(uint32_t*)(r0 + 0x148) & 0x10000);
        if (V.pe_on && r0 && !(*(uint32_t*)(r0 + 0x148) & 0x10000)) { int a = r0[0x1c] & 0x3f; g_kn0b[c->niv][a <= 21 ? 0 : a <= 27 ? 1 : 2]++; }
      }
      double u = urand();
      uint8_t tp = u < q[c->niv] * 1.5;
      if (!tp && V.pe_on && u < (q[c->niv] + qem[c->niv]) * 1.5) {
        uint8_t* r1 = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)e);
        int a = r1 ? r1[0x1c] & 0x3f : 25;
        if (u < (q[c->niv] + qe[c->niv][a <= 21 ? 0 : a <= 27 ? 1 : 2]) * 1.5) tp = 2;
      }
      if (!tp && g_vpos && PW.upg && u < q[c->niv] * 1.5 * PW.exc) {

        const uint8_t* cp = c->exok != 2 ? comp_pos(blk, h, g_cdia) : 0;
        if (!c->exok) {
          int o[CAR2], ex = 0;
          if (cp) { carencia(cp, c->niv, o); ex = cp[0] > GK_MAX; for (int p = 1; p < 13; p++) ex |= (cp[p] > POS_MAX || o[4 + LINHA[p]] <= -15) << p; }
          c->exm = (uint16_t)ex; c->exok = ex ? 1 : 2;
        }
        uint8_t* r1 = cp && c->exok == 1 ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)e) : 0;
        int P0 = r1 ? pos_de(r1) : 0;
        if (r1 && (c->exm >> P0 & 1) && ovr_de(*(uint64_t*)e) < comp_bp(blk, h, cp, P0) - 3) { tp = 1; V.n_exc++; }
      }
      if (!tp && g_vpos && !PW.upg && (*(uint32_t*)(e + 0x14) & 1) && u < q[c->niv] * 1.5 * GK_EXC) {

        const uint8_t* cp = comp_pos(blk, h, g_cdia);
        uint8_t* r1 = cp && cp[0] > GK_MAX ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)e) : 0;
        if (r1 && pos_de(r1) == 0) { tp = 1; V.n_gkexc++; }
      }
      if (!tp) continue;
      uint64_t key = *(uint64_t*)e;
      if (g_vbl && (uint32_t)(key >> 32) == g_vbl) continue;
      if (g_npd && pd_find(key) >= 0) continue;
      if (g_estado) { int32_t st[7]; if (g_estado(key, st) && urand() * 1.5 >= 0.5 + (100 - st[3]) / 100.0) continue; }
      else if (urand() >= 1 / 1.5) continue;
      if (nc < NCAND) { g_cand[nc].key = key; g_cand[nc].b = (uint16_t)b; g_cand[nc].tp = tp; g_cand[nc++].i = (uint32_t)((e - v[0]) / 0x18); }
    }
  }
  for (int i = nc - 1; i > 0; i--) { int j = (int)(rnd() % (uint32_t)(i + 1)); struct cand x = g_cand[i]; g_cand[i] = g_cand[j]; g_cand[j] = x; }
  for (int i = 0; i < nc && !teto; i++) {
    {
      uint8_t** v = (uint8_t**)(idx + 0x18 * g_cand[i].b);
      uint8_t* e = v[0] + 0x18 * (size_t)g_cand[i].i;
      if (!v[0] || e >= v[1] || *(uint64_t*)e != g_cand[i].key || !*(uint32_t*)(e + 0x10)) continue;
      uint64_t key = g_cand[i].key;
      uint32_t h = *(uint32_t*)(e + 8);
      struct vc* c = &g_vc[h & (NSLOT - 1)];
      if (c->dia != chave || c->h != h || !c->ok) continue;
      sor++;
      uint8_t* rec = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key);
      if (!rec || *(uint32_t*)(rec + 0x12c) != h) { fora++; continue; }
      if (*(uint32_t*)(rec + 0x148) & 0x10000) { emp++; continue; }
      int tp = g_cand[i].tp, P = g_vpos ? pos_de(rec) : -1;
      if (V.revenda && *(uint32_t*)(rec + 0x168) && dia_n(*(uint32_t*)(rec + 0x168)) > ini_n && hoje_n - dia_n(*(uint32_t*)(rec + 0x168)) < V.revenda) { V.n_rev++; continue; }
      if (tp == 1 && V.fim_on && V.fim_frac[c->niv] < 1 && dia_n(*(uint32_t*)(rec + 0x138)) - hoje_n <= V.fim_dias && urand() >= V.fim_frac[c->niv]) { V.n_fim++; continue; }
      if (c->el - c->sai <= V.min_vend) { vmin++; continue; }
      if (!forte(blk, c, key)) { fraco++; continue; }
      if (!guarda_ok(blk, key, h, 0, 0)) { vmin++; continue; }
      if (g_npd >= NPEND) { teto = 1; break; }
      struct vc* d = tp == 2 ? comprador_emp(blk, c, key, rec, P) : comprador(blk, c, key, rec, 1, P);
      if (!d) { semc++; continue; }
      if (V.pref && aceita_fn(chave) && !aceita_fn(chave)(key, d->h, 2, 0, 0, 0)) { d->nrec++; V.n_pref++; continue; }
      struct { uint64_t key; uint32_t buyer, flag, src; } it = { key, d->h, 0, 0 };
      if (tp == 2) g_emp_key = key;
      QueryPerformanceCounter(&ta);
      ((prop_t)(uintptr_t)(B + F_PROPOSTA))(comp, &it, 1);
      QueryPerformanceCounter(&tb);
      g_emp_key = ~0ull;
      if (tp == 2) V.n_emp++; else V.n_paga++;
      *(uint32_t*)(e + 0x10) = 0;
      if (g_res && d->fee > 0 && g_res(d->h, d->fee)) { d->verba -= d->fee; d->lim = 0; }
      c->sai++; d->entra++; pro++;
      int ov = P >= 0 ? ovr_de(key) : 0;
      if (P >= 0) { d->pe[P]++; if (ov > d->pb[P]) d->pb[P] = (uint8_t)ov; }
      g_pd[g_npd] = (struct pend){ key, h, d->h, c->cid, d->cid, ord, jan, 1, c->niv, (uint8_t)tp, (uint8_t)(P < 0 ? 13 : P), (uint8_t)ov }; pd_put(g_npd++);
      uint64_t us = (uint64_t)((tb.QuadPart - ta.QuadPart) * 1000000 / f0.QuadPart);
      us_p += us; if (us > VS.us_max) VS.us_max = us;
      log_volume(tp == 2 ? "%d-%02d-%02d\temprestimo\t%llu\t%u\t%u\t%d\t%d\t%d\t%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n"
                         : "%d-%02d-%02d\toferta\t%llu\t%u\t%u\t%d\t%d\t%d\t%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n", y, mes, dia,
                 (unsigned long long)(key >> 32), h >> 14, d->h >> 14, c->niv, d->niv, c->pais == d->pais, (unsigned long long)us);
      if (tb.QuadPart - t0.QuadPart > lim) { teto = 1; break; }
    }
  }
  }
  QueryPerformanceCounter(&t1);
  uint64_t usd = (uint64_t)((t1.QuadPart - t0.QuadPart) * 1000000 / f0.QuadPart);
  VS.dias++; VS.sorteadas += sor; VS.propostas += pro; VS.vend_min += vmin; VS.sem_comprador += semc; VS.emprestado += emp;
  VS.teto += teto; VS.us_prop += us_p; VS.us_dia += usd;
  VS.executadas += exe; VS.falhas += fal; VS.expiradas += expi; VS.pendente = (uint64_t)g_npd;
  log_volume("%d-%02d-%02d\tdia\t\t\t\t\t\t\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%d\t%llu\t%llu\t%llu\t%.2f/%.2f/%.2f/%.2f\t%llu\t%d\n", y, mes, dia,
             (unsigned long long)(pro ? us_p / pro : 0), (unsigned long long)sor, (unsigned long long)pro,
             (unsigned long long)vmin, (unsigned long long)semc, (unsigned long long)emp, (unsigned long long)teto,
             (unsigned long long)usd, (unsigned long long)exe, (unsigned long long)fal, (unsigned long long)expi, g_npd, (unsigned long long)fora, (unsigned long long)(V.npaga - npaga0), (unsigned long long)fraco, g_k[1], g_k[2], g_k[3], g_k[4], (unsigned long long)(V.np8 - np80), 0);
  if (V.pp_on || V.pe_on || V.pref || V.revenda || V.fim_on || V.memo_mv)
    log_volume("%d-%02d-%02d\tcategoria\tpagas=%llu emp=%llu exec_paga=%llu exec_emp=%llu emergencia=%llu fim_contrato=%llu revenda=%llu "
               "recusa_aceite=%llu kemp=%.2f/%.2f/%.2f/%.2f memo=%llu/%llu/%llu livres_us=%llu posveto=%llu gk_excedente=%llu posicao_us=%llu suave=%llu upgrade=%llu excedente=%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n",
               y, mes, dia, (unsigned long long)(V.n_paga - n_paga0), (unsigned long long)(V.n_emp - n_emp0),
               (unsigned long long)(V.x_paga - x_paga0), (unsigned long long)(V.x_emp - x_emp0), (unsigned long long)(V.n_emerg - n_emerg0),
               (unsigned long long)(V.n_fim - n_fim0), (unsigned long long)(V.n_rev - n_rev0), (unsigned long long)(V.n_pref - n_pref0),
               g_ke[1], g_ke[2], g_ke[3], g_ke[4], (unsigned long long)V.memo_hit, (unsigned long long)V.memo_miss,
               (unsigned long long)V.memo_dif, (unsigned long long)V.us_livres, (unsigned long long)V.n_posveto,
               (unsigned long long)V.n_gkexc, (unsigned long long)V.us_pos, (unsigned long long)(V.n_suave - n_suave0),
               (unsigned long long)(V.n_up - n_up0), (unsigned long long)(V.n_exc - n_exc0));
  if (m2)
    log_volume("%d-%02d-%02d\tm2\tlistados=%llu mantidos=%llu vaga=%llu upgrade=%llu emp=%llu top3=%llu xi=%llu pais=%llu conf=%llu fora=%llu "
               "sem_vaga=%llu sem_upgrade=%llu propostas=%llu\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\n", y, mes, dia,
               (unsigned long long)(M2S.listados - m0.l), (unsigned long long)(M2S.nlist - m0.n), (unsigned long long)(M2S.vaga - m0.va),
               (unsigned long long)(M2S.upg - m0.up), (unsigned long long)(M2S.emp - m0.em), (unsigned long long)(M2S.top3 - m0.t3),
               (unsigned long long)(M2S.xi - m0.xi), (unsigned long long)(M2S.cat[0] - m0.c0), (unsigned long long)(M2S.cat[1] - m0.c1),
               (unsigned long long)(M2S.cat[2] - m0.c2), (unsigned long long)(M2S.semv - m0.sv), (unsigned long long)(M2S.semu - m0.su),
               (unsigned long long)pro);
  if (m2 && g_vbl)
    logf("fl26mercado: Rumo ao Estrelato %d-%02d-%02d -- M2 vaga %llu upgrade %llu emprestimo %llu listados %llu", y, mes, dia,
         (unsigned long long)(M2S.vaga - m0.va), (unsigned long long)(M2S.upg - m0.up), (unsigned long long)(M2S.emp - m0.em),
         (unsigned long long)(M2S.listados - m0.l));
  if (g_vf) fflush(g_vf);
  return 1;
}

void mercado_dia(uint8_t* comp)
{
  g_mgen++; g_in_dia = 1;
  if (!V.on || !volume_dia(comp)) ((void (*)(void*))(uintptr_t)(B + F_FILA))(comp);
  g_in_dia = 0; g_mgen++;

  uint32_t dt = 0; uint32_t* hj = ((hoje_t)(uintptr_t)(B + F_HOJE))(&dt);
  int dk = hj ? (int)(*hj & 0xffff) * 400 + (int)((*hj >> 16) & 0xff) * 32 + (int)(*hj >> 24) : -1;
  if (!g_livres && !g_livres_teste && dk != g_livres_dia) {
    g_livres_dia = dk;
    HMODULE h = GetModuleHandleA("fl26renova.dll");
    g_livres = h ? (livres_t)(uintptr_t)GetProcAddress(h, "fl26_livres_dia") : 0;
    if (g_livres) logf("fl26mercado: ML-LIVRES -- fl26_livres_dia(comp) once a day after the queue and the batch");
  }
  if (g_livres) {
    LARGE_INTEGER f, a, z; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    g_livres(comp);
    QueryPerformanceCounter(&z); V.us_livres += (uint64_t)((z.QuadPart - a.QuadPart) * 1000000 / f.QuadPart);
  }
}

__declspec(dllexport) void fl26_mercado_fin_teste(eco_res_t r) { g_res = r; g_res_tried = 1; }
__declspec(dllexport) void fl26_mercado_volume_teste(eco_teto_t eco, estado_t est, uint32_t semente)
{
  g_eco = eco; g_estado = est; g_vteste = 1; if (semente) g_rng = semente; g_vdia = -1;
  memset(g_vc, 0, sizeof g_vc); memset(&VS, 0, sizeof VS); g_npd = 0; memset(g_ph, 0, sizeof g_ph);
  for (int k = 0; k < 5; k++) { g_k[k] = 1; g_kx[k] = g_kn0[k] = 0; } g_kjan = g_kord0 = 0;
}

__declspec(dllexport) void fl26_mercado_aceita_teste(aceita_t f) { g_aceita = f; g_aceita_teste = 1; }
__declspec(dllexport) void fl26_mercado_livres_teste(livres_t f) { g_livres = f; g_livres_teste = 1; }
__declspec(dllexport) int fl26_mercado_categoria_stats(uint64_t* out, int cap)
{
  uint64_t v[12] = { V.n_paga, V.n_emp, V.x_paga, V.x_emp, V.n_emerg, V.n_fim, V.n_rev, V.n_pref, V.memo_hit, V.memo_miss, V.memo_dif, V.us_livres };
  int n = cap < 12 ? cap : 12;
  memcpy(out, v, 8 * n);
  return n;
}
__declspec(dllexport) int fl26_mercado_volume_stats(uint64_t* out, int cap)
{
  uint64_t v[14] = { VS.dias, VS.sorteadas, VS.propostas, VS.vend_min, VS.sem_comprador, VS.emprestado, VS.teto,
                     VS.us_prop, VS.us_dia, VS.us_max, VS.executadas, VS.falhas, VS.expiradas, VS.pendente };
  int n = cap < 14 ? cap : 14;
  memcpy(out, v, 8 * n);
  return n;
}

#define F_BLOQ    0xf2c750
#define S_VEND    0xf2c827
#define F_VEND    0xf2bfd0
#define S_GREG    0xf2c7f7
#define F_USER    0x14bb650
#define F_PGET    0x14c66c0
#define F_MLOBJ   0x149a470
#define F_MLMODE  0x149f4f0
#define G_LIVRE   0x351ae44
static const uint32_t S_BLOQ[13] = { 0xf29c41, 0xf29c82, 0xf2ae4b, 0xf2af07, 0xf2e7d4, 0xf2ef46, 0xf2f02c, 0xf2f8e4,
                                     0xf2f9cc, 0xf2fe3d, 0xf2fef5, 0xf30460, 0xf31047 };
static const unsigned char SIG_BLOQ[19] = { @LOCAL_4201568_19@ };
static const unsigned char SIG_GREG[53] = { @LOCAL_15908343_53@ };
static const unsigned char SIG_VEND[10] = { @LOCAL_2264448_10@ };
static const unsigned char SIG_PGET[9] = { @LOCAL_21781696_9@ };
static const unsigned char SIG_USER[12] = { @LOCAL_21736528_12@ };
static const unsigned char SIG_MLMODE[9] = { @LOCAL_21621488_9@ };
typedef uint8_t (*bloq_t)(void*, void*);
typedef uint64_t (*vend_t)(uint32_t*, uint64_t);
typedef uint8_t (*pget_t)(const void*, uint32_t, uint32_t*);
typedef void* (*userclub_t)(void*, uint32_t*, const char*, int*);
typedef void* (*mlobj_t)(void);
typedef uint32_t (*mlmode_t)(void*);

static struct { int on, min_r, min_u, gk, gk_u, lin[4], pct, pend_dias, prazo, pz_tipo, pz_off, nub; uint32_t ub[13]; int dir, dir_piso, gkc, livres; } GD =
  { 0, 19, 16, 2, 1, { 0, 4, 4, 2 }, 40, 3, 3, 0, 0, 0, { 0 }, 2, 15, GK_MAX, 0 };
static const char* MOTIVO[4] = { "elenco", "goleiro", "linha", "janela" };
#define NGC 16384
static struct gc { uint32_t h; int dia; int16_t n0, sai, n, pn; uint8_t l[4], pl[4]; uint8_t p[13], ngki; int gkd; uint64_t gki[3]; uint8_t bp[13], gko; uint16_t bpok;
                   int lsem; uint8_t nlk; uint64_t lk[16]; int ld[16]; uint8_t la[16]; } g_gc[NGC];

#define NGP 16384
#define NGH (1 << 15)
static struct gp { uint64_t key; uint32_t s; int ord; uint8_t lin; } g_gp[NGP];
static int g_ngp;
static uint32_t g_gph[NGH];
static struct { uint64_t key; uint32_t s, b; int ok; } g_gr[8];
static int g_gdep, g_gdia = -1, g_gord, g_gsem = -1, g_gml;
static uint32_t g_guser;
static char g_gpath[MAX_PATH];
static FILE* g_gf;
static long long g_gsize;
static struct { uint64_t passou, recusa[4], usuario, executadas, vontade, comprador, livres; } GS, GS0;

static int load_guarda(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return 0;
  char ln[200]; int a, b, c;
  while (fgets(ln, sizeof ln, f)) {
    if (ln[0] == '#') continue;
    if (sscanf(ln, "min_restante %d", &a) == 1 && a >= 11 && a < 60) GD.min_r = a;
    else if (sscanf(ln, "min_usuario %d", &a) == 1 && a >= 11 && a < 60) GD.min_u = a;
    else if (sscanf(ln, "gk_usuario %d", &a) == 1 && a >= 0 && a < 10) GD.gk_u = a;
    else if (sscanf(ln, "gk %d", &a) == 1 && a >= 0 && a < 10) GD.gk = a;
    else if (sscanf(ln, "linhas %d %d %d", &a, &b, &c) == 3 && a >= 0 && b >= 0 && c >= 0) { GD.lin[1] = a; GD.lin[2] = b; GD.lin[3] = c; }
    else if (sscanf(ln, "saidas_pct %d", &a) == 1 && a > 0 && a <= 100) GD.pct = a;
    else if (sscanf(ln, "posicao %d", &a) == 1) g_pos = a != 0;
    else if (sscanf(ln, "gk_comprador %d", &a) == 1 && a >= 0 && a < 10) GD.gkc = a;
    else if (sscanf(ln, "pos_duro %d", &a) == 1 && a >= POS_MAX && a < 60) PW.pos_duro = a;
    else if (sscanf(ln, "linha_dura %d", &a) == 1 && a >= 5 && a < 400) PW.linha_dura = a;
    else if (sscanf(ln, "upgrade %d", &a) == 1 && a >= 0 && a < 50) PW.upg = a;
    else if (sscanf(ln, "pen_suave %d", &a) == 1 && a >= 0 && a < 100) PW.pen = a;
    else if (sscanf(ln, "excedente %d", &a) == 1 && a >= 1 && a < 20) PW.exc = a;
    else if (sscanf(ln, "oportunidade_dia %d", &a) == 1 && a >= 0) PW.opo_dia = a;
    else if (sscanf(ln, "oportunidade %d", &a) == 1) PW.opo = a != 0;
    else if (sscanf(ln, "p1_dia %d", &a) == 1 && a >= 0) PW.p1_dia = a;
    else if (sscanf(ln, "oferta_procura %d", &a) == 1) M2.on = a != 0;
    else if (sscanf(ln, "alcance %d", &a) == 1) M2.alcance = a != 0;
    else if (sscanf(ln, "m2_compras %d", &a) == 1 && a >= 1 && a < 30) M2.ja = a;
    else if (sscanf(ln, "m2_upgrades %d", &a) == 1 && a >= 0 && a < 10) M2.up = a;
    else if (sscanf(ln, "m2_passo %d", &a) == 1 && a >= 1 && a < 32) M2.passo = a;
    else if (sscanf(ln, "m2_tenta %d", &a) == 1 && a >= 1 && a < 100) M2.tenta = a;
    else if (sscanf(ln, "forca_min %d", &a) == 1 && (a == 0 || (a >= 40 && a < 60))) M2.forca_min = a;
    else if (sscanf(ln, "m2_ciclo %d", &a) == 1) M2.ciclo = a < 0 ? 0 : a > 2 ? 2 : a;
    else if (sscanf(ln, "livres_janela %d", &a) == 1 && a >= 0 && a < 16) GD.livres = a;
    else if (sscanf(ln, "pendente_dias %d", &a) == 1 && a >= 1 && a < 400) GD.pend_dias = a;
    else if (!strncmp(ln, "prazo_usuario registro", 22)) GD.prazo = 1;
    else if (!strncmp(ln, "prazo_usuario desligado", 23)) GD.prazo = 0;
    else if (sscanf(ln, "prazo_usuario bloqueia clube %i", &a) == 1 && a >= 0 && a <= 0x34) { GD.prazo = 2; GD.pz_tipo = 1; GD.pz_off = a; }
    else if (sscanf(ln, "prazo_usuario bloqueia jogador %i", &a) == 1 && a >= 0 && a <= 0x30) { GD.prazo = 2; GD.pz_tipo = 2; GD.pz_off = a; }
    else if (!strncmp(ln, "diretor_usuario desligado", 25)) GD.dir = 0;
    else if (!strncmp(ln, "diretor_usuario registro", 24)) GD.dir = 1;
    else if (!strncmp(ln, "diretor_usuario bloqueia", 24)) { GD.dir = 2; GD.dir_piso = 0; }
    else if (sscanf(ln, "diretor_usuario piso %d", &a) == 1 && a >= 0 && a < 40) { GD.dir = 2; GD.dir_piso = a; }
    else if (!strncmp(ln, "usuario_bloqueia", 16)) {
      char* q = ln + 16; unsigned long long v; int k;
      while (GD.nub < 13 && sscanf(q, " %llx%n", &v, &k) == 1) { GD.ub[GD.nub++] = (uint32_t)(v - 0x140000000ull); q += k; }
    }
  }
  fclose(f);
  return 1;
}

static int guarda_sitios(const unsigned char* p)
{
  for (int i = 0; i < 13; i++)
    if (p[S_BLOQ[i]] != 0xe8 || S_BLOQ[i] + 5 + *(const int32_t*)(p + S_BLOQ[i] + 1) != F_BLOQ) return 0;
  return p[S_VEND] == 0xe8 && S_VEND + 5 + *(const int32_t*)(p + S_VEND + 1) == F_VEND &&
         !memcmp(p + F_BLOQ, SIG_BLOQ, sizeof SIG_BLOQ) && !memcmp(p + S_GREG, SIG_GREG, sizeof SIG_GREG) &&
         !memcmp(p + F_VEND, SIG_VEND, sizeof SIG_VEND) && !memcmp(p + F_PGET, SIG_PGET, sizeof SIG_PGET) &&
         !memcmp(p + F_USER, SIG_USER, sizeof SIG_USER) && !memcmp(p + F_MLMODE, SIG_MLMODE, sizeof SIG_MLMODE) &&
         *(const uint32_t*)(p + G_LIVRE) == 0xffffffffu;
}

static uint32_t gk_slot(uint64_t key) { return (uint32_t)((key * 0x9e3779b97f4a7c15ull) >> 49); }
static int gp_find(uint64_t key)
{
  for (uint32_t i = gk_slot(key); g_gph[i]; i = (i + 1) & (NGH - 1)) if (g_gp[g_gph[i] - 1].key == key) return (int)g_gph[i] - 1;
  return -1;
}
static void gp_put(int j)
{
  uint32_t i = gk_slot(g_gp[j].key);
  while (g_gph[i]) i = (i + 1) & (NGH - 1);
  g_gph[i] = (uint32_t)j + 1;
}

static struct gc* gclube(uint32_t h)
{
  if (!h) return 0;
  uint32_t i = (h * 0x9e3779b1u) >> 18;
  for (int k = 0; k < NGC; k++, i = (i + 1) & (NGC - 1)) {
    struct gc* c = &g_gc[i];
    if (c->h == h) return c;
    if (!c->h) { memset(c, 0, sizeof *c); c->h = h; c->n0 = -1; c->dia = -1; return c; }
  }
  return 0;
}

static int pos_de(const uint8_t* r)
{
  uint32_t v = 0;
  ((pget_t)(uintptr_t)(B + F_PGET))(r, 0, &v);
  return v > 12 ? 12 : (int)v;
}
static int linha_de(const uint8_t* r) { return LINHA[pos_de(r)]; }

static void comp_conta(void* blk, struct gc* c, uint8_t* t, int n, int dia)
{
  if (c->dia == dia && c->n == n) return;
  LARGE_INTEGER a, z; QueryPerformanceCounter(&a);
  memset(c->l, 0, 4); memset(c->p, 0, 13); c->bpok = 0; c->gko = 0;
  for (int i = 0; i < n; i++) {
    uint8_t* ri = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)(t + 0x14c + 8 * (size_t)i));
    if (ri) { int v = pos_de(ri); c->p[v]++; c->l[LINHA[v]]++; c->gko += !v && !(*(uint32_t*)(ri + 0x148) & 0x10000); }
  }
  c->n = (int16_t)n; c->dia = dia;
  static LARGE_INTEGER fq; if (!fq.QuadPart) QueryPerformanceFrequency(&fq);
  QueryPerformanceCounter(&z); V.us_pos += (uint64_t)((z.QuadPart - a.QuadPart) * 1000000 / fq.QuadPart);
}
static const uint8_t* comp_pos(void* blk, uint32_t h, int dia)
{
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, h);
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
  struct gc* c = n ? gclube(h) : 0;
  if (!c) return 0;
  comp_conta(blk, c, t, n, dia);
  return c->p;
}

static int comp_bp(void* blk, uint32_t h, const uint8_t* p, int pos)
{
  struct gc* c = (struct gc*)(void*)(p - offsetof(struct gc, p));
  if (c->bpok >> pos & 1) return c->bp[pos];
  c->bpok |= (uint16_t)(1 << pos); c->bp[pos] = 0;
  uint8_t* t = p[pos] ? ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, h) : 0;
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
  int32_t treze = 13;
  for (int i = 0; i < n; i++) {
    uint64_t k = *(uint64_t*)(t + 0x14c + 8 * (size_t)i);
    uint8_t* ri = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, k);
    if (!ri || pos_de(ri) != pos) continue;
    int o = ((ovrk_t)(uintptr_t)(B + F_OVR_K))(&k, &treze, 2);
    if (o > c->bp[pos]) c->bp[pos] = (uint8_t)(o > 255 ? 255 : o);
  }
  return c->bp[pos];
}

static void log_guarda(const char* fmt, ...)
{
  if (!abrir_tsv(&g_gf, g_gpath, &g_gsize, "data\ttipo\tvendedor\tcomprador\tjogador\tusuario\telenco\tpendentes\tlinha\t"
                 "na_linha\tsaidas_semestre\tmotivo\tpassou\trecusa_elenco\trecusa_goleiro\trecusa_linha\trecusa_janela\texecutadas\n")
      || g_gsize > LOG_TETO) return;
  va_list ap; va_start(ap, fmt);
  int n = vfprintf(g_gf, fmt, ap);
  va_end(ap);
  if (n > 0) g_gsize += n;
}

static uint32_t usuario_agora(void* blk)
{
  uint32_t t = 0; int mode = 3; static const char none[1] = { 0 };
  if (g_vusig && blk) ((userclub_t)(uintptr_t)(B + F_USER))(blk, &t, none, &mode);
  return t >> 14 ? t : 0;
}

typedef int (*saude_t)(int32_t*);
static struct { int ok, dia; int32_t saldo, meses; } g_saude;
static void saude_cache(void)
{
  static saude_t f; static int tried;
  if (!tried) { tried = 1; HMODULE h = GetModuleHandleA("fl26economia.dll"); f = h ? (saude_t)(uintptr_t)GetProcAddress(h, "fl26_economia_saude") : 0; }
  int32_t o[4] = { 0 };
  g_saude.ok = f && g_gml && f(o);
  if (g_saude.ok) { g_saude.saldo = o[0]; g_saude.meses = o[2]; g_saude.dia = g_gdia; }
}

static void guarda_dia(void* blk)
{
  uint32_t dt = 0;
  uint32_t* hj = ((hoje_t)(uintptr_t)(B + F_HOJE))(&dt);
  if (!hj) return;
  int y = *hj & 0xffff, mes = (*hj >> 16) & 0xff, dia = (int)(*hj >> 24), chave = y * 512 + mes * 32 + dia;
  if (chave == g_gdia) return;
  if (g_gdia >= 0 && memcmp(&GS, &GS0, sizeof GS))
    log_guarda("%d-%02d-%02d\tdia\t\t\t\t\t\t\t\t\t\t\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
               (unsigned long long)(GS.passou - GS0.passou), (unsigned long long)(GS.recusa[0] - GS0.recusa[0]),
               (unsigned long long)(GS.recusa[1] - GS0.recusa[1]), (unsigned long long)(GS.recusa[2] - GS0.recusa[2]),
               (unsigned long long)(GS.recusa[3] - GS0.recusa[3]), (unsigned long long)(GS.executadas - GS0.executadas));
  if (g_gf) fflush(g_gf);
  g_gdia = chave; g_gord = y * 372 + (mes - 1) * 31 + dia;
  g_guser = 0; { int mode = 3; static const char none[1] = { 0 }; ((userclub_t)(uintptr_t)(B + F_USER))(blk, &g_guser, none, &mode); }
  g_gml = ((mlmode_t)(uintptr_t)(B + F_MLMODE))(((mlobj_t)(uintptr_t)(B + F_MLOBJ))()) == 9;
  saude_cache();
  int sem = y * 2 + (mes >= 7), n = 0;
  for (int j = 0; j < g_ngp; j++) {
    struct gp* q = &g_gp[j];
    if (!q->s) continue;
    uint8_t* r = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, q->key);
    if (!r || *(uint32_t*)(r + 0x12c) != q->s) { struct gc* c = gclube(q->s); if (c) c->sai++; GS.executadas++; continue; }
    if (g_gord - q->ord >= GD.pend_dias) continue;
    g_gp[n++] = *q;
  }
  g_ngp = n; memset(g_gph, 0, sizeof g_gph);
  for (int j = 0; j < n; j++) gp_put(j);
  if (sem != g_gsem) {
    g_gsem = sem;
    for (int i = 0; i < NGC; i++) if (g_gc[i].h) { g_gc[i].n0 = -1; g_gc[i].sai = 0; }
  }
  for (int i = 0; i < NGC; i++) if (g_gc[i].h) { g_gc[i].pn = 0; memset(g_gc[i].pl, 0, 4); }
  for (int j = 0; j < n; j++) { struct gc* c = gclube(g_gp[j].s); if (c) { c->pn++; c->pl[g_gp[j].lin]++; } }
  GS0 = GS;
}

static int guarda_vende(void* blk, uint64_t key, uint32_t s, uint32_t b, int reg)
{
  if (!GD.on || !blk || !s || s == b || s == 0xffffffffu || s == *(uint32_t*)(uintptr_t)(B + G_LIVRE)) return 1;
  guarda_dia(blk);
  if (!g_gml || (b && b == g_guser)) return 1;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, s);
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
  struct gc* c = n ? gclube(s) : 0;
  uint8_t* r = c ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key) : 0;
  if (!r) return 1;
  comp_conta(blk, c, t, n, g_gdia);
  if (c->n0 < 0) c->n0 = (int16_t)n;
  int L = linha_de(r), usr = s == g_guser, j = gp_find(key), ja = j >= 0 && g_gp[j].s == s;
  int pn = c->pn - ja, pl = c->pl[L] - (ja && g_gp[j].lin == L), resto = n - pn - 1, rl = c->l[L] - pl - 1;
  int teto = GD.pct * c->n0 / 100, m = -1;
  if (resto < (usr ? GD.min_u : GD.min_r)) m = 0;
  else if (!L && c->gko - pl - 1 < (usr ? GD.gk_u : GD.gk)) m = 1;
  else if (L && !usr && rl < GD.lin[L]) m = 2;
  else if (c->sai + pn + 1 > (teto > 4 ? teto : 4)) m = 3;
  if (m < 0 && reg && !usr && b && aceita_fn(g_gdia)) {
    int32_t o8[8] = { 0 };
    if (!aceita_fn(g_gdia)(key, b, ja ? 1 : 0, 0, 0, o8)) {
      GS.vontade++;
      if (ja) { g_gp[j].s = 0; c->pn--; c->pl[g_gp[j].lin]--; }
      log_guarda("%d-%02d-%02d\trecusa\t%u\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\tvontade:%d\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
                 s >> 14, b >> 14, (unsigned)(key >> 32), usr, n, pn, L, c->l[L] - pl, c->sai + pn, o8[2]);
      return 0;
    }
  }
  if (m < 0) {
    if (reg && !ja && g_ngp < NGP) { g_gp[g_ngp] = (struct gp){ key, s, g_gord, (uint8_t)L }; gp_put(g_ngp++); c->pn++; c->pl[L]++; }
    if (reg) GS.passou++;
    return 1;
  }
  if (reg) {
    GS.recusa[m]++; GS.usuario += usr;
    if (ja) { g_gp[j].s = 0; c->pn--; c->pl[g_gp[j].lin]--; }
    log_guarda("%d-%02d-%02d\trecusa\t%u\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
               s >> 14, b >> 14, (unsigned)(key >> 32), usr, n, pn, L, c->l[L] - pl, c->sai + pn, MOTIVO[m]);
  }
  return 0;
}

static int guarda_compra(void* blk, uint64_t key, uint32_t s, uint32_t b, int reg, struct gc** out)
{
  *out = 0;
  if (!g_pos || !GD.gkc || !b || b == 0xffffffffu || b == g_guser || (g_guser && s == g_guser) || selecao(b)) return 0;
  uint8_t* r = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key);
  if (!r || pos_de(r) != 0) return 0;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, b);
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
  struct gc* c = n ? gclube(b) : 0;
  if (!c) return 0;
  comp_conta(blk, c, t, n, g_gdia);
  if (c->gkd != g_gdia) { c->gkd = g_gdia; c->ngki = 0; }
  int k = c->p[0];
  for (int i = 0; i < c->ngki; i++) k += c->gki[i] != key;
  if (k < GD.gkc) { *out = c; return 1; }
  if (reg) {
    GS.comprador++;
    log_guarda("%d-%02d-%02d\trecusa\t%u\t%u\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
               s == 0xffffffffu ? 0 : s >> 14, b >> 14, (unsigned)(key >> 32), 0, n, 0, 0, k, 0, "goleiro-comprador");
  }
  return -1;
}

static int guarda_livres(void* blk, uint64_t key, uint32_t s, uint32_t b, int reg)
{
  if (!GD.livres || !g_gml || b == 0xffffffffu || b == g_guser || selecao(b) || (s != 0xffffffffu && s != *(uint32_t*)(uintptr_t)(B + G_LIVRE))) return 1;
  uint8_t* t = ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, b);
  int n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0;
  struct gc* c = n >= GD.min_r ? gclube(b) : 0;
  uint8_t* r = c ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, key) : 0;
  if (!r || pos_de(r) == 0) return 1;
  if (c->lsem != g_gsem) { c->lsem = g_gsem; c->nlk = 0; }
  int sig = 0;
  for (int i = 0; i < c->nlk; i++) {
    if (c->lk[i] == key) return 1;
    int in = 0;
    for (int j = 0; j < n && !in; j++) in = *(uint64_t*)(t + 0x14c + 8 * (size_t)j) == c->lk[i];
    uint8_t* ri = in ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, c->lk[i]) : 0;
    if (ri && (ri[0x1c] & 0x3f) < c->la[i]) in = 0;
    if (in || c->ld[i] == g_gdia) sig++;
    else if (c->nlk == 16) { --c->nlk; c->lk[i] = c->lk[c->nlk]; c->ld[i] = c->ld[c->nlk]; c->la[i--] = c->la[c->nlk]; }
  }
  if (sig < GD.livres) { if (reg && c->nlk < 16) { c->ld[c->nlk] = g_gdia; c->la[c->nlk] = r[0x1c] & 0x3f; c->lk[c->nlk++] = key; } return 1; }
  if (reg) {
    GS.livres++;
    log_guarda("%d-%02d-%02d\trecusa\t0\t%u\t%u\t0\t%d\t0\t0\t0\t%d\tlivres-janela\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
               b >> 14, (unsigned)(key >> 32), n, sig);
  }
  return 0;
}
static int guarda_ok(void* blk, uint64_t key, uint32_t s, uint32_t b, int reg)
{
  struct gc* gb = 0;
  if (GD.on && blk && b && b != s) {
    guarda_dia(blk);
    if (g_gml && guarda_compra(blk, key, s, b, reg, &gb) < 0) return 0;
    if (!guarda_livres(blk, key, s, b, reg)) return 0;
  }
  int ok = guarda_vende(blk, key, s, b, reg);
  if (ok && reg && gb) {
    int ja = 0;
    for (int i = 0; i < gb->ngki; i++) ja |= gb->gki[i] == key;
    if (!ja && gb->ngki < 3) gb->gki[gb->ngki++] = key;
  }
  return ok;
}

uint8_t guarda_bloqueio(void* comp, void* nego)
{
  uint32_t sitio = (uint32_t)((uintptr_t)__builtin_return_address(0) - 5 - (uintptr_t)B);
  int d = g_gdep < 8 ? g_gdep : 7;
  g_gr[d].ok = 0; g_gdep++;
  uint8_t nat = ((bloq_t)(uintptr_t)(B + F_BLOQ))(comp, nego), r = nat;
  g_gdep--;
  if (!r && g_gr[d].ok && (selecao(g_gr[d].b) || selecao(g_gr[d].s))) {
    void* blk = block();
    r = 1; g_sel_bloq++;
    if (blk) {
      guarda_dia(blk);
      uint32_t s = g_gr[d].s, b = g_gr[d].b;
      log_guarda("%d-%02d-%02d\trecusa\t%u\t%u\t%u\t%d\t\t\t\t\t\tselecao\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
                 s == 0xffffffffu ? 0 : s >> 14, b >> 14, (unsigned)(g_gr[d].key >> 32), g_guser && (s == g_guser || b == g_guser));
    }
  }
  if (!r && g_gr[d].ok && !guarda_ok(block(), g_gr[d].key, g_gr[d].s, g_gr[d].b, 1)) r = 1;

  if (g_gr[d].ok) {
    void* blk = block();
    if (blk) {
      guarda_dia(blk);
      uint32_t s = g_gr[d].s, b = g_gr[d].b;
      for (int i = 0; !r && g_guser && s == g_guser && i < GD.nub; i++) r = GD.ub[i] == sitio;
      if (g_guser && (s == g_guser || b == g_guser))
        log_guarda("%d-%02d-%02d\tusuario\t%u\t%u\t%u\t%d\t\t\t\t\t\tsitio:0x%llx nativo:%d final:%d\n", g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32,
                   s == 0xffffffffu ? 0 : s >> 14, b >> 14, (unsigned)(g_gr[d].key >> 32), s == g_guser ? 1 : 2,
                   (unsigned long long)0x140000000ull + sitio, nat, r);
    }
  }
  return r;
}

#define S_PRAZO   0xf04be4
#define F_CONCLUI 0xef73d0
typedef void (*conclui_t)(void*, int, uint32_t, uint32_t);

#define F_OF_COMPR 0xadf6c0
#define F_IT_CHAVE 0xee3990
#define F_SOLTA    0xedf4e0
static const unsigned char SIG_OFC[12] = { @LOCAL_11398336_12@ };
static const unsigned char SIG_ITC[9] = { @LOCAL_1928480_9@ };
static const unsigned char SIG_SOL[9] = { @LOCAL_2261280_9@ };
typedef uint32_t* (*ofc_t)(void*, uint32_t*);
typedef uint64_t* (*itc_t)(uint64_t*, void*);
typedef void (*sol_t)(void*);
static uint64_t g_pz_mask;
__declspec(dllexport) uint64_t fl26_mercado_prazo_humano(void) { return g_pz_mask; }

static uint8_t* oferta_cel(uint8_t* it)
{
  uint8_t *b = *(uint8_t**)(it + 0x20), *e = *(uint8_t**)(it + 0x28);
  uint8_t* c = b && e > b ? *(uint8_t**)(e - 0x18) : 0;
  return c && !c[0x10] && *(void**)(c + 8) ? c : 0;
}

void prazo_conclui(void* obj, int lista, uint32_t idx, uint32_t data)
{
  uint8_t* L = obj ? *(uint8_t**)((uint8_t*)obj + 0x428) : 0;
  uint8_t** v = L ? (uint8_t**)(L + 0x20 + 0x18 * (lista & 3)) : 0;
  uint8_t** e = v && v[0] && v[1] > v[0] && idx < (uint32_t)((v[1] - v[0]) / 0x18) ? (uint8_t**)(v[0] + 0x18 * (size_t)idx) : 0;
  int n = e && e[0] && e[1] > e[0] ? (int)((e[1] - e[0]) / 0x38) : 0, usuario = 0;
  void* blk = block();
  if (blk) guarda_dia(blk);
  for (int k = 0; k < n && GD.prazo == 2 && g_guser; k++) {
    uint8_t* it = e[0] + 0x38 * k;
    if (GD.pz_tipo == 1) usuario |= *(uint32_t*)(it + GD.pz_off) == g_guser;
    else { uint8_t* r = blk ? ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)(it + GD.pz_off)) : 0; usuario |= r && *(uint32_t*)(r + 0x12c) == g_guser; }
  }
  char hx[0x38 * 2 + 1] = { 0 };
  for (int i = 0; n && i < 0x38; i++) sprintf(hx + 2 * i, "%02x", e[0][i]);
  if (GD.prazo != 3) log_guarda("%d-%02d-%02d\tprazo\t\t\t\t\t\t\t\t\t\tlista:%d idx:%u itens:%d usuario:%u pula:%d item0:%s\n", g_gdia / 512, g_gdia % 512 / 32,
             g_gdia % 32, lista, idx, n, g_guser >> 14, usuario, hx);
  if (usuario) return;
  uint8_t* msk[64]; int nm = 0;
  for (int k = 0; k < n && GD.prazo == 3 && g_guser && blk && nm < 64; k++) {
    uint8_t* it = e[0] + 0x38 * k; uint8_t* c = oferta_cel(it);
    if (!c) continue;
    uint32_t b = 0, s[8] = { 0 }; uint64_t key = 0;
    ((ofc_t)(uintptr_t)(B + F_OF_COMPR))(*(void**)(c + 8), &b);
    if (b != g_guser) continue;
    ((itc_t)(uintptr_t)(B + F_IT_CHAVE))(&key, it);
    if (!(key >> 32)) continue;
    ((vend_t)(uintptr_t)(B + F_VEND))(s, key);
    if (s[0] != g_guser) continue;

    if (!__sync_bool_compare_and_swap(c + 0x10, 0, 2)) continue;
    InterlockedIncrement((volatile LONG*)c); msk[nm++] = c; g_pz_mask++;
    log_guarda("%d-%02d-%02d\tprazo_humano\t%u\t%u\t%u\t1\t\t\t\t\t\trenovacao nao concluida no prazo (sem decisao do gestor) lista:%d idx:%u\n",
               g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32, s[0] >> 14, b >> 14, (unsigned)(key >> 32), lista, idx);
  }
  ((conclui_t)(uintptr_t)(B + F_CONCLUI))(obj, lista, idx, data);
  for (int i = 0; i < nm; i++) { uint8_t* c = msk[i]; __sync_bool_compare_and_swap(c + 0x10, 2, 0); ((sol_t)(uintptr_t)(B + F_SOLTA))(&c); }
}

#define S_DIRETOR 0xefc9c9
#define F_DIRETOR 0xef8e30
static const unsigned char SIG_DIR[16] = { @LOCAL_5643984_16@ };
typedef void (*diretor_t)(void*, uint64_t);
static uint64_t g_dir_n;
__declspec(dllexport) uint64_t fl26_mercado_diretor(void) { return g_dir_n; }

static uint8_t* elenco_usuario(void* blk, uint32_t h, int* n, int* disp, int* aptos)
{
  uint8_t* t = blk && h ? ((team_rec_t)(uintptr_t)(B + F_TEAM_REC))(blk, h) : 0;
  *n = t ? *(uint16_t*)(t + 0x426) & 0x7f : 0; *disp = 0; *aptos = 0;
  for (int i = 0; i < *n; i++) {
    uint8_t* r = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)(t + 0x14c + 8 * (size_t)i));
    if (!r) continue;
    *disp += !(r[0x14a] & 1); *aptos += !*(uint32_t*)(r + 0x148);
  }
  return t;
}

#define S_DIR_LIM 0xef8edb
static const unsigned char SIG_DIR_LIM[9] = { @LOCAL_15697115_9@ };

#define S_DIR_POS 0xef8efc
#define S_DIR_NPL 0xef8f74
static const unsigned char SIG_DIR_POS[33] = { @LOCAL_15697148_33@ };
static const unsigned char SIG_DIR_NPL[3] = { @LOCAL_4446485_3@ };
static int32_t g_dir_npl;
static uint64_t g_dir_gk;
static int dir_linha(void* blk, uint8_t* t, int n, uint64_t* ref, int* gk)
{
  uint8_t c[13] = { 0 }; int o[CAROUT];
  for (int i = 0; i < n; i++) {
    uint8_t* r = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)(t + 0x14c + 8 * (size_t)i));
    if (r) c[pos_de(r)]++;
  }
  *gk = c[0];
  uint8_t* r0 = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *ref);
  int L0 = r0 ? linha_de(r0) : -1;
  fl26_mercado_carencia(c, 0, o);
  int L = c[0] < 2 ? 0 : o[0];
  if (L < 0 || L == L0 || !g_dir_npl) return L0;
  uint32_t np = *(uint32_t*)((uint8_t*)blk + g_dir_npl);
  if (np > 0x7531) np = 0x7531;
  for (uint32_t i = 0; i < np; i++) {
    uint8_t* r = (uint8_t*)blk + 0x17c * (size_t)i;
    uint64_t k = *(uint64_t*)(r + 0x2c);
    if (!(k >> 32) || LINHA[pos_de(r)] != L) continue;
    *ref = k; g_dir_gk++;
    return 4 + L;
  }
  return L0;
}

void diretor_contrata(void* sd, uint64_t ref)
{
  void* blk = block();
  if (blk) guarda_dia(blk);
  int n, disp, aptos;
  uint8_t* t = elenco_usuario(blk, g_guser, &n, &disp, &aptos);
  if (!t) { ((diretor_t)(uintptr_t)(B + F_DIRETOR))(sd, ref); return; }
  if (GD.dir != 2) {
    if (disp < 11 && n < 40) {
      g_dir_n++;
      log_guarda("%d-%02d-%02d\tdiretor\t%u\t%u\t%u\t1\t%d\t\t\t%d\t\tdiretor esportivo contrata base/livre pelo humano (elenco < 11; saiu o jogador da coluna): nativo\n",
                 g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32, g_guser >> 14, g_guser >> 14, (unsigned)(ref >> 32), n, disp);
    }
    ((diretor_t)(uintptr_t)(B + F_DIRETOR))(sd, ref);
    return;
  }
  int permite = n < GD.dir_piso && n < 40, gk = -1;
  uint64_t r1 = ref;
  int L = permite ? dir_linha(blk, t, n, &r1, &gk) : -1;
  if (permite || disp < 11) {
    static const char* LN[4] = { "GOL", "DEF", "MEI", "ATA" };
    char lin[48] = "";
    if (L >= 4) snprintf(lin, sizeof lin, "; linha %s pela carencia (%d goleiro(s))", LN[L - 4], gk);
    g_dir_n += permite;
    log_guarda("%d-%02d-%02d\tdiretor\t%u\t%u\t%u\t1\t%d\t\t%s\t%d\t\tdiretor esportivo contrata base/livre pelo humano (elenco %d, piso %d; saiu o jogador da coluna%s): %s\n",
               g_gdia / 512, g_gdia % 512 / 32, g_gdia % 32, g_guser >> 14, g_guser >> 14, (unsigned)(ref >> 32), n,
               L >= 4 ? LN[L - 4] : "", disp, n, GD.dir_piso, lin, permite ? "permitido piso" : "bloqueado");
  }
  if (permite) ((diretor_t)(uintptr_t)(B + F_DIRETOR))(sd, r1);
}

__declspec(dllexport) int fl26_mercado_elenco(int32_t* out, int cap)
{
  void* blk = block();
  uint32_t u = blk ? usuario_agora(blk) : 0;
  int n, disp, aptos;
  uint8_t* t = out && cap > 0 ? elenco_usuario(blk, u, &n, &disp, &aptos) : 0;
  if (!t) return 0;
  int gk = 0;
  for (int i = 0; i < n && cap > 7; i++) {
    uint8_t* r = ((player_t)(uintptr_t)(B + F_PLAYER))(blk, *(uint64_t*)(t + 0x14c + 8 * (size_t)i));
    gk += r && pos_de(r) == 0;
  }
  int32_t v[8] = { n, aptos, disp, GD.dir == 2 ? GD.dir_piso : 11, g_saude.saldo, g_saude.meses, g_saude.dia, gk };
  int k = cap < 8 ? cap : 8;
  memcpy(out, v, 4 * (size_t)k);
  return k;
}

uint64_t guarda_vend(uint32_t* out, uint64_t key)
{
  uint64_t r = ((vend_t)(uintptr_t)(B + F_VEND))(out, key);
  int d = g_gdep - 1;
  if (d >= 0 && d < 8) { g_gr[d].key = key; g_gr[d].s = out[0]; g_gr[d].b = out[5]; g_gr[d].ok = 1; }
  return r;
}

__declspec(dllexport) void fl26_mercado_guarda_teste(void)
{
  memset(g_gc, 0, sizeof g_gc); memset(g_gph, 0, sizeof g_gph); g_ngp = 0; g_gdep = 0; g_gdia = -1; g_gsem = -1;
  memset(&GS, 0, sizeof GS); GS0 = GS;
}
__declspec(dllexport) int fl26_mercado_guarda_stats(uint64_t* out, int cap)
{
  uint64_t v[9] = { GS.passou, GS.recusa[0], GS.recusa[1], GS.recusa[2], GS.recusa[3], GS.usuario, GS.executadas, GS.vontade,
                    GS.comprador };
  int n = cap < 9 ? cap : 9;
  memcpy(out, v, 8 * n);
  return n;
}

static unsigned char* near_alloc(uint64_t base)
{
  for (uint64_t a = (base & ~0xffffULL) - 0x10000; a > base - 0x70000000ULL; a -= 0x10000) {
    void* p = VirtualAlloc((void*)(uintptr_t)a, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (p) return (unsigned char*)p;
  }
  return 0;
}

static int put_bytes(unsigned char* at, const void* b, int len)
{
  DWORD old;
  if (!VirtualProtect(at, len, PAGE_EXECUTE_READWRITE, &old)) return 0;
  memcpy(at, b, len);
  VirtualProtect(at, len, old, &old);
  FlushInstructionCache(GetCurrentProcess(), at, len);
  return 1;
}

static int jmp_abs(unsigned char* s, int n, uint64_t to)
{
  s[n++] = 0x48; s[n++] = 0xb8; memcpy(s + n, &to, 8); n += 8; s[n++] = 0xff; s[n++] = 0xe0;
  return n;
}

static int redirect_call(uint64_t site, unsigned char* stub)
{
  int32_t rel = (int32_t)((int64_t)(uintptr_t)stub - (int64_t)(site + 5));
  return put_bytes((unsigned char*)(uintptr_t)(site + 1), &rel, 4);
}

__declspec(dllexport) int fl26_mercado_install(uint64_t exe_base, int flags, const char* geo_path)
{
  B = exe_base;
  const unsigned char* p = (const unsigned char*)(uintptr_t)exe_base;
  g_vusig = !memcmp(p + F_USER, SIG_USER, sizeof SIG_USER);
  {
    static const unsigned char SIG_MODO[9] = { @LOCAL_21621488_9@ };
    const unsigned char *j1 = p + S_JOGBL1 - 3, *j2 = p + S_JOGBL2 - 3, *mo = p + 0x149a470;
    uint32_t d1, d2; memcpy(&d1, j1 + 3, 4); memcpy(&d2, j2 + 3, 4);
    o_jogbl = j1[0] == 0x4d && j1[1] == 0x8b && j1[2] == 0xb5 && j2[0] == 0x48 && j2[1] == 0x8b && j2[2] == 0x87 && d1 == d2 &&
              d1 >= 0x1000000 && d1 < 0x10000000 && !memcmp(p + 0x149f4f0, SIG_MODO, 9) && mo[0] == 0x48 && mo[1] == 0x8b &&
              mo[2] == 0x05 && mo[7] == 0xc3 ? d1 : 0;
    if (!o_jogbl) logf("fl26mercado: Rumo ao Estrelato -- player key (%x/%x) or mode getter not as expected: the player's club stays out of the batch", d1, d2);
  }
  if ((flags & 1) && (memcmp(p + S_PRED, SIG_PRED, 5) || memcmp(p + S_GATHER, SIG_GATHER, 5) ||
                      memcmp(p + S_SEARCH, SIG_SEARCH, 5) || memcmp(p + S_RANK, SIG_RANK, 3))) {
    logf("fl26mercado: the market call sites (0x140f97de5/0x140f9866a/0x140fb555c) are not the ones expected -- nothing patched");
    return 2;
  }
  if ((flags & 2) && memcmp(p + S_STAGE, SIG_STAGE, 5)) {
    logf("fl26mercado: 0x140f9ae1b is not the queue layer read expected -- nothing patched");
    return 2;
  }
  if (flags & 1) {
    int n = load_geo(geo_path);
    if (n <= 0) { logf("fl26mercado: no geography table (%s) -- nothing patched", geo_path ? geo_path : "?"); return 5; }
    logf("fl26mercado: geography of %d leagues", n);

    const char* sl = strrchr(geo_path, '\\'), *sl2 = strrchr(geo_path, '/');
    if (sl2 > sl) sl = sl2;
    size_t d = sl ? (size_t)(sl - geo_path) + 1 : 0;
    if (d + 32 < MAX_PATH) {
      char pp[MAX_PATH];
      memcpy(pp, geo_path, d); strcpy(pp + d, "fl26mercado_perfil.tsv");
      g_perfil = load_perfil(pp) > 0;
      if (!g_perfil) logf("fl26mercado: no transfer profile (%s): fixed weights by class and division", pp);
      size_t e = d ? d - 1 : 0;
      while (e > 0 && geo_path[e - 1] != '\\' && geo_path[e - 1] != '/') e--;
      memcpy(g_logpath, geo_path, e); strcpy(g_logpath + e, "fl26mercado_compras.tsv");

      strcpy(pp + d, "fl26world.txt");
      if (load_selecoes(pp) > 0) logf("fl26mercado: %d regional selections of the recipe never search and never deal (0x140fb555c, 0x140f2c750)", g_nsel);
      else logf("fl26mercado: no regional selection read from %s -- selections are NOT kept out of the market", pp);

      strcpy(pp + d, "fl26mercado_p3.txt");
      if (GetFileAttributesA(pp) != INVALID_FILE_ATTRIBUTES) {
        if (memcmp(p + F_OVR_POS, SIG_OVR, sizeof SIG_OVR) || memcmp(p + F_OVR_BODY, SIG_OVR_BODY, sizeof SIG_OVR_BODY))
          logf("fl26mercado: 0x1415130f0 is not the overall-at-position expected -- need of the squad (P3) off");
        else { g_p3 = 1; memcpy(g_p3path, geo_path, e); strcpy(g_p3path + e, "fl26mercado_necessidade.tsv"); }
      }

      strcpy(pp + d, "fl26mercado_volume.txt");
      if (GetFileAttributesA(pp) != INVALID_FILE_ATTRIBUTES) {
        if (memcmp(p + S_DIA, SIG_DIA, 5) || memcmp(p + F_FILA, SIG_FILA, sizeof SIG_FILA) ||
            memcmp(p + F_PROPOSTA, SIG_PROP, sizeof SIG_PROP) || memcmp(p + F_HOJE, SIG_HOJE, sizeof SIG_HOJE) ||
            memcmp(p + F_JANELA, SIG_JAN, sizeof SIG_JAN) ||
            memcmp(p + F_TAXA, SIG_TAXA, sizeof SIG_TAXA) || memcmp(p + F_OVR_K, SIG_OVR_K, sizeof SIG_OVR_K))
          logf("fl26mercado: 0x140f2e217/0x140f28240/0x140f29a50/0x140eec060/0x141513110 are not the ones expected -- volume batch off");
        else if (load_volume(pp) <= 0) logf("fl26mercado: %s has no rate -- volume batch off", pp);
        else { V.on = 1; memcpy(g_vpath, geo_path, e); strcpy(g_vpath + e, "fl26mercado_volume.tsv"); }
      }

      strcpy(pp + d, "fl26mercado_guarda.txt");
      if (GetFileAttributesA(pp) != INVALID_FILE_ATTRIBUTES) {
        if (!guarda_sitios(p)) logf("fl26mercado: the call sites of 0x140f2c750 / 0x140f2c827 or the natives are not the ones expected -- squad guard off");
        else if (!load_guarda(pp)) logf("fl26mercado: %s unreadable -- squad guard off", pp);
        else { GD.on = 1; memcpy(g_gpath, geo_path, e); strcpy(g_gpath + e, "fl26mercado_guarda.tsv"); g_pos_ok = g_pos; }
      }
    }
  }
  unsigned char* t = near_alloc(exe_base);
  if (!t) return 3;
  memset(t, 0xcc, 0x1000);
  int n = 0;
  unsigned char *st_pred = t, *st_gather, *st_search, *st_stage = 0, *st_dia, *st_gb, *st_gv, *st_emp = 0, *st_pz, *st_dir;
  n = jmp_abs(t, n, (uint64_t)(uintptr_t)mercado_pred);
  st_gather = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)mercado_gather);
  st_search = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)mercado_search);
  st_dia = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)mercado_dia);
  st_gb = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)guarda_bloqueio);
  st_gv = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)guarda_vend);
  st_pz = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)prazo_conclui);
  st_dir = t + (n = (n + 15) & ~15); n = jmp_abs(t, n, (uint64_t)(uintptr_t)diretor_contrata);

  static const unsigned char SIG_PEMP[15] = { @LOCAL_6500160_15@ };
  if (V.on && V.pe_on && (flags & 1)) {
    if (memcmp(p + F_PEMP, SIG_PEMP, 15)) { V.pe_on = 0; logf("fl26mercado: 0x140f2c110 is not P(loan) expected -- loans off (p_emp)"); }
    else {
      unsigned char* s = t; st_emp = t + (n = (n + 15) & ~15);
      uint64_t ka = (uint64_t)(uintptr_t)&g_emp_key;
      s[n++] = 0x48; s[n++] = 0xb8; memcpy(s + n, &ka, 8); n += 8;
      s[n++] = 0x48; s[n++] = 0x3b; s[n++] = 0x10;
      s[n++] = 0x75; s[n++] = 0x06;
      s[n++] = 0xb8; *(uint32_t*)(s + n) = 100; n += 4; s[n++] = 0xc3;
      memcpy(s + n, SIG_PEMP, 15); n += 15;
      n = jmp_abs(s, n, exe_base + F_PEMP + 15);
    }
  }
  if (flags & 2) {
    uint32_t* cnt = (uint32_t*)(t + 0xf00); *cnt = g_stage;
    st_stage = t + (n = (n + 15) & ~15);
    unsigned char* s = t; int jne, jl;
    s[n++] = 0x8b; s[n++] = 0x46; s[n++] = 0x24;
    s[n++] = 0x83; s[n++] = 0x3e; s[n++] = 0x03;
    s[n++] = 0x75; jne = n++;
    s[n++] = 0x8b; s[n++] = 0x05; *(int32_t*)(s + n) = (int32_t)((unsigned char*)cnt - (s + n + 4)); n += 4;
    s[n++] = 0xff; s[n++] = 0xc0;
    s[n++] = 0x83; s[n++] = 0xf8; s[n++] = 0x05;
    s[n++] = 0x7c; jl = n++;
    s[n++] = 0xb8; *(uint32_t*)(s + n) = 2; n += 4;
    s[jl] = (unsigned char)(n - (jl + 1));
    s[n++] = 0x89; s[n++] = 0x05; *(int32_t*)(s + n) = (int32_t)((unsigned char*)cnt - (s + n + 4)); n += 4;
    s[jne] = (unsigned char)(n - (jne + 1));
    s[n++] = 0x89; s[n++] = 0x03;
    s[n++] = 0xff; s[n++] = 0x25; *(uint32_t*)(s + n) = 0; n += 4;
    *(uint64_t*)(s + n) = exe_base + S_STAGE + 5; n += 8;
  }
  FlushInstructionCache(GetCurrentProcess(), t, 0x1000);
  if (flags & 1) {
    if (!redirect_call(exe_base + S_PRED, st_pred) || !redirect_call(exe_base + S_GATHER, st_gather) ||
        !redirect_call(exe_base + S_SEARCH, st_search)) return 4;
    g_geo = 1;
    if (g_p3) logf("fl26mercado: process-1 searches target the squad's main need (Hungarian XI; log %s)", g_p3path);
    if (V.on) {
      if (!redirect_call(exe_base + S_DIA, st_dia)) return 4;
      if (st_emp) {
        unsigned char j[5] = { 0xe9 };
        *(int32_t*)(j + 1) = (int32_t)((int64_t)(uintptr_t)st_emp - (int64_t)(exe_base + F_PEMP + 5));
        if (!put_bytes((unsigned char*)(uintptr_t)(exe_base + F_PEMP), j, 5)) return 4;
        logf("fl26mercado: loans of the batch (p_emp level 1 young/prime/veteran %.3f/%.3f/%.3f) -- P(loan) 0x140f2c110 = 100 for the batch's loan offer",
             V.pe[1][0], V.pe[1][1], V.pe[1][2]);
      }
      if (V.pp_on) logf("fl26mercado: paid moves by p_paga %.4f %.4f %.4f %.4f/year%s", V.pp[1], V.pp[2], V.pp[3], V.pp[4], V.pw_on ? ", buyer weighted by squad value profile" : "");
      logf("fl26mercado: window-day batch at the real turnover (levels 1-4: %.3f %.3f %.3f %.3f/year), offers by the game "
           "0x140f29a50 (log %s)", V.p[1], V.p[2], V.p[3], V.p[4], g_vpath);
    }
    if (GD.on) {
      if (!redirect_call(exe_base + S_VEND, st_gv)) return 4;
      for (int i = 0; i < 13; i++) if (!redirect_call(exe_base + S_BLOQ[i], st_gb)) return 4;
      if (GD.prazo) {
        int32_t rel = *(const int32_t*)(p + S_PRAZO + 1);
        if (p[S_PRAZO] != 0xe8 || (int64_t)S_PRAZO + 5 + rel != F_CONCLUI) { GD.prazo = 0; logf("fl26mercado: D1 off -- 0x140f04be4 is not call 0x140ef73d0"); }
        else if (GD.prazo == 3 && (memcmp(p + F_OF_COMPR, SIG_OFC, sizeof SIG_OFC) || memcmp(p + F_IT_CHAVE, SIG_ITC, sizeof SIG_ITC) ||
                                   memcmp(p + F_SOLTA, SIG_SOL, sizeof SIG_SOL))) { GD.prazo = 0; logf("fl26mercado: D1 off -- offer getters not as expected"); }
        else if (!redirect_call(exe_base + S_PRAZO, st_pz)) return 4;
        else logf("fl26mercado: D1 deadline conclusion 0x140f04be4 -- %s", GD.prazo == 1 ? "record only (prazo rows)" : GD.prazo == 3 ?
                  "the human's own renewals are not concluded (HOM-V1L-06), cell mark 2 (REV1012-03)" : "the user's deals are not concluded");
      }
      if (GD.dir) {
        int32_t rel = *(const int32_t*)(p + S_DIRETOR + 1);
        if (p[S_DIRETOR] != 0xe8 || (int64_t)S_DIRETOR + 5 + rel != F_DIRETOR || memcmp(p + F_DIRETOR, SIG_DIR, sizeof SIG_DIR)) {
          GD.dir = 0; logf("fl26mercado: D3 off -- 0x140efc9c9 is not call 0x140ef8e30");
        }
        else if (!redirect_call(exe_base + S_DIRETOR, st_dir)) return 4;
        else {
          if (GD.dir == 2 && GD.dir_piso > 11) {
            unsigned char lim = (unsigned char)GD.dir_piso;
            if (memcmp(p + S_DIR_LIM, SIG_DIR_LIM, sizeof SIG_DIR_LIM) || !put_bytes((unsigned char*)(uintptr_t)(exe_base + S_DIR_LIM + 2), &lim, 1)) {
              GD.dir_piso = 11; logf("fl26mercado: D3 floor kept at 11 -- 0x140ef8edb is not `cmp eax,0xb` as expected");
            }
          }
          if (GD.dir == 2) logf("fl26mercado: D3 sporting director signing for the human 0x140efc9c9 -- blocked from %d players up, signs below "
                                "(floor MERCADO-1012; the human signs; default since MERCADO-FECHO-REV1012)", GD.dir_piso);
          if (GD.dir == 2 && g_pos && !memcmp(p + S_DIR_POS, SIG_DIR_POS, sizeof SIG_DIR_POS) && !memcmp(p + S_DIR_NPL, SIG_DIR_NPL, sizeof SIG_DIR_NPL)) {
            g_dir_npl = *(const int32_t*)(p + S_DIR_NPL + 3);
            logf("fl26mercado: D3 below the floor the director signs in the line in need of the human squad (goalkeeper first "
                 "with fewer than 2; MERC-DIRETOR-GK; table count at block+0x%x)", g_dir_npl);
          }
          else if (GD.dir == 2) logf("fl26mercado: D3 line in need OFF -- %s", g_pos ? "0x140ef8efc/0x140ef8f74 not as expected" : "posicao 0");
          else logf("fl26mercado: D3 sporting director signing for the human 0x140efc9c9 -- recorded (diretor rows)");
        }
      }
      for (int i = 0; i < GD.nub; i++) {
        int ok = 0; for (int j = 0; j < 13; j++) ok |= S_BLOQ[j] == GD.ub[i];
        if (!ok) { logf("fl26mercado: D2 site 0x%llx is not one of the 13 -- ignored", 0x140000000ull + GD.ub[i]); GD.ub[i--] = GD.ub[--GD.nub]; }
      }
      if (GD.nub) logf("fl26mercado: D2 the user's sales are refused at %d site(s) of 0x140f2c750", GD.nub);
      logf("fl26mercado: squad guard on every viability check 0x140f2c750 (AI >= %d, user >= %d, GK %d/%d, lines %d %d %d, "
           "%d%%/half-year; log %s)", GD.min_r, GD.min_u, GD.gk, GD.gk_u, GD.lin[1], GD.lin[2], GD.lin[3], GD.pct, g_gpath);
    }

    if (!g_pos) logf("fl26mercado: need by position off (posicao 0 in fl26mercado_guarda.txt) -- buyers by squad size only");
    else {
      if (g_p3) logf("fl26mercado: process 1 -- 5th gap linha-carente; no need from %d players = the vacancy is not used; "
                     "vetoed positions (5th goalkeeper, 6th at one position, a line above target) left out", P3_FECHA);
      if (V.on && g_pos_ok) logf("fl26mercado: P8 batch -- buyer by squad deficit + need of the player's line/position "
                                  "(weight %d), never a vetoed buyer; goalkeepers of clubs with %d+ drawn x%d", POS_PESO, GK_MAX + 1, GK_EXC);
      else if (V.on) logf("fl26mercado: P8 batch -- need by position OFF (squad guard off: 0x1414c66c0 not checked)");
      if (PW.upg) logf("fl26mercado: MERC-PESO-01 hard veto only for the absurd (5th goalkeeper, %dth at one position, a line %d.%d above "
                       "target); the rest weighs -- a player >= the best of the position + %d (note -%d, gain over the best in the note), "
                       "the surplus of the position drawn x%d; process 1 with 24-29 and no need: opportunity %s (<= %d a day)",
                       PW.pos_duro + 1, PW.linha_dura / 10, PW.linha_dura % 10, PW.upg, PW.pen, PW.exc, PW.opo ? "on" : "off", PW.opo_dia);
      else logf("fl26mercado: MERC-PESO-01 off (upgrade 0) -- every veto of MERC-POSICAO-02");
      logf("fl26mercado: MERC-PESO-01 goalkeeper need only below 2; seller floor on own goalkeepers; process 1 with %d-%d players "
           "staggered (one day of the window, <= %d clubs a day; 0 = every day)", P1_BASE, P3_OPO_MAX - 1, PW.p1_dia);
      if (g_pos_ok && GD.gkc) logf("fl26mercado: an AI buyer with %d goalkeepers takes no other (every deal)", GD.gkc);
      g_m2_ativo = V.on && g_pos_ok && M2.on;
      if (g_m2_ativo) logf("fl26mercado: MERC-OFERTA-01 supply and demand -- listed / reserve price by importance, vacancy and upgrade "
                           "(<= %d purchases, %d upgrade(s) a window, every %d days, below the critical floor every 3 -- MERC-TEMPO-1112), reach by %s; no p_paga/p_emp/K draw; "
                           "process 1 opportunity left to the batch; FORCA_MIN 0-2 -> %d by the lua", M2.ja, M2.up, M2.passo,
                           M2.alcance && g_perfil ? "the country x level profile" : "dom", M2.forca_min);
      else logf("fl26mercado: MERC-OFERTA-01 off (%s) -- the batch's draw", !M2.on ? "oferta_procura 0" : "batch or guard off");
      if (M2.ciclo || GD.livres) logf("fl26mercado: MERC-EMP-1112 %s; free agents per AI club and window <= %d (0 = no cap)", g_m2_ativo && M2.ciclo ?
           "loan cycle off (a club that lent takes no loan, one that borrowed lends no one; the 12th-16th lent only by a squad >= alvo-2), "
           "the contract ending at the window's close listed from its 2nd day" : "off (m2_ciclo 0)", GD.livres);
      if (g_m2_ativo && M2.ciclo >= 2) logf("fl26mercado: MERC-EMP-1112 m2_ciclo 2 -- the player leaving free at the window's close is taken before a loan");
    }
    logf(g_perfil ? "fl26mercado: AI searches of sources 1-7 draw the origin by the buyer's transfer profile (classes 0-7; log %s)"
                  : "fl26mercado: AI searches of sources 1-7 keep to the buyer's country first (classes 0-7; weights by class and division)",
         g_logpath);
  }
  if (flags & 2) {
    unsigned char j[5] = { 0xe9 };
    *(int32_t*)(j + 1) = (int32_t)((int64_t)(uintptr_t)st_stage - (int64_t)(exe_base + S_STAGE + 5));
    if (!put_bytes((unsigned char*)(uintptr_t)(exe_base + S_STAGE), j, 5)) return 4;
    logf("fl26mercado: queue 3 (classes 0-2) runs layers 2, 3, 4 one per day");
  }
  return 0;
}

__declspec(dllexport) int fl26_mercado_log(char* out, int cap)
{
  int n = g_log_len; if (n > cap - 1) n = cap - 1; if (n < 0) n = 0;
  memcpy(out, g_log, n); out[n] = 0;
  g_log_len = 0;
  return n;
}

__declspec(dllexport) int fl26_mercado_stats(uint64_t* out, int cap)
{
  uint64_t v[15] = { ST.searches, ST.passes2, ST.passes3, ST.chosen[1], ST.chosen[2], ST.chosen[3], ST.empty, ST.r11,
                     ST.mismatch, ST.nolv, ST.livre, ST.eco, ST.eco_refused, ST.pais, ST.recuo };
  int n = cap < 15 ? cap : 15;
  memcpy(out, v, 8 * n);
  return n;
}

__declspec(dllexport) const uint8_t* fl26_mercado_peso(void) { return &PESO[0][0][0]; }
