#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <io.h>
#include "fl26_layout.h"
#include "fl26savedir.h"

#define DISP_RVA     0x0f7e320
#define DISP_LEN     15
#define CLOSE_CALL   0x133de4a
#define CLOSE_RVA    0x133c7e0
#define OWNER_RVA    0x3705e10
#define PREC_RVA     0x14bb2a0
#define OVR_RVA      0x15130f0
#define PGET_RVA     0x14c66c0
#define RANKFIND_RVA 0x0de2310
#define RANK_SITE    0x0f2c17e
#define REG_RVA      0x14bb000
#define STAND_RVA    0x1579b90
#define STANDP_RVA   0x1579ba0
#define MONEY_DAY    0x133c535
#define MONEY_CLOSE  0x133cbf6
#define PCOUNT_A     0x0f59379
#define PCOUNT_B     0x1567f56
#define BLKSIZE_RVA  0x14b6f72
#define SAL_RVA      0x15683b0
#define ESP_RVA      0x0eedd80
#define ESP_LEN      14

#define S        0x17c
#define P_ID     0x30
#define P_AGE    0x1c
#define P_CLUB   0x12c
#define P_FLAGS  0x14a
#define P_LOAN   0x160
#define P_SAL    0x15c
#define P_CONTR  0x138
#define P_NAT    0x144
#define P_F7     0x13c
#define M_NONCE  0x20
#define M_STATE  0x38
#define NSLOT    16384
#define SLOT(h)  ((h) & 0x3fffu)
#define HVALID(h) ((h) != 0xffffffffu && ((h) >> 14))

#pragma pack(push, 1)
typedef struct { uint32_t pid; uint8_t rd, ri, amb, sat, ema, lvl, ovr, flags; } ent1_t;

#define SLOT_NOVO 0xfffe
typedef struct { uint32_t pid; uint8_t rd, ri, amb, sat, ema, lvl, ovr, flags;
                 uint16_t seed, slot; uint8_t ten, livre, inter, melhor, idade, ovr12; int16_t h; } ent_t;
typedef struct { uint32_t h; uint16_t r, hist, r0, res; } crep_t;
typedef struct { uint16_t rid, l, l0; } lrep_t;
typedef struct { char magic[8]; uint32_t versao, tam, nonce, ym, n, check, res[2]; } hdr_t;
#pragma pack(pop)
typedef struct { int idade, ovr, forca, share, lvl, div, cls, pos, camp; } in_t;

#define MAGIC   "FL27JOGD"
#define VERSAO  2
#define NLIG    2048
#define CLUB_BYTES ((uint32_t)(NSLOT * sizeof(crep_t)))
#define LIG_BYTES  ((uint32_t)(NLIG * sizeof(lrep_t)))
#define REG_MAX 10
#define REG_FICA 6
#define K_MAX   36

typedef int      (*disp_fn)(uint64_t pid, uint32_t comprador);
typedef uint64_t (*fn1)(void*);
typedef void*    (*prec_fn)(void* blk, uint64_t pid);
typedef uint8_t  (*ovr_fn)(void* rec, int* pos, int modo);
typedef char     (*pget_fn)(void* rec, int idx, int* out);
typedef void*    (*rank_fn)(void* tab, const uint32_t* h);
typedef void*    (*reg_fn)(void* blk, unsigned id);
typedef unsigned char* (*stand_fn)(uint32_t rid);

static uint64_t g_base;
static int g_modo = 1;
static disp_fn g_tr_disp; static unsigned char* g_stub;
static prec_fn f_prec; static ovr_fn f_ovr; static pget_fn f_pget; static rank_fn f_rank; static reg_fn f_reg;
static stand_fn f_stand, f_standp;
static uint32_t o_money, o_pcount, o_rank; static int g_layout;
static unsigned char* g_test_blk; static char g_test_dir[512];

static ent_t* g_e; static uint32_t g_n, g_cap;
typedef int (*hype_fn)(int h, int sat, int ovr, int ovr12, int idade, int rclube, int hist);
static hype_fn f_hype; static int g_hype_teste;
static uint32_t g_nonce, g_ym; static int g_ready;
static uint16_t g_lrid[NLIG]; static uint8_t g_ldiv[NLIG]; static int g_nl;
typedef struct { uint32_t h; uint8_t div, cls, pos, camp, forca, lvl, epos, res; uint16_t lk; } clube_t;
static clube_t g_c[NSLOT];

typedef int32_t (*sal_fn)(uint64_t pid, uint32_t clube);
typedef int     (*ccls_fn)(uint32_t h, int32_t* out6);
static sal_fn f_sal; static ccls_fn f_ccls;
static crep_t g_cr[NSLOT]; static lrep_t g_lr[NLIG]; static int g_rep_ok;
static uint16_t g_lmem[NLIG][48]; static uint8_t g_lpos[NLIG][48], g_lcnt[NLIG];
#define SQ 24
static uint8_t g_sq[NSLOT][SQ], g_sqg[NSLOT][3], g_nsq[NSLOT], g_nsqg[NSLOT], g_forca[NSLOT];
static uint32_t g_hsq[NSLOT]; static int g_sq_ok;
static uint16_t* g_tpais;
static uint8_t g_pconf[512];
static struct { int salario, humano; } CFG = { 1, 60 };
static char g_reptsv[MAX_PATH]; static FILE* g_rf;
typedef int (*esp_fn)(uint64_t pid, uint32_t clube);

static uint32_t g_mq[5], g_ma[5], g_mr[10], g_rico, g_menor, g_esp_n; static int64_t g_esp_sum;

static char g_log[8192]; static long g_log_len;
static char g_tsv[MAX_PATH]; static FILE* g_tf;
static uint32_t g_stat[8];
static int64_t g_dsum; static uint32_t g_dn, g_dbig;

static const uint8_t AMB_IDADE[64] = { 72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,72,85,95,99,100,100,97,94,86,81,75,69,61,56,51,55,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51,51 };
static const uint8_t DIVW[6] = { 0, 95, 65, 40, 25, 15 };

static void elog(const char* fmt, ...)
{
  char line[320]; va_list ap; va_start(ap, fmt);
  int n = vsnprintf(line, sizeof line - 1, fmt, ap); va_end(ap);
  if (n < 0) return; if (n > (int)sizeof line - 2) n = sizeof line - 2;
  line[n++] = '\n';
  if (g_log_len + n < (long)sizeof g_log) { memcpy(g_log + g_log_len, line, n); g_log_len += n; }
}

