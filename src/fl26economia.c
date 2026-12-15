#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "fl26_layout.h"
#include "fl26savedir.h"
#include <io.h>
#include <stddef.h>

#define CLOSE_RVA    0x133c7e0
#define DAY_RVA      0x133c4f0
#define MONEY_DAY    0x133c535
#define MONEY_CLOSE  0x133cbf6
#define PCOUNT_A     0x0f59379
#define PCOUNT_B     0x1567f56
#define RANKTAB      0x150e99b
#define OWNER_RVA    0x3705e10
#define REG_RVA      0x14bb000
#define USERCLUB_RVA 0x14bb650
#define RANKFIND_RVA 0x0de2310
#define BLKSIZE_RVA  0x14b6f72
#define TAXA_RVA     0x0eec060
#define MV_RVA       0x1569090
#define TAB_RVA      0x1579b90
#define TABANT_RVA   0x1579ba0
#define RIGHT_RVA    0x15799e0
#define NOCLUB_RVA   0x351ae44

#define F_MOBJ       0x149a470
#define F_MODO       0x149f4f0
#define BLDIA_RVA    0x13269d0
#define BLDIA_A_RVA  0x1325a80
#define BLDIA_B_RVA  0x1325d00

#define M_TRANSF 0x00
#define M_POT    0x14
#define M_NONCE  0x20
#define M_STATE  0x38
#define M_TV     0x2c
#define M_PAT    0x30
#define M_SOC    0x34
#define M_PHOTO  0x10
#define M_PHOTOS 0x1c
#define M_REC    0x26a8
#define M_DESP   0x26c0
#define M_RECANT 0x26c4
#define M_DESPANT 0x26dc
#define CAT_RECEITA 1

#define P_STRIDE 0x17c
#define P_CLUB   0x12c
#define P_FLAGS  0x14a
#define P_WAGE   0x15c
#define P_LOAN   0x160
#define P_ID     0x2c
#define P_AGE    0x1c
#define P_CEND   0x138
#define P_NAT    0x144

#define R_CLUBS  0x170
#define R_COUNT  0x308
#define R_MAX    ((R_COUNT - R_CLUBS) / 4)

#define MAX_TID  16384
#define MAX_DIV  2048
#define HSHIFT   14
#define SLOT(h)  ((h) & 0x3fffu)

#define VALIDO(h) ((h) != 0xffffffffu && (h) >> HSHIFT && (h) >> HSHIFT != 0x3ffffu)

typedef void* (*reg_fn)(void* blk, unsigned id);
typedef void* (*userclub_fn)(void* blk, uint32_t* team, const char* name, int* mode);
typedef void* (*rankfind_fn)(void* table, const uint32_t* key);
typedef int   (*fanspost_fn)(uint32_t h, int base);
typedef uint64_t (*fn1)(void*);
typedef int32_t  (*mv_fn)(uint64_t id);
typedef unsigned char* (*tab_fn)(uint64_t reg);

static uint64_t     g_base;
static void*        (*f_mobj)(void);
static int          (*f_modo)(void*);
static int          g_test_modo;
static uint64_t     (*f_bla)(void*), (*f_blb)(void*);
static uint32_t     g_bl_dia, g_bl_n, g_bl_max, g_bl_close_us, g_bl_chave;
static uint64_t     g_bl_us;
static int          g_p8 = 1;
static char         g_tsv[600];
static int          g_renov_det = 1;
static tab_fn       f_tab;
static uint8_t*     g_preva;
static uint32_t*    g_prevl, *g_preve;
static int32_t*     g_prevw;
enum { C_CC, C_LIVRE, C_EMP, C_RET, C_DEF, C_RENOV, C_SAIDA, C_REGEN, C_N };
static const char*  CAT_NOME[C_N] = { "cc", "livre", "emp", "ret", "def", "renov", "saida", "regen" };
static uint32_t     g_cat[C_N], g_livres;
static int64_t      g_cat_taxa;
static uint32_t     g_dia_feito;
static uint32_t     g_diff_us;
static unsigned char* g_tr_close, *g_tr_day;
static reg_fn       f_reg;
static userclub_fn  f_user;
static rankfind_fn  f_rank;
static fanspost_fn  f_fans;
typedef int32_t (*taxa_fn)(uint64_t key, uint32_t comprador, uint32_t vendedor, uint8_t emp, uint8_t f);
static taxa_fn      f_taxa;
static mv_fn        f_mv;
static uint64_t*    g_prev;
static uint32_t*    g_prevc;
static uint32_t     g_prev_n;
static int32_t      g_tx_n, g_tx_soma;
static void transferencias(unsigned char* blk, int retratar);
static int          g_fans_tried;
static unsigned char* g_test_blk;
static char         g_test_dir[512];
static uint32_t     g_test_ym;
static uint32_t     o_money, o_pcount, o_rank, o_day;
static int          g_layout;

static int      g_ndiv, g_migrar;
static uint16_t g_dreg[MAX_DIV];
static uint8_t  g_dtier[MAX_DIV];
static uint16_t g_drho[MAX_DIV], g_dcus[MAX_DIV];

static uint32_t g_nonce, g_ym;
static int      g_ready;
static int32_t  g_B[MAX_TID];
static int32_t  g_R[MAX_TID], g_W[MAX_TID], g_TV[MAX_TID], g_PAT[MAX_TID];
static int16_t  g_div[MAX_TID];
static uint8_t  g_cls[MAX_TID];
static uint16_t g_n[MAX_TID];
static uint16_t g_mer[MAX_TID];
static int32_t  g_wj[MAX_DIV];
static int32_t  g_anc[MAX_DIV];
static uint16_t g_s[MAX_TID];
static uint8_t  g_cls0[MAX_TID];
static uint32_t g_user;
static int32_t  g_uW, g_uTV, g_uPAT, g_uSOC;

static uint32_t g_stat[6];
static char g_log[8192];
static volatile long g_log_len;

static const int CLASS_BASE[10] = { 10000, 15000, 20000, 25000, 35000, 50000, 65000, 80000, 110000, 140000 };

typedef unsigned char* (*team_fn)(void* blk, uint32_t h);
#define TEAM_RVA  0x14bb580
#define OPC_RVA   0x1566193
#define T_VERBA   0x648
#define T_VINI    0x644
static int      g_fin;
static team_fn  f_team;
static uint32_t o_opc;
static int      g_test_opc = 2;
static uint32_t g_h[MAX_TID];
static int32_t  g_res[MAX_TID];
static int64_t  g_aporte, g_exced;

static int      g_saldo, g_mjan, g_mac_on;
static int32_t  g_mac[MAX_TID];
static int64_t  g_sobra;
static uint32_t g_ntet;

static int      g_rx, g_rp;

static int      g_ret;
static uint32_t g_ret_us;
static int64_t  g_ralo;
static uint32_t g_user_dia, g_ult_dia, g_nat_n, g_b0[3];
static int32_t  g_u4, g_ud;
static int      g_recarga;
static uint32_t g_disp_nonce, g_disp_ym;
static uint32_t* g_vt;
static int      g_vn;
static int32_t  g_mig_d[MAX_TID];
static uint32_t g_rec_flag, g_rec_check;
static int      g_test_falha_mig;
static int      g_mig_ok;
static uint32_t g_last_check;

#define MAX_COMP 64
typedef uint32_t* (*right_fn)(uint32_t* out, uint64_t reg, uint32_t tipo);
typedef int (*rep_fn)(uint32_t handle, int32_t* out4);

typedef struct { int32_t Rs, R0, D, P, M; uint16_t ifr; uint8_t nm, k0, perf, pad; uint16_t dreg; } din_t;
static int      g_din, g_isobe = 4, g_idesce = 12, g_tliga = 100, g_ppasso = 100, g_kdin = 1;

static int      g_troca, g_psim, g_ralvo, g_rphi, g_rcol, g_no_fecho;

static int      g_cred, g_folga_orc, g_piso_ini = 85, g_rep_pronto;
static int64_t  g_reinv;
static uint32_t g_ntroca;
static int div_de_reg(uint16_t reg);
static FILE* abrir_livro(void);
static uint32_t hoje(unsigned char* blk, char* txt);
static int      g_ncomp;
static struct { uint16_t reg, ref; int32_t part, tit; } g_comp[MAX_COMP];
static int32_t* g_ini;
static int      g_inin;
static din_t    g_dn[MAX_TID];
static int32_t  g_Ralvo[MAX_TID];
static int16_t  g_rep[MAX_TID];
static struct { uint32_t club, ym; } g_cw[MAX_COMP];
static uint8_t  g_lflag[MAX_DIV];
static uint32_t g_din_ini_ym, g_din_flags;
static int64_t  g_din_part, g_din_tit, g_din_apo, g_din_div;
static uint32_t g_din_k, g_din_sobe, g_din_desce;
static right_fn f_right;
static tab_fn   f_tabant;
static rep_fn   f_rep;

static rep_fn rep_de(void)
{
  if (!f_rep && !g_test_blk) {
    HMODULE m = GetModuleHandleA("fl26jogador.dll");
    if (m) f_rep = (rep_fn)(void*)GetProcAddress(m, "fl26_jogador_reputacao_clube");
  }
  return f_rep;
}

typedef int (*garantir_fn)(void);
static garantir_fn f_garantir;
static garantir_fn garantir_de(void)
{
  if (!f_garantir && !g_test_blk) {
    HMODULE m = GetModuleHandleA("fl26jogador.dll");
    if (m && !(f_garantir = (garantir_fn)(void*)GetProcAddress(m, "fl26_jogador_garantir")))
      f_garantir = (garantir_fn)(void*)GetProcAddress(m, "fl26_jogador_teste_garantir");
  }
  return f_garantir;
}

static void elog(const char* fmt, ...)
{
  char line[640];
  va_list ap; va_start(ap, fmt);
  int n = vsnprintf(line, sizeof line - 1, fmt, ap);
  va_end(ap);
  if (n < 0) return;
  if (n > (int)sizeof line - 2) n = (int)sizeof line - 2;
  line[n++] = '\n';
  long len = g_log_len;
  if (len + n >= (long)sizeof g_log) return;
  memcpy(g_log + len, line, n);
  g_log_len = len + n;
}

static unsigned char* block(void)
{
  if (g_test_blk) return g_test_blk;
  unsigned char* owner = *(unsigned char**)(uintptr_t)(g_base + OWNER_RVA);
  return owner ? *(unsigned char**)(owner + 0x48) : 0;
}

static int modo_bl(void)
{
  if (g_test_blk) return g_test_modo == 10;
  void* o = f_mobj && f_modo ? f_mobj() : 0;
  return o && f_modo(o) == 10;
}

static int layout(void)
{
  if (g_layout || g_test_blk) return g_test_blk ? 1 : g_layout;
  uint32_t a = fl26_layout_u32(g_base, MONEY_DAY), b = fl26_layout_u32(g_base, MONEY_CLOSE);
  uint32_t c = fl26_layout_u32(g_base, PCOUNT_A), d = fl26_layout_u32(g_base, PCOUNT_B);
  uint32_t r = fl26_layout_u32(g_base, RANKTAB);

  uint32_t lim = *(unsigned char*)(uintptr_t)(g_base + BLKSIZE_RVA) == 0xba ? fl26_layout_u32(g_base, BLKSIZE_RVA + 1) : 0x1877068;
  if (a != b || c != d || a < 0x1000000 || a >= lim || c >= lim || r >= lim) {
    elog("fl26economia: deslocamentos incoerentes (money %x/%x, jogadores %x/%x, ranking %x, bloco %x): camada parada",
         a, b, c, d, r, lim);
    return g_layout = -1;
  }
  o_money = a; o_pcount = c; o_rank = r;
  o_day = fl26_date_offset(g_base, 0x19115e4 + 8) - 8;
  {
    const unsigned char* p = (const unsigned char*)(uintptr_t)(g_base + OPC_RVA);
    uint32_t o = p[0] == 0x0f && p[1] == 0xb6 && p[2] == 0x83 ? fl26_layout_u32(g_base, OPC_RVA + 3) : 0;
    o_opc = o && o < lim ? o : 0;
  }
  elog("fl26economia: money block+%x, jogadores block+%x, ranking block+%x, data block+%x", a, c, r, o_day);
  return g_layout = 1;
}

static int32_t* money(unsigned char* blk) { return (int32_t*)(blk + o_money); }

static fanspost_fn fans_fn(void)
{
  if (!g_fans_tried && !g_test_blk) {
    g_fans_tried = 1;
    HMODULE h = GetModuleHandleA("fl26clubs.dll");
    f_fans = h ? (fanspost_fn)(uintptr_t)GetProcAddress(h, "fans_post") : 0;
    elog("fl26economia: fl26clubs fans_post %s", f_fans ? "presente" : "ausente (socios da IA pela classe pura)");
  }
  return f_fans;
}

static uint32_t today_ym(unsigned char* blk)
{
  if (g_test_blk) return g_test_ym;
  int d = *(uint16_t*)(blk + o_day), y = *(uint16_t*)(blk + o_day + 8);
  static const int fim[12] = { 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 };
  if (d < 0 || d >= 365 || y < 1990 || y > 2200) return 0;
  int m = 0; while (d >= fim[m]) m++;
  return (uint32_t)(y * 12 + m);
}

static uint32_t g_test_doy;
static uint32_t hoje(unsigned char* blk, char* txt)
{
  static const int ini[13] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365 };
  int y, d;
  if (g_test_blk) { y = (int)(g_test_ym / 12); d = ini[g_test_ym % 12] + (int)g_test_doy; }
  else { d = *(uint16_t*)(blk + o_day); y = *(uint16_t*)(blk + o_day + 8); }
  if (d < 0 || d >= 365 || y < 1990 || y > 2200) { strcpy(txt, "0000-00-00"); return 0; }
  int m = 0; while (d >= ini[m + 1]) m++;
  snprintf(txt, 11, "%04d-%02d-%02d", y, m + 1, d - ini[m] + 1);
  return (uint32_t)y << 9 | (uint32_t)d;
}

static int clamp_i(int64_t v, int64_t lo, int64_t hi) { return (int)(v < lo ? lo : v > hi ? hi : v); }

__declspec(dllexport) void fl26_economia_receita(int32_t ns, int dcls, int32_t* tv, int32_t* pat)
{
  if (dcls < -4) dcls = -4; if (dcls > 4) dcls = 4;
  *tv  = clamp_i((int64_t)llround(ns * 0.55 * pow(1.15, dcls)), 0, 99999999);
  *pat = clamp_i((int64_t)llround(ns * 0.45 * pow(1.55, dcls)), 0, 99999999);
}

__declspec(dllexport) int32_t fl26_economia_mes_ia(int32_t B, int32_t R, int cus, int32_t W)
{
  int64_t liq = (int64_t)R * (1000 - cus) / 1000 - W;
  return clamp_i((int64_t)B + liq / 12, -(int64_t)R, (int64_t)R * 3 / 2);
}

__declspec(dllexport) int32_t fl26_economia_ancora(int32_t folha_med, int rho, int32_t soc_med)
{
  if (folha_med <= 0 || rho <= 0) return 0;
  int64_t r = (int64_t)folha_med * 1000 / rho, a = r - soc_med;
  return clamp_i(a < r * 3 / 10 ? r * 3 / 10 : a, 0, 99999999);
}

static uint32_t user_club(unsigned char* blk)
{
  uint32_t t = 0; int mode = 3; static const char none[1] = { 0 };
  if (modo_bl()) return 0;
  f_user(blk, &t, none, &mode);
  return t >> HSHIFT ? t : 0;
}

static int cls_of(unsigned char* blk, uint32_t h)
{
  uint32_t key = h;
  unsigned char* e = (unsigned char*)f_rank(blk + o_rank, &key);
  int c = e ? e[0xe] : 0;
  return c > 9 ? 9 : c;
}

static int32_t soc_est(uint32_t h, int cls)
{
  fanspost_fn f = fans_fn();
  int b = CLASS_BASE[cls];
  return f ? f(h, b) : b;
}

static void folhas(unsigned char* blk)
{
  memset(g_W, 0, sizeof g_W); memset(g_n, 0, sizeof g_n);
  static int64_t acc[MAX_TID];
  memset(acc, 0, sizeof acc);
  uint32_t n = *(uint32_t*)(blk + o_pcount);
  for (uint32_t i = 0; i < n; i++) {
    unsigned char* r = blk + (size_t)i * P_STRIDE;
    uint32_t c = *(uint32_t*)(r + P_CLUB);
    if (VALIDO(c) && g_n[SLOT(c)] < 0xffff) g_n[SLOT(c)]++;
    uint32_t h = (r[P_FLAGS] & 1) ? *(uint32_t*)(r + P_LOAN) : c;
    if (!VALIDO(h)) continue;
    uint32_t t = SLOT(h);
    acc[t] += *(int32_t*)(r + P_WAGE);
  }
  for (int t = 0; t < MAX_TID; t++) g_W[t] = clamp_i(acc[t], 0, 0x7fffffff);
}

static int32_t folha_user(unsigned char* blk, uint32_t u)
{
  int64_t s = 0;
  uint32_t n = *(uint32_t*)(blk + o_pcount);
  for (uint32_t i = 0; i < n; i++) {
    unsigned char* r = blk + (size_t)i * P_STRIDE;
    int loan = r[P_FLAGS] & 1;
    if ((!loan && *(uint32_t*)(r + P_CLUB) == u) || (loan && *(uint32_t*)(r + P_LOAN) == u))
      s += *(int32_t*)(r + P_WAGE);
  }
  return clamp_i(s, 0, 0x7fffffff);
}

static int cmp_i32(const void* a, const void* b) { int32_t x = *(const int32_t*)a, y = *(const int32_t*)b; return (x > y) - (x < y); }

static void receitas(unsigned char* blk, int ancoras)
{
  for (int t = 0; t < MAX_TID; t++) { g_div[t] = -1; g_R[t] = g_TV[t] = g_PAT[t] = 0; g_h[t] = 0; }
  static uint32_t hs[MAX_DIV][R_MAX];
  static uint8_t nh[MAX_DIV];
  static int32_t soc[MAX_TID];
  for (int k = 0; k < g_ndiv; k++) {
    nh[k] = 0;
    unsigned char* reg = (unsigned char*)f_reg(blk, g_dreg[k]);
    if (!reg || *(uint16_t*)reg != g_dreg[k]) continue;
    unsigned cnt = (*(uint32_t*)(reg + R_COUNT) >> 16) & 0x7f;
    if (!cnt || cnt > R_MAX) cnt = R_MAX;
    const uint32_t* l = (const uint32_t*)(reg + R_CLUBS);
    for (unsigned j = 0; j < cnt; j++) {
      uint32_t h = l[j], t = SLOT(h);
      if (h == 0xffffffffu || !h) break;
      if (!VALIDO(h)) continue;
      if (g_div[t] < 0 || g_dtier[g_div[t]] > g_dtier[k]) { g_div[t] = (int16_t)k; g_h[t] = h; }
      hs[k][nh[k]++] = h;
    }
  }
  for (int k = 0; k < g_ndiv; k++) {
    int32_t w[R_MAX], sm[R_MAX], wj[R_MAX]; int n = 0, nj = 0;
    for (int j = 0; j < nh[k]; j++) {
      uint32_t h = hs[k][j], t = SLOT(h);
      if (g_div[t] != k) continue;
      g_cls[t] = (uint8_t)cls_of(blk, h);
      soc[t] = soc_est(h, g_cls[t]);
      if (g_W[t] > 0) { w[n] = g_W[t]; sm[n] = soc[t]; n++; }
      if (g_W[t] > 0 && g_n[t]) wj[nj++] = g_W[t] / g_n[t];
    }
    if (nj) { qsort(wj, nj, 4, cmp_i32); g_wj[k] = wj[nj / 2]; } else g_wj[k] = 0;
    if (!n || !(ancoras || !g_anc[k])) continue;
    qsort(w, n, 4, cmp_i32); qsort(sm, n, 4, cmp_i32);
    int32_t a = fl26_economia_ancora(w[n / 2], g_drho[k], sm[n / 2]);
    if (ancoras == 2 && g_anc[k] && a)
      a = clamp_i(a, (int64_t)g_anc[k] * 97 / 100, (int64_t)g_anc[k] * 103 / 100);
    g_anc[k] = a;
  }
  if (g_troca && g_din && g_fin && g_no_fecho) {

    static double mb[MAX_DIV], ma[MAX_DIV], sp[MAX_TID];
    memset(mb, 0, sizeof mb); memset(ma, 0, sizeof ma);
    for (int t = 0; t < MAX_TID; t++) {
      int kn = g_div[t], ko = g_dn[t].dreg ? div_de_reg(g_dn[t].dreg) : -1;
      sp[t] = -1;
      if (!g_s[t]) continue;
      if (ko >= 0 && g_anc[ko]) mb[ko] += (double)g_anc[ko] * g_s[t];
      if (kn < 0 || !g_anc[kn]) continue;
      sp[t] = ko >= 0 && ko != kn && g_anc[ko] ? g_s[t] * pow((double)g_anc[ko] / g_anc[kn], 1.0 - g_troca / 1000.0) : g_s[t];
      ma[kn] += (double)g_anc[kn] * sp[t];
    }
    FILE* lv = 0; char data[16]; data[0] = 0;
    for (int t = 0; t < MAX_TID; t++) {
      int kn = g_div[t];
      if (sp[t] >= 0) {
        int ko = g_dn[t].dreg ? div_de_reg(g_dn[t].dreg) : -1;
        uint16_t s0 = g_s[t];
        g_s[t] = (uint16_t)clamp_i(llround(sp[t] * (mb[kn] > 0 && ma[kn] > 0 ? mb[kn] / ma[kn] : 1.0)), 1, 65535);
        if (ko >= 0 && ko != kn) {
          g_cls0[t] = g_cls[t]; g_ntroca++;
          if (!lv && g_tsv[0]) { lv = abrir_livro(); hoje(blk, data); }
          if (lv) fprintf(lv, "%s\t%08x\ttroca\t%u\t%u\t%u\t%u\t%u\n", data, g_nonce, g_h[t] >> HSHIFT, g_dn[t].dreg, g_dreg[kn], s0, g_s[t]);
        }
      }
      g_dn[t].dreg = kn >= 0 ? g_dreg[kn] : 0;
    }
    if (lv) fclose(lv);
  }

  for (int t = 0; t < MAX_TID; t++) g_mer[t] = 1000;
  for (int k = 0; g_p8 && f_tab && k < g_ndiv; k++) {
    unsigned char* tb = f_tab(g_dreg[k]);
    uint32_t rows = tb ? *(uint32_t*)(tb + 0x3c0) : 0;
    if (rows < 2 || rows > 48) continue;
    for (uint32_t j = 0; j < rows; j++) {
      uint32_t h = *(uint32_t*)(tb + 20 * j); int32_t pos = *(int32_t*)(tb + 20 * j + 4);
      if (h == 0xffffffffu || !(h >> HSHIFT) || pos < 1 || pos > (int32_t)rows || g_div[SLOT(h)] != k) continue;
      g_mer[SLOT(h)] = (uint16_t)(1300 - 600 * (pos - 1) / (int)(rows - 1));
    }
  }
  if (g_din && g_fin && g_rep_pronto && rep_de()) { garantir_fn g = garantir_de(); if (g) g(); }
  for (int t = 0; t < MAX_TID; t++) {
    int k = g_div[t];
    if (k < 0 || !g_anc[k]) { g_div[t] = -1; continue; }
    if (!g_s[t]) {
      int64_t ns = g_W[t] > 0 ? fl26_economia_ancora(g_W[t], g_drho[k], soc[t]) : g_anc[k];
      g_s[t] = (uint16_t)clamp_i(ns * 1000 / g_anc[k], 1, 65535);
      g_cls0[t] = g_cls[t];
    }
    int32_t ns = clamp_i((int64_t)g_anc[k] * g_s[t] / 1000, 0, 99999999);
    fl26_economia_receita(ns, (int)g_cls[t] - g_cls0[t], &g_TV[t], &g_PAT[t]);
    g_rep[t] = -1;
    if (g_din && g_fin) {
      rep_fn fr = rep_de(); int32_t o[4];
      if (fr && fr(g_h[t], o) == 1) {
        g_PAT[t] = clamp_i((int64_t)llround(ns * 0.45) * clamp_i(1000 + (o[0] - o[3]) / 2, 600, 1800) / 1000, 0, 99999999);
        g_rep[t] = (int16_t)clamp_i(o[0], 0, 1000);
      }
    }
    if (g_mer[t] != 1000) g_TV[t] = clamp_i((int64_t)g_TV[t] * g_mer[t] / 1000, 0, 99999999);
    g_R[t] = clamp_i((int64_t)soc[t] + g_TV[t] + g_PAT[t], 0, 99999999);
  }
}

#define REC_MAGIC "FL27ECO2"
typedef struct { char magic[8]; uint32_t nonce, ym, ntid, ndiv, check, pad; } rec_hdr_t;

static uint32_t fnv(const void* p, size_t n, uint32_t h)
{
  const unsigned char* b = (const unsigned char*)p;
  for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 16777619u; }
  return h;
}

static int side_path(uint32_t nonce, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-economia-%08x.bin", d, nonce);
  return 1;
}

static int side_append(uint32_t nonce, uint32_t ym)
{
  char p[700];
  if (!side_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"ab");
  if (!f) { elog("fl26economia: nao gravou %s", p); return 0; }
  rec_hdr_t h; memset(&h, 0, sizeof h);
  memcpy(h.magic, REC_MAGIC, 8); h.nonce = nonce; h.ym = ym; h.ntid = MAX_TID; h.ndiv = (uint32_t)g_ndiv;
  h.pad = g_mig_ok ? 1u : 0u;
  uint32_t c = fnv(g_B, sizeof g_B, 2166136261u);
  c = fnv(g_s, sizeof g_s, c); c = fnv(g_cls0, sizeof g_cls0, c); h.check = fnv(g_anc, sizeof(int32_t) * g_ndiv, c);
  int ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(g_B, sizeof g_B, 1, f) == 1 && fwrite(g_s, sizeof g_s, 1, f) == 1 &&
           fwrite(g_cls0, sizeof g_cls0, 1, f) == 1 && fwrite(g_anc, sizeof(int32_t), g_ndiv, f) == (size_t)g_ndiv;
  ok = fclose(f) == 0 && ok;
  if (ok) g_last_check = h.check;
  return ok;
}

static int side_load(uint32_t nonce, uint32_t ym)
{
  char p[700];
  if (!ym || !side_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"rb");
  if (!f) return 0;
  static int32_t B[MAX_TID]; static int32_t anc[MAX_DIV]; static uint16_t sz_[MAX_TID]; static uint8_t c0[MAX_TID];
  int found = 0; rec_hdr_t h;
  while (fread(&h, sizeof h, 1, f) == 1) {
    if (memcmp(h.magic, REC_MAGIC, 8) || h.ntid != MAX_TID || h.ndiv > MAX_DIV) break;
    long sz = (long)(sizeof B + sizeof sz_ + sizeof c0) + (long)h.ndiv * 4;
    if (h.nonce != nonce || h.ym != ym || h.ndiv != (uint32_t)g_ndiv) { if (fseek(f, sz, SEEK_CUR)) break; continue; }
    if (fread(B, sizeof B, 1, f) != 1 || fread(sz_, sizeof sz_, 1, f) != 1 || fread(c0, sizeof c0, 1, f) != 1 ||
        fread(anc, 4, h.ndiv, f) != h.ndiv) break;
    uint32_t c = fnv(B, sizeof B, 2166136261u); c = fnv(sz_, sizeof sz_, c); c = fnv(c0, sizeof c0, c);
    if (fnv(anc, 4 * h.ndiv, c) != h.check) continue;
    memcpy(g_B, B, sizeof B); memcpy(g_s, sz_, sizeof sz_); memcpy(g_cls0, c0, sizeof c0); memcpy(g_anc, anc, 4 * h.ndiv);
    g_rec_flag = h.pad & 1u; g_rec_check = h.check;
    found = 1;
  }
  fclose(f);
  return found;
}

static int nova_carreira(int32_t* m)
{
  if (m[M_PHOTO / 4] || m[M_PHOTOS / 4] || m[M_DESPANT / 4]) return 0;
  for (int k = 0; k < 6; k++) if (m[M_RECANT / 4 + k]) return 0;
  return 1;
}

static int ativa(unsigned char* blk)
{
  int32_t* m = money(blk);
  if (m[M_NONCE / 4]) return 1;
  int nova = nova_carreira(m);
  if (!nova && !g_migrar) {
    static uint32_t avisado;
    if (avisado != (uint32_t)m[M_POT / 4]) { avisado = (uint32_t)m[M_POT / 4]; elog("fl26economia: save sem a camada: desligada (migrar 0)"); }
    return 0;
  }
  LARGE_INTEGER q; QueryPerformanceCounter(&q);
  uint32_t n = (uint32_t)(q.QuadPart ^ (q.QuadPart >> 32) ^ GetTickCount() ^ (uintptr_t)blk) | 1u;
  m[M_NONCE / 4] = (int32_t)n;
  m[M_STATE / 4] = 0;
  elog("fl26economia: camada ligada nesta carreira (%s), chave %08x", nova ? "carreira nova" : "migracao", n);
  return 1;
}

static int salvar_snapshot(uint32_t n);
static FILE* abrir_livro(void);

static void usuario_vivo(unsigned char* blk)
{
  if (!g_fin) return;
  char tx[16]; uint32_t d = hoje(blk, tx);
  if (d && d == g_user_dia) return;
  g_user_dia = d; g_user = user_club(blk);
}

static void vigiar(unsigned char* blk)
{
  if (!g_fin) return;
  char tx[16]; uint32_t d = hoje(blk, tx);
  if (d && g_ult_dia && d < g_ult_dia) { g_ready = 0; g_disp_nonce = g_disp_ym = 0; g_user_dia = 0; elog("fl26economia: a data voltou: estado relido do arquivo"); }
  if (d) g_ult_dia = d;
}

static int64_t credito(int64_t R, int cus, int64_t W, int64_t b, int64_t m)
{
  int64_t sup = R * (1000 - cus) / 1000 - W, L = sup > 0 ? sup * g_cred / 12 : 0, lim = R / (g_mjan ? g_mjan : 20);
  if (L > lim) L = lim;
  if (b < 0) L += b;
  return L < 0 ? 0 : L < m ? L : m;
}

static int32_t verba_regra(int64_t R, int cus, int64_t W, int64_t B, int64_t res, int n, int64_t mac)
{
  int64_t m = R / 20, cap = R * 3 / 2;
  if (g_fin && (g_saldo || g_mjan)) {
    if (B - res <= -R / 2 && n >= 20) m = 0; else if (g_mjan) m += mac;
    if (g_cred && n >= 20) m = credito(R, cus, W, B - res, m);
    if (g_saldo && B > cap) B = cap;
    return clamp_i((B > 0 ? B : 0) + m - res, 0, 0x7fffffff);
  }
  if (g_fin) { B -= res; if (B <= -R / 2 && n >= 20) m = 0; if (g_cred && n >= 20) m = credito(R, cus, W, B, m); }
  return clamp_i((B > 0 ? B : 0) + m, 0, 0x7fffffff);
}

static int32_t verba_de(int t)
{
  return verba_regra(g_R[t], g_div[t] >= 0 ? g_dcus[g_div[t]] : 0, g_W[t], g_B[t], g_res[t], g_n[t], g_mac[t]);
}