static void tsv(const char* fmt, ...)
{
  if (!g_tsv[0]) return;
  if (!g_tf) {
    g_tf = fl26_u8open(g_tsv, L"ab"); if (!g_tf) { g_tsv[0] = 0; return; }
    fseek(g_tf, 0, SEEK_END);
    if (ftell(g_tf) == 0)
      fprintf(g_tf, "tipo\tmes\tchave\tjogadores\tcom_clube\tiniciados\tpassos\trd_med\tri_med\tsat_med\tema_med\tsat_lt30\tsat_gt70\t"
                    "dsat_ge10\tdrep_ge5\tdisp_n\tdisp_delta_med\tdisp_ge10\tus_varredura\tus_arquivo\n"
                    "#mov\tmes\tpid\tidade\tovr\tforca\tclube\tshare\tema\tsat_antes\tsat\trd_antes\trd\tri_antes\tri\tamb\tlvl\n");
  }
  va_list ap; va_start(ap, fmt); vfprintf(g_tf, fmt, ap); va_end(ap);
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int aprox(int x, int alvo, int den, int k)
{
  for (int i = 0; i < k && x != alvo; i++) { int d = alvo - x; x += d > 0 ? (d + den - 1) / den : -((-d + den - 1) / den); }
  return x;
}

__declspec(dllexport) int fl26_jogador_share(int gk, int rank)
{
  if (gk) return rank == 1 ? 92 : rank == 2 ? 8 : 2;
  return rank <= 10 ? 89 - rank : rank <= 13 ? 50 : rank <= 16 ? 30 : rank <= 20 ? 15 : 5;
}

__declspec(dllexport) int fl26_jogador_nivel(int cls, int div)
{
  int c = clampi(cls, 0, 9) * 10 + 5;
  return div > 0 ? (c * 6 + DIVW[div > 5 ? 5 : div] * 4) / 10 : c;
}

static void passo1(ent_t* e, const in_t* in)
{
  int ini = !(e->flags & 1), k = 1;
  int ema = ini ? in->share : aprox(e->ema, in->share, 4, k);
  int c = clampi(in->cls, 0, 9) * 100 / 9, pos = clampi(in->pos, 0, 100);
  int dw = in->div > 0 ? DIVW[in->div > 5 ? 5 : in->div] : clampi(in->cls * 10 + 10, 10, 100);
  int tdom = dw * (30 + 45 * ema / 100 + 15 * c / 100 + 10 * pos / 100) / 100 + (in->camp ? 8 * ema / 100 : 0);
  int tint = (clampi(in->cls, 0, 9) * 10 + 10) * (35 + 45 * ema / 100 + 20 * pos / 100) / 100 + (in->camp && in->div == 1 ? 6 * ema / 100 : 0);
  int rd = ini ? clampi(tdom, 0, 100) : aprox(e->rd, clampi(tdom, 0, 100), 6, k);
  int ri = ini ? clampi(tint, 0, 100) : aprox(e->ri, clampi(tint, 0, 100), 6, k);
  int d = in->forca > 0 ? in->ovr - in->forca : 0;
  int amb = clampi(AMB_IDADE[clampi(in->idade, 0, 63)] * 8 / 10 + 2 * clampi(d, -10, 10) + (ri - 50) / 5, 5, 100);
  int E = d >= 0 ? 85 : d >= -4 ? 65 : d >= -8 ? 40 : d >= -14 ? 20 : 8;
  if (in->idade <= 20) E = E * 6 / 10; else if (in->idade >= 34) E = E * 8 / 10;
  if (in->forca <= 0) E = 0;
  int tsat = 50 + (ema - E) * 7 / 10 - (d >= 5 ? (d - 4) * 2 * amb / 100 : 0);
  tsat = clampi(tsat, 0, 100);
  e->ema = (uint8_t)ema; e->rd = (uint8_t)rd; e->ri = (uint8_t)ri; e->amb = (uint8_t)amb;
  e->sat = (uint8_t)(ini ? tsat : aprox(e->sat, tsat, 3, k));
  e->lvl = (uint8_t)clampi(in->lvl, 0, 100); e->ovr = (uint8_t)clampi(in->ovr, 0, 255); e->flags |= 1;
}

__declspec(dllexport) void fl26_jogador_passo(ent_t* e, const in_t* in, int meses)
{
  int k = (e->flags & 1) ? clampi(meses, 1, K_MAX) : 1;
  for (int j = 0; j < k; j++) passo1(e, in);
}

__declspec(dllexport) int fl26_jogador_vontade(int v, int amb, int sat, int lvl_atual, int lvl_comprador, int mesmo_clube)
{
  int t = mesmo_clube ? -(50 - sat) * 4 / 10 : (lvl_comprador - lvl_atual) * amb * 3 / 1000 + (50 - sat) * 4 / 10;
  return clampi(v + clampi(t, -25, 25), 0, 100);
}

enum { T_ESP, T_FIN, T_MIN, T_DEV, T_LEAL, T_CASA, T_RISCO, T_FLEX, T_SEG, T_PAC, T_CONSC, NT };
enum { D_ESP, D_FIN, D_MIN, D_DEV, D_LEAL, D_CASA, D_RISCO, D_FLEX, D_SEG, D_PAC, D_CONSC, ND };

enum { C_ESP, C_MIN, C_SAL, C_GEO, C_LEAL, C_CONTR, C_URG, C_INSAT, NC };

static const int MOTIVO_DE[NC] = { 1, 2, 3, 4, 5, 7, 8, 9 };

static uint64_t mix64(uint64_t x)
{
  x += 0x9e3779b97f4a7c15ull; x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull; x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
  return x ^ (x >> 31);
}

__declspec(dllexport) void fl26_jogador_tracos(uint32_t pid, uint32_t seed, int32_t* t)
{
  uint64_t a = mix64(((uint64_t)pid << 16) ^ seed), w[3] = { a, mix64(a), mix64(a ^ 0x5bd1e995u) };
  for (int i = 0; i < NT; i++) {
    unsigned b0 = (unsigned)(w[(2 * i) / 8] >> (8 * ((2 * i) % 8))) & 0xff, b1 = (unsigned)(w[(2 * i + 1) / 8] >> (8 * ((2 * i + 1) % 8))) & 0xff;
    t[i] = (int)((b0 + b1) * 100 / 510);
  }
}

__declspec(dllexport) void fl26_jogador_dimensoes(const int32_t* t, int idade, int amb, int ten, int f7, int ri, int32_t* d)
{
  int v = idade >= 30 ? idade - 29 : 0;
  d[D_ESP] = clampi(amb + (t[T_ESP] - 50) * 6 / 10, 0, 100);
  d[D_FIN] = clampi(t[T_FIN] + (idade >= 28 ? (idade - 27) * 2 < 16 ? (idade - 27) * 2 : 16 : 0) - (idade <= 21 ? 8 : 0), 0, 100);
  d[D_MIN] = clampi(t[T_MIN] * 7 / 10 + 15 + v * 3 + (idade <= 21 ? 5 : 0), 0, 100);
  d[D_DEV] = idade <= 23 ? clampi(t[T_DEV] / 2 + (24 - idade) * 6, 0, 100) : 0;
  d[D_LEAL] = clampi(t[T_LEAL] * 4 / 10 + clampi(f7, 0, 127) * 30 / 127 + (ten < 60 ? ten : 60) / 3, 0, 100);
  d[D_CASA] = clampi(t[T_CASA] * 7 / 10 + v * 4, 0, 100);
  d[D_RISCO] = clampi(t[T_RISCO] - v * 3 + (idade <= 23 ? 10 : 0), 0, 100);
  d[D_FLEX] = t[T_FLEX];
  d[D_SEG] = clampi(t[T_SEG] * 7 / 10 + v * 5, 0, 100);
  d[D_PAC] = t[T_PAC];
  d[D_CONSC] = clampi(t[T_CONSC] * 6 / 10 + ri * 4 / 10, 0, 100);
}

typedef struct {
  int32_t idade, ovr, ovr12, forca_a, forca_b, gk;
  int32_t rd, ri, amb, sat, ema, ten, livre, inter, melhor, f7;
  int32_t ctx;
  int32_t livre_flag;
  int32_t ra, rb, la, lb;
  int32_t perf_b;
  int32_t minb;
  int32_t sal_a, sal_b, sal_of;
  int32_t dist_a, dist_b;
  int32_t meses_contrato, anos;
  uint32_t pid, seed;
} cand_t;
typedef struct {
  int32_t p1000, u10, motivo, pedido, minimo, anos_min, anos_max, luvas, papel, poder;
  int32_t comp10[NC];
} res_t;

static double clampd(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }

__declspec(dllexport) int fl26_jogador_util(const cand_t* c, res_t* r)
{
  int32_t t[NT], d[ND];
  memset(r, 0, sizeof *r);
  fl26_jogador_tracos(c->pid, c->seed, t);
  fl26_jogador_dimensoes(t, c->idade, c->amb, c->ten, c->f7, c->ri, d);
  int livre = c->livre_flag != 0, ctx = c->ctx;

  double pw = 30 + clampi(c->ovr - c->forca_b, -10, 10) * 2 + (c->ri - 40) * 0.3 + (c->rd - 40) * 0.15;
  if (!livre && ctx != 3) pw += c->meses_contrato <= 6 ? 12 : c->meses_contrato <= 12 ? 6 : 0;
  if (ctx == 3) pw += clampi(c->ovr - c->forca_a, -5, 10) * 1.5;
  pw += (c->inter < 4 ? c->inter : 4) * 4;
  pw += clampi(c->ovr - c->ovr12, -5, 5) * 2;
  if (c->idade >= 31) pw -= (c->idade - 30) * 2;
  if (c->sat < 50 && ctx != 3) pw -= (50 - c->sat) * 0.1;
  if (livre) pw -= c->livre * (100 - d[D_PAC]) / 100.0 * 4;
  pw += d[D_CONSC] / 10.0 - 5;
  pw = clampd(pw, 0, 100);
  double m = (0.85 + pw * 0.0065) * (0.9 + d[D_FIN] / 500.0);
  if (livre) m *= clampd(1.2 - c->livre * (0.03 + (100 - d[D_PAC]) * 0.0007), 0.7, 1.2);
  double base = c->sal_b > 0 ? c->sal_b : c->sal_a > 0 ? c->sal_a : 1;
  double pedido = base * m;
  double urg = livre ? clampd(c->livre * (100 - d[D_PAC]) / 100.0 * 2.5, 0, 20) : 0;
  double minimo = pedido * (1 - d[D_FLEX] / 250.0 - urg / 100.0);
  if (minimo < base * 0.5) minimo = base * 0.5;
  r->poder = (int)pw; r->pedido = (int)(pedido + 0.5); r->minimo = (int)(minimo + 0.5);
  int amin = c->idade <= 23 ? 3 : c->idade <= 29 ? 2 : c->idade <= 32 ? 2 : 1;
  int amax = c->idade <= 29 ? 5 : c->idade <= 32 ? 3 : 2;
  if (d[D_SEG] > 60 && amin < amax) amin++;
  r->anos_min = amin; r->anos_max = amax;
  r->luvas = (livre || (ctx != 3 && c->meses_contrato <= 6)) ? (int)(pedido * pw / 200.0) : 0;
  r->papel = d[D_MIN] > 60 && c->ovr >= c->forca_b ? 0 : d[D_MIN] > 40 ? 1 : 3;

  double comp[NC] = { 0 };
  double fa = 0.6 + 0.4 * c->ema / 100.0, fb = 0.6 + 0.4 * c->minb / 100.0;
  double of = c->sal_of > 0 ? c->sal_of : c->sal_b > 0 ? c->sal_b : base;
  double ref = livre ? pedido : (c->sal_a > 0 ? c->sal_a : base);
  double lr = clampd(log(of / (ref > 1 ? ref : 1)), -1.6, 1.6);
  double ubase = 4;
  if (ctx == 3) {
    comp[C_ESP] = -d[D_ESP] / 100.0 * clampi(c->ovr - c->forca_a - 3, 0, 15) * 1.5;
    comp[C_SAL] = d[D_FIN] / 100.0 * 28 * clampd(log(of / (pedido > 1 ? pedido : 1)), -1.6, 1.6);
    comp[C_LEAL] = d[D_LEAL] / 100.0 * 12;
    comp[C_CONTR] = d[D_SEG] / 100.0 * 6;
    comp[C_INSAT] = (c->sat - 50) * 0.4;
    ubase = 6;
  } else {
    double esp = d[D_ESP] / 100.0 * (0.9 * (c->rb * fb - c->ra * fa) / 10.0 + 0.5 * (c->lb * fb - c->la * fa) / 10.0 + 0.05 * c->perf_b);
    double dev = d[D_DEV] / 100.0 * 0.25 * ((double)c->minb * c->lb - (double)c->ema * c->la) / 1000.0;
    double wmin = ctx == 4 ? 0.6 : 0.45;
    comp[C_ESP] = (ctx == 4 ? 0.5 : 1.0) * esp + dev;
    comp[C_MIN] = d[D_MIN] / 100.0 * wmin * (c->minb - (livre ? 50 : c->ema));
    comp[C_SAL] = ctx == 4 ? 0 : d[D_FIN] / 100.0 * 28 * lr;
    if (ctx != 4 && of < minimo) comp[C_SAL] -= (1 - of / minimo) * 60;
    comp[C_GEO] = -d[D_CASA] / 100.0 * (1 - d[D_RISCO] / 150.0) * 7 * (c->dist_b - c->dist_a);
    comp[C_LEAL] = livre || ctx == 4 ? 0 : -d[D_LEAL] / 100.0 * 10;
    comp[C_CONTR] = livre ? 0 : c->meses_contrato <= 6 ? 4 : c->meses_contrato <= 12 ? 2 : 0;
    comp[C_URG] = livre ? urg + 3 : 0;
    comp[C_INSAT] = (50 - c->sat) * 0.25;
    if (c->anos > 0 && (c->anos < amin || c->anos > amax)) comp[C_CONTR] -= d[D_SEG] / 100.0 * 8 * (c->anos < amin ? amin - c->anos : c->anos - amax);
  }
  double u = ubase;
  int mn = 0, mx = 0;
  for (int i = 0; i < NC; i++) {
    u += comp[i]; r->comp10[i] = (int)(comp[i] * 10);
    if (comp[i] < comp[mn]) mn = i;
    if (comp[i] > comp[mx]) mx = i;
  }
  double p = 1 / (1 + exp(-u / 8));
  r->u10 = (int)(u * 10); r->p1000 = (int)(p * 1000 + 0.5);
  r->motivo = MOTIVO_DE[u < 0 ? mn : mx];
  return 1;
}

__declspec(dllexport) int fl26_jogador_rep_alvo(int hist, int hnow, int pos, int epos, int camp, int tit)
{
  int t = (hist + hnow) / 2;
  if (pos >= 0 && epos >= 0) t += 18 * (pos - epos) / 10;
  if (camp && epos >= 0) t += 120 * (100 - epos) / 100;
  if (tit) t += 40 * (1000 - hist) / 1000;
  return clampi(t, 0, 1000);
}
__declspec(dllexport) void fl26_jogador_rep_passo(int32_t* io, int hnow, int pos, int epos, int camp, int tit, int meses)
{
  for (int k = 0; k < (meses < 1 ? 1 : meses); k++) {
    int alvo = fl26_jogador_rep_alvo(io[1], hnow, pos, epos, camp, tit);
    io[0] = aprox(io[0], alvo, 18, 1);
    io[1] = aprox(io[1], io[0], 60, 1);
  }
}

static unsigned char* block(void)
{
  if (g_test_blk) return g_test_blk;
  unsigned char* owner = *(unsigned char**)(uintptr_t)(g_base + OWNER_RVA);
  return owner ? *(unsigned char**)(owner + 0x48) : 0;
}

static int layout(void)
{
  if (g_test_blk) return 1;
  if (g_layout) return g_layout;
  uint32_t a = fl26_layout_u32(g_base, MONEY_DAY), b = fl26_layout_u32(g_base, MONEY_CLOSE);
  uint32_t c = fl26_layout_u32(g_base, PCOUNT_A), d = fl26_layout_u32(g_base, PCOUNT_B);
  uint32_t r = fl26_layout_u32(g_base, RANK_SITE + 3);
  uint32_t lim = *(unsigned char*)(uintptr_t)(g_base + BLKSIZE_RVA) == 0xba ? fl26_layout_u32(g_base, BLKSIZE_RVA + 1) : 0x1877068;
  if (a != b || c != d || a < 0x1000000 || a >= lim || c >= lim || r >= lim) {
    elog("fl26jogador: deslocamentos incoerentes (money %x/%x, jogadores %x/%x, classes %x, bloco %x): parado", a, b, c, d, r, lim);
    return g_layout = -1;
  }
  o_money = a; o_pcount = c; o_rank = r;
  return g_layout = 1;
}

static int cls_of(unsigned char* blk, uint32_t h)
{
  uint32_t key = h;
  unsigned char* e = (unsigned char*)f_rank(blk + o_rank, &key);
  int c = e ? e[0xe] : 0;
  return c > 9 ? 9 : c;
}

static int nivel_de(unsigned char* blk, uint32_t h)
{
  if (!HVALID(h)) return 0;
  clube_t* c = &g_c[SLOT(h)];
  return fl26_jogador_nivel(cls_of(blk, h), c->h == h ? c->div : 0);
}

static void clubes(unsigned char* blk)
{
  memset(g_c, 0, sizeof g_c); memset(g_lcnt, 0, sizeof g_lcnt);
  for (int s = 0; s < NSLOT; s++) g_c[s].lk = 0xffff;
  for (int k = 0; k < g_nl; k++) {
    unsigned char* reg = (unsigned char*)f_reg(blk, g_lrid[k]);
    if (!reg || *(uint16_t*)reg != g_lrid[k]) continue;
    unsigned char* t = f_stand(g_lrid[k]); int ant = 0;
    if (t && *(uint32_t*)(t + 0x3c0) > 0 && ((*(uint32_t*)(t + 4) + 1) & ~1u) == 0) { t = f_standp(g_lrid[k]); ant = 1; }
    if (!t) continue;
    uint32_t rows = *(uint32_t*)(t + 0x3c0); if (rows > 48) rows = 48;
    uint32_t hs[48]; int nv = 0;
    for (uint32_t i = 0; i < rows; i++) {
      unsigned char* row = t + i * 20;
      if (*(int32_t*)(row + 4) == -1 || !HVALID(*(uint32_t*)row)) continue;
      hs[nv++] = *(uint32_t*)row;
    }
    for (int i = 0; i < nv; i++) {
      clube_t* c = &g_c[SLOT(hs[i])];
      uint8_t pos = (uint8_t)(nv > 1 ? 100 - 100 * i / (nv - 1) : 100);
      g_lmem[k][g_lcnt[k]] = (uint16_t)SLOT(hs[i]); g_lpos[k][g_lcnt[k]] = pos; g_lcnt[k]++;
      if (c->h == hs[i] && c->div && c->div <= g_ldiv[k]) continue;
      c->h = hs[i]; c->div = g_ldiv[k]; c->lk = (uint16_t)k;
      c->pos = pos; c->camp = (uint8_t)(ant && i == 0);
    }
  }
}

static uint32_t fnv(const void* p, size_t n, uint32_t h)
{
  const unsigned char* b = (const unsigned char*)p;
  for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; }
  return h;
}
static uint32_t checksum(const hdr_t* h, const void* pay)
{
  uint32_t k[3] = { h->nonce, h->ym, h->n };
  return fnv(pay, h->tam, fnv(k, sizeof k, 2166136261u));
}