static int32_t folga_regra(int64_t R, int cus, int64_t W, int n, int64_t wj)
{
  int64_t alvo = R * (1000 - cus) / 1000, liq = alvo - W;
  int64_t f = (liq > 0 ? liq : 0) + W / 10;
  if (g_folga_orc) { f = liq > 0 ? liq : 0; if (n < 20 && f < wj) f = wj; }
  else if (g_p8 && liq < 0) {
    f = W / 10 * alvo / W * alvo / W;
    int64_t piso = n < 20 ? wj : wj / 2;
    if (f < piso) f = piso;
  }
  return clamp_i(f, 0, 0x7fffffff);
}

static unsigned char* time_reg(unsigned char* blk, uint32_t h)
{
  unsigned char* r = f_team && h ? f_team(blk, h) : 0;
  return r && *(uint32_t*)r == h ? r : 0;
}

static int ponte_um(unsigned char* blk, int t)
{
  unsigned char* r = time_reg(blk, g_h[t]);
  if (!r) return 0;
  int32_t v = verba_de(t);
  *(int32_t*)(r + T_VERBA) = v < 1 ? 1 : v > 0x7fffff ? 0x7fffff : v;
  return 1;
}

static void ponte(unsigned char* blk)
{
  if (g_fin < 2 || !f_team) return;
  usuario_vivo(blk);
  uint32_t us = g_user ? SLOT(g_user) : MAX_TID, n = 0;
  for (int t = 0; t < MAX_TID; t++)
    if (g_div[t] >= 0 && (uint32_t)t != us) n += ponte_um(blk, t);
  g_nat_n = n;
}

static int32_t b0(unsigned char* blk, int t)
{
  static const int F[5] = { 500, 700, 1000, 5000, 20000 };
  unsigned char* r = g_fin ? time_reg(blk, g_h[t]) : 0;
  int32_t v = r ? *(int32_t*)(r + T_VINI) & 0xffffff : 0;
  if (v <= 100) { g_b0[1]++; return g_R[t] / 4; }
  unsigned o = modo_bl() ? 2u : g_test_blk ? (unsigned)g_test_opc : o_opc ? blk[o_opc] : 2;
  int64_t b = (int64_t)v * F[o < 5 ? o : 2] / 1000, cap = (int64_t)g_R[t] * 3 / 2;
  if (b > cap) { g_b0[2]++; b = cap; }
  g_b0[0]++;
  return (int32_t)b;
}

#define SNAP_MAGIC "FL27ECR1"
typedef struct { char magic[8]; uint32_t nonce, ym, n, check; } snap_hdr_t;
static int snap_path(uint32_t nonce, uint32_t ym, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-economia-%08x-r%u.bin", d, nonce, ym);
  return 1;
}

static void snap_save(uint32_t nonce, uint32_t ym)
{
  char p[700]; wchar_t w[700];
  uint32_t n = g_prev_n;
  if (!g_fin || !n || !snap_path(nonce, ym, p, sizeof p)) return;
  FILE* f = fl26_u8open(p, L"wb");
  if (!f) { elog("fl26economia: nao gravou o retrato %s", p); return; }
  snap_hdr_t h; memset(&h, 0, sizeof h); memcpy(h.magic, SNAP_MAGIC, 8); h.nonce = nonce; h.ym = ym; h.n = n;
  uint32_t c = fnv(g_prev, 8 * (size_t)n, 2166136261u); c = fnv(g_prevc, 4 * (size_t)n, c); c = fnv(g_preva, n, c);
  c = fnv(g_prevl, 4 * (size_t)n, c); c = fnv(g_preve, 4 * (size_t)n, c); h.check = fnv(g_prevw, 4 * (size_t)n, c);
  int ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(g_prev, 8, n, f) == n && fwrite(g_prevc, 4, n, f) == n &&
           fwrite(g_preva, 1, n, f) == n && fwrite(g_prevl, 4, n, f) == n && fwrite(g_preve, 4, n, f) == n &&
           fwrite(g_prevw, 4, n, f) == n;
  if (fclose(f) || !ok) elog("fl26economia: retrato %s incompleto", p);
  if (ym > 3 && snap_path(nonce, ym - 3, p, sizeof p) && fl26_u2w(p, w, 700)) DeleteFileW(w);
}

static int snap_load(unsigned char* blk, uint32_t nonce, uint32_t ym)
{
  char p[700];
  if (!snap_path(nonce, ym, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"rb");
  if (!f) return 0;
  snap_hdr_t h; unsigned char* b = 0; int ok = 0;
  uint32_t n = *(uint32_t*)(blk + o_pcount);
  if (fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, SNAP_MAGIC, 8) && h.nonce == nonce && h.ym == ym && h.n &&
      h.n <= 0x1000000 && (b = (unsigned char*)malloc(25 * (size_t)h.n)) && fread(b, 25, h.n, f) == h.n) {
    size_t N = h.n;
    uint32_t c = fnv(b, 8 * N, 2166136261u); c = fnv(b + 8 * N, 4 * N, c); c = fnv(b + 12 * N, N, c);
    c = fnv(b + 13 * N, 4 * N, c); c = fnv(b + 17 * N, 4 * N, c);
    if (fnv(b + 21 * N, 4 * N, c) == h.check && salvar_snapshot(n)) {
      uint32_t k = n < h.n ? n : h.n;
      memcpy(g_prev, b, 8 * (size_t)k); memcpy(g_prevc, b + 8 * N, 4 * (size_t)k); memcpy(g_preva, b + 12 * N, k);
      memcpy(g_prevl, b + 13 * N, 4 * (size_t)k); memcpy(g_preve, b + 17 * N, 4 * (size_t)k); memcpy(g_prevw, b + 21 * N, 4 * (size_t)k);
      for (uint32_t i = k; i < n; i++) {
        unsigned char* r = blk + (size_t)i * P_STRIDE;
        g_prev[i] = *(uint64_t*)(r + P_ID); g_prevc[i] = *(uint32_t*)(r + P_CLUB);
        g_preva[i] = (uint8_t)((r[P_AGE] & 0x3f) | (r[P_FLAGS] & 1) << 7); g_prevl[i] = *(uint32_t*)(r + P_LOAN);
        g_preve[i] = *(uint32_t*)(r + P_CEND); g_prevw[i] = *(int32_t*)(r + P_WAGE);
      }
      ok = 1;
    }
  }
  free(b); fclose(f);
  return ok;
}

#define MIG_MAGIC "FL27ECM2"
typedef struct { char magic[8]; uint32_t nonce, ym, base, check; } mig_hdr_t;
static int mig_path(uint32_t nonce, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-economia-%08x-migra.bin", d, nonce);
  return 1;
}

static int mig_achar(uint32_t nonce, uint32_t ym, uint32_t base)
{
  char p[700]; mig_hdr_t h; int ok = 0;
  if (!mig_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"rb");
  if (!f) return 0;
  static int32_t d[MAX_TID];
  while (fread(&h, sizeof h, 1, f) == 1 && fread(d, sizeof d, 1, f) == 1)
    if (!memcmp(h.magic, MIG_MAGIC, 8) && h.nonce == nonce && h.ym == ym && h.base == base && fnv(d, sizeof d, 2166136261u) == h.check) {
      memcpy(g_mig_d, d, sizeof d); ok = 1;
    }
  fclose(f);
  return ok;
}

static int mig_gravar(uint32_t nonce, uint32_t ym, uint32_t base)
{
  char p[700]; mig_hdr_t h;
  if (g_test_falha_mig || !mig_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"r+b");
  if (!f) f = fl26_u8open(p, L"w+b");
  if (!f) return 0;
  const long REC = (long)(sizeof h + sizeof g_mig_d);
  long sz = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
  if (sz < 0 || (sz % REC && _chsize(_fileno(f), sz - sz % REC)) || fseek(f, 0, SEEK_END)) { fclose(f); return 0; }
  memset(&h, 0, sizeof h); memcpy(h.magic, MIG_MAGIC, 8); h.nonce = nonce; h.ym = ym; h.base = base;
  h.check = fnv(g_mig_d, sizeof g_mig_d, 2166136261u);
  int ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(g_mig_d, sizeof g_mig_d, 1, f) == 1 && fflush(f) == 0 &&
           FlushFileBuffers((HANDLE)_get_osfhandle(_fileno(f)));
  ok = fclose(f) == 0 && ok;
  return ok;
}

static const uint32_t* vt_find(uint32_t tid)
{
  int lo = 0, hi = g_vn - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2; uint32_t k = g_vt[3 * m];
    if (k == tid) return g_vt + 3 * m;
    if (k < tid) lo = m + 1; else hi = m - 1;
  }
  return 0;
}

static int mig_644(unsigned char* blk, uint32_t us)
{
  int n = 0;
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0 || (uint32_t)t == us) continue;
    unsigned char* r = time_reg(blk, g_h[t]); const uint32_t* e = vt_find(g_h[t] >> HSHIFT);
    if (!r || !e || e[1] == e[2]) continue;
    uint32_t* p = (uint32_t*)(r + T_VINI);
    if ((*p & 0xffffff) == e[1]) { *p = (*p & 0xff000000u) | e[2]; n++; }
  }
  return n;
}

static void migra(unsigned char* blk, int lido, uint32_t nonce, uint32_t ym)
{
  int marca = lido && g_rec_flag;
  g_mig_ok = marca;
  if (g_fin < 2 || !g_vn || !f_team) return;
  usuario_vivo(blk);
  uint32_t us = g_user ? SLOT(g_user) : MAX_TID;
  int nv = 0, nn = 0, nf = 0;
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0 || (uint32_t)t == us) continue;
    unsigned char* r = time_reg(blk, g_h[t]); const uint32_t* e = vt_find(g_h[t] >> HSHIFT);
    if (!r || !e || e[1] == e[2]) continue;
    uint32_t v = *(uint32_t*)(r + T_VINI) & 0xffffff;
    if (v == e[1]) nv++; else if (v == e[2]) nn++; else nf++;
  }
  elog("fl26economia: verbas no save: +0x644 antigo em %d clubes, novo em %d, outro em %d; registro %s", nv, nn, nf,
       !lido ? "novo" : marca ? "marcado (B ja migrado)" : "sem marca");
  if (nv + nn < nf) { elog("fl26economia: migracao de verbas NAO feita: save de outra database"); return; }
  int velho = nv > nn;
  if (!lido || marca) {
    int n = velho ? mig_644(blk, us) : 0;
    if (n) elog("fl26economia: verba inicial do ML-FIN-DB gravada em %d clubes (B %s)", n, lido ? "do registro, ja migrado" : "inicial");
    g_mig_ok = 1;
    return;
  }
  int ev = mig_achar(nonce, ym, g_rec_check);
  FILE* f = g_tsv[0] ? abrir_livro() : 0;
  char data[16]; hoje(blk, data);
  if (!velho) {
    int nb = 0;
    if (ev) for (int t = 0; t < MAX_TID; t++) if (g_mig_d[t]) { g_B[t] = clamp_i((int64_t)g_B[t] + g_mig_d[t], -0x7fffffffLL, 0x7fffffff); nb++; }
    elog(ev ? "fl26economia: migracao de verbas reaplicada a %d clubes (save migrado depois do fechamento)"
            : "fl26economia: save ja migrado e registro sem evento: o B do registro ja tem a verba nova (%d)", nb);
    if (f && ev) fprintf(f, "%s\t%08x\tmigra_rc\tclubes %d\n", data, nonce, nb);
    if (f) fclose(f);
    g_mig_ok = 1;
    return;
  }
  int64_t mais = 0, menos = 0, poup = 0, teto = 0; int nb = 0;
  if (!ev) {
    memset(g_mig_d, 0, sizeof g_mig_d);
    for (int t = 0; t < MAX_TID; t++) {
      if (g_div[t] < 0 || (uint32_t)t == us || !time_reg(blk, g_h[t])) continue;
      const uint32_t* e = vt_find(g_h[t] >> HSHIFT);
      unsigned char* r = time_reg(blk, g_h[t]);
      uint32_t* p = (uint32_t*)(r + T_VINI), v0 = *p;
      if (e && (v0 & 0xffffff) == e[1]) *p = (v0 & 0xff000000u) | e[2];
      int64_t B = g_B[t], R = g_R[t], d = (int64_t)b0(blk, t) - R / 4, Bn;
      *p = v0;
      if (d > 0) { int64_t teto = g_saldo && g_fin ? 0x7fffffff : R * 3 / 2 > B ? R * 3 / 2 : B; Bn = B + d < teto ? B + d : teto; }
      else { int64_t piso = B < 0 ? B : 0; Bn = B + d > piso ? B + d : piso; }
      g_mig_d[t] = clamp_i(Bn - B, -0x7fffffffLL, 0x7fffffff);
    }
    if (!mig_gravar(nonce, ym, g_rec_check)) {
      elog("fl26economia: migracao de verbas ADIADA: nao gravou o evento (disco); nada mudou, tenta na proxima carga");
      if (f) fclose(f);
      return;
    }
  }
  int n644 = mig_644(blk, us);
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0 || (uint32_t)t == us || !time_reg(blk, g_h[t])) continue;
    int64_t B = g_B[t], R = g_R[t], d = (int64_t)b0(blk, t) - R / 4;
    g_B[t] = clamp_i(B + g_mig_d[t], -0x7fffffffLL, 0x7fffffff);
    if (g_mig_d[t] > 0) mais += g_mig_d[t]; else menos -= g_mig_d[t];
    if (g_mig_d[t] < d) teto += d - g_mig_d[t];
    else if (g_mig_d[t] > d) poup += g_mig_d[t] - d;
    nb++;
    if (f && !ev) fprintf(f, "%s\t%08x\tmigra\t%u\t%d\t%lld\t%lld\t%d\n", data, nonce, g_h[t] >> HSHIFT, g_R[t], (long long)B,
                          (long long)d, g_B[t]);
  }
  g_mig_ok = 1;
  elog("fl26economia: migracao de verbas (ML-FIN-DB)%s -- +0x644 novo em %d clubes; B ajustado em %d: +%lld, -%lld "
       "(acima do teto 1,5R %lld; dotacao ja gasta preservada %lld)", ev ? " pelo evento do mesmo registro" : "", n644, nb,
       (long long)mais, (long long)menos, (long long)teto, (long long)poup);
  if (f) {
    fprintf(f, "%s\t%08x\t%s\tverba_inicial %d\tclubes %d\tacrescimo %lld\tretirada %lld\tteto %lld\tpreservado %lld\n", data, nonce,
            ev ? "migra_rc" : "migra_fim", n644, nb, (long long)mais, (long long)menos, (long long)teto, (long long)poup);
    fclose(f);
  }
}