static int side_path(uint32_t nonce, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-mercado-%08x.bin", d, nonce);
  return 1;
}

typedef struct { long fim_bom; int nreg; long off[64]; uint32_t ym[64], n[64], ver[64], tam[64]; int ok[64]; } scan_t;

static int tam_ok(const hdr_t* h)
{
  if (h->versao == 1) return h->tam == h->n * sizeof(ent1_t);
  if (h->versao == 2) return h->tam == h->n * sizeof(ent_t) + CLUB_BYTES + LIG_BYTES;
  return 0;
}

static void varrer_arquivo(FILE* f, uint32_t nonce, scan_t* s, int conferir)
{
  memset(s, 0, sizeof *s);
  static unsigned char* buf; static size_t bcap;
  hdr_t h; long pos = 0;
  while (fread(&h, sizeof h, 1, f) == 1) {
    if (memcmp(h.magic, MAGIC, 8) || h.tam > (64u << 20)) break;
    if (!tam_ok(&h)) {
      if (fseek(f, h.tam, SEEK_CUR)) break;
      pos += sizeof h + h.tam; s->fim_bom = pos; continue;
    }
    if (conferir) {
      if (bcap < h.tam) { free(buf); buf = (unsigned char*)malloc(h.tam); bcap = buf ? h.tam : 0; if (!buf) break; }
      if (fread(buf, 1, h.tam, f) != h.tam) break;
    } else {
      if (fseek(f, 0, SEEK_END) || ftell(f) < pos + (long)sizeof h + (long)h.tam) break;
      fseek(f, pos + (long)sizeof h + (long)h.tam, SEEK_SET);
    }
    int i = s->nreg < 64 ? s->nreg : 63;
    if (s->nreg >= 64) { memmove(s->off, s->off + 1, 63 * sizeof(long)); memmove(s->ym, s->ym + 1, 63 * 4); memmove(s->n, s->n + 1, 63 * 4); memmove(s->ver, s->ver + 1, 63 * 4); memmove(s->tam, s->tam + 1, 63 * 4); memmove(s->ok, s->ok + 1, 63 * sizeof(int)); }
    s->off[i] = pos; s->ym[i] = h.ym; s->n[i] = h.n; s->ver[i] = h.versao; s->tam[i] = h.tam;
    s->ok[i] = h.nonce == nonce && (!conferir || h.check == checksum(&h, buf));
    if (s->nreg < 64) s->nreg++;
    pos += sizeof h + h.tam; s->fim_bom = pos;
  }
}

static int garante_cap(uint32_t n)
{
  if (n <= g_cap) return 1;
  ent_t* e = (ent_t*)realloc(g_e, (size_t)n * sizeof(ent_t));
  if (!e) return 0;
  memset(e + g_cap, 0, (size_t)(n - g_cap) * sizeof(ent_t));
  g_e = e; g_cap = n; return 1;
}

static int carregar(uint32_t nonce, uint32_t want, uint32_t* lido)
{
  char p[700]; *lido = 0;
  if (!side_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"rb"); if (!f) return 0;
  scan_t s; varrer_arquivo(f, nonce, &s, 1);
  int best = -1;
  for (int i = 0; i < s.nreg; i++) {
    if (!s.ok[i] || s.ym[i] > want) continue;
    if (best < 0 || s.ym[i] >= s.ym[best]) best = i;
  }
  int ok = 0;
  if (best >= 0 && garante_cap(s.n[best]) && !fseek(f, s.off[best] + (long)sizeof(hdr_t), SEEK_SET)) {
    memset(g_e, 0, (size_t)g_cap * sizeof(ent_t));
    uint32_t n = s.n[best];
    if (s.ver[best] == 1) {
      ent1_t* v = (ent1_t*)malloc((size_t)n * sizeof(ent1_t));
      ok = v && fread(v, sizeof(ent1_t), n, f) == n;
      for (uint32_t i = 0; ok && i < n; i++) {
        memcpy(&g_e[i], &v[i], sizeof(ent1_t));
        if (!v[i].pid) continue;
        g_e[i].seed = (uint16_t)(fnv(&v[i].pid, 4, fnv(&nonce, 4, 2166136261u)) | 1);
        g_e[i].slot = SLOT_NOVO; g_e[i].ten = 24;
      }
      free(v);
      g_rep_ok = 0;
    } else {
      static lrep_t lr[NLIG];
      ok = fread(g_e, sizeof(ent_t), n, f) == n && fread(g_cr, sizeof(crep_t), NSLOT, f) == NSLOT && fread(lr, sizeof(lrep_t), NLIG, f) == NLIG;
      memset(g_lr, 0, sizeof g_lr);
      for (int k = 0; ok && k < g_nl; k++) {
        g_lr[k].rid = g_lrid[k];
        for (int j = 0; j < NLIG; j++) if (lr[j].rid == g_lrid[k] && lr[j].l) { g_lr[k] = lr[j]; break; }
      }
      g_rep_ok = ok;
    }
    if (ok) *lido = s.ym[best];
    else { memset(g_e, 0, (size_t)g_cap * sizeof(ent_t)); memset(g_cr, 0, sizeof g_cr); g_rep_ok = 0; }
  }
  fclose(f);
  return ok;
}

static int escrever_reg(FILE* f, uint32_t nonce, uint32_t ym, const ent_t* e, uint32_t n)
{
  hdr_t h; memset(&h, 0, sizeof h);
  memcpy(h.magic, MAGIC, 8); h.versao = VERSAO; h.tam = n * sizeof(ent_t) + CLUB_BYTES + LIG_BYTES; h.nonce = nonce; h.ym = ym; h.n = n;
  h.res[0] = NSLOT; h.res[1] = NLIG;
  for (int k = 0; k < g_nl; k++) g_lr[k].rid = g_lrid[k];
  uint32_t k3[3] = { h.nonce, h.ym, h.n };
  h.check = fnv(g_lr, LIG_BYTES, fnv(g_cr, CLUB_BYTES, fnv(e, (size_t)n * sizeof(ent_t), fnv(k3, sizeof k3, 2166136261u))));
  return fwrite(&h, sizeof h, 1, f) == 1 && fwrite(e, sizeof(ent_t), n, f) == n && fwrite(g_cr, sizeof(crep_t), NSLOT, f) == NSLOT &&
         fwrite(g_lr, sizeof(lrep_t), NLIG, f) == NLIG;
}