static void din_carregar(unsigned char* blk, uint32_t nonce, uint32_t ym, int lido);
static void lanc_carregar(uint32_t nonce, uint32_t ym);
static void lanc_descartar(void);
static int g_nlanc;
static void estado(unsigned char* blk)
{
  int32_t* m = money(blk);
  uint32_t nonce = (uint32_t)m[M_NONCE / 4], ym = (uint32_t)m[M_STATE / 4] & 0xffff;
  if (g_ready && g_nonce == nonce && g_ym == ym) return;
  folhas(blk);
  int lido = side_load(nonce, ym);
  if (!lido) { memset(g_anc, 0, sizeof g_anc); memset(g_s, 0, sizeof g_s); memset(g_cls0, 0, sizeof g_cls0); }
  receitas(blk, !lido);
  din_carregar(blk, nonce, ym, lido);
  memset(g_b0, 0, sizeof g_b0);
  migra(blk, lido, nonce, ym);
  if (!lido)
    for (int t = 0; t < MAX_TID; t++) g_B[t] = g_div[t] >= 0 ? (g_fin ? b0(blk, t) : g_R[t] / 4) : 0;
  g_stat[3] += lido;
  g_nonce = nonce; g_ym = ym; g_ready = 1;
  memset(g_res, 0, sizeof g_res);
  int rec = g_fin && lido && snap_load(blk, nonce, ym);
  if (rec) { g_u4 = g_ud = 0; g_recarga = 1; usuario_vivo(blk); lanc_carregar(nonce, today_ym(blk)); transferencias(blk, 0); g_recarga = 0; lanc_descartar(); }
  else { g_nlanc = 0; transferencias(blk, 1); }
  elog("fl26economia: estado da carreira %08x mes %u %s", nonce, ym, lido ? "lido do arquivo" : "iniciado (25% da receita)");
  if (g_fin) {
    elog("fl26economia: fin %d -- %s; verba inicial do Team.bin %u clubes (%u limitados a 1,5R), R/4 em %u", g_fin,
         rec ? "mes em curso cobrado do retrato do fechamento" : lido ? "SEM retrato do fechamento: o mes antes da carga nao e cobrado"
                                                                   : "carreira nova", g_b0[0], g_b0[2], g_b0[1]);
    ponte(blk);
  }
}

static void usuario(unsigned char* blk)
{
  int32_t* m = money(blk);
  g_user = user_club(blk);
  if (modo_bl()) { g_uW = g_uTV = g_uPAT = g_uSOC = 0; return; }
  uint32_t t = g_user ? SLOT(g_user) : MAX_TID;
  g_uW = folha_user(blk, g_user);
  g_uSOC = m[M_SOC / 4] > 0 ? m[M_SOC / 4] : 0;
  if (t < MAX_TID && g_div[t] >= 0) {
    g_uTV = g_mer[t] != 1000 ? (int32_t)((int64_t)g_TV[t] * 1000 / g_mer[t]) : g_TV[t]; g_uPAT = g_PAT[t];
  }
  else {
    int64_t r = (int64_t)g_uW * 1000 / 850 - g_uSOC; if (r < 0) r = 0;
    g_uTV = (int32_t)(r * 55 / 100); g_uPAT = (int32_t)(r - g_uTV);
  }
}

static int custeio_user(void)
{
  uint32_t t = g_user ? SLOT(g_user) : MAX_TID;
  return t < MAX_TID && g_div[t] >= 0 ? g_dcus[g_div[t]] : 150;
}

static void add_sat(int32_t* p, int64_t v) { *p = clamp_i((int64_t)*p + v, -0x7fffffffLL - 1, 0x7fffffff); }

static int div_reg(uint32_t h) { return VALIDO(h) && g_div[SLOT(h)] >= 0 ? g_dreg[g_div[SLOT(h)]] : 0; }
static int div_tier(uint32_t h) { return VALIDO(h) && g_div[SLOT(h)] >= 0 ? g_dtier[g_div[SLOT(h)]] : 0; }
static int tid_of(uint32_t h) { return VALIDO(h) ? (int)(h >> HSHIFT) : -1; }

static void cobrar(uint32_t comprador, uint32_t vendedor, int32_t fee, uint32_t us)
{
  uint32_t b = SLOT(comprador), v = SLOT(vendedor);
  if (b != us) { g_B[b] = clamp_i((int64_t)g_B[b] - fee, -0x7fffffffLL, 0x7fffffff); g_mac[b] = 0; }
  if (v != us) g_B[v] = clamp_i((int64_t)g_B[v] + fee, -0x7fffffffLL, 0x7fffffff);
  g_tx_n++; g_tx_soma = clamp_i((int64_t)g_tx_soma + fee, 0, 0x7fffffff);
}

static FILE* abrir_livro(void)
{
  FILE* f = fl26_u8open(g_tsv, L"ab");
  if (!f) { elog("fl26economia: nao abriu o livro %s", g_tsv); g_tsv[0] = 0; return 0; }
  fseek(f, 0, SEEK_END);
  if (ftell(f) == 0)
    fputs("data\tchave\tcat\tpid\tcomprador\tvendedor\ttaxa\tvm\tsal\tsal_ant\tfim\tidade\tnac\treg_c\tnivel_c\treg_v\tnivel_v\tB_c\n", f);
  return f;
}

static int salvar_snapshot(uint32_t n)
{
  free(g_prev); free(g_prevc); free(g_preva); free(g_prevl); free(g_preve); free(g_prevw);
  g_prev = (uint64_t*)malloc((size_t)n * 8); g_prevc = (uint32_t*)malloc((size_t)n * 4);
  g_preva = (uint8_t*)malloc(n ? n : 1); g_prevl = (uint32_t*)malloc((size_t)n * 4);
  g_preve = (uint32_t*)malloc((size_t)n * 4); g_prevw = (int32_t*)malloc((size_t)n * 4);
  g_prev_n = g_prev && g_prevc && g_preva && g_prevl && g_preve && g_prevw ? n : 0;
  return g_prev_n != 0;
}

static void linha(FILE* f, const char* data, int c, unsigned char* r, uint64_t id, uint32_t comp, uint32_t vend, int32_t fee,
                  int32_t mv, int32_t w, int32_t wa, uint32_t e, uint8_t ida)
{
  fprintf(f, "%s\t%08x\t%s%s\t%u\t%d\t%d\t%d\t%d\t%d\t%d\t%u-%02u-%02u\t%u\t%u\t%d\t%d\t%d\t%d\t%d\n", data, g_nonce,
          CAT_NOME[c], g_recarga ? "_rc" : "", (unsigned)(id >> 32), tid_of(comp), tid_of(vend), fee, mv, w, wa,
          e & 0xffff, (e >> 16) & 0xff, e >> 24, ida, *(uint16_t*)(r + P_NAT) & 0x1ff,
          div_reg(comp), div_tier(comp), div_reg(vend), div_tier(vend), VALIDO(comp) ? g_B[SLOT(comp)] : 0);
}

#define LANC_MAX 4096
#define LANC_MAGIC "FL27LAN1"
typedef struct { uint32_t pid, h, ym; int32_t valor; uint8_t tipo, feito, pad[2]; } lanc_t;
typedef struct { char magic[8]; uint32_t nonce, ym, pid, h; int32_t valor; uint32_t tipo, check; } lanc_rec_t;
static lanc_t   g_lanc[LANC_MAX];
static uint32_t g_lanc_ym, g_lanc_exp;
static int64_t  g_lanc_soma;
static const char* LANC_NOME[4] = { "lanc_outro", "luvas", "comissao", "lanc_outro" };

static int lanc_path(uint32_t nonce, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-economia-%08x-lanc.bin", d, nonce);
  return 1;
}

static void lanc_mes(uint32_t ym)
{
  if (g_lanc_ym == ym) return;
  for (int k = 0; k < g_nlanc; k++) g_lanc_exp += !g_lanc[k].feito;
  g_nlanc = 0; g_lanc_ym = ym;
}

static void lanc_cobrar(int k, const char* data, FILE** f)
{
  lanc_t* e = &g_lanc[k];
  uint32_t t = SLOT(e->h), us = g_user ? SLOT(g_user) : MAX_TID;
  if (e->feito) return;
  e->feito = 1;
  if (t == us) {
    if (!g_recarga) { int32_t* m = money(block()); add_sat(&m[M_DESP / 4], e->valor); }
    g_ud += e->valor;
  }
  else if (g_div[t] >= 0) add_sat(&g_B[t], -(int64_t)e->valor);
  else return;
  g_lanc_soma += e->valor;
  if (g_tsv[0] && (*f || (*f = abrir_livro())))
    fprintf(*f, "%s\t%08x\t%s%s\t%u\t%d\t0\t%d\t0\t0\t0\t0-00-00\t0\t0\t%d\t%d\t0\t0\t%d\n", data, g_nonce, LANC_NOME[e->tipo & 3],
            g_recarga ? "_rc" : "", e->pid, tid_of(e->h), e->valor, div_reg(e->h), div_tier(e->h),
            t == us ? 0 : g_B[t]);
}

static void lanc_ver(uint32_t pid, uint32_t h, const char* data, FILE** f)
{
  for (int k = 0; k < g_nlanc; k++) if (g_lanc[k].pid == pid && g_lanc[k].h == h && !g_lanc[k].feito) lanc_cobrar(k, data, f);
}

static void lanc_carregar(uint32_t nonce, uint32_t ym)
{
  g_nlanc = 0; g_lanc_ym = ym;
  char p[700];
  if (!lanc_path(nonce, p, sizeof p)) return;
  FILE* f = fl26_u8open(p, L"rb");
  if (!f) return;
  lanc_rec_t r;
  while (fread(&r, sizeof r, 1, f) == 1) {
    if (memcmp(r.magic, LANC_MAGIC, 8)) break;
    if (r.nonce != nonce || r.ym != ym || fnv(&r, offsetof(lanc_rec_t, check), 2166136261u) != r.check) continue;
    int k = 0;
    while (k < g_nlanc && !(g_lanc[k].pid == r.pid && g_lanc[k].h == r.h && g_lanc[k].tipo == r.tipo)) k++;
    if (k == g_nlanc) { if (g_nlanc >= LANC_MAX) continue; g_nlanc++; }
    g_lanc[k].pid = r.pid; g_lanc[k].h = r.h; g_lanc[k].ym = r.ym; g_lanc[k].valor = r.valor; g_lanc[k].tipo = (uint8_t)r.tipo;
    g_lanc[k].feito = 0;
  }
  fclose(f);
}

static void lanc_descartar(void)
{
  int n = 0;
  for (int k = 0; k < g_nlanc; k++) if (g_lanc[k].feito) g_lanc[n++] = g_lanc[k];
  g_nlanc = n;
}

static FILE* lanc_fw(char* p, int cap)
{
  static FILE* fw; static uint32_t non; static char pth[700];
  if (fw && non == g_nonce && !g_test_blk) { snprintf(p, cap, "%s", pth); return fw; }
  if (!lanc_path(g_nonce, p, cap)) return 0;
  if (fw && non == g_nonce && !strcmp(p, pth)) return fw;
  if (fw) fclose(fw);
  fw = fl26_u8open(p, L"ab"); non = g_nonce; snprintf(pth, sizeof pth, "%s", p);
  return fw;
}

static int64_t pix_busca(unsigned char* blk, uint32_t m, uint32_t pid)
{
  static uint32_t* ix; static uint32_t cap, ixn, ixdia;
  char tx[16]; uint32_t d = hoje(blk, tx);
  if (!ix || d != ixdia || m != ixn) {
    uint32_t c = 1; while (c < 2 * m + 2) c <<= 1;
    if (c != cap) { free(ix); ix = (uint32_t*)malloc((size_t)c * 4); cap = ix ? c : 0; }
    if (!ix) return -1;
    memset(ix, 0xff, (size_t)c * 4);
    for (uint32_t i = 0; i < m; i++) {
      uint32_t p = (uint32_t)(g_prev[i] >> 32), s = (p * 0x9e3779b1u) & (c - 1);
      while (ix[s] != 0xffffffffu && (uint32_t)(g_prev[ix[s]] >> 32) != p) s = (s + 1) & (c - 1);
      if (ix[s] == 0xffffffffu) ix[s] = i;
    }
    ixdia = d; ixn = m;
  }
  for (uint32_t s = (pid * 0x9e3779b1u) & (cap - 1); ix[s] != 0xffffffffu; s = (s + 1) & (cap - 1))
    if (ix[s] < m && (uint32_t)(g_prev[ix[s]] >> 32) == pid) return ix[s];
  return -2;
}

__declspec(dllexport) int fl26_economia_lancar(uint32_t handle, int32_t valor, int tipo, uint32_t pid)
{
  unsigned char* blk = block();
  if (!blk || !g_ready || !g_fin || !VALIDO(handle) || valor <= 0 || !pid || tipo < 1 || tipo > 3) return 0;
  uint32_t ym = today_ym(blk);
  lanc_mes(ym);
  for (int k = 0; k < g_nlanc; k++)
    if (g_lanc[k].pid == pid && g_lanc[k].h == handle && g_lanc[k].tipo == tipo) return 2;
  if (g_nlanc >= LANC_MAX) return 0;
  lanc_t* e = &g_lanc[g_nlanc++];
  memset(e, 0, sizeof *e); e->pid = pid; e->h = handle; e->ym = ym; e->valor = valor; e->tipo = (uint8_t)tipo;
  lanc_rec_t r; memset(&r, 0, sizeof r);
  memcpy(r.magic, LANC_MAGIC, 8); r.nonce = g_nonce; r.ym = ym; r.pid = pid; r.h = handle; r.valor = valor; r.tipo = (uint32_t)tipo;
  r.check = fnv(&r, offsetof(lanc_rec_t, check), 2166136261u);
  char p[700] = "";
  FILE* fw = lanc_fw(p, sizeof p);
  if (fw) { fwrite(&r, sizeof r, 1, fw); fflush(fw); } else elog("fl26economia: nao gravou o pedido de lancamento (%s)", p);
  usuario_vivo(blk);
  if (g_user && SLOT(handle) == SLOT(g_user)) {
    char data[16]; hoje(blk, data); FILE* f = 0;
    lanc_cobrar(g_nlanc - 1, data, &f);
    if (f) fclose(f);
    return 1;
  }

  uint32_t n = *(uint32_t*)(blk + o_pcount), i0 = 0, i1 = n < g_prev_n ? n : g_prev_n;
  int64_t ix = g_prev && i1 ? pix_busca(blk, i1, pid) : -1;
  if (ix >= 0 && *(uint32_t*)(blk + (size_t)ix * P_STRIDE + 0x30) == pid) { i0 = (uint32_t)ix; i1 = i0 + 1; }
  for (uint32_t i = i0; g_prev && i < i1; i++) {
    unsigned char* rr = blk + (size_t)i * P_STRIDE;
    if (*(uint32_t*)(rr + 0x30) != pid) continue;
    if (*(uint32_t*)(rr + P_CLUB) == handle && g_prevc[i] == handle && g_preve[i] == *(uint32_t*)(rr + P_CEND)) {
      char data[16]; hoje(blk, data); FILE* f = 0;
      lanc_cobrar(g_nlanc - 1, data, &f);
      if (f) fclose(f);
    }
    break;
  }
  return 1;
}

static int32_t taxa_de(unsigned char* blk, unsigned char* rr, uint32_t i, uint64_t id, uint32_t comp, uint32_t vend, uint8_t emp, int* nat)
{
  *nat = 0;
  if (!f_taxa || !g_fin) return emp || !f_mv ? 0 : f_mv(id);
  uint32_t c0 = *(uint32_t*)(rr + P_CLUB), l0 = *(uint32_t*)(rr + P_LOAN), e0 = *(uint32_t*)(rr + P_CEND);
  uint8_t f0 = rr[P_FLAGS];
  *(uint32_t*)(rr + P_CLUB) = g_prevc[i]; *(uint32_t*)(rr + P_LOAN) = g_prevl[i]; *(uint32_t*)(rr + P_CEND) = g_preve[i];
  rr[P_FLAGS] = (uint8_t)((f0 & ~1u) | (g_preva[i] >> 7));
  int32_t t = f_taxa(id, comp, vend, emp, 1);
  *(uint32_t*)(rr + P_CLUB) = c0; *(uint32_t*)(rr + P_LOAN) = l0; *(uint32_t*)(rr + P_CEND) = e0; rr[P_FLAGS] = f0;
  if (t <= 0) return 0;
  unsigned char* r = time_reg(blk, comp);
  int32_t v = r ? *(int32_t*)(r + T_VERBA) : 0;
  if (v > 0 && t > v && (float)t <= (float)v * 1.1f) t = v;
  *nat = 1;
  return t;
}