static int gravar(uint32_t nonce, uint32_t ym)
{
  char p[700], q[720];
  if (!side_path(nonce, p, sizeof p)) return 0;
  scan_t s; memset(&s, 0, sizeof s);
  FILE* f = fl26_u8open(p, L"r+b");
  if (f) varrer_arquivo(f, nonce, &s, 0);
  if (f && s.nreg >= REG_MAX) {
    snprintf(q, sizeof q, "%s.tmp", p);
    FILE* g = fl26_u8open(q, L"wb"); int ok = g != 0;
    int ini = s.nreg > REG_FICA ? s.nreg - REG_FICA : 0;
    for (int i = ini; ok && i < s.nreg; i++) {
      if (!s.ok[i]) continue;
      size_t tam = sizeof(hdr_t) + (size_t)s.tam[i];
      unsigned char* b = (unsigned char*)malloc(tam);
      ok = b && !fseek(f, s.off[i], SEEK_SET) && fread(b, 1, tam, f) == tam && fwrite(b, 1, tam, g) == tam;
      free(b);
    }
    ok = ok && escrever_reg(g, nonce, ym, g_e, g_n);
    if (g) ok = fclose(g) == 0 && ok;
    fclose(f);
    if (ok && fl26_u8move(q, p)) return 1;
    elog("fl26jogador: compactacao falhou (%s): arquivo anterior mantido", p);
    f = fl26_u8open(p, L"r+b"); if (f) varrer_arquivo(f, nonce, &s, 0);
  }
  if (!f) { f = fl26_u8open(p, L"wb"); memset(&s, 0, sizeof s); }
  if (!f) { elog("fl26jogador: nao gravou %s", p); return 0; }
  fflush(f);
  if (_chsize(_fileno(f), s.fim_bom)) { fclose(f); return 0; }
  fseek(f, 0, SEEK_END);
  int ok = escrever_reg(f, nonce, ym, g_e, g_n);
  ok = fclose(f) == 0 && ok;
  return ok;
}

static int cmp_u64(const void* a, const void* b) { uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b; return (x > y) - (x < y); }

typedef struct { uint32_t i; int dsum; uint8_t sat, rd, ri; } mov_t;

static uint64_t* g_key; static uint8_t *g_ov, *g_gk, *g_share; static uint32_t g_kcap, g_nk;
static uint8_t g_ccls[NSLOT], g_clvl[NSLOT];

static int elencos(unsigned char* blk, uint32_t n)
{
  if (g_kcap < n) {
    free(g_key); free(g_ov); free(g_gk); free(g_share);
    g_key = (uint64_t*)malloc((size_t)n * 8); g_ov = (uint8_t*)malloc(n); g_gk = (uint8_t*)malloc(n); g_share = (uint8_t*)malloc(n);
    g_kcap = g_key && g_ov && g_gk && g_share ? n : 0; if (!g_kcap) return 0;
  }
  uint32_t nk = 0;
  for (uint32_t i = 0; i < n; i++) {
    unsigned char* r = blk + (size_t)i * S;
    uint32_t h = *(uint32_t*)(r + P_CLUB);
    g_ov[i] = 0; g_gk[i] = 0;
    if (!*(uint32_t*)(r + P_ID) || !HVALID(h)) continue;
    int pos = 13, rp = -1;
    g_ov[i] = f_ovr(r, &pos, 2);
    f_pget(r, 0, &rp); g_gk[i] = rp == 0;
    g_key[nk++] = ((uint64_t)SLOT(h) << 40) | ((uint64_t)(255 - g_ov[i]) << 32) | i;
  }
  qsort(g_key, nk, 8, cmp_u64);
  g_nk = nk;
  memset(g_share, 0, n); memset(g_forca, 0, sizeof g_forca); memset(g_nsq, 0, sizeof g_nsq); memset(g_nsqg, 0, sizeof g_nsqg);
  memset(g_hsq, 0, sizeof g_hsq);
  for (uint32_t a = 0; a < nk;) {
    uint32_t sl = (uint32_t)(g_key[a] >> 40), b = a, rg = 0, ro = 0, s11 = 0, m11 = 0;
    while (b < nk && (uint32_t)(g_key[b] >> 40) == sl) b++;
    for (uint32_t j = a; j < b; j++) {
      uint32_t i = (uint32_t)g_key[j];
      if (m11 < 11) { s11 += g_ov[i]; m11++; }
      g_share[i] = (uint8_t)fl26_jogador_share(g_gk[i], g_gk[i] ? ++rg : ++ro);
      if (g_gk[i]) { if (g_nsqg[sl] < 3) g_sqg[sl][g_nsqg[sl]++] = g_ov[i]; }
      else if (g_nsq[sl] < SQ) g_sq[sl][g_nsq[sl]++] = g_ov[i];
    }
    g_forca[sl] = (uint8_t)(m11 ? (s11 + m11 / 2) / m11 : 0);
    uint32_t h = *(uint32_t*)(blk + (size_t)(uint32_t)g_key[a] * S + P_CLUB);
    g_hsq[sl] = h; g_ccls[sl] = (uint8_t)cls_of(blk, h);
    g_clvl[sl] = (uint8_t)fl26_jogador_nivel(g_ccls[sl], g_c[sl].h == h ? g_c[sl].div : 0);
    a = b;
  }
  g_sq_ok = 1;
  return 1;
}

static uint16_t seed_de(uint32_t pid, uint32_t ym) { uint32_t k[3] = { pid, g_nonce, ym }; return (uint16_t)(fnv(k, sizeof k, 2166136261u) | 1); }

static int dist_geo(int nat, uint32_t h)
{
  if (!g_tpais || !HVALID(h) || !nat) return 1;
  int p = g_tpais[(h >> 14) & 0x3ffff];
  if (!p) return 1;
  if (p == nat) return 0;
  int a = g_pconf[nat & 0x1ff], b = g_pconf[p & 0x1ff];
  return a && a == b ? 1 : a && b ? 2 : 1;
}

static int hnow_de(unsigned char* blk, uint32_t h)
{
  uint32_t sl = SLOT(h);
  if (g_sq_ok && g_hsq[sl] == h) return g_clvl[sl] * 10;
  return fl26_jogador_nivel(cls_of(blk, h), g_c[sl].h == h ? g_c[sl].div : 0) * 10;
}

static void resolve_ccls(void)
{
  static int feito;
  if (feito || f_ccls || g_test_blk) return;
  feito = 1;
  HMODULE m = GetModuleHandleA("fl26clubs.dll");
  if (m) f_ccls = (ccls_fn)(uintptr_t)GetProcAddress(m, "fl26_clubs_classe");
}

static void reps(unsigned char* blk, int k)
{
  resolve_ccls();

  for (int kk = 0; kk < g_nl; kk++) {
    int n = g_lcnt[kk]; if (n < 2) { if (n == 1 && g_c[g_lmem[kk][0]].lk == kk) g_c[g_lmem[kk][0]].epos = 100; continue; }
    int hv[48];
    for (int i = 0; i < n; i++) {
      uint32_t sl = g_lmem[kk][i], h = g_c[sl].h;
      hv[i] = g_cr[sl].h == h ? g_cr[sl].hist : hnow_de(blk, h);
    }
    for (int i = 0; i < n; i++) {
      int acima = 0;
      for (int j = 0; j < n; j++) acima += hv[j] > hv[i] || (hv[j] == hv[i] && j < i);
      uint32_t sl = g_lmem[kk][i];
      if (g_c[sl].lk == kk) g_c[sl].epos = (uint8_t)(100 - 100 * acima / (n - 1));
    }
  }
  for (uint32_t sl = 0; sl < NSLOT; sl++) {
    uint32_t h = g_c[sl].h ? g_c[sl].h : g_hsq[sl];
    if (!HVALID(h)) continue;
    int hn = hnow_de(blk, h);
    crep_t* c = &g_cr[sl];
    if (c->h != h) { c->h = h; c->r = c->hist = c->r0 = (uint16_t)hn; continue; }
    if (k <= 0) continue;
    int pos = -1, epos = -1, camp = 0, tit = 0;
    if (g_c[sl].h == h && g_c[sl].lk != 0xffff) { pos = g_c[sl].pos; epos = g_c[sl].epos; camp = g_c[sl].camp; }
    if (f_ccls) { int32_t o6[6] = { 0 }; if (f_ccls(h, o6) >= 0) tit = o6[4] > 0; }
    int32_t io[2] = { c->r, c->hist };
    fl26_jogador_rep_passo(io, hn, pos, epos, camp, tit, k);
    c->r = (uint16_t)io[0]; c->hist = (uint16_t)io[1];
  }
  for (int kk = 0; kk < g_nl; kk++) {
    int n = g_lcnt[kk], top[6] = { 0 }, nt = 0;
    for (int i = 0; i < n; i++) {
      uint32_t sl = g_lmem[kk][i]; if (g_cr[sl].h != g_c[sl].h && g_cr[sl].h != g_hsq[sl]) continue;
      int v = g_cr[sl].r, j = nt < 6 ? nt++ : 5;
      if (j == 5 && nt == 6 && v <= top[5]) continue;
      top[j] = v;
      for (; j > 0 && top[j] > top[j - 1]; j--) { int t = top[j]; top[j] = top[j - 1]; top[j - 1] = t; }
    }
    if (!nt) continue;
    int s = 0; for (int i = 0; i < nt; i++) s += top[i];
    int alvo = s / nt;
    lrep_t* l = &g_lr[kk];
    if (!l->l || l->rid != g_lrid[kk]) { l->rid = g_lrid[kk]; l->l = l->l0 = (uint16_t)(alvo ? alvo : 1); continue; }
    if (k > 0) l->l = (uint16_t)clampi(aprox(l->l, alvo, 36, k), 1, 1000);
  }
  g_rep_ok = 1;
}