#define NU 256
static void transferencias(unsigned char* blk, int retratar)
{
  LARGE_INTEGER q0, q1, fq; QueryPerformanceCounter(&q0);
  uint32_t n = *(uint32_t*)(blk + o_pcount);
  if (n != g_prev_n) {
    retratar = 1;
    if (!salvar_snapshot(n)) return;
  }
  g_tx_n = g_tx_soma = 0;
  usuario_vivo(blk);
  uint32_t us = g_user ? SLOT(g_user) : MAX_TID;
  char data[16]; hoje(blk, data);
  FILE* f = 0; uint32_t cat[C_N] = { 0 }, livres = 0;
  int64_t rn_sal = 0, rn_ant = 0;

  static struct { uint32_t i, comp, vend; int32_t mv, wa; } ub[NU];
  int nu = 0;
  for (uint32_t i = 0; i < n; i++) {
    unsigned char* r = blk + (size_t)i * P_STRIDE;
    uint64_t id = *(uint64_t*)(r + P_ID); uint32_t h = *(uint32_t*)(r + P_CLUB), a = g_prevc[i];
    uint32_t e = *(uint32_t*)(r + P_CEND);
    uint8_t emp = r[P_FLAGS] & 1, ida = r[P_AGE] & 0x3f, pa = g_preva[i];
    int32_t w = *(int32_t*)(r + P_WAGE);
    if (!VALIDO(h) && id) livres++;
    if (!retratar && g_prev[i] == id && (a != h || emp != pa >> 7 || e != g_preve[i] || ida < (pa & 0x3f))) {
      int c = -1, nat = 0; int32_t fee = 0; uint32_t comp = h, vend = a;
      if (ida < (pa & 0x3f)) c = C_REGEN;
      else if (a == h) {
        if (pa >> 7 && !emp) { c = C_DEF; vend = g_prevl[i]; }
        else if (e != g_preve[i] && VALIDO(h)) c = C_RENOV;
      } else if (!VALIDO(a) && VALIDO(h)) c = C_LIVRE;
      else if (VALIDO(a) && !VALIDO(h)) c = C_SAIDA;
      else if (VALIDO(a) && VALIDO(h)) {
        if (emp) { c = C_EMP; vend = *(uint32_t*)(r + P_LOAN); }
        else if (pa >> 7 && h == g_prevl[i]) c = C_RET;
        else { c = C_CC; if (pa >> 7) vend = g_prevl[i]; }
      }
      if (c >= 0 && g_nlanc) lanc_ver((uint32_t)(id >> 32), h, data, &f);
      if (!g_p8) {
        if (f_mv && a != h && !emp && VALIDO(a) && VALIDO(h) && (fee = f_mv(id)) > 0) cobrar(h, a, fee, us); else fee = 0;
      } else if ((c == C_CC || (c == C_EMP && f_taxa && g_fin)) && (f_mv || f_taxa) && VALIDO(vend) && vend != h
                 && (fee = taxa_de(blk, r, i, id, h, vend, emp, &nat)) > 0) {
        if (g_fin && (SLOT(h) == us || SLOT(vend) == us) && nu < NU && c == C_CC) {
          ub[nu].i = i; ub[nu].comp = h; ub[nu].vend = vend; ub[nu].mv = fee; ub[nu++].wa = g_prevw[i];
          cat[c]++;
          goto retrato;
        }
        if (c == C_EMP && (SLOT(h) == us || SLOT(vend) == us)) fee = 0;
        else cobrar(h, vend, fee, us);
      }
      else fee = 0;
      if (c >= 0) {
        cat[c]++;
        g_cat_taxa += fee;
        if (c == C_RENOV && !g_renov_det) { rn_sal += w; rn_ant += g_prevw[i]; }
        else if (g_tsv[0] && (f || (f = abrir_livro()))) {
          int32_t mv = (c == C_CC || c == C_LIVRE || c == C_EMP) && f_mv ? (fee && !nat ? fee : f_mv(id)) : 0;
          linha(f, data, c, r, id, comp, vend, fee, mv, w, g_prevw[i], e, ida);
        }
      }
    }
  retrato:
    g_prev[i] = id; g_prevc[i] = h; g_preva[i] = (uint8_t)(ida | emp << 7);
    g_prevl[i] = *(uint32_t*)(r + P_LOAN); g_preve[i] = e; g_prevw[i] = w;
  }
  if (g_fin) {

    int32_t* m = money(blk);
    int64_t d4 = (int64_t)m[(M_REC + 16) / 4] - g_u4, dd = (int64_t)m[M_DESP / 4] - g_ud, sv = 0, sc = 0;
    for (int k = 0; k < nu; k++) { if (SLOT(ub[k].vend) == us) sv += ub[k].mv; else sc += ub[k].mv; }
    for (int k = 0; k < nu; k++) {
      int venda = SLOT(ub[k].vend) == us;
      int64_t tot = venda ? d4 : dd, sm = venda ? sv : sc;
      int32_t fee = tot > 0 && sm > 0 ? clamp_i(tot * ub[k].mv / sm, 1, 0x7fffffff) : ub[k].mv;
      cobrar(ub[k].comp, ub[k].vend, fee, us);
      g_cat_taxa += fee;
      unsigned char* r = blk + (size_t)ub[k].i * P_STRIDE;
      if (g_tsv[0] && (f || (f = abrir_livro())))
        linha(f, data, C_CC, r, *(uint64_t*)(r + P_ID), ub[k].comp, ub[k].vend, fee, f_mv ? f_mv(*(uint64_t*)(r + P_ID)) : ub[k].mv,
              *(int32_t*)(r + P_WAGE), ub[k].wa,
              *(uint32_t*)(r + P_CEND), r[P_AGE] & 0x3f);
    }
    g_u4 = m[(M_REC + 16) / 4]; g_ud = m[M_DESP / 4];
    if (!retratar) memset(g_res, 0, sizeof g_res);
  }
  for (int k = 0; k < C_N; k++) g_cat[k] += cat[k];
  g_livres = livres;
  QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&fq);
  g_diff_us = (uint32_t)((q1.QuadPart - q0.QuadPart) * 1000000 / fq.QuadPart);
  if (cat[C_RENOV] && !g_renov_det && g_tsv[0] && (f || (f = abrir_livro())))
    fprintf(f, "%s\t%08x\trenov_ag\t%u\t0\t0\t0\t0\t%lld\t%lld\t0-00-00\t0\t0\t0\t0\t0\t0\t0\n", data, g_nonce,
            cat[C_RENOV], (long long)rn_sal, (long long)rn_ant);
  if (f) {
    fprintf(f, "%s\t%08x\tresumo\tcc %u\tlivre %u\temp %u\tret %u\tdef %u\trenov %u\tsaida %u\tregen %u\tlivres %u\ttaxas %d\tus %u%s\n",
            data, g_nonce, cat[C_CC], cat[C_LIVRE], cat[C_EMP], cat[C_RET], cat[C_DEF], cat[C_RENOV], cat[C_SAIDA],
            cat[C_REGEN], livres, g_tx_soma, g_diff_us, g_recarga ? "\trecarga 1" : "");
    fclose(f);
  }
}

static int32_t g_close_W;

static void retrato(unsigned char* blk, uint32_t ym, uint32_t ut)
{
  if (!g_ret || !g_tsv[0]) return;
  LARGE_INTEGER a, b, fq; QueryPerformanceCounter(&a);
  char p[700]; size_t n = strlen(g_tsv);
  while (n && g_tsv[n - 1] != '\\' && g_tsv[n - 1] != '/') n--;
  uint32_t temp = (ym % 12 >= 6 ? ym / 12 : ym / 12 - 1);
  snprintf(p, sizeof p, "%.*sfl26economia_retrato_%08x_%u.tsv", (int)n, g_tsv, g_nonce, temp);
  FILE* f = fl26_u8open(p, L"ab");
  if (!f) { elog("fl26economia: nao abriu o retrato %s", p); return; }
  fseek(f, 0, SEEK_END);
  if (ftell(f) == 0)
    fputs("ym\tchave\ttid\tusuario\treg\tnivel\tR\tTV\tpatrocinio\tsocios\tmerito\tfolha\tcusteio\tB\tverba\treservado\tk\tlim648\tvini644\tnativo_rec"
          "\tR_alvo\tporte\tpremios_temp\tdivida\taporte_x1000\trep\n", f);
  int32_t* m = money(blk);
  for (int t = 0; t < MAX_TID; t++) {
    int us = (uint32_t)t == ut;
    if (g_div[t] < 0 && !us) continue;
    uint32_t h = us ? g_user : g_h[t];
    unsigned char* r = time_reg(blk, h);
    int k = r ? (int)((*(uint32_t*)(r + 0x63c) >> 5) & 0xf) : -1;
    int32_t l648 = r ? *(int32_t*)(r + T_VERBA) : -1, v644 = r ? *(int32_t*)(r + T_VINI) & 0xffffff : -1;
    int k_ = g_div[t] >= 0 ? g_div[t] : 0;
    if (us)
      fprintf(f, "%u\t%08x\t%u\t1\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t0\t%d\t%d\t%d\t%d,%d,%d,%d,%d,%d\t%d\t%u\t%d\t%d\t%u\t%d\n", ym, g_nonce,
              h >> HSHIFT, g_div[t] >= 0 ? g_dreg[k_] : 0, g_div[t] >= 0 ? g_dtier[k_] : 0, g_uTV + g_uPAT + g_uSOC, g_uTV, g_uPAT,
              g_uSOC, 1000, g_uW, custeio_user(), m[M_TRANSF / 4], m[M_TRANSF / 4], k, l648, v644, m[M_REC / 4], m[M_REC / 4 + 1],
              m[M_REC / 4 + 2], m[M_REC / 4 + 3], m[M_REC / 4 + 4], m[M_REC / 4 + 5], g_Ralvo[t], g_s[t], g_dn[t].P, g_dn[t].D,
              g_dn[t].ifr, g_rep[t]);
    else
      fprintf(f, "%u\t%08x\t%u\t0\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t\t%d\t%u\t%d\t%d\t%u\t%d\n", ym, g_nonce, h >> HSHIFT, g_dreg[k_],
              g_dtier[k_], g_R[t], g_TV[t], g_PAT[t], g_R[t] - g_TV[t] - g_PAT[t], g_mer[t], g_W[t], g_dcus[k_], g_B[t], verba_de(t),
              g_res[t], k, l648, v644, g_Ralvo[t], g_s[t], g_dn[t].P, g_dn[t].D, g_dn[t].ifr, g_rep[t]);
  }
  fclose(f);
  QueryPerformanceCounter(&b); QueryPerformanceFrequency(&fq);
  g_ret_us = (uint32_t)((b.QuadPart - a.QuadPart) * 1000000 / fq.QuadPart);
}

static const int32_t CORTES_K[9] = { 1200000, 700000, 500000, 500000, 300000, 100000, 50000, 30000, 10000 };
static int k_de_b(int64_t b) { int k = 1; for (int i = 0; i < 9; i++) k += b < CORTES_K[i]; return k; }
static const int DECAI_APORTE[7] = { 0, 0, 150, 150, 150, 100, 150 };

static const int32_t* ini_de(uint32_t tid)
{
  int lo = 0, hi = g_inin - 1;
  while (lo <= hi) { int m = (lo + hi) / 2; uint32_t v = (uint32_t)g_ini[5 * m]; if (v == tid) return g_ini + 5 * m; if (v < tid) lo = m + 1; else hi = m - 1; }
  return 0;
}

static int div_de_reg(uint16_t reg) { for (int k = 0; k < g_ndiv; k++) if (g_dreg[k] == reg) return k; return -1; }

static int ia_viva(uint32_t h, uint32_t ut) { uint32_t t = SLOT(h); return VALIDO(h) && g_div[t] >= 0 && t != ut && g_h[t] == h; }

static uint32_t campeao(unsigned char* blk, uint16_t reg)
{
  if (!f_right) return 0;
  unsigned char* r = (unsigned char*)f_reg(blk, reg);
  if (!r || *(uint16_t*)r != reg) return 0;
  uint32_t c = 0xffffffffu;
  f_right(&c, reg, 0);
  if (!g_test_blk && c == *(uint32_t*)(uintptr_t)(g_base + NOCLUB_RVA)) return 0;
  return VALIDO(c) ? c : 0;
}

static int tab_viva(unsigned char* tb, uint32_t* rows)
{
  *rows = tb ? *(uint32_t*)(tb + 0x3c0) : 0;
  return tb && *rows >= 2 && *rows <= 48 && *(int32_t*)(tb + 4) >= 1;
}

static int k_do(unsigned char* r) { int k = r ? (int)((*(uint32_t*)(r + 0x63c) >> 5) & 0xf) : 0; return k <= 10 ? k : 0; }

static void din_init(unsigned char* blk, uint32_t ym, int nova)
{
  memset(g_dn, 0, sizeof g_dn); memset(g_cw, 0, sizeof g_cw); memset(g_lflag, 1, sizeof g_lflag);
  g_din_ini_ym = ym; g_din_flags = 0;
  uint32_t ut = user_club(blk), uts = ut ? SLOT(ut) : MAX_TID;
  if (nova && g_inin) {
    static int32_t rr[R_MAX * 4], sc[R_MAX * 4];
    int nmud = 0;
    for (int k = 0; k < g_ndiv; k++) {
      int nr = 0, ns = 0;
      for (int t = 0; t < MAX_TID; t++) {
        if (g_div[t] != k || ns >= R_MAX * 4) continue;
        sc[ns++] = g_R[t] - g_TV[t] - g_PAT[t];
        const int32_t* e = ini_de(g_h[t] >> HSHIFT);
        if (e && e[2] > 0) rr[nr++] = e[2];
      }
      if (!nr || !g_anc[k]) continue;
      qsort(rr, nr, 4, cmp_i32); qsort(sc, ns, 4, cmp_i32);
      int64_t med = rr[nr / 2], soc_med = sc[ns / 2];
      for (int t = 0; t < MAX_TID; t++) {
        if (g_div[t] != k) continue;
        const int32_t* e = ini_de(g_h[t] >> HSHIFT);
        if (!e) continue;
        if (e[2] > 0) {
          int64_t Ra = (int64_t)e[2] * ((int64_t)g_anc[k] + soc_med) / med, soc = g_R[t] - g_TV[t] - g_PAT[t];
          int64_t s = (Ra - soc) * 1000 / g_anc[k], piso = (int64_t)g_s[t] * g_piso_ini / 100;
          g_s[t] = (uint16_t)clamp_i(s < piso ? piso : s, 1, 65535); nmud++;
        }
        g_dn[t].perf = (uint8_t)clamp_i(e[1], 0, 6);
        g_dn[t].ifr = (uint16_t)clamp_i(e[3], 0, 65535);
        g_dn[t].D = e[4];
      }
    }
    receitas(blk, 0);
    for (int t = 0; t < MAX_TID; t++) if (g_div[t] >= 0 && g_dn[t].D) g_dn[t].D = clamp_i((int64_t)g_dn[t].D * g_R[t] / 1000, 0, 0x7fffffff);
    g_din_flags |= 1;
    elog("fl26economia: dinamica -- estado inicial do ML-FIN-DB: porte pela receita relativa em %d clubes", nmud);
  }
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0) continue;
    g_dn[t].Rs = g_dn[t].R0 = g_R[t] > 0 ? g_R[t] : 1;
    g_dn[t].k0 = (uint8_t)k_do(time_reg(blk, (uint32_t)t == uts ? ut : g_h[t]));
  }
  for (int c = 0; c < g_ncomp; c++) { g_cw[c].club = campeao(blk, g_comp[c].reg); g_cw[c].ym = ym; }
}