static void tsv_rep(uint32_t ym, int todos)
{
  if (!g_reptsv[0]) return;
  if (!g_rf) {
    g_rf = fl26_u8open(g_reptsv, L"ab"); if (!g_rf) { g_reptsv[0] = 0; return; }
    fseek(g_rf, 0, SEEK_END);
    if (ftell(g_rf) == 0)
      fprintf(g_rf, "tipo\tmes\tchave\tclubes\tR_med\tR0_med\tsubiram10\tcairam10\tligas\tL_med\tL0_med\tligas_mov5\n"
                    "#liga\tmes\trid\tdiv\tL\tL0\tclubes\n#clube\tmes\ttid\tR\tR0\thist\tdiv\tpos\tepos\n");
  }
  uint64_t sr = 0, s0 = 0, sl_ = 0, sl0 = 0; uint32_t nc = 0, up = 0, dn = 0, nl = 0, lm = 0;
  for (uint32_t s = 0; s < NSLOT; s++) {
    crep_t* c = &g_cr[s]; if (!c->h) continue;
    nc++; sr += c->r; s0 += c->r0; up += c->r >= c->r0 + 100; dn += c->r + 100 <= c->r0;
  }
  for (int k = 0; k < g_nl; k++) {
    lrep_t* l = &g_lr[k]; if (!l->l) continue;
    nl++; sl_ += l->l; sl0 += l->l0; lm += abs((int)l->l - l->l0) >= 50;
  }
  fprintf(g_rf, "rep\t%u-%02u\t%08x\t%u\t%.1f\t%.1f\t%u\t%u\t%u\t%.1f\t%.1f\t%u\n", ym / 12, ym % 12 + 1, g_nonce, nc,
          nc ? sr / 10.0 / nc : 0, nc ? s0 / 10.0 / nc : 0, up, dn, nl, nl ? sl_ / 10.0 / nl : 0, nl ? sl0 / 10.0 / nl : 0, lm);
  for (int k = 0; k < g_nl; k++) {
    lrep_t* l = &g_lr[k]; if (!l->l) continue;
    if (todos || abs((int)l->l - l->l0) >= 50)
      fprintf(g_rf, "liga\t%u-%02u\t%u\t%u\t%.1f\t%.1f\t%u\n", ym / 12, ym % 12 + 1, g_lrid[k], g_ldiv[k], l->l / 10.0, l->l0 / 10.0, g_lcnt[k]);
  }
  if (todos)
    for (uint32_t s = 0; s < NSLOT; s++) {
      crep_t* c = &g_cr[s]; if (!c->h || abs((int)c->r - c->r0) < 100) continue;
      int liga = g_c[s].h == c->h;
      fprintf(g_rf, "clube\t%u-%02u\t%u\t%.1f\t%.1f\t%.1f\t%u\t%d\t%d\n", ym / 12, ym % 12 + 1, c->h >> 14, c->r / 10.0, c->r0 / 10.0,
              c->hist / 10.0, liga ? g_c[s].div : 0, liga ? g_c[s].pos : -1, liga ? g_c[s].epos : -1);
    }
  fflush(g_rf);
}

static void varrer(unsigned char* blk, int meses, uint32_t ym)
{
  LARGE_INTEGER t0, t1, fq; QueryPerformanceCounter(&t0); QueryPerformanceFrequency(&fq);
  uint32_t n = *(uint32_t*)(blk + o_pcount);
  if (!garante_cap(n)) { elog("fl26jogador: sem memoria para %u jogadores", n); return; }
  g_n = n;
  clubes(blk);
  if (!elencos(blk, n)) return;
  reps(blk, g_rep_ok ? meses : 0);
  if (!f_hype && !g_hype_teste) { HMODULE v = GetModuleHandleA("fl26valor.dll"); if (v) f_hype = (hype_fn)(uintptr_t)GetProcAddress(v, "fl26_valor_hype_mes"); }

  uint32_t ini = 0, ncl = 0, ds10 = 0, dr5 = 0, slt30 = 0, sgt70 = 0, regen = 0;
  uint64_t srd = 0, sri = 0, ssat = 0, sema = 0;
  mov_t top[30]; int ntop = 0;
  for (uint32_t i = 0; i < n; i++) {
    unsigned char* r = blk + (size_t)i * S;
    uint32_t pid = *(uint32_t*)(r + P_ID), h = *(uint32_t*)(r + P_CLUB);
    int idade = r[P_AGE] & 0x3f;
    ent_t* e = &g_e[i];
    if (!pid) { memset(e, 0, sizeof *e); continue; }
    if (e->pid != pid || meses == 0) {
      memset(e, 0, sizeof *e); e->pid = pid; e->seed = seed_de(pid, meses ? ym : 0); e->slot = SLOT_NOVO; e->ten = 24; ini++;
    } else if ((e->flags & 1) && e->idade && idade < e->idade) {
      memset(e, 0, sizeof *e); e->pid = pid; e->seed = seed_de(pid, ym); e->slot = SLOT_NOVO; ini++; regen++;
    }
    ent_t a0 = *e;
    in_t in; memset(&in, 0, sizeof in);
    in.idade = idade;
    if (HVALID(h) && g_ov[i]) {
      uint32_t sl = SLOT(h); clube_t* c = &g_c[sl];
      in.ovr = g_ov[i]; in.forca = g_forca[sl]; in.share = g_share[i]; in.lvl = g_clvl[sl]; in.cls = g_ccls[sl];
      if (c->h == h) { in.div = c->div; in.pos = c->pos; in.camp = c->camp; }
      ncl++;
    } else in.ovr = e->ovr;
    fl26_jogador_passo(e, &in, meses ? meses : 1);
    {
      uint16_t sl = HVALID(h) ? (uint16_t)SLOT(h) : 0xffff; int k = meses ? meses : 1;
      if (e->slot == SLOT_NOVO) e->slot = sl;
      else if (e->slot != sl) { e->slot = sl; e->ten = 0; }
      else e->ten = (uint8_t)(e->ten + k > 255 ? 255 : e->ten + k);
      e->livre = sl == 0xffff ? (uint8_t)(e->livre + k > 255 ? 255 : e->livre + k) : 0;
      e->inter = k >= 8 ? 0 : (uint8_t)(e->inter >> k); e->melhor = 0;
      if (!(e->flags & 2)) { e->ovr12 = e->ovr; e->flags |= 2; } else e->ovr12 = (uint8_t)aprox(e->ovr12, e->ovr, 12, k);
      e->idade = (uint8_t)idade;
      if (f_hype && meses > 0 && (e->flags & 1)) {
        crep_t* cr = HVALID(h) && g_rep_ok && g_cr[SLOT(h)].h == h ? &g_cr[SLOT(h)] : 0;
        for (int j = 0; j < (k < 12 ? k : 12); j++)
          e->h = (int16_t)f_hype(e->h, e->sat, e->ovr, e->ovr12, idade, cr ? cr->r : 0, cr ? cr->hist : 0);
      }
    }
    srd += e->rd; sri += e->ri; ssat += e->sat; sema += e->ema;
    slt30 += e->sat < 30; sgt70 += e->sat > 70;
    if (a0.flags & 1) {
      int dsat = abs((int)e->sat - a0.sat), drep = abs((int)e->rd - a0.rd) + abs((int)e->ri - a0.ri);
      ds10 += dsat >= 10; dr5 += drep >= 5;
      int sc = dsat + drep;
      if (sc > 0) {
        int m = 0;
        if (ntop < 30) m = ntop++;
        else { for (int t = 1; t < 30; t++) if (top[t].dsum < top[m].dsum) m = t; if (top[m].dsum >= sc) m = -1; }
        if (m >= 0) { top[m].i = i; top[m].dsum = sc; top[m].sat = a0.sat; top[m].rd = a0.rd; top[m].ri = a0.ri; }
      }
    }
  }
  QueryPerformanceCounter(&t1);
  uint32_t us = (uint32_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);
  g_stat[0]++; g_stat[1] = n; g_stat[2] = us; g_stat[4] += ini;

  LARGE_INTEGER a1, a2; QueryPerformanceCounter(&a1);
  int gr = gravar(g_nonce, ym);
  QueryPerformanceCounter(&a2);
  uint32_t usa = (uint32_t)((a2.QuadPart - a1.QuadPart) * 1000000 / fq.QuadPart);
  g_stat[5] += gr; g_stat[7] = usa;
  uint32_t m = n ? n : 1;
  tsv("mes\t%u-%02u\t%08x\t%u\t%u\t%u\t%d\t%.1f\t%.1f\t%.1f\t%.1f\t%u\t%u\t%u\t%u\t%u\t%.2f\t%u\t%u\t%u\n", ym / 12, ym % 12 + 1, g_nonce, n,
      ncl, ini, meses, (double)srd / m, (double)sri / m, (double)ssat / m, (double)sema / m, slt30, sgt70, ds10, dr5, g_dn,
      g_dn ? (double)g_dsum / g_dn : 0.0, g_dbig, us, usa);

  tsv("aceite\t%u-%02u\t%08x\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%.3f\t%u\n",
      ym / 12, ym % 12 + 1, g_nonce, g_mq[0], g_ma[0], g_mq[1], g_ma[1], g_mq[2], g_ma[2], g_mq[3], g_ma[3], g_mq[4], g_ma[4],
      g_mr[1], g_mr[2], g_mr[3], g_mr[4], g_mr[5], g_mr[6], g_mr[7], g_mr[8], g_mr[9], g_rico, g_menor,
      g_esp_n ? (double)g_esp_sum / g_esp_n / 1000.0 : 0.0, regen);
  memset(g_mq, 0, sizeof g_mq); memset(g_ma, 0, sizeof g_ma); memset(g_mr, 0, sizeof g_mr); g_rico = g_menor = g_esp_n = 0; g_esp_sum = 0;
  for (int t = 0; t < ntop; t++) {
    uint32_t i = top[t].i; ent_t* e = &g_e[i]; unsigned char* r = blk + (size_t)i * S;
    uint32_t h = *(uint32_t*)(r + P_CLUB), sl = SLOT(h);
    tsv("mov\t%u-%02u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n", ym / 12, ym % 12 + 1, e->pid, r[P_AGE] & 0x3f,
        e->ovr, HVALID(h) ? g_forca[sl] : 0, HVALID(h) ? h >> 14 : 0, g_share[i], e->ema, top[t].sat, e->sat, top[t].rd, e->rd,
        top[t].ri, e->ri, e->amb, e->lvl);
  }
  if (g_tf) fflush(g_tf);
  tsv_rep(ym, meses == 0 || ym % 12 == 6);
  g_dsum = 0; g_dn = g_dbig = 0;
  elog("fl26jogador: mes %u-%02u chave %08x: %u jogadores (%u com clube, %u iniciados, %u regen, %d passo(s)), %u us varredura, %u us arquivo%s",
       ym / 12, ym % 12 + 1, g_nonce, n, ncl, ini, regen, meses, us, usa, gr ? "" : " (NAO GRAVOU)");
}