static void din_R(int step)
{
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0) continue;
    din_t* d = &g_dn[t];
    int64_t alvo = g_R[t];
    g_Ralvo[t] = g_R[t];
    if (d->Rs <= 0) { d->Rs = alvo > 0 ? (int32_t)alvo : 1; if (d->R0 <= 0) d->R0 = d->Rs; }
    else if (step) {
      int64_t df = alvo - d->Rs; int a = df > 0 ? g_isobe : g_idesce;
      d->Rs = clamp_i(d->Rs + (a > 1 ? df / a : df), 1, 99999999);
    }
    if (alvo > 0 && d->Rs != alvo) {
      g_TV[t] = clamp_i((int64_t)g_TV[t] * d->Rs / alvo, 0, 99999999);
      g_PAT[t] = clamp_i((int64_t)g_PAT[t] * d->Rs / alvo, 0, 99999999);
    }
    g_R[t] = d->Rs;
  }
}

static FILE* din_livro(FILE* f) { return f ? f : g_tsv[0] ? abrir_livro() : 0; }

static FILE* din_k(unsigned char* blk, int t, uint32_t h, const char* data, FILE* f)
{
  unsigned char* r = time_reg(blk, h);
  din_t* d = &g_dn[t];
  int k = k_do(r);
  if (!k) return f;
  if (!d->k0) d->k0 = (uint8_t)k;
  int64_t a = *(int32_t*)(r + T_VINI) & 0xffffff;
  if (a <= 100 || d->R0 <= 0) return f;
  int64_t bref = a * 730 / 1000, beq = bref * d->Rs / d->R0;
  int kref = k_de_b(bref);
  int rico = d->k0 + k_de_b(beq * 10 / 11) - kref, pobre = d->k0 + k_de_b(beq * 11 / 10) - kref;
  int nk = rico < k ? k - 1 : pobre > k ? k + 1 : k;
  nk = nk < 1 ? 1 : nk > 10 ? 10 : nk;
  if (nk == k) return f;
  uint32_t* w = (uint32_t*)(r + 0x63c);
  *w = (*w & ~(0xfu << 5)) | ((uint32_t)nk << 5);
  g_din_k++;
  if ((f = din_livro(f)))
    fprintf(f, "%s\t%08x\tk\t%u\t%d\t%d\tR %d\tR0 %d\tb_eq %lld\n", data, g_nonce, h >> HSHIFT, k, nk, d->Rs, d->R0, (long long)beq);
  return f;
}

static void din_temporada(unsigned char* blk)
{
  uint32_t ut = user_club(blk), uts = ut ? SLOT(ut) : MAX_TID;
  char data[16]; hoje(blk, data);
  FILE* f = 0;

  static int64_t gm[MAX_DIV]; static int gn[MAX_DIV];
  memset(gm, 0, sizeof gm); memset(gn, 0, sizeof gn);
  for (int t = 0; g_psim && t < MAX_TID; t++) {
    if (g_div[t] < 0 || (uint32_t)t == uts) continue;
    const din_t* d = &g_dn[t];
    int64_t R = d->Rs > 0 ? d->Rs : 1, mavg = d->nm ? d->M / d->nm : 1000, g = (int64_t)d->P * 500 / R + (mavg - 1000) * 3 / 10;
    gm[g_div[t]] += (g < -g_psim ? -g_psim : g > g_psim ? g_psim : g); gn[g_div[t]]++;
  }
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0) continue;
    din_t* d = &g_dn[t];
    int64_t R = d->Rs > 0 ? d->Rs : 1, mavg = d->nm ? d->M / d->nm : 1000;
    int64_t g = (int64_t)d->P * 500 / R + (mavg - 1000) * 3 / 10, fx = 1000 + g;
    if (g_psim) { g = g < -g_psim ? -g_psim : g > g_psim ? g_psim : g; fx = 1000 + g - (gn[g_div[t]] ? gm[g_div[t]] / gn[g_div[t]] : 0); }
    int64_t lo = g_psim ? 1000 - g_psim : 950, hi = g_psim ? 1000 + g_psim : 1000 + g_ppasso;
    fx = fx < lo ? lo : fx > hi ? hi : fx;
    if (g_s[t] && fx != 1000) {
      int ns = clamp_i((int64_t)g_s[t] * fx / 1000, 1, 65535);
      if (ns > g_s[t]) g_din_sobe++; else if (ns < g_s[t]) g_din_desce++;
      g_s[t] = (uint16_t)ns;
    }
    if (d->ifr) d->ifr = (uint16_t)((int64_t)d->ifr * (1000 - DECAI_APORTE[d->perf < 7 ? d->perf : 0]) / 1000);
    if (g_kdin) f = din_k(blk, t, (uint32_t)t == uts ? ut : g_h[t], data, f);
    d->P = d->M = 0; d->nm = 0;
  }
  if (f) fclose(f);
}

static void din_mes_pre(unsigned char* blk, uint32_t ym)
{
  if (!g_din || !g_fin) return;
  if (ym % 12 == 6) din_temporada(blk);
  din_R(1);
}

static void din_mes_pos(unsigned char* blk, uint32_t ym, uint32_t ut)
{
  if (!g_din || !g_fin) return;
  int32_t* m = money(blk);
  char data[16]; hoje(blk, data);
  FILE* f = 0;
  for (int t = 0; t < MAX_TID; t++)
    if (g_div[t] >= 0 && g_dn[t].nm < 255) { g_dn[t].M += g_mer[t]; g_dn[t].nm++; }
  if (ut < MAX_TID && g_div[ut] >= 0 && m[M_REC / 4 + 2] > 0)
    g_dn[ut].P = clamp_i((int64_t)g_dn[ut].P + m[M_REC / 4 + 2], 0, 0x7fffffff);
  for (int c = 0; c < g_ncomp; c++) {
    int kr = div_de_reg(g_comp[c].ref);
    int64_t anc = kr >= 0 ? g_anc[kr] : 0;
    unsigned char* reg = anc ? (unsigned char*)f_reg(blk, g_comp[c].reg) : 0;
    if (!reg || *(uint16_t*)reg != g_comp[c].reg) continue;
    if (g_comp[c].part > 0) {
      unsigned cnt = (*(uint32_t*)(reg + R_COUNT) >> 16) & 0x7f;
      if (!cnt || cnt > R_MAX) cnt = R_MAX;
      const uint32_t* l = (const uint32_t*)(reg + R_CLUBS);
      int32_t v = clamp_i(anc * g_comp[c].part / 1000 / 12, 0, 0x7fffffff);
      for (unsigned j = 0; j < cnt && l[j] && l[j] != 0xffffffffu; j++) {
        if (!ia_viva(l[j], ut)) continue;
        din_t* d = &g_dn[SLOT(l[j])];
        add_sat(&g_B[SLOT(l[j])], v); d->P = clamp_i((int64_t)d->P + v, 0, 0x7fffffff); g_din_part += v;
      }
    }
    if (g_comp[c].tit > 0) {
      uint32_t ch = campeao(blk, g_comp[c].reg);

      if (ch && (ch != g_cw[c].club || ym - g_cw[c].ym >= 13)) {
        if (ia_viva(ch, ut)) {
          int32_t v = clamp_i(anc * g_comp[c].tit / 1000, 0, 0x7fffffff);
          din_t* d = &g_dn[SLOT(ch)];
          add_sat(&g_B[SLOT(ch)], v); d->P = clamp_i((int64_t)d->P + v, 0, 0x7fffffff); g_din_tit += v;
          if ((f = din_livro(f))) fprintf(f, "%s\t%08x\ttitulo\t%u\t%u\t%d\n", data, g_nonce, ch >> HSHIFT, g_comp[c].reg, v);
        }
        g_cw[c].club = ch; g_cw[c].ym = ym;
      }
    }
  }

  for (int k = 0; g_tliga > 0 && f_tab && f_tabant && k < g_ndiv; k++) {
    uint32_t rows;
    if (tab_viva(f_tab(g_dreg[k]), &rows)) { g_lflag[k] = 0; continue; }
    if (g_lflag[k]) continue;
    g_lflag[k] = 1;
    unsigned char* ta = f_tabant(g_dreg[k]);
    if (!tab_viva(ta, &rows) || !g_anc[k]) continue;
    for (uint32_t j = 0; j < rows; j++) {
      uint32_t h = *(uint32_t*)(ta + 20 * j);
      if (*(int32_t*)(ta + 20 * j + 4) != 1) continue;
      if (ia_viva(h, ut)) {
        int32_t v = clamp_i((int64_t)g_anc[k] * g_tliga / 1000, 0, 0x7fffffff);
        din_t* d = &g_dn[SLOT(h)];
        add_sat(&g_B[SLOT(h)], v); d->P = clamp_i((int64_t)d->P + v, 0, 0x7fffffff); g_din_tit += v;
        if ((f = din_livro(f))) fprintf(f, "%s\t%08x\ttitulo\t%u\t%u\t%d\n", data, g_nonce, h >> HSHIFT, g_dreg[k], v);
      }
      break;
    }
  }

  uint32_t jul = g_din_ini_ym - g_din_ini_ym % 12 + 6;
  if (jul <= g_din_ini_ym) jul += 12;
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0 || (uint32_t)t == ut) continue;
    din_t* d = &g_dn[t];
    if (d->ifr && ym >= jul) { int64_t v = (int64_t)d->Rs * d->ifr / 1000 / 12; add_sat(&g_B[t], v); g_din_apo += v; }
    if (d->D > 0) {
      int32_t s = d->D / 120 ? d->D / 120 : d->D;
      add_sat(&g_B[t], -(int64_t)s); g_din_div += s;
      d->D -= s / 2 ? s / 2 : s;
    }
  }
  if (f) fclose(f);
}

#define DIN_MAGIC "FL27DIN1"
typedef struct { char magic[8]; uint32_t nonce, ym, base, n, ncomp, ndiv, ini_ym, flags, check; } din_hdr_t;
#pragma pack(push, 1)
typedef struct { uint16_t slot; din_t d; } din_ent_t;
#pragma pack(pop)

static int din_path(uint32_t nonce, char* out, int cap)
{
  char d[600];
  if (g_test_blk) snprintf(d, sizeof d, "%s", g_test_dir);
  else if (!fl26_save_dir(d, sizeof d)) return 0;
  snprintf(out, cap, "%s\\fl27-economia-%08x-din.bin", d, nonce);
  return 1;
}

static int din_append(uint32_t nonce, uint32_t ym)
{
  if (!g_din || !g_fin) return 0;
  static din_ent_t e[MAX_TID];
  uint32_t n = 0;
  for (int t = 0; t < MAX_TID; t++) if (g_dn[t].Rs > 0 || g_dn[t].D || g_dn[t].P) { e[n].slot = (uint16_t)t; e[n].d = g_dn[t]; n++; }
  din_hdr_t h; memset(&h, 0, sizeof h);
  memcpy(h.magic, DIN_MAGIC, 8); h.nonce = nonce; h.ym = ym; h.base = g_last_check; h.n = n; h.ncomp = MAX_COMP;
  h.ndiv = (uint32_t)g_ndiv; h.ini_ym = g_din_ini_ym; h.flags = g_din_flags;
  uint32_t c = fnv(e, sizeof(din_ent_t) * n, 2166136261u); c = fnv(g_cw, sizeof g_cw, c); h.check = fnv(g_lflag, g_ndiv, c);
  char p[700];
  if (!din_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"ab");
  if (!f) { elog("fl26economia: nao gravou %s", p); return 0; }
  int ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(e, sizeof(din_ent_t), n, f) == n && fwrite(g_cw, sizeof g_cw, 1, f) == 1 &&
           fwrite(g_lflag, 1, g_ndiv, f) == (size_t)g_ndiv;
  return (fclose(f) == 0) && ok;
}

static int din_load(uint32_t nonce, uint32_t ym, uint32_t base)
{
  char p[700];
  if (!din_path(nonce, p, sizeof p)) return 0;
  FILE* f = fl26_u8open(p, L"rb");
  if (!f) return 0;
  static din_ent_t e[MAX_TID]; static uint8_t lf[MAX_DIV];
  static struct { uint32_t club, ym; } cw[MAX_COMP];
  din_hdr_t h; int found = 0;
  while (fread(&h, sizeof h, 1, f) == 1) {
    if (memcmp(h.magic, DIN_MAGIC, 8) || h.n > MAX_TID || h.ncomp != MAX_COMP || h.ndiv > MAX_DIV) break;
    long sz = (long)(sizeof(din_ent_t) * h.n + sizeof cw + h.ndiv);
    if (h.nonce != nonce || h.ym != ym || h.base != base || h.ndiv != (uint32_t)g_ndiv) { if (fseek(f, sz, SEEK_CUR)) break; continue; }
    if (fread(e, sizeof(din_ent_t), h.n, f) != h.n || fread(cw, sizeof cw, 1, f) != 1 || fread(lf, 1, h.ndiv, f) != h.ndiv) break;
    uint32_t c = fnv(e, sizeof(din_ent_t) * h.n, 2166136261u); c = fnv(cw, sizeof cw, c);
    if (fnv(lf, h.ndiv, c) != h.check) continue;
    memset(g_dn, 0, sizeof g_dn);
    for (uint32_t i = 0; i < h.n; i++) if (e[i].slot < MAX_TID) g_dn[e[i].slot] = e[i].d;
    memcpy(g_cw, cw, sizeof cw); memcpy(g_lflag, lf, h.ndiv);
    g_din_ini_ym = h.ini_ym; g_din_flags = h.flags;
    found = 1;
  }
  fclose(f);
  return found;
}

static void din_carregar(unsigned char* blk, uint32_t nonce, uint32_t ym, int lido)
{
  if (!g_din || !g_fin) return;
  int ok = lido && din_load(nonce, ym, g_rec_check);
  if (!ok) din_init(blk, ym ? ym : today_ym(blk), !lido && nova_carreira(money(blk)));
  din_R(0);
  elog("fl26economia: dinamica -- estado %s (inercia 1/%d sobe, 1/%d desce; %d competicoes; titulo de liga %d; porte +%d/1000 por ano; k %d; reputacao %s)",
       ok ? "lido do -din.bin" : lido ? "iniciado agora (save sem estado dinamico)" : "da ativacao", g_isobe, g_idesce, g_ncomp,
       g_tliga, g_ppasso, g_kdin, rep_de() ? "fl26jogador" : "classe");
}

__declspec(dllexport) void fl26_economia_dinamica(const int32_t* o, int n)
{
  if (!o || n < 1) return;
  g_din = o[0] ? 1 : 0;
  if (n > 2) { g_isobe = o[1] < 1 ? 1 : o[1]; g_idesce = o[2] < 1 ? 1 : o[2]; }
  if (n > 3) g_tliga = o[3] < 0 ? 0 : o[3];
  if (n > 4) g_ppasso = o[4] < 0 ? 0 : o[4] > 500 ? 500 : o[4];
  if (n > 5) g_kdin = o[5] ? 1 : 0;
  g_troca = n > 6 ? clamp_i(o[6], 0, 1000) : 0;
  g_psim = n > 7 ? clamp_i(o[7], 0, 500) : 0;
  g_ralvo = n > 9 ? clamp_i(o[8], 0, 1000) : 0; g_rphi = n > 9 ? clamp_i(o[9], 0, 1000) : 0;
  g_rcol = n > 10 ? clamp_i(o[10], 0, 120) : 0;
  g_cred = n > 11 ? clamp_i(o[11], 0, 120) : 0;
  g_folga_orc = n > 12 && o[12] ? 1 : 0;
  g_piso_ini = n > 13 && o[13] > 0 ? clamp_i(o[13], 1, 200) : 85;
  g_rep_pronto = n > 14 && o[14] ? 1 : 0;
  g_ready = 0;
}

__declspec(dllexport) int fl26_economia_comp(const int32_t* v, int n)
{
  g_ncomp = 0;
  for (int i = 0; v && i < n && g_ncomp < MAX_COMP; i++) {
    if (v[4 * i] <= 0 || v[4 * i] > 65535 || v[4 * i + 1] <= 0 || v[4 * i + 1] > 65535) continue;
    g_comp[g_ncomp].reg = (uint16_t)v[4 * i]; g_comp[g_ncomp].ref = (uint16_t)v[4 * i + 1];
    g_comp[g_ncomp].part = v[4 * i + 2]; g_comp[g_ncomp].tit = v[4 * i + 3]; g_ncomp++;
  }
  return g_ncomp;
}