static int garantir(unsigned char* blk)
{
  if (layout() < 0) return 0;
  int32_t* m = (int32_t*)(blk + o_money);
  uint32_t nonce = (uint32_t)m[M_NONCE / 4], ym = (uint32_t)m[M_STATE / 4] & 0xffff;
  if (!nonce || !ym) return 0;
  if (g_ready && g_nonce == nonce && g_ym == ym) return 1;
  if (g_ready && g_nonce == nonce && ym == g_ym + 1) {
    g_ym = ym; varrer(blk, 1, ym); return 1;
  }
  uint32_t lido = 0;
  g_nonce = nonce; g_ym = ym; g_ready = 1; g_rep_ok = 0; memset(g_cr, 0, sizeof g_cr); memset(g_lr, 0, sizeof g_lr);
  if (carregar(nonce, ym, &lido)) {
    g_stat[3]++;
    if (lido == ym) {
      uint32_t n = *(uint32_t*)(blk + o_pcount);
      if (n > g_cap) garante_cap(n);
      g_n = n; clubes(blk); elencos(blk, n);
      if (!g_rep_ok) reps(blk, 0);
      elog("fl26jogador: estado da carreira %08x mes %u-%02u lido do arquivo", nonce, ym / 12, ym % 12 + 1);
      return 1;
    }
    varrer(blk, (int)(ym - lido > K_MAX ? K_MAX : ym - lido), ym);
    elog("fl26jogador: estado %u-%02u trazido ate %u-%02u", lido / 12, lido % 12 + 1, ym / 12, ym % 12 + 1);
    return 1;
  }
  varrer(blk, 0, ym);
  elog("fl26jogador: estado da carreira %08x iniciado em %u-%02u (sem registro anterior)", nonce, ym / 12, ym % 12 + 1);
  return 1;
}

static ent_t* ent_de(unsigned char* blk, uint64_t pid, unsigned char** rec)
{
  unsigned char* r = (unsigned char*)f_prec(blk, pid);
  if (!r || r < blk) return 0;
  size_t off = (size_t)(r - blk);
  if (off % S || off / S >= g_n) return 0;
  ent_t* e = &g_e[off / S];
  if (!(e->flags & 1) || e->pid != *(uint32_t*)(r + P_ID)) return 0;
  *rec = r; return e;
}

__declspec(dllexport) int fl26_jogador_valor_h(void* rec)
{
  unsigned char* blk = block(); unsigned char* r = (unsigned char*)rec;
  if (!blk || !r || r < blk || !g_ready || layout() < 0 || (uint32_t)((int32_t*)(blk + o_money))[M_NONCE / 4] != g_nonce) return 0;
  size_t off = (size_t)(r - blk);
  if (off % S || off / S >= g_n) return 0;
  ent_t* e = &g_e[off / S];
  return (e->flags & 1) && e->pid == *(uint32_t*)(r + P_ID) ? e->h : 0;
}

static int rep_de(unsigned char* blk, uint32_t h)
{
  if (!HVALID(h)) return 0;
  crep_t* c = &g_cr[SLOT(h)];
  return c->h == h ? c->r : hnow_de(blk, h);
}

static int liga_de(unsigned char* blk, uint32_t h)
{
  if (!HVALID(h)) return 0;
  clube_t* c = &g_c[SLOT(h)];
  if (c->h == h && c->lk != 0xffff && g_lr[c->lk].l) return g_lr[c->lk].l;
  return rep_de(blk, h);
}

static int minb_de(uint32_t h, int ovr, int gk)
{
  if (!HVALID(h) || !g_sq_ok || g_hsq[SLOT(h)] != h) return 50;
  uint32_t sl = SLOT(h); int acima = 0;
  if (gk) { for (int i = 0; i < g_nsqg[sl] && g_sqg[sl][i] > ovr; i++) acima++; }
  else { for (int i = 0; i < g_nsq[sl] && g_sq[sl][i] > ovr; i++) acima++; }
  return fl26_jogador_share(gk, acima + 1);
}

static void montar(unsigned char* blk, unsigned char* r, ent_t* e, uint32_t comprador, int ctx, int32_t sal_of, int32_t anos, cand_t* c)
{
  memset(c, 0, sizeof *c);
  uint32_t atual = (r[P_FLAGS] & 1) ? *(uint32_t*)(r + P_LOAN) : *(uint32_t*)(r + P_CLUB);
  int nat = *(uint16_t*)(r + P_NAT) & 0x1ff, rp = -1;
  f_pget(r, 0, &rp);
  c->idade = r[P_AGE] & 0x3f; c->ovr = e->ovr; c->ovr12 = (e->flags & 2) ? e->ovr12 : e->ovr; c->gk = rp == 0;
  c->rd = e->rd; c->ri = e->ri; c->amb = e->amb; c->sat = e->sat; c->ema = e->ema; c->ten = e->ten; c->livre = e->livre;
  c->inter = e->inter; c->melhor = e->melhor; c->f7 = (int)((*(uint32_t*)(r + P_F7) >> 18) & 0x7f);
  c->ctx = ctx; c->livre_flag = !HVALID(atual);
  if (c->livre_flag) { c->ra = c->la = e->lvl * 10; c->forca_a = 0; c->dist_a = 0; }
  else {
    c->ra = rep_de(blk, atual); c->la = liga_de(blk, atual); c->dist_a = dist_geo(nat, atual);
    c->forca_a = g_hsq[SLOT(atual)] == atual ? g_forca[SLOT(atual)] : e->ovr;
  }
  c->rb = rep_de(blk, comprador); c->lb = liga_de(blk, comprador); c->dist_b = dist_geo(nat, comprador);
  uint32_t sb = SLOT(comprador);
  c->forca_b = HVALID(comprador) && g_hsq[sb] == comprador ? g_forca[sb] : e->ovr;
  if (HVALID(comprador) && g_c[sb].h == comprador && g_c[sb].lk != 0xffff) c->perf_b = (int)g_c[sb].pos - g_c[sb].epos;
  c->minb = ctx == 3 ? e->ema : minb_de(comprador, e->ovr, c->gk);
  c->sal_a = *(int32_t*)(r + P_SAL);
  c->sal_b = f_sal && HVALID(comprador) ? f_sal(*(uint64_t*)(r + 0x2c), comprador) : c->sal_a;
  c->sal_of = sal_of; c->anos = anos;
  uint32_t ct = *(uint32_t*)(r + P_CONTR), cy = ct & 0xffff, cm = (ct >> 16) & 0xff;
  c->meses_contrato = cy ? clampi((int)(cy * 12 + (cm ? cm - 1 : 0)) - (int)g_ym, 0, 120) : 0;
  c->pid = e->pid; c->seed = e->seed;
}

__declspec(dllexport) int fl26_jogador_aceita(uint64_t pid, uint32_t comprador, int ctx, int32_t sal_of, int32_t anos, int32_t* out8)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return -1;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e || !HVALID(comprador)) return -1;
  ctx = clampi(ctx, 0, 4);
  cand_t c; res_t rr;
  montar(blk, r, e, comprador, ctx, sal_of, anos, &c);
  fl26_jogador_util(&c, &rr);
  uint32_t k[4] = { e->pid, comprador, g_ym, g_nonce };
  int dec = (int)(fnv(k, sizeof k, 2166136261u) % 1000) < rr.p1000, mot = rr.motivo, u = rr.u10 / 10;
  if (ctx == 0 || ctx == 1) {
    if (ctx == 0 && e->inter < 255) e->inter++;
    int mel = e->melhor ? e->melhor - 128 : -1000;
    if (dec && e->inter >= 2 && mel > -1000 && u < mel - 3 && rr.p1000 < 900) { dec = 0; mot = 6; }
    if (ctx == 0 && u + 128 > e->melhor) e->melhor = (uint8_t)clampi(u + 128, 1, 255);
  }
  g_mq[ctx]++;
  if (dec) g_ma[ctx]++; else g_mr[mot < 10 ? mot : 0]++;
  int32_t of = sal_of > 0 ? sal_of : c.sal_b;
  if (!dec && ctx != 3 && c.sal_a > 0 && (int64_t)of * 100 >= (int64_t)c.sal_a * 125) g_rico++;
  if (dec && ctx != 3 && c.rb < c.ra - 50 && c.minb - c.ema >= 20) g_menor++;
  if (out8) { out8[0] = rr.p1000; out8[1] = rr.u10; out8[2] = mot; out8[3] = rr.pedido; out8[4] = rr.minimo;
              out8[5] = rr.anos_min; out8[6] = rr.anos_max; out8[7] = rr.poder; }
  return dec;
}

__declspec(dllexport) int fl26_jogador_renovar(uint64_t pid, uint32_t team, int32_t oferta, int anos, int32_t* exige)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return -1;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e || !HVALID(team)) return -1;
  cand_t c; res_t rr;
  montar(blk, r, e, team, 3, oferta, anos, &c);
  fl26_jogador_util(&c, &rr);
  if (exige) *exige = rr.pedido;
  return (rr.p1000 + 5) / 10;
}

__declspec(dllexport) int fl26_jogador_exigencia(uint64_t pid, uint32_t comprador, int ctx, int32_t* out6)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return 0;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e || !HVALID(comprador)) return 0;
  cand_t c; res_t rr;
  montar(blk, r, e, comprador, clampi(ctx, 0, 4), 0, 0, &c);
  fl26_jogador_util(&c, &rr);
  out6[0] = rr.pedido; out6[1] = rr.minimo; out6[2] = rr.anos_min; out6[3] = rr.anos_max; out6[4] = rr.luvas; out6[5] = rr.papel;
  return 1;
}

__declspec(dllexport) int fl26_jogador_estimativa(uint64_t pid, uint32_t comprador, uint32_t observador, int32_t* out4)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return 0;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e || !HVALID(comprador)) return 0;
  cand_t c; res_t rr;
  montar(blk, r, e, comprador, 2, 0, 0, &c);
  fl26_jogador_util(&c, &rr);
  uint32_t atual = (r[P_FLAGS] & 1) ? *(uint32_t*)(r + P_LOAN) : *(uint32_t*)(r + P_CLUB);
  double sd = 12;
  if (HVALID(observador) && HVALID(atual) && g_tpais && g_tpais[(observador >> 14) & 0x3ffff] &&
      g_tpais[(observador >> 14) & 0x3ffff] == g_tpais[(atual >> 14) & 0x3ffff]) sd *= 0.5;
  if (HVALID(observador) && HVALID(atual) && g_c[SLOT(observador)].h == observador && g_c[SLOT(atual)].h == atual &&
      g_c[SLOT(observador)].lk == g_c[SLOT(atual)].lk && g_c[SLOT(atual)].lk != 0xffff) sd *= 0.6;
  if (e->ri >= 70) sd *= 0.7;
  uint32_t k[4] = { e->pid, observador, g_ym, g_nonce ^ 0x0b5e7au };
  uint32_t h = fnv(k, sizeof k, 2166136261u);
  double z = ((h & 0xff) + ((h >> 8) & 0xff) + ((h >> 16) & 0xff) + (h >> 24)) / 255.0 - 2.0;
  double ue = rr.u10 / 10.0 + z * sd / 0.577;
  out4[0] = rr.p1000; out4[1] = (int)(1000 / (1 + exp(-ue / 8)) + 0.5); out4[2] = (int)(sd * 10); out4[3] = (int)(ue * 10);
  return 1;
}