static int ini_cmp(const void* a, const void* b) { uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b; return x < y ? -1 : x > y; }

__declspec(dllexport) int fl26_economia_inicial(const int32_t* v, int n)
{
  free(g_ini); g_ini = 0; g_inin = 0;
  if (!v || n <= 0) return 0;
  if (!(g_ini = (int32_t*)malloc(sizeof(int32_t) * 5 * (size_t)n))) return 0;
  memcpy(g_ini, v, sizeof(int32_t) * 5 * (size_t)n);
  qsort(g_ini, n, 5 * sizeof(int32_t), ini_cmp);
  return g_inin = n;
}

__declspec(dllexport) int fl26_economia_dinamica_clube(uint32_t handle, int32_t* out8)
{
  if (!g_ready || !g_din || !VALIDO(handle) || !out8) return 0;
  uint32_t t = SLOT(handle);
  if (g_div[t] < 0) return 0;
  const din_t* d = &g_dn[t];
  out8[0] = d->Rs; out8[1] = g_Ralvo[t]; out8[2] = d->R0; out8[3] = d->D; out8[4] = d->P; out8[5] = d->ifr; out8[6] = g_s[t];
  out8[7] = g_rep[t];
  return 1;
}

__declspec(dllexport) int32_t fl26_economia_div_ancora(uint32_t reg)
{
  int k = reg <= 65535 ? div_de_reg((uint16_t)reg) : -1;
  return k >= 0 ? g_anc[k] : 0;
}

static void close_pre(void)
{
  unsigned char* blk = block();
  if (!blk || layout() < 0 || !ativa(blk)) { g_close_W = -1; return; }
  LARGE_INTEGER a, b, fq; QueryPerformanceCounter(&a);
  int32_t* m = money(blk);
  vigiar(blk);
  estado(blk);
  folhas(blk);
  uint32_t ym = g_ym ? g_ym + 1 : today_ym(blk);
  g_no_fecho = 1; g_ntroca = 0;
  receitas(blk, ym % 12 == 6 ? 2 : 0);
  g_no_fecho = 0;
  if (g_ntroca) elog("fl26economia: troca de divisao -- %u clubes herdaram a massa de receita da divisao nova (M1)", g_ntroca);
  din_mes_pre(blk, ym);
  usuario(blk);
  uint32_t ut = g_user ? SLOT(g_user) : MAX_TID;

  int64_t R = (int64_t)g_uTV + g_uPAT + g_uSOC;
  int64_t desp = g_uW / 12 + R * custeio_user() / 1000 / 12;
  transferencias(blk, 0);
  if (!modo_bl()) {
    add_sat(&m[M_REC / 4 + CAT_RECEITA], R / 12);
    add_sat(&m[M_DESP / 4], desp);
    m[M_TV / 4] = g_uTV; m[M_PAT / 4] = g_uPAT;
  }
  din_mes_pos(blk, ym, ut);

  int n = 0;
  for (int t = 0; t < MAX_TID; t++) {
    if (g_div[t] < 0 || t == (int)ut) continue;
    int64_t liq = ((int64_t)g_R[t] * (1000 - g_dcus[g_div[t]]) / 1000 - g_W[t]) / 12, alvo = (int64_t)g_R[t] * g_ralvo / 12000;
    if (g_fin && g_rphi && liq > alvo) {
      int64_t ex = liq - alvo;
      if (g_rcol) { int64_t col = ((int64_t)g_R[t] * g_dcus[g_div[t]] / 1000 + g_W[t]) * g_rcol / 12, acima = (int64_t)g_B[t] + liq - col; if (acima < ex) ex = acima; }
      if (ex > 0) { int64_t inv = ex * g_rphi / 1000; liq -= inv; g_reinv += inv; }
    }
    int64_t bruto = (int64_t)g_B[t] + liq;
    int64_t cap = (int64_t)g_R[t] * 3 / 2;
    if (bruto > cap) { g_ntet++; if (g_fin && g_saldo) g_sobra += bruto - cap; }
    g_B[t] = g_fin && g_saldo && bruto > cap ? clamp_i(bruto, 0, 0x7fffffff)
                                             : clamp_i(bruto, -(int64_t)g_R[t], cap);
    n++;
    if (g_B[t] > bruto) g_aporte += g_B[t] - bruto; else g_exced += bruto - g_B[t];
    if (g_fin && g_saldo && g_rx > 0 && g_rp > 0) {
      int64_t lim = (int64_t)g_R[t] * g_rx / 10, sai = g_B[t] > lim ? ((int64_t)g_B[t] - lim) * g_rp / 1000 : 0;
      if (sai > 0) { g_B[t] = (int32_t)(g_B[t] - sai); g_ralo += sai; }
    }
  }
  if (side_append(g_nonce, ym)) din_append(g_nonce, ym);
  snap_save(g_nonce, ym);
  m[M_STATE / 4] = (int32_t)(((uint32_t)m[M_STATE / 4] & 0xffff0000u) | (ym & 0xffff));
  g_ym = ym; g_close_W = g_uW;
  QueryPerformanceCounter(&b); QueryPerformanceFrequency(&fq);
  g_stat[0]++; g_stat[1] = n; g_stat[2] = (uint32_t)((b.QuadPart - a.QuadPart) * 1000000 / fq.QuadPart);
  elog("fl26economia: fechamento %u/%u -- clube %u: TV %d, patrocinio %d, socios %d, folha %d, custeio %d (/12 no mes); "
       "IA %d clubes; no mes: clube->clube %u (%lld em taxas), livre %u, emprestimo %u, volta %u, definitivo %u, "
       "renovacao %u, saida %u, regen %u; sem clube %u; p8 %d; %u us (diff %u us)", ym % 12 + 1, ym / 12, g_user >> HSHIFT,
       g_uTV, g_uPAT, g_uSOC, g_uW, (int)(R * custeio_user() / 1000), n, g_cat[C_CC], (long long)g_cat_taxa, g_cat[C_LIVRE],
       g_cat[C_EMP], g_cat[C_RET], g_cat[C_DEF], g_cat[C_RENOV], g_cat[C_SAIDA], g_cat[C_REGEN], g_livres, g_p8, g_stat[2],
       g_diff_us);
  if (g_fin) {
    ponte(blk);
    retrato(blk, ym, ut);
    elog("fl26economia: fin %d -- aporte (piso -R) %lld, excedente (teto 1,5R) %lld; %u clubes acima de 1,5R%s (%lld guardado); "
         "ralo da reserva %lld; ponte nativa %u clubes; retrato %u us", g_fin, (long long)g_aporte, (long long)g_exced, g_ntet,
         g_saldo ? ", saldo 1: teto so da verba" : "", (long long)g_sobra, (long long)g_ralo, g_fin >= 2 ? g_nat_n : 0,
         g_ret ? g_ret_us : 0);
    FILE* f = g_tsv[0] ? abrir_livro() : 0;
    if (f) {
      char data[16]; hoje(blk, data);
      char rv[40] = "";
      if (g_rphi) snprintf(rv, sizeof rv, "\treinvestido %lld", (long long)g_reinv);
      fprintf(f, "%s\t%08x\tfecho\taporte %lld\texcedente %lld\tclubes %d\tponte %u\tacima_teto %u\tguardado %lld\tralo %lld"
              "\tpremios %lld\ttitulos %lld\taporte_dono %lld\tdivida %lld\tk_mudou %u\tporte_sobe %u\tporte_desce %u\tlancado %lld\tlanc_expirado %u%s\n", data, g_nonce,
              (long long)g_aporte, (long long)g_exced, n, g_fin >= 2 ? g_nat_n : 0, g_ntet, (long long)g_sobra, (long long)g_ralo,
              (long long)g_din_part, (long long)g_din_tit, (long long)g_din_apo, (long long)g_din_div, g_din_k, g_din_sobe, g_din_desce,
              (long long)g_lanc_soma, g_lanc_exp, rv);
      fclose(f);
    }
  }
  g_aporte = g_exced = g_sobra = g_ralo = 0; g_ntet = 0; g_reinv = 0;
  g_din_part = g_din_tit = g_din_apo = g_din_div = 0; g_din_k = g_din_sobe = g_din_desce = 0; g_lanc_soma = 0; g_lanc_exp = 0;
  memset(g_cat, 0, sizeof g_cat); g_cat_taxa = 0;
}

static void close_post(void)
{
  if (g_close_W < 0) return;
  unsigned char* blk = block();
  int32_t* m = money(blk);
  uint32_t s = (uint32_t)m[M_STATE / 4], neg = s >> 16;
  int64_t folga = (int64_t)m[M_POT / 4] - g_close_W;
  neg = folga < 0 ? (neg < 0xffff ? neg + 1 : neg) : 0;
  m[M_STATE / 4] = (int32_t)((neg << 16) | (s & 0xffff));
  if (neg) elog("fl26economia: saldo salarial negativo (%lld) ha %u mes(es)", (long long)folga, neg);
  if (g_fin) { g_u4 = m[(M_REC + 16) / 4]; g_ud = m[M_DESP / 4]; }
}

static void day_pre(void)
{
  unsigned char* blk = block();
  if (!blk || layout() < 0 || !ativa(blk)) return;
  int32_t* m = money(blk);
  vigiar(blk);
  if (g_disp_nonce != (uint32_t)m[M_NONCE / 4] || g_disp_ym != ((uint32_t)m[M_STATE / 4] & 0xffff) || !g_ready) {
    estado(blk);
    usuario(blk);
    g_disp_nonce = g_nonce; g_disp_ym = g_ym;
  }

  if (g_p8) {
    uint32_t mes = today_ym(blk) % 12; char tx[16]; uint32_t d = hoje(blk, tx);
    int jan = mes == 0 || mes == 6 || mes == 7;
    if (jan && d && d != g_dia_feito) {
      g_dia_feito = d; transferencias(blk, 0);
      if (g_folga_orc || g_cred) folhas(blk);
      if (g_mjan && g_fin) {
        for (int t = 0; t < MAX_TID; t++)
          if (g_div[t] >= 0) { int64_t m = g_R[t] / 20, v = (int64_t)g_mac[t] + m, c = g_R[t] / g_mjan - m; g_mac[t] = clamp_i(v < c ? v : c, 0, 0x7fffffff); }
        g_mac_on = 1;
      }
      ponte(blk);
    } else if (!jan && g_mac_on) { memset(g_mac, 0, sizeof g_mac); g_mac_on = 0; }
  }

  if (modo_bl()) return;
  if (m[M_TV / 4] != g_uTV) m[M_TV / 4] = g_uTV;
  if (m[M_PAT / 4] != g_uPAT) m[M_PAT / 4] = g_uPAT;
}

static uint64_t close_hook(void* a) { close_pre(); uint64_t r = ((fn1)g_tr_close)(a); close_post(); return r; }

static void bl_dia(void)
{
  unsigned char* blk = block();
  if (!blk || layout() < 0 || !modo_bl()) return;
  char tx[16]; uint32_t d = hoje(blk, tx), ym = today_ym(blk);
  if (!d || !ym || d == g_bl_dia) return;
  g_bl_dia = d;
  LARGE_INTEGER a, b, fq; QueryPerformanceCounter(&a);
  int32_t* m = money(blk);
  int nova = !m[M_NONCE / 4];
  if (!ativa(blk)) return;
  if (nova) m[M_STATE / 4] = (int32_t)(ym & 0xffff);
  if (nova || (uint32_t)m[M_NONCE / 4] != g_bl_chave)
    elog("fl26economia: Rumo ao Estrelato -- chave %08x em %s: %s", (uint32_t)m[M_NONCE / 4], tx,
         nova ? "camada ligada agora (clube do jogador = IA; 1o fechamento no mes seguinte)" : "estado do save");
  g_bl_chave = (uint32_t)m[M_NONCE / 4];
  int fecha = ((uint32_t)m[M_STATE / 4] & 0xffff) != (ym & 0xffff);
  if (fecha) close_pre(); else day_pre();
  QueryPerformanceCounter(&b); QueryPerformanceFrequency(&fq);
  uint32_t us = (uint32_t)((b.QuadPart - a.QuadPart) * 1000000 / fq.QuadPart);
  if (fecha) {
    g_bl_close_us = us;
    int64_t cx = 0; int nc = 0;
    for (int t = 0; t < MAX_TID; t++) if (g_div[t] >= 0) { cx += g_B[t]; nc++; }
    elog("fl26economia: Rumo ao Estrelato -- fechamento %u/%u chave %08x: caixa da IA %lld em %d clubes; %u dias desde o anterior: "
         "%llu us no total, maximo %u us; fechamento %u us", g_ym % 12 + 1, g_ym / 12, g_bl_chave, (long long)cx, nc,
         g_bl_n, (unsigned long long)g_bl_us, g_bl_max, us);
    g_bl_n = 0; g_bl_us = 0; g_bl_max = 0;
  } else { g_bl_n++; g_bl_us += us; if (us > g_bl_max) g_bl_max = us; }
}

static uint64_t bl_hook(void* c) { bl_dia(); f_bla(c); return f_blb(c); }

__declspec(dllexport) void fl26_economia_bl_stats(uint32_t* out4)
{
  out4[0] = g_bl_n; out4[1] = (uint32_t)(g_bl_us > 0xffffffffu ? 0xffffffffu : g_bl_us); out4[2] = g_bl_max; out4[3] = g_bl_close_us;
}
static uint64_t day_hook(void* a) { day_pre(); return ((fn1)g_tr_day)(a); }

__declspec(dllexport) int fl26_economia_teto(uint32_t handle, int32_t* verba, int32_t* folga)
{
  unsigned char* blk = block();
  uint32_t t = SLOT(handle);
  if (!blk || layout() < 0 || !money(blk)[M_NONCE / 4]) return 0;
  vigiar(blk);
  estado(blk);
  usuario_vivo(blk);
  if (!VALIDO(handle) || g_div[t] < 0 || (g_user && t == SLOT(g_user))) return 0;
  if (verba) *verba = verba_de((int)t);
  if (folga) *folga = folga_regra(g_R[t], g_dcus[g_div[t]], g_W[t], g_n[t], g_wj[g_div[t]]);
  return 1;
}

__declspec(dllexport) void fl26_economia_regra_orc(const int32_t* in8, int32_t* out2)
{
  out2[0] = verba_regra(in8[0], in8[1], in8[2], in8[3], in8[4], in8[5], in8[6]);
  out2[1] = folga_regra(in8[0], in8[1], in8[2], in8[5], in8[7]);
}

__declspec(dllexport) int fl26_economia_orcamento(uint32_t handle, int32_t* out8)
{
  int32_t v, f;
  if (!fl26_economia_teto(handle, &v, &f)) return 0;
  uint32_t t = SLOT(handle);
  int32_t alvo = clamp_i((int64_t)g_R[t] * (1000 - g_dcus[g_div[t]]) / 1000, 0, 0x7fffffff);
  out8[0] = v; out8[1] = f; out8[2] = g_B[t]; out8[3] = g_R[t]; out8[4] = g_W[t]; out8[5] = alvo;
  out8[6] = g_W[t] <= alvo ? 1 : g_B[t] > -g_R[t] / 2 ? 2 : 3; out8[7] = g_n[t];
  return 1;
}

__declspec(dllexport) int fl26_economia_ia(uint32_t handle, int32_t* out4)
{
  unsigned char* blk = block();
  uint32_t t = SLOT(handle);
  if (!blk || layout() < 0 || !money(blk)[M_NONCE / 4]) return 0;
  estado(blk);
  if (!VALIDO(handle) || g_div[t] < 0) return 0;
  out4[0] = g_B[t]; out4[1] = g_R[t]; out4[2] = g_W[t]; out4[3] = g_dcus[g_div[t]];
  return 1;
}