__declspec(dllexport) int fl26_jogador_perfil(uint64_t pid, int32_t* out14)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return 0;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e) return 0;
  fl26_jogador_tracos(e->pid, e->seed, out14);
  out14[11] = e->seed; out14[12] = e->ten; out14[13] = e->livre;
  return 1;
}

__declspec(dllexport) int fl26_jogador_reputacao_clube(uint32_t h, int32_t* out4)
{
  unsigned char* blk = block();
  if (!blk || !g_ready || !g_rep_ok || layout() < 0 || (uint32_t)((int32_t*)(blk + o_money))[M_NONCE / 4] != g_nonce || !HVALID(h)) return 0;
  crep_t* c = &g_cr[SLOT(h)];
  if (c->h != h) return 0;
  out4[0] = c->r; out4[1] = c->hist; out4[2] = liga_de(blk, h); out4[3] = c->r0;
  return 1;
}
__declspec(dllexport) int fl26_jogador_reputacao_liga(uint32_t rid, int32_t* out3)
{
  unsigned char* blk = block();
  if (!blk || !g_ready || !g_rep_ok || layout() < 0 || (uint32_t)((int32_t*)(blk + o_money))[M_NONCE / 4] != g_nonce) return 0;
  for (int k = 0; k < g_nl; k++)
    if (g_lrid[k] == rid && g_lr[k].l) { out3[0] = g_lr[k].l; out3[1] = g_lr[k].l0; out3[2] = g_lcnt[k]; return 1; }
  return 0;
}

static int ajusta(uint64_t pid, uint32_t comprador, int v)
{
  unsigned char* blk = block(); unsigned char* r;
  if (!blk || !garantir(blk)) return v;
  ent_t* e = ent_de(blk, pid, &r);
  if (!e) return v;
  uint32_t atual = (r[P_FLAGS] & 1) ? *(uint32_t*)(r + P_LOAN) : *(uint32_t*)(r + P_CLUB);
  int mesmo = HVALID(atual) && atual == comprador;
  cand_t c; res_t rr;
  montar(blk, r, e, comprador, mesmo ? 3 : 1, 0, 0, &c);
  fl26_jogador_util(&c, &rr);
  double t = 0;
  for (int i = 0; i < NC; i++) t += rr.comp10[i] / 10.0 * (i == C_SAL ? 0 : i == C_ESP || i == C_MIN ? CFG.humano / 100.0 : 1);
  int nv = clampi(v + clampi((int)(t * 0.6), -25, 25), 0, 100);
  g_dn++; g_dsum += nv - v; g_dbig += abs(nv - v) >= 10;
  return nv;
}

static int disp_hook(uint64_t pid, uint32_t comprador) { return ajusta(pid, comprador, g_tr_disp(pid, comprador)); }

typedef void* (*userclub_t)(void*, uint32_t*, const char*, int*);
static userclub_t g_user;
#define USER_RVA 0x14bb650
static const unsigned char SIG_USER[12] = { @LOCAL_21736528_12@ };

static int esp_hook(uint64_t pid, uint32_t clube)
{
  unsigned char* blk = block();
  unsigned char* r = blk ? (unsigned char*)f_prec(blk, pid) : 0;
  if (r && (r[P_F7] & 0xf) == 6) return *(int32_t*)(r + P_SAL);
  int32_t s = f_sal(pid, clube);
  ent_t* e;
  if (!r || !g_user || !garantir(blk) || !(e = ent_de(blk, pid, &r)) || !HVALID(clube)) return s;
  uint32_t atual = (r[P_FLAGS] & 1) ? *(uint32_t*)(r + P_LOAN) : *(uint32_t*)(r + P_CLUB);

  uint32_t u = 0; { int mode = 3; static const char none[1] = { 0 }; g_user(blk, &u, none, &mode); }
  if (!HVALID(u) || (u != clube && u != atual)) return s;
  cand_t c; res_t rr;
  montar(blk, r, e, clube, atual == clube ? 3 : 1, 0, 0, &c);
  fl26_jogador_util(&c, &rr);
  if (rr.pedido <= 0) return s;
  g_esp_n++; g_esp_sum += (int64_t)rr.pedido * 1000 / (s > 0 ? s : 1);
  return rr.pedido;
}

static uint64_t fecha_mes(void* a)
{
  uint64_t r = ((fn1)(uintptr_t)(g_base + CLOSE_RVA))(a);
  unsigned char* blk = block();
  if (blk) garantir(blk);
  return r;
}

__declspec(dllexport) int fl26_jogador_estado(uint64_t pid, int32_t* out7)
{
  unsigned char* blk = block();
  if (!blk || !garantir(blk)) return 0;
  unsigned char* r = (unsigned char*)f_prec(blk, pid);
  if (!r || r < blk || (size_t)(r - blk) % S || (size_t)(r - blk) / S >= g_n) return 0;
  ent_t* e = &g_e[(size_t)(r - blk) / S];
  if (!(e->flags & 1) || e->pid != *(uint32_t*)(r + P_ID)) return 0;
  out7[0] = e->rd; out7[1] = e->ri; out7[2] = e->amb; out7[3] = e->sat; out7[4] = e->ema; out7[5] = e->lvl; out7[6] = e->ovr;
  return 1;
}

static const unsigned char SIG_DISP[DISP_LEN] = { @LOCAL_2652849_15@ };

static const unsigned char SIG_ESP[ESP_LEN] = { @LOCAL_15651712_14@ };

static int rel_ok(uint64_t site, uint64_t target)
{
  unsigned char* p = (unsigned char*)(uintptr_t)site;
  return p[0] == 0xe8 && site + 5 + *(int32_t*)(p + 1) == target;
}

static unsigned char* perto(uint64_t site)
{
  SYSTEM_INFO si; GetSystemInfo(&si);
  uint64_t g = si.dwAllocationGranularity;
  for (uint64_t d = g; d < 0x7ff00000ull; d += g) {
    uint64_t c[2] = { ((site + d) & ~(g - 1)), site > d ? ((site - d) & ~(g - 1)) : 0 };
    for (int k = 0; k < 2; k++) {
      if (!c[k]) continue;
      void* p = VirtualAlloc((void*)(uintptr_t)c[k], 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
      if (p) {
        int64_t rel = (int64_t)(uintptr_t)p - (int64_t)(site + 5);
        if (rel == (int32_t)rel) return (unsigned char*)p;
        VirtualFree(p, 0, MEM_RELEASE);
      }
    }
  }
  return 0;
}

static int le_ligas(const char* path)
{
  g_nl = 0;
  if (!path || !path[0]) return 0;
  FILE* f = fl26_u8open(path, L"rb"); if (!f) return 0;
  char ln[512];
  while (fgets(ln, sizeof ln, f) && g_nl < 2048) {
    int rid, grp, pais, div;
    if (ln[0] == '#' || sscanf(ln, "%d\t%d\t%d\t%d", &rid, &grp, &pais, &div) != 4) continue;
    if (rid <= 0 || rid > 0xffff || div <= 0 || div > 9) continue;
    g_lrid[g_nl] = (uint16_t)rid; g_ldiv[g_nl] = (uint8_t)div; g_nl++;
  }
  fclose(f);
  return g_nl;
}

static void irmao(const char* ligas, const char* nome, char* out, int cap)
{
  out[0] = 0;
  if (!ligas || !ligas[0]) return;
  const char* a = strrchr(ligas, 92); const char* b = strrchr(ligas, '/');
  if (b > a) a = b;
  int n = a ? (int)(a - ligas) + 1 : 0;
  if (n + (int)strlen(nome) + 1 > cap) return;
  memcpy(out, ligas, n); strcpy(out + n, nome);
}

static int le_geo(const char* path)
{
  FILE* f = path && path[0] ? fl26_u8open(path, L"rb") : 0;
  if (!f) return 0;
  if (!g_tpais) g_tpais = (uint16_t*)calloc(1u << 18, 2);
  if (!g_tpais) { fclose(f); return 0; }
  char ln[256]; int n = 0;
  while (fgets(ln, sizeof ln, f)) {
    int a, b, c, d;
    if (ln[0] == 't' && sscanf(ln + 1, "%d %d", &a, &b) == 2) { if (a > 0 && a < (1 << 18) && b > 0 && b < 512) { g_tpais[a] = (uint16_t)b; n++; } }
    else if (ln[0] != '#' && sscanf(ln, "%d %d %d %d", &a, &b, &c, &d) == 4 && b > 0 && b < 512 && c > 0 && c < 16) g_pconf[b] = (uint8_t)c;
  }
  fclose(f);
  return n;
}

static void le_cfg(const char* path)
{
  FILE* f = path && path[0] ? fl26_u8open(path, L"rb") : 0;
  if (!f) return;
  char ln[256], k[64]; int v;
  while (fgets(ln, sizeof ln, f)) {
    if (ln[0] == '#' || sscanf(ln, "%63s %d", k, &v) != 2) continue;
    if (!strcmp(k, "salario")) CFG.salario = v ? 1 : 0;
    else if (!strcmp(k, "humano")) CFG.humano = clampi(v, 0, 100);
  }
  fclose(f);
}

static void funcoes(uint64_t b)
{
  f_prec = (prec_fn)(uintptr_t)(b + PREC_RVA); f_ovr = (ovr_fn)(uintptr_t)(b + OVR_RVA); f_pget = (pget_fn)(uintptr_t)(b + PGET_RVA);
  f_rank = (rank_fn)(uintptr_t)(b + RANKFIND_RVA); f_reg = (reg_fn)(uintptr_t)(b + REG_RVA);
  f_stand = (stand_fn)(uintptr_t)(b + STAND_RVA); f_standp = (stand_fn)(uintptr_t)(b + STANDP_RVA);
  f_sal = (sal_fn)(uintptr_t)(b + SAL_RVA);
}

__declspec(dllexport) int fl26_jogador_install(uint64_t exe_base, int modo, const char* ligas_tsv, const char* log_tsv)
{
  g_base = exe_base;
  if (modo < 0) { elog("fl26jogador: desligado"); return 3; }
  g_modo = modo ? 1 : 0;
  uint64_t disp = exe_base + DISP_RVA, call = exe_base + CLOSE_CALL;
  if (memcmp((void*)(uintptr_t)disp, SIG_DISP, DISP_LEN) || !rel_ok(exe_base + 0x0f7e2e1, disp) ||
      !rel_ok(call, exe_base + CLOSE_RVA) || *(uint8_t*)(uintptr_t)(exe_base + RANK_SITE) != 0x48 ||
      *(uint16_t*)(uintptr_t)(exe_base + RANK_SITE + 1) != 0xc781) {
    elog("fl26jogador: 0x140f7e320 (disposicao) / 0x14133de4a (fechamento) / 0x140f2c17e diferentes do esperado: nada foi tocado");
    return 1;
  }
  funcoes(exe_base);
  le_ligas(ligas_tsv);
  char aux[MAX_PATH];
  irmao(ligas_tsv, "fl26mercado_geo.tsv", aux, sizeof aux); int ngeo = le_geo(aux);
  irmao(ligas_tsv, "fl26jogador.txt", aux, sizeof aux); le_cfg(aux);
  if (log_tsv && log_tsv[0]) {
    strncpy(g_tsv, log_tsv, sizeof g_tsv - 1);
    size_t L = strlen(g_tsv);
    if (L > 4 && L + 5 < sizeof g_reptsv) { memcpy(g_reptsv, g_tsv, L - 4); strcpy(g_reptsv + L - 4, "_rep.tsv"); }
  }
  unsigned char* st = perto(call); g_stub = st;
  unsigned char* tr = g_modo ? (unsigned char*)VirtualAlloc(0, 0x40, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE) : 0;
  if (!st || (g_modo && !tr)) return 2;
  st[0] = 0xff; st[1] = 0x25; *(uint32_t*)(st + 2) = 0; *(uint64_t*)(st + 6) = (uint64_t)(uintptr_t)fecha_mes;
  FlushInstructionCache(GetCurrentProcess(), st, 14);
  DWORD old;
  if (g_modo) {
    memcpy(tr, (void*)(uintptr_t)disp, DISP_LEN);
    tr[DISP_LEN] = 0xff; tr[DISP_LEN + 1] = 0x25; *(uint32_t*)(tr + DISP_LEN + 2) = 0; *(uint64_t*)(tr + DISP_LEN + 6) = disp + DISP_LEN;
    FlushInstructionCache(GetCurrentProcess(), tr, 0x40);
    g_tr_disp = (disp_fn)(uintptr_t)tr;
    unsigned char* t = (unsigned char*)(uintptr_t)disp;
    if (!VirtualProtect(t, 16, PAGE_EXECUTE_READWRITE, &old)) return 2;
    t[0] = 0xff; t[1] = 0x25; *(uint32_t*)(t + 2) = 0; *(uint64_t*)(t + 6) = (uint64_t)(uintptr_t)disp_hook; t[14] = 0xcc;
    VirtualProtect(t, 16, old, &old); FlushInstructionCache(GetCurrentProcess(), t, 16);
  }
  int esp_on = 0;
  if (g_modo && CFG.salario) {
    unsigned char* t = (unsigned char*)(uintptr_t)(exe_base + ESP_RVA);
    if (!memcmp((void*)(uintptr_t)(exe_base + USER_RVA), SIG_USER, sizeof SIG_USER)) g_user = (userclub_t)(uintptr_t)(exe_base + USER_RVA);
    if (g_user && !memcmp(t, SIG_ESP, ESP_LEN) && rel_ok(exe_base + ESP_RVA + 13, exe_base + 0x14b6a60) && VirtualProtect(t, 16, PAGE_EXECUTE_READWRITE, &old)) {
      t[0] = 0xff; t[1] = 0x25; *(uint32_t*)(t + 2) = 0; *(uint64_t*)(t + 6) = (uint64_t)(uintptr_t)esp_hook;
      VirtualProtect(t, 16, old, &old); FlushInstructionCache(GetCurrentProcess(), t, 16); esp_on = 1;
    } else elog("fl26jogador: 0x140eedd80 (salario esperado) diferente do esperado: gancho do salario nao instalado");
  }
  unsigned char* c = (unsigned char*)(uintptr_t)call;
  if (!VirtualProtect(c, 5, PAGE_EXECUTE_READWRITE, &old)) return 2;
  *(int32_t*)(c + 1) = (int32_t)((int64_t)(uintptr_t)st - (int64_t)(call + 5));
  VirtualProtect(c, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), c, 5);
  elog("fl26jogador: ligado -- fechamento 0x14133de4a, disposicao %s, salario esperado %s, %d ligas, geo %d clubes, log %s",
       g_modo ? "0x140f7e320 (atratividade)" : "nativa (A/B)", esp_on ? "0x140eedd80 (barganha)" : "nativo", g_nl, ngeo,
       g_tsv[0] ? g_tsv : "(sem arquivo)");
  return 0;
}

__declspec(dllexport) int fl26_jogador_log(char* out, int cap)
{
  long n = g_log_len < cap ? g_log_len : cap;
  memcpy(out, g_log, n); g_log_len = 0;
  return (int)n;
}

__declspec(dllexport) void fl26_jogador_stats(uint32_t* out8)
{
  for (int i = 0; i < 8; i++) out8[i] = g_stat[i];
  out8[6] = g_dn;
}

__declspec(dllexport) int fl26_jogador_teste(unsigned char* blk, uint32_t money_off, uint32_t pcount_off, void* prec, void* ovr,
                                             void* pget, void* rank, void* reg, void* stand, void* standp, const char* dir,
                                             const char* ligas, const char* log_tsv)
{
  g_test_blk = blk; o_money = money_off; o_pcount = pcount_off; o_rank = 0;
  f_prec = (prec_fn)prec; f_ovr = (ovr_fn)ovr; f_pget = (pget_fn)pget; f_rank = (rank_fn)rank; f_reg = (reg_fn)reg;
  f_stand = (stand_fn)stand; f_standp = (stand_fn)standp;
  snprintf(g_test_dir, sizeof g_test_dir, "%s", dir ? dir : ".");
  g_ready = 0; g_nonce = g_ym = 0; memset(g_stat, 0, sizeof g_stat); g_dsum = 0; g_dn = g_dbig = 0;
  if (g_tf) { fclose(g_tf); g_tf = 0; }
  g_tsv[0] = 0; if (log_tsv) strncpy(g_tsv, log_tsv, sizeof g_tsv - 1);
  return le_ligas(ligas);
}
__declspec(dllexport) int fl26_jogador_teste_garantir(void) { unsigned char* b = block(); return b ? garantir(b) : 0; }
__declspec(dllexport) int fl26_jogador_teste_disp(uint64_t pid, uint32_t comprador, int v) { return ajusta(pid, comprador, v); }
__declspec(dllexport) void fl26_jogador_teste_esquecer(void)
{
  g_ready = 0; g_nonce = g_ym = 0; if (g_e) memset(g_e, 0, (size_t)g_cap * sizeof(ent_t));
  g_rep_ok = 0; g_sq_ok = 0; memset(g_cr, 0, sizeof g_cr); memset(g_lr, 0, sizeof g_lr);
}
__declspec(dllexport) uint32_t fl26_jogador_teste_hash(void)
{
  return g_e ? fnv(g_lr, LIG_BYTES, fnv(g_cr, CLUB_BYTES, fnv(g_e, (size_t)g_n * sizeof(ent_t), 2166136261u))) : 0;
}

__declspec(dllexport) uint32_t fl26_jogador_teste_hash5(void)
{
  uint32_t h = 2166136261u;
  for (uint32_t i = 0; g_e && i < g_n; i++) h = fnv(&g_e[i], 12, h);
  return h;
}
__declspec(dllexport) void fl26_jogador_teste_fechar_log(void) { if (g_tf) { fclose(g_tf); g_tf = 0; } if (g_rf) { fclose(g_rf); g_rf = 0; } }

__declspec(dllexport) void fl26_jogador_teste_hype(void* fn) { f_hype = (hype_fn)fn; g_hype_teste = 1; }
__declspec(dllexport) int fl26_jogador_teste_valor_h_i(uint32_t i) { return g_e && i < g_n ? g_e[i].h : 0; }

__declspec(dllexport) uint32_t fl26_jogador_teste_bench_h(uint32_t n, int64_t* soma)
{
  unsigned char* blk = block(); LARGE_INTEGER t0, t1, fq; int64_t sm = 0;
  if (!blk || !g_n) return 0;
  QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
  for (uint32_t k = 0; k < n; k++) sm += fl26_jogador_valor_h(blk + (size_t)(k % g_n) * S);
  QueryPerformanceCounter(&t1); *soma = sm;
  return (uint32_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);
}
__declspec(dllexport) int fl26_jogador_teste2(void* sal, void* ccls, const char* geo, const char* cfg, const char* rep_tsv)
{
  f_sal = (sal_fn)sal; f_ccls = (ccls_fn)ccls; CFG.salario = 1; CFG.humano = 60;
  g_rep_ok = 0; g_sq_ok = 0; memset(g_cr, 0, sizeof g_cr); memset(g_lr, 0, sizeof g_lr);
  memset(g_mq, 0, sizeof g_mq); memset(g_ma, 0, sizeof g_ma); memset(g_mr, 0, sizeof g_mr); g_rico = g_menor = g_esp_n = 0;
  if (g_rf) { fclose(g_rf); g_rf = 0; }
  g_reptsv[0] = 0; if (rep_tsv) strncpy(g_reptsv, rep_tsv, sizeof g_reptsv - 1);
  le_cfg(cfg);
  return le_geo(geo);
}
static uint32_t g_tuser;
static void* user_teste(void* b, uint32_t* t, const char* s, int* m) { (void)b; (void)s; (void)m; *t = g_tuser; return t; }

__declspec(dllexport) int fl26_jogador_teste_esp(uint64_t pid, uint32_t clube, uint32_t usuario)
{
  userclub_t g0 = g_user; g_tuser = usuario; g_user = usuario ? user_teste : 0;
  int v = esp_hook(pid, clube); g_user = g0; return v;
}

__declspec(dllexport) uint32_t fl26_jogador_teste_bench(const uint64_t* pids, const uint32_t* comp, int n, int ctx, int32_t* ac)
{
  LARGE_INTEGER t0, t1, fq; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
  int a = 0; for (int i = 0; i < n; i++) a += fl26_jogador_aceita(pids[i], comp[i], ctx, 0, 0, 0) == 1;
  QueryPerformanceCounter(&t1); if (ac) *ac = a;
  return (uint32_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);
}

__declspec(dllexport) void fl26_jogador_metricas(uint32_t* out22)
{
  for (int i = 0; i < 5; i++) { out22[i] = g_mq[i]; out22[5 + i] = g_ma[i]; }
  for (int i = 0; i < 10; i++) out22[10 + i] = g_mr[i];
  out22[20] = g_rico; out22[21] = g_menor;
}

__declspec(dllexport) uint64_t fl26_jogador_teste_gancho_esp(void) { return (uint64_t)(uintptr_t)esp_hook; }

__declspec(dllexport) void fl26_jogador_teste_ganchos(uint64_t* out4)
{
  out4[0] = (uint64_t)(uintptr_t)g_stub; out4[1] = (uint64_t)(uintptr_t)g_tr_disp;
  out4[2] = (uint64_t)(uintptr_t)disp_hook; out4[3] = (uint64_t)(uintptr_t)fecha_mes;
}