__declspec(dllexport) int fl26_economia_saude(int32_t* out4)
{
  unsigned char* blk = block();
  if (!blk || layout() < 0 || !money(blk)[M_NONCE / 4]) return 0;
  int32_t* m = money(blk);
  estado(blk); usuario(blk);
  out4[0] = clamp_i((int64_t)m[M_POT / 4] - g_uW, -0x7fffffffLL, 0x7fffffff);
  out4[1] = m[M_TRANSF / 4];
  out4[2] = (int32_t)((uint32_t)m[M_STATE / 4] >> 16);
  out4[3] = clamp_i((int64_t)g_uTV + g_uPAT + g_uSOC, 0, 0x7fffffff);
  return 1;
}

__declspec(dllexport) int fl26_economia_reservar(uint32_t handle, int32_t valor)
{
  unsigned char* blk = block();
  uint32_t t = SLOT(handle);
  if (!g_fin || valor <= 0 || !blk || layout() < 0 || !money(blk)[M_NONCE / 4]) return 0;
  vigiar(blk); estado(blk); usuario_vivo(blk);
  if (!VALIDO(handle) || g_div[t] < 0 || (g_user && t == SLOT(g_user))) return 0;
  g_res[t] = clamp_i((int64_t)g_res[t] + valor, 0, 0x7fffffff);
  if (g_fin >= 2) ponte_um(blk, (int)t);
  return 1;
}

__declspec(dllexport) void fl26_economia_opcoes(int saldo, int mesada_janela)
{
  g_saldo = saldo != 0; g_mjan = mesada_janela > 0 ? mesada_janela : 0;
  if (!g_mjan) { memset(g_mac, 0, sizeof g_mac); g_mac_on = 0; }
  elog("fl26economia: saldo %d (%s), mesada_janela %d (%s)", g_saldo, g_saldo ? "teto 1,5R so da verba; o resto fica de reserva" :
       "teto 1,5R corta o saldo no fechamento", g_mjan, g_mjan ? "R/20 acumula por dia de janela ate R/N" : "R/20 por dia");
}

__declspec(dllexport) void fl26_economia_reserva(int x10, int pmil)
{
  g_rx = x10 > 0 ? x10 : 0; g_rp = pmil > 0 ? (pmil > 1000 ? 1000 : pmil) : 0;
  elog("fl26economia: reserva %d/10 x R, %d/1000 do excesso por mes (%s)", g_rx, g_rp, g_rx && g_rp ? "ralo explicito" : "desligado");
}

__declspec(dllexport) void fl26_economia_retrato(int on)
{
  g_ret = on != 0;
  elog("fl26economia: retrato mensal por clube %s", g_ret ? "ligado (fl26economia_retrato_<nonce>_<temporada>.tsv, pasta do livro)" : "desligado");
}

__declspec(dllexport) void fl26_economia_fin(int modo)
{
  g_fin = modo < 0 ? 0 : modo > 2 ? 2 : modo;
  g_ready = 0; g_disp_nonce = g_disp_ym = 0; g_user_dia = g_ult_dia = 0;
  const unsigned char* p = g_base ? (const unsigned char*)(uintptr_t)(g_base + OPC_RVA) : 0;
  elog("fl26economia: fin %d (%s); registro do clube %s, opcao de orcamento %s", g_fin,
       g_fin == 2 ? "contabilidade unica + ponte nativa team+0x648" : g_fin ? "contabilidade unica" : "desligado, ML-CUSTO-01",
       f_team ? "ok" : "AUSENTE (sem verba inicial do Team.bin nem ponte)",
       g_test_blk || (p && p[0] == 0x0f && p[1] == 0xb6 && p[2] == 0x83) ? "ok" : "AUSENTE (x1)");
}

static int vt_cmp(const void* a, const void* b) { uint32_t x = *(const uint32_t*)a, y = *(const uint32_t*)b; return x < y ? -1 : x > y; }
__declspec(dllexport) int fl26_economia_verbas(const uint32_t* v, int n)
{
  free(g_vt); g_vt = 0; g_vn = 0;
  if (!v || n <= 0 || !(g_vt = (uint32_t*)malloc(12 * (size_t)n))) return 0;
  for (int i = 0; i < n; i++)
    if (v[3 * i] && v[3 * i + 1] <= 0xffffff && v[3 * i + 2] <= 0xffffff) memcpy(g_vt + 3 * g_vn++, v + 3 * i, 12);
  qsort(g_vt, g_vn, 12, vt_cmp);
  g_ready = 0; g_disp_nonce = g_disp_ym = 0;
  elog("fl26economia: tabela de migracao de verbas: %d clubes", g_vn);
  return g_vn;
}

__declspec(dllexport) void fl26_economia_teste_falha_migra(int s) { g_test_falha_mig = s; }

static const unsigned char SIG_PRO[16] = {
  @LOCAL_2654960_16@ };
static const unsigned char SIG_CLOSE_TAIL[7] = { @LOCAL_190114_7@ };
static const unsigned char SIG_MV[14] = { @LOCAL_22447760_14@ };
static const unsigned char SIG_DAY_TAIL[7]   = { @LOCAL_24645_7@ };

static unsigned char* tramp(unsigned char* fn, int n)
{
  unsigned char* t = (unsigned char*)VirtualAlloc(0, 0x40, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  if (!t) return 0;
  memcpy(t, fn, n);
  t[n] = 0xFF; t[n + 1] = 0x25; *(uint32_t*)(t + n + 2) = 0; *(uint64_t*)(t + n + 6) = (uint64_t)(uintptr_t)(fn + n);
  FlushInstructionCache(GetCurrentProcess(), t, 0x40);
  return t;
}

static int replace(unsigned char* target, void* handler)
{
  DWORD old;
  if (!VirtualProtect(target, 14, PAGE_EXECUTE_READWRITE, &old)) return 1;
  target[0] = 0xFF; target[1] = 0x25; *(uint32_t*)(target + 2) = 0;
  *(uint64_t*)(target + 6) = (uint64_t)(uintptr_t)handler;
  VirtualProtect(target, 14, old, &old);
  FlushInstructionCache(GetCurrentProcess(), target, 14);
  return 0;
}

static int set_divs(const uint32_t* v, int n)
{
  if (!v || n < 0 || n > MAX_DIV) return 0;
  g_ndiv = 0;
  for (int i = 0; i < n; i++) {
    uint32_t reg = v[4 * i], tier = v[4 * i + 1], rho = v[4 * i + 2], cus = v[4 * i + 3];
    if (!reg || reg > 0xffff || !tier || tier > 9 || rho < 100 || rho > 2000 || cus > 900) continue;
    g_dreg[g_ndiv] = (uint16_t)reg; g_dtier[g_ndiv] = (uint8_t)tier;
    g_drho[g_ndiv] = (uint16_t)rho; g_dcus[g_ndiv] = (uint16_t)cus; g_ndiv++;
  }
  return g_ndiv;
}

__declspec(dllexport) int fl26_economia_install(uint64_t exe_base, const uint32_t* divs, int ndiv, int migrar)
{
  g_base = exe_base;
  if (set_divs(divs, ndiv) <= 0) return 3;
  g_migrar = migrar;
  unsigned char* c = (unsigned char*)(uintptr_t)(exe_base + CLOSE_RVA);
  unsigned char* d = (unsigned char*)(uintptr_t)(exe_base + DAY_RVA);
  if (memcmp(c, SIG_PRO, 16) || memcmp(c + 16, SIG_CLOSE_TAIL, 7) || memcmp(d, SIG_PRO, 16) ||
      memcmp(d + 16, SIG_DAY_TAIL, 7)) return 1;

  f_reg = (reg_fn)(uintptr_t)(exe_base + REG_RVA);
  f_user = (userclub_fn)(uintptr_t)(exe_base + USERCLUB_RVA);
  f_rank = (rankfind_fn)(uintptr_t)(exe_base + RANKFIND_RVA);
  static const unsigned char SIG_TEAM[12] = { @LOCAL_4839360_12@ };
  f_team = memcmp((void*)(uintptr_t)(exe_base + TEAM_RVA), SIG_TEAM, 12) ? 0 : (team_fn)(uintptr_t)(exe_base + TEAM_RVA);
  f_mv = memcmp((void*)(uintptr_t)(exe_base + MV_RVA), SIG_MV, 14) ? 0 : (mv_fn)(uintptr_t)(exe_base + MV_RVA);
  if (!f_mv) elog("fl26economia: 0x141569090 nao e o valor de mercado esperado: taxas da IA desligadas");
  static const unsigned char SIG_TAXA[14] = { @LOCAL_15644256_14@ };
  f_taxa = memcmp((void*)(uintptr_t)(exe_base + TAXA_RVA), SIG_TAXA, 14) ? 0 : (taxa_fn)(uintptr_t)(exe_base + TAXA_RVA);
  if (!f_taxa) elog("fl26economia: 0x140eec060 nao e a taxa do TeamContract esperada: troca da IA paga o valor de mercado");
  static const unsigned char SIG_TAB[5] = { @LOCAL_22516112_5@ };
  f_tab = memcmp((void*)(uintptr_t)(exe_base + TAB_RVA), SIG_TAB, 5) ? 0 : (tab_fn)(uintptr_t)(exe_base + TAB_RVA);
  if (!f_tab) elog("fl26economia: 0x141579b90 nao e a tabela esperada: merito por posicao desligado");
  static const unsigned char SIG_TABANT[5] = { @LOCAL_22516128_5@ };
  f_tabant = memcmp((void*)(uintptr_t)(exe_base + TABANT_RVA), SIG_TABANT, 5) ? 0 : (tab_fn)(uintptr_t)(exe_base + TABANT_RVA);
  static const unsigned char SIG_RIGHT[16] = { @LOCAL_22515680_16@ };
  f_right = memcmp((void*)(uintptr_t)(exe_base + RIGHT_RVA), SIG_RIGHT, 16) ? 0 : (right_fn)(uintptr_t)(exe_base + RIGHT_RVA);
  if (!f_tabant || !f_right) elog("fl26economia: tabela anterior/direito de vaga fora do esperado: titulos da dinamica desligados");
  if (!(g_tr_close = tramp(c, 16)) || !(g_tr_day = tramp(d, 16))) return 2;
  if (replace(c, (void*)close_hook) || replace(d, (void*)day_hook)) return 2;
  elog("fl26economia: ligado -- %d divisoes, migrar %d", g_ndiv, migrar);
  {
    static const unsigned char SIG_MODO[9] = { @LOCAL_21621488_9@ };
    static const unsigned char SIG_BL[27] = { @LOCAL_20078544_27@ };
    const unsigned char* mo = (const unsigned char*)(uintptr_t)(exe_base + F_MOBJ);
    unsigned char* bl = (unsigned char*)(uintptr_t)(exe_base + BLDIA_RVA);
    if (memcmp((void*)(uintptr_t)(exe_base + F_MODO), SIG_MODO, 9) || mo[0] != 0x48 || mo[1] != 0x8b || mo[2] != 0x05 || mo[7] != 0xc3 ||
        memcmp(bl, SIG_BL, 27)) elog("fl26economia: Rumo ao Estrelato SEM a camada (0x14149f4f0/0x1413269d0 fora do esperado)");
    else {
      f_mobj = (void* (*)(void))(uintptr_t)(exe_base + F_MOBJ); f_modo = (int (*)(void*))(uintptr_t)(exe_base + F_MODO);
      f_bla = (uint64_t (*)(void*))(uintptr_t)(exe_base + BLDIA_A_RVA); f_blb = (uint64_t (*)(void*))(uintptr_t)(exe_base + BLDIA_B_RVA);
      if (replace(bl, (void*)bl_hook)) { f_mobj = 0; f_modo = 0; elog("fl26economia: Rumo ao Estrelato SEM a camada (protecao)"); }
      else elog("fl26economia: Rumo ao Estrelato -- dia do modo 10 0x1413269d0 ligado (fechamento e dia da ML, clube do jogador = IA)");
    }
  }
  return 0;
}

__declspec(dllexport) int fl26_economia_log(char* out, int cap)
{
  long n = g_log_len;
  if (n > cap) n = cap;
  memcpy(out, g_log, n);
  g_log_len = 0;
  return (int)n;
}

__declspec(dllexport) void fl26_economia_config(const char* tsv, int p8)
{
  g_p8 = p8 ? 1 : 0;
  snprintf(g_tsv, sizeof g_tsv, "%s", tsv ? tsv : "");
  elog("fl26economia: P8 %s; livro de transacoes %s", g_p8 ? "ligado (financas da IA)" : "desligado (F1, A/B)",
       g_tsv[0] ? g_tsv : "desligado");
}

__declspec(dllexport) void fl26_economia_livro_renov(int detalhe)
{
  g_renov_det = detalhe ? 1 : 0;
  elog("fl26economia: renovacoes no livro: %s", g_renov_det ? "uma linha por renovacao" : "agregadas por diff (renov_ag)");
}

__declspec(dllexport) void fl26_economia_stats(uint32_t* out4)
{
  for (int i = 0; i < 4; i++) out4[i] = g_stat[i];
}

__declspec(dllexport) int fl26_economia_teste(unsigned char* blk, uint32_t money_off, uint32_t pcount_off,
                                              reg_fn reg, userclub_fn user, rankfind_fn rank, fanspost_fn fans,
                                              const char* dir, const uint32_t* divs, int ndiv, int migrar)
{
  g_test_blk = blk; o_money = money_off; o_pcount = pcount_off; o_rank = 0;
  f_reg = reg; f_user = user; f_rank = rank; f_fans = fans; g_fans_tried = 1;
  snprintf(g_test_dir, sizeof g_test_dir, "%s", dir ? dir : ".");
  g_ready = 0; g_disp_nonce = g_disp_ym = 0; memset(g_stat, 0, sizeof g_stat); g_dia_feito = 0;
  g_migrar = migrar;
  return set_divs(divs, ndiv);
}
__declspec(dllexport) void fl26_economia_teste_fechamento_pre(void) { close_pre(); }
__declspec(dllexport) void fl26_economia_teste_modo(int m) { g_test_modo = m; }
__declspec(dllexport) void fl26_economia_teste_bl_dia(void) { bl_dia(); }
__declspec(dllexport) void fl26_economia_teste_fechamento_pos(void) { close_post(); }
__declspec(dllexport) void fl26_economia_teste_dia(void) { day_pre(); }
__declspec(dllexport) void fl26_economia_teste_mv(mv_fn f) { f_mv = f; }
__declspec(dllexport) void fl26_economia_teste_taxa(taxa_fn f) { f_taxa = f; }
__declspec(dllexport) void fl26_economia_teste_data(uint32_t ym) { g_test_ym = ym; }
__declspec(dllexport) void fl26_economia_teste_esquecer(void) { g_ready = 0; g_disp_nonce = g_disp_ym = 0; g_prev_n = 0; }
__declspec(dllexport) void fl26_economia_teste_tabela(tab_fn f) { f_tab = f; }
__declspec(dllexport) void fl26_economia_teste_tabela_ant(tab_fn f) { f_tabant = f; }
__declspec(dllexport) void fl26_economia_teste_direito(right_fn f) { f_right = f; }
__declspec(dllexport) void fl26_economia_teste_reputacao(rep_fn f) { f_rep = f; }
__declspec(dllexport) void fl26_economia_teste_garantir(garantir_fn f) { f_garantir = f; }
__declspec(dllexport) void fl26_economia_teste_dia_do_mes(uint32_t d) { g_test_doy = d ? d - 1 : 0; }
__declspec(dllexport) void fl26_economia_teste_clubes(team_fn f, int opcao) { f_team = f; g_test_opc = opcao; }
