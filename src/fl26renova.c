#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define SITE_RVA   0x0f28704
#define BACK_RVA   0x0f287a6
#define THR_RVA    0x36fcce0
#define YRS_RVA    0x27ec4e0
#define ROLE_RVA   0x0ee1c40
#define SAL_RVA    0x15683b0
#define RNG_RVA    0x15872f0
#define OVR_RVA    0x15130f0
#define PREC_RVA   0x14bc9a0

#define R_END   0x138
#define R_WAGE  0x15c
#define R_FLAGS 0x14a
#define T_ROSTER 0x14c
#define T_COUNT  0x426

typedef int      (*role_fn)(uint64_t pid, uint32_t team);
typedef int      (*sal_fn)(uint64_t pid, uint32_t team);
typedef int      (*rng_fn)(int* n);
typedef uint8_t  (*ovr_fn)(void* rec, int* pos, int mode);
typedef void*    (*prec_fn)(void* blk, uint64_t pid);
typedef int      (*teto_fn)(uint32_t h, int32_t* verba, int32_t* folga);
typedef int      (*ia_fn)(uint32_t h, int32_t* out4);

static uint64_t g_base;
static int g_pol = 1;
static int g_piso = 0;
static int g_rede_on = 0;
static int g_metas = 0;
static int nivel_clube(uint32_t team);
typedef int (*jren_fn)(uint64_t pid, uint32_t comprador, int ctx, int32_t sal_of, int32_t anos, int32_t* out8);
static jren_fn f_jren; static int g_jren_tried;
static role_fn f_role; static sal_fn f_sal; static rng_fn f_rng; static ovr_fn f_ovr; static prec_fn f_prec;
static teto_fn f_teto; static ia_fn f_ia; static int g_eco_tried;
static const int32_t* g_thr; static const int32_t* g_yrs;
static unsigned char* g_stub;
static char g_log[8192]; static long g_log_len;
static char g_path[MAX_PATH]; static FILE* g_f; static long long g_fsize;
static int g_detail = 1;

#define AUMENTO_MAX  100
#define AUMENTO_CRISE  5
#define ELENCO_CURTO  25
#define PISO_ELENCO 19
#define PISO_GK      2
#define IDADE_MAX_EXTRA 32
#define LOG_TETO   (256LL << 20)

static void elog(const char* fmt, ...)
{
  char line[300]; va_list ap; va_start(ap, fmt);
  int n = vsnprintf(line, sizeof line - 1, fmt, ap); va_end(ap);
  if (n < 0) return; if (n > (int)sizeof line - 2) n = sizeof line - 2;
  line[n++] = '\n';
  if (g_log_len + n < (long)sizeof g_log) { memcpy(g_log + g_log_len, line, n); g_log_len += n; }
}

static void tsv(const char* fmt, ...)
{
  if (!g_path[0]) return;
  if (!g_f) {
    g_f = fopen(g_path, "ab"); if (!g_f) { g_path[0] = 0; return; }
    setvbuf(g_f, 0, _IOFBF, 1 << 16);
    fseek(g_f, 0, SEEK_END); g_fsize = ftell(g_f);
    if (g_fsize == 0) g_fsize += fprintf(g_f, "tipo\tdata\tclube\tpid\tidade\tovr\tforca\telenco\tpapel\tmotivo\tsal_antes\tsal_depois\tsal_mercado\tanos\tfim_antes\tfim_depois\n");
  }
  if (g_fsize > LOG_TETO && fmt[0] != 'r') return;
  va_list ap; va_start(ap, fmt); int n = vfprintf(g_f, fmt, ap); va_end(ap);
  if (n > 0) g_fsize += n;
}

static uint32_t mix(uint64_t x)
{
  x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; x ^= x >> 33;
  return (uint32_t)x;
}

__declspec(dllexport) uint32_t fl26_renova_fim(uint32_t cend, uint32_t today, int anos)
{
  uint32_t y = today & 0xffff;
  if ((today & 0xff0000) > (cend & 0xff0000)) y++;
  return (cend & 0xffff0000u) | ((y + anos) & 0xffff);
}

__declspec(dllexport) int fl26_renova_vontade(int idade, int ovr, int forca, int32_t sal_novo, int32_t sal_mercado)
{
  int p = 0;
  if (idade <= 29 && ovr - forca >= 8) p += 6 * (ovr - forca - 7);
  if (sal_mercado > 0 && sal_novo < sal_mercado) {
    int gap = (int)((int64_t)(sal_mercado - sal_novo) * 100 / sal_mercado);
    if (gap > 30) p += (gap - 30) / 2;
  }
  if (p > 60) p = 60;
  return 100 - p;
}

__declspec(dllexport) int32_t fl26_renova_salario(int32_t antes, int32_t mercado, int32_t folga, int crise)
{
  if (antes <= 0 || mercado <= antes) return mercado > 0 ? mercado : antes;
  int64_t teto = (int64_t)antes * (100 + (crise ? AUMENTO_CRISE : AUMENTO_MAX)) / 100;
  if (folga >= 0 && antes + (int64_t)folga < teto) teto = antes + (int64_t)folga;
  return (int32_t)(mercado < teto ? mercado : teto);
}

enum { M_NADA, M_NATIVO, M_ELENCO, M_QUALIDADE, M_PROMESSA, M_PISO, M_PLANO, M_FALTA, M_ESTRELA };
static const char* MOTIVO[] = { "sai", "nativo", "elenco", "qualidade", "promessa", "piso", "plano", "falta", "estrela" };
__declspec(dllexport) int fl26_renova_politica(int papel, int idade, int ovr, int forca, int elenco, int dias,
                                               int janela, int emprestado, int nat_anos, uint32_t h, int* motivo)
{
  *motivo = M_NADA;
  if (nat_anos > 0) {
    int a = nat_anos;
    if (idade >= 31) a = 1;
    else if (idade <= 23 && papel >= 1 && papel <= 3) a = 3 + (int)((h >> 8) % 3);
    else if (idade <= 23 && papel == 5 && a < 3) a = 3;
    *motivo = M_NATIVO;
    return a;
  }
  if (dias > janela || emprestado || idade > IDADE_MAX_EXTRA) return 0;
  if (elenco <= ELENCO_CURTO && ovr >= forca - 15) *motivo = M_ELENCO;
  else if (ovr >= forca - 8 && papel != 7) *motivo = M_QUALIDADE;
  else if (idade <= 21 && ovr >= forca - 10) *motivo = M_PROMESSA;
  else return 0;
  return idade >= 30 ? 1 : 2;
}

#define ULTIMO 214
static const uint8_t OFERTA[4][4] = { { 90, 80, 65, 50 }, { 70, 55, 45, 35 }, { 45, 35, 25, 20 }, { 95, 90, 85, 80 } };

static int g_m1 = 0, g_m1_piso = 19, g_m1_max_dia = 150, g_m1_teto = 60000;
static uint8_t g_alvo[512][4];
#define ALVO_PADRAO 22
__declspec(dllexport) int fl26_renova_clube(int papel, int idade, int ovr, int forca, int nivel, int dias, int nat_anos,
                                            int falta, uint32_t h, int* motivo)
{
  *motivo = M_NADA;
  if (nivel < 1) nivel = 1; if (nivel > 4) nivel = 4;
  if (dias > ULTIMO) {
    if (papel == 1 && idade <= 27 && nat_anos > 0) { *motivo = M_ESTRELA; return nat_anos < 3 ? 3 : nat_anos; }
    return 0;
  }
  int cl = papel == 1 || papel == 2 ? 0 : papel == 3 ? 1 : papel == 5 ? 3 : papel == 4 || papel == 6 ? 2 : -1;
  int anos = idade >= 31 ? 1 : idade <= 23 && (cl == 0 || cl == 3) ? 3 : nivel >= 3 ? 1 : 2;
  if (falta && (idade <= 34 || (falta == 2 && idade <= 41))) { *motivo = M_FALTA; return anos; }
  if (cl < 0 || idade >= 35) return 0;
  if (g_m1 && cl == 2 && ovr < forca - 12 + (idade > 30 ? 2 * (idade - 30) : 0)) return 0;
  if (g_m1 && cl == 0 && idade <= 30 && ovr >= forca - 3) { *motivo = M_PLANO; return anos; }
  if ((int)(h % 100) >= OFERTA[cl][nivel - 1]) return 0;
  *motivo = M_PLANO; return anos;
}

__declspec(dllexport) int fl26_renova_piso(int elenco, int vencem, int ficam, int gk, int gk_vencem, int gk_ficam, int e_gk)
{
  return elenco - vencem + ficam < PISO_ELENCO || (e_gk && gk - gk_vencem + gk_ficam < PISO_GK);
}

static int dia_n(uint32_t d)
{
  int y = (int)(d & 0xffff), m = (int)((d >> 16) & 0xff), dd = (int)(d >> 24);
  if (m < 3) { y--; m += 12; }
  return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + dd;
}

static int fecha_n(uint32_t today)
{
  uint32_t m = (today >> 16) & 0xff, y = today & 0xffff;
  return m <= 1 ? dia_n(y | 1u << 16 | 31u << 24) : m == 7 || m == 8 ? dia_n(y | 8u << 16 | 31u << 24) : 0;
}

__declspec(dllexport) int fl26_livres_lista(int idade, int ovr, int forca, int emp, int proprio, int tempo)
{
  return tempo && proprio && !emp && idade <= 31 && ovr >= forca - 10;
}

typedef int (*exig_fn)(uint64_t pid, uint32_t comprador, int ctx, int32_t* out6);
typedef int (*lanc_fn)(uint32_t handle, int32_t valor, int tipo, uint32_t pid);
static exig_fn f_exig; static lanc_fn f_lanc; static int g_luv_tried; static uint64_t g_luv[4];
static void luvas(uint64_t key, uint32_t h, int ctx)
{
  if (!g_luv_tried) {
    g_luv_tried = 1;
    HMODULE j = GetModuleHandleA("fl26jogador.dll"), e = GetModuleHandleA("fl26economia.dll");
    f_exig = j ? (exig_fn)(uintptr_t)GetProcAddress(j, "fl26_jogador_exigencia") : 0;
    f_lanc = e ? (lanc_fn)(uintptr_t)GetProcAddress(e, "fl26_economia_lancar") : 0;
    elog("fl26renova: luvas %s", f_exig && f_lanc ? "do modelo do jogador, debitadas pelo fl26economia" : "desligadas (fl26_jogador_exigencia/fl26_economia_lancar ausente)");
  }
  if (!f_exig || !f_lanc) return;
  int32_t o6[6] = { 0 };
  if (f_exig(key, h, ctx, o6) != 1 || o6[4] <= 0) { g_luv[3]++; return; }
  int r = f_lanc(h, o6[4], 1, (uint32_t)(key >> 32));
  g_luv[r >= 0 && r <= 2 ? r : 0]++;
}

static int jren(void)
{
  if (!g_jren_tried) {
    g_jren_tried = 1;
    HMODULE h = GetModuleHandleA("fl26jogador.dll");
    f_jren = h ? (jren_fn)(uintptr_t)GetProcAddress(h, "fl26_jogador_aceita") : 0;
    elog("fl26renova: exigencia na renovacao %s", f_jren ? "do jogador (fl26_jogador_aceita, ML-ATRATIVIDADE)" : "pela regra P10 (fl26_jogador_aceita ausente)");
  }
  return f_jren != 0;
}

static uint32_t g_run_day; static int g_n[8]; static LARGE_INTEGER g_t0, g_tacc, g_freq;
static unsigned char* g_team; static int g_forca, g_elenco;
static int g_vencem, g_ficam, g_gk, g_gkv, g_gkf, g_gka, g_own;
#define R_CLUBE 0x12c
#define T_USER  0x41d

#define F_MOBJ   0x149a470
#define F_MODO   0x149f4f0
#define B_JOGBL  0x1819540
static void* (*f_mobj)(void); static int (*f_modo)(void*);
static void* bloco(void);
static int modo_bl(void) { void* o = f_mobj && f_modo ? f_mobj() : 0; return o && f_modo(o) == 10; }
static int gestor(const unsigned char* t) { return !t[T_USER] && !modo_bl(); }
static int jogador_bl(void* blk, uint64_t k)
{
  uint32_t u = blk && modo_bl() ? (uint32_t)(*(uint64_t*)((uint8_t*)blk + B_JOGBL) >> 32) : 0;
  return u && (uint32_t)(k >> 32) == u;
}

static void resumo(void)
{
  if (!g_run_day) return;
  double us = g_freq.QuadPart ? (double)g_tacc.QuadPart * 1e6 / g_freq.QuadPart : 0;
  tsv("resumo\t%u-%02u-%02u\tvisitados %d\tnativo %d\textra %d\trecusa %d\tsai %d\tus %.0f\tcaro %d\tlista %d\n",
      g_run_day & 0xffff, (g_run_day >> 16) & 0xff, g_run_day >> 24, g_n[0], g_n[1], g_n[2], g_n[3], g_n[4], us, g_n[5], g_n[6]);
  elog("fl26renova: %u-%02u-%02u visitados %d, renovados pelo jogo %d, extras %d, recusas %d, saem %d, %.0f us, caros %d, listados %d",
       g_run_day & 0xffff, (g_run_day >> 16) & 0xff, g_run_day >> 24, g_n[0], g_n[1], g_n[2], g_n[3], g_n[4], us, g_n[5], g_n[6]);
  if (g_f) fflush(g_f);
  memset(g_n, 0, sizeof g_n); g_tacc.QuadPart = 0;
}

static void clube(unsigned char* team, void* blk, uint32_t h, uint32_t today)
{
  if (team == g_team) return;
  g_team = team;
  g_vencem = g_ficam = g_gk = g_gkv = g_gkf = g_gka = g_own = 0;
  int n = *(uint16_t*)(team + T_COUNT) & 0x7f, ov[128], k = 0;
  for (int i = 0; i < n; i++) {
    void* r = f_prec(blk, *(uint64_t*)(team + T_ROSTER + 8 * i));
    int pos = 13;
    if (r) ov[k++] = f_ovr(r, &pos, 2);
    if (r) {
      unsigned char* q = (unsigned char*)r; int gk = (*(uint32_t*)(q + 4) >> 28) == 0;
      int vence = *(uint32_t*)(q + R_CLUBE) == h && !(*(q + R_FLAGS) & 1) && dia_n(*(uint32_t*)(q + R_END)) <= fecha_n(today);
      int own = *(uint32_t*)(q + R_CLUBE) == h && !(*(q + R_FLAGS) & 1);
      g_gk += gk; g_vencem += vence; g_gkv += vence && gk; g_gka += gk && own; g_own += own;
    }
  }
  for (int i = 1; i < k; i++) for (int j = i; j > 0 && ov[j] > ov[j - 1]; j--) { int t = ov[j]; ov[j] = ov[j - 1]; ov[j - 1] = t; }
  int m = k < 11 ? k : 11, s = 0;
  for (int i = 0; i < m; i++) s += ov[i];
  g_forca = m ? (s + m / 2) / m : 0; g_elenco = n;
}

static void clube_sujo(uint32_t h);

static void eco(uint32_t team, int32_t* folga, int* crise)
{
  *folga = -1; *crise = 0;
  if (!g_eco_tried) {
    g_eco_tried = 1;
    HMODULE h = GetModuleHandleA("fl26economia.dll");
    f_teto = h ? (teto_fn)(uintptr_t)GetProcAddress(h, "fl26_economia_teto") : 0;
    f_ia = h ? (ia_fn)(uintptr_t)GetProcAddress(h, "fl26_economia_ia") : 0;
    elog("fl26renova: fl26economia %s", f_teto && f_ia ? "presente (teto pela folga do orcamento-sombra)" : "ausente (so o teto de aumento)");
  }
  int32_t v, f, o[4];
  if (f_teto && f_teto(team, &v, &f)) *folga = f;
  if (f_ia && f_ia(team, o)) *crise = o[0] < -(o[1] / 2);
}

__declspec(dllexport) void fl26_renova_decide(unsigned char* rec, uint64_t pid, uint32_t team, int dias,
                                              uint32_t idade_raw, uint32_t today, unsigned char* tptr, void* blk)
{
  LARGE_INTEGER t1; QueryPerformanceCounter(&t1);
  if (today != g_run_day) { resumo(); g_run_day = today; g_team = 0; }
  int idade = idade_raw & 0xff;
  int faixa = idade <= 23 ? 0 : idade > 29 ? 2 : 1;
  int papel = f_role(pid, team), i = papel * 3 + faixa;

  int nat = 0, casou = 0;
  if (dias <= g_thr[i]) {
    casou = 1; nat = g_yrs[i];
    if (nat == 6) { int n3 = 3; nat = 3 + f_rng(&n3); }
  }
  uint32_t cend = *(uint32_t*)(rec + R_END);
  int32_t antes = *(int32_t*)(rec + R_WAGE);
  g_n[0]++;
  if (g_pol == 0) {
    if (casou) { *(uint32_t*)(rec + R_END) = fl26_renova_fim(cend, today, nat); *(int32_t*)(rec + R_WAGE) = f_sal(pid, team); clube_sujo(team); }
    goto fim;
  }
  if ((cend & 0xffff) == 0xffff) goto fim;
  {
    clube(tptr, blk, team, today);
    void* r = rec; int pos = 13;
    int ovr = f_ovr(r, &pos, 2);
    int emp = *(rec + R_FLAGS) & 1, motivo;
    uint32_t h = mix(pid ^ ((uint64_t)cend << 32));
    int anos = fl26_renova_politica(papel, idade, ovr, g_forca, g_elenco, dias, g_thr[5], emp, casou ? nat : 0, h, &motivo);
    int proprio = *(uint32_t*)(rec + R_CLUBE) == team && !emp && dia_n(cend) <= fecha_n(today), e_gk = (*(uint32_t*)(rec + 4) >> 28) == 0;
    if (g_metas) {
      int falta = proprio && ((g_m1 ? g_own : g_elenco) - g_vencem + g_ficam < (g_m1 ? g_m1_piso : 22) || (e_gk && (g_m1 ? g_gka : g_gk) - g_gkv + g_gkf < 2));
      int fgk = g_m1 && falta && e_gk && g_gka - g_gkv + g_gkf < 2 && !gestor(tptr);
      anos = fl26_renova_clube(papel, idade, ovr, g_forca, nivel_clube(team), dias, casou ? nat : 0, falta + fgk, h, &motivo);
      if (g_m1 && anos && motivo == M_PLANO && (papel == 4 || papel == 6)) {
        int32_t fo; int cr; eco(team, &fo, &cr); if (cr) anos = 0;
      }
    }
    if (!anos && g_piso && proprio && fl26_renova_piso(g_elenco, g_vencem, g_ficam, g_gk, g_gkv, g_gkf, e_gk)) {
      anos = idade >= 30 ? 1 : 2; motivo = M_PISO;
    }
    if (!anos) {
      if (dias <= (g_metas ? ULTIMO : g_thr[5])) {
        g_n[4]++;
        if (g_detail) tsv("sai\t%u-%02u-%02u\t%u\t%llu\t%d\t%d\t%d\t%d\t%d\tsai\t%d\t\t\t0\t%08x\t\n", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                          team >> 14, (unsigned long long)(pid >> 32), idade, ovr, g_forca, g_elenco, papel, antes, cend);
      }
      goto fim;
    }
    int32_t folga; int crise; eco(team, &folga, &crise);
    int32_t mercado = f_sal(pid, team);
    int32_t novo = fl26_renova_salario(antes, mercado, folga, crise);
    int aceite = fl26_renova_vontade(idade, ovr, g_forca, novo, mercado), caro = 0;
    int32_t o8[8] = { 0 };
    int dj = motivo != M_PISO && jren() ? f_jren(pid, team, 3, novo, anos, o8) : -1;
    if (dj >= 0) {
      aceite = dj ? 100 : 0;
      if (!dj && (o8[2] == 3 || o8[2] == 7)) {
        int vale = (papel >= 1 && papel <= 3) || ovr >= g_forca - 3;
        int32_t teto = fl26_renova_salario(antes, o8[3] > novo ? o8[3] : novo, folga, crise);
        int na = o8[5] > 0 && anos < o8[5] ? o8[5] : o8[6] > 0 && anos > o8[6] ? o8[6] : anos;
        if (vale && (teto > novo || na != anos)) {
          if (teto > novo) novo = teto;
          anos = na; dj = f_jren(pid, team, 3, novo, anos, o8); aceite = dj > 0 ? 100 : 0;
        } else if (!vale && o8[3] > novo) caro = 1;
      }
    }
    if (motivo != M_PISO && (caro || (int)(h % 100) >= aceite)) {
      g_n[caro ? 5 : 3]++;

      int lista = fl26_livres_lista(idade, ovr, g_forca, emp, *(uint32_t*)(rec + R_CLUBE) == team, dia_n(cend) > fecha_n(today));
      if (lista) { *(uint32_t*)(rec + 0x148) |= 0x20000u; g_n[6]++; }
      if (g_detail) tsv("%s\t%u-%02u-%02u\t%u\t%llu\t%d\t%d\t%d\t%d\t%d\t%s%s\t%d\t%d\t%d\t%d\t%08x\t\n", caro ? "caro" : "recusa", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                        team >> 14, (unsigned long long)(pid >> 32), idade, ovr, g_forca, g_elenco, papel, MOTIVO[motivo], lista ? "+lista" : "", antes, novo, mercado, anos, cend);
      goto fim;
    }
    uint32_t nfim = fl26_renova_fim(cend, today, anos);
    *(uint32_t*)(rec + R_END) = nfim;
    *(int32_t*)(rec + R_WAGE) = novo; clube_sujo(team);
    g_n[motivo == M_NATIVO ? 1 : 2]++;
    if (motivo != M_PISO) luvas(pid, team, 3);
    if (proprio) { g_ficam++; g_gkf += e_gk; }
    if (g_detail) tsv("renova\t%u-%02u-%02u\t%u\t%llu\t%d\t%d\t%d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%08x\t%08x\n", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                      team >> 14, (unsigned long long)(pid >> 32), idade, ovr, g_forca, g_elenco, papel, MOTIVO[motivo], antes, novo, mercado, anos, cend, nfim);
  }
fim:;
  LARGE_INTEGER t2; QueryPerformanceCounter(&t2); g_tacc.QuadPart += t2.QuadPart - t1.QuadPart;
}

#define EXP_SITE   0x0fcfa8a
#define POST_RVA   0x14a03e0
#define F_PROPOSTA 0x0f29a50
#define F_TEAMREC  0x14bb580
#define F_DISP     0x0f7e320
#define F_HOJE     0x15765e0
#define F_JANELA   0x151e340
#define F_LEAGUE   0x1510160
#define F_REG_CID  0x150b7d0
#define G_ROOT     0x3705e10
#define O_INDICE   0x400
#define R_AGE      0x1c
#define R_NAT      0x144
#define R_ST       0x13c
#define MAXC       4096
#define NCL        16384
#define NPOOL      32768
#define NNEED      8192
#define NSAL       12

typedef void      (*prop_fn)(void*, void*, int);
typedef uint32_t* (*hoje_fn)(uint32_t*);
typedef uint8_t   (*jan_fn)(uint32_t*);
typedef uint8_t*  (*trec_fn)(void*, uint32_t);
typedef int       (*disp_fn)(uint64_t, uint32_t);
typedef uint32_t  (*lig_fn)(uint32_t*);
typedef int32_t*  (*rcid_fn)(int32_t*, uint16_t*);
static prop_fn f_prop; static hoje_fn f_hoje; static jan_fn f_jan; static trec_fn f_trec; static disp_fn f_disp;
static lig_fn f_lig; static rcid_fn f_rcid; static void* (*f_blk)(void);

static int L_max_plano = 0;
static int L_on = 0, L_teto_us = 20000, L_teto_prop_us = 60000, L_max_dia = 150, L_max_fora = 40, L_max_clube = 5, L_elenco_max = 25;

#define PISO_N 19
#define PISO_G 2
#define ALVO_PLANO 22

static uint16_t g_cpais[MAXC]; static uint8_t g_cconf[MAXC], g_cdiv[MAXC], g_pconf[512]; static int g_geo;
#define MAXT (1 << 17)
static uint16_t g_tpais[MAXT];
static int load_geo(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return 0;
  char ln[160]; int a, b, c, d, n = 0;
  while (fgets(ln, sizeof ln, f)) {
    if (ln[0] == '#') continue;
    if (ln[0] == 't') { if (sscanf(ln + 1, "%d %d", &a, &b) == 2 && a > 0 && a < MAXT && b > 0 && b < 512) g_tpais[a] = (uint16_t)b; continue; }
    if (sscanf(ln, "%d %d %d %d", &a, &b, &c, &d) == 4 && a >= 0 && a < MAXC && b > 0 && b < 512) {
      g_cpais[a] = (uint16_t)b; g_cconf[a] = (uint8_t)c; g_cdiv[a] = (uint8_t)d; g_pconf[b] = (uint8_t)c; n++;
    }
  }
  fclose(f);
  return n;
}

static int load_alvo(const char* path)
{
  FILE* f = fopen(path, "r");
  if (!f) return 0;
  char ln[160]; int a, b, c, on = 0;
  while (fgets(ln, sizeof ln, f)) {
    if (ln[0] == '#') continue;
    if (sscanf(ln, "ligado %d", &a) == 1) { on = a == 1; continue; }
    if (sscanf(ln, "piso %d", &a) == 1) { if (a >= 16 && a <= 22) g_m1_piso = a; continue; }

    if (sscanf(ln, "max_dia %d", &a) == 1) { if (a >= 150 && a <= 400) g_m1_max_dia = a; continue; }
    if (sscanf(ln, "teto_prop_us %d", &a) == 1) { if (a >= 60000 && a <= 150000) g_m1_teto = a; continue; }
    if (sscanf(ln, "%d %d %d", &a, &b, &c) == 3 && a > 0 && a < 512 && b >= 1 && b <= 4 && c >= 19 && c <= 30) g_alvo[a][b - 1] = (uint8_t)c;
  }
  fclose(f);
  return on;
}

static void* bloco(void)
{
  if (f_blk) return f_blk();
  uint8_t* o = *(uint8_t**)(uintptr_t)(g_base + G_ROOT);
  return o ? *(void**)(o + 0x48) : 0;
}

static int geo_clube(uint32_t h, int32_t cid, int* pais, int* conf)
{
  if (cid >= 0 && cid < MAXC && g_cdiv[cid] >= 1) { *pais = g_cpais[cid]; *conf = g_cconf[cid]; return g_cdiv[cid]; }
  uint32_t tid = h >> 14;
  if (tid < 1000 || tid >= MAXT || !g_tpais[tid]) return 0;
  *pais = g_tpais[tid]; *conf = g_pconf[g_tpais[tid]]; return 3;
}
static int div_clube(uint32_t h, int32_t* pcid)
{
  uint32_t hh = h; uint16_t reg = (uint16_t)f_lig(&hh); int32_t cid = -1;
  f_rcid(&cid, &reg);
  if (pcid) *pcid = cid;
  int p, c; return geo_clube(h, cid, &p, &c);
}
static int nivel_clube(uint32_t team)
{
  static uint32_t t0; static int n0;
  if (team == t0) return n0;
  t0 = team; n0 = g_geo && f_lig && f_rcid ? div_clube(team, 0) : 2;
  if (n0 < 1) n0 = 2; if (n0 > 4) n0 = 4;
  return n0;
}

static const uint8_t LINHA[16] = { 0, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3 };
static const uint8_t LIN_MIN[4] = { 2, 4, 4, 2 };
static int pos_de(const uint8_t* r) { return (int)(*(const uint32_t*)(r + 4) >> 28); }
static int vence_ate(const uint8_t* r, uint32_t h, int lim)
{
  uint32_t ce = *(const uint32_t*)(r + R_END);
  return *(const uint32_t*)(r + R_CLUBE) == h && !(r[R_FLAGS] & 1) && (ce & 0xffff) != 0xffff && dia_n(ce) <= lim;
}

static struct rede { uint32_t h, dia; uint8_t nk; uint64_t keep[8]; } g_rede[NCL];
static struct { uint64_t vistos, mantidos, clubes; } RS;

__declspec(dllexport) uint32_t fl26_rede_escolhe(int elenco, int gk, int n, const int* e_gk, const int* ovr, const int* idade)
{
  int sc[32], usado[32] = { 0 }; uint32_t m = 0;
  if (n > 32) n = 32;
  int gkv = 0; for (int i = 0; i < n; i++) { gkv += e_gk[i]; sc[i] = ovr[i] - (idade[i] > 33 ? 3 * (idade[i] - 33) : 0); }
  int kg = PISO_G - (gk - gkv); if (kg < 0) kg = 0;
  for (int k = 0; k < kg; k++) {
    int b = -1; for (int i = 0; i < n; i++) if (!usado[i] && e_gk[i] && idade[i] < (g_m1 ? 42 : 39) && (b < 0 || sc[i] > sc[b])) b = i;
    if (b < 0) break; usado[b] = 1; m |= 1u << b;
  }
  int fica = 0; for (int i = 0; i < n; i++) fica += usado[i];
  int kn = PISO_N - (elenco - n) - fica;
  for (int k = 0; k < kn; k++) {
    int b = -1; for (int i = 0; i < n; i++) if (!usado[i] && idade[i] < 39 && (b < 0 || sc[i] > sc[b])) b = i;
    if (b < 0) break; usado[b] = 1; m |= 1u << b;
  }
  return m;
}

static struct rede* rede_clube(void* blk, uint32_t h, uint32_t today)
{
  struct rede* c = &g_rede[h & (NCL - 1)];
  int dn = dia_n(today);
  if (c->h == h && c->dia == (uint32_t)dn) return c;
  c->h = h; c->dia = (uint32_t)dn; c->nk = 0;
  uint8_t* t = f_trec(blk, h);
  if (!t || gestor(t) || div_clube(h, 0) < 1) return c;
  RS.clubes++;
  int n = *(uint16_t*)(t + T_COUNT) & 0x7f, gk = 0, m = 0, egk[32], ov[32], id[32], own = 0, gko = 0, xbl = 0, xg = 0; uint64_t ks[32];
  for (int i = 0; i < n && i < 40; i++) {
    uint64_t k = *(uint64_t*)(t + T_ROSTER + 8 * i);
    uint8_t* r = (uint8_t*)f_prec(blk, k);
    if (!r) continue;
    int g = pos_de(r) == 0; gk += g;
    int o = *(uint32_t*)(r + R_CLUBE) == h && !(r[R_FLAGS] & 1); own += o; gko += o && g;
    if (vence_ate(r, h, dn) && jogador_bl(blk, k)) { xbl++; xg += g; continue; }
    if (m < 32 && vence_ate(r, h, dn)) { int p = 13; egk[m] = g; ov[m] = f_ovr(r, &p, 2); id[m] = r[R_AGE] & 0x3f; ks[m++] = k; }
  }
  uint32_t mask = g_m1 ? fl26_rede_escolhe(own - xbl, gko - xg, m, egk, ov, id) : fl26_rede_escolhe(n - xbl, gk - xg, m, egk, ov, id);
  for (int i = 0; i < m && c->nk < 8; i++) if (mask >> i & 1) c->keep[c->nk++] = ks[i];
  return c;
}

__declspec(dllexport) int fl26_renova_expira(uint8_t* rec)
{
  if (!rec || !g_rede_on) return 0;
  RS.vistos++;
  uint32_t h = *(uint32_t*)(rec + R_CLUBE);
  if (h == 0xffffffffu || !(h >> 14) || (rec[R_FLAGS] & 1)) return 0;
  void* blk = bloco(); uint32_t dt = 0, *hj = f_hoje(&dt);
  if (!blk || !hj) return 0;
  uint32_t today = *hj;
  struct rede* c = rede_clube(blk, h, today);
  uint64_t k = *(uint64_t*)(rec + 0x2c);
  int i = 0; while (i < c->nk && c->keep[i] != k) i++;
  if (i == c->nk) return 0;
  uint32_t cend = *(uint32_t*)(rec + R_END); int32_t antes = *(int32_t*)(rec + R_WAGE);
  int idade = rec[R_AGE] & 0x3f, anos = idade >= 30 ? 1 : 2;
  int32_t folga; int crise; eco(h, &folga, &crise);
  int32_t mercado = f_sal(k, h), novo = fl26_renova_salario(antes, mercado, folga, crise);
  uint32_t nfim = fl26_renova_fim(cend, today, anos);
  *(uint32_t*)(rec + R_END) = nfim; *(int32_t*)(rec + R_WAGE) = novo; clube_sujo(h);
  RS.mantidos++;
  int p = 13, ovr = f_ovr(rec, &p, 2);
  if (g_detail) tsv("rede\t%u-%02u-%02u\t%u\t%llu\t%d\t%d\t\t\t%d\t%s\t%d\t%d\t%d\t%d\t%08x\t%08x\n", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                    h >> 14, (unsigned long long)(k >> 32), idade, ovr, pos_de(rec), pos_de(rec) == 0 ? "goleiro" : "elenco", antes, novo, mercado, anos, cend, nfim);
  return 1;
}

static unsigned char* g_xstub;
static unsigned char* monta_xstub(unsigned char* s, uint64_t expira, uint64_t post)
{
  static const unsigned char a[] = {
    0x51,
    0x52,
    0x48,0x83,0xec,0x28,
    0x48,0x8b,0x4a,0x10,
    0x48,0xb8 };
  static const unsigned char b[] = {
    0xff,0xd0,
    0x48,0x83,0xc4,0x28,
    0x5a,
    0x59,
    0x85,0xc0,
    0x75,0x0e,
    0xff,0x25,0,0,0,0 };
  unsigned n = 0;
  memcpy(s, a, sizeof a); n = sizeof a; memcpy(s + n, &expira, 8); n += 8;
  memcpy(s + n, b, sizeof b); n += sizeof b; memcpy(s + n, &post, 8); n += 8;
  s[n++] = 0xc3;
  FlushInstructionCache(GetCurrentProcess(), s, n);
  return s;
}

static struct cl {
  uint32_t h; int dia, jan; int16_t cid, n, gk, saem, gks, lin[4], lsai[4], forca; uint8_t top[11], nt, div, jn, hoje;
  uint16_t pais; uint8_t conf, user;
  int32_t folga; int op; uint64_t ult[2]; uint8_t segura, qn[4];
  uint64_t sig, sai[8]; uint8_t nsai;
} g_cl[NCL];
static struct fa { uint64_t key; uint32_t i; uint16_t b, nat; uint8_t ovr, idade, pos, conf; } g_pool[NPOOL];
static int g_np;
static int32_t g_porpais[512], g_prox[NPOOL];
static int32_t g_porconf[16], g_proxc[NPOOL], g_gks, g_proxg[NPOOL], g_dono[NPOOL];
static struct nd { int c; uint8_t tipo, lin, nex, urg, emerg; int ex[3]; int cand; int disp; } g_nd[NNEED];
static int g_nn, g_ldia = -1, g_ult_off, g_nsal, g_seg, g_lst[NCL];
static uint32_t g_lrng = 0x9e3779b9u;
static uint32_t lrnd(void) { g_lrng ^= g_lrng << 13; g_lrng ^= g_lrng >> 17; g_lrng ^= g_lrng << 5; return g_lrng; }
static struct { uint64_t dias, clubes, necessidades, livres, propostas, disputas, sem_candidato, sem_folga, teto, us; uint64_t tipo[4], us_et[4]; uint64_t emerg, gk0, gk0_prop, varridos, us_prop, us_luvas; } LS;
static const char* TIPO[4] = { "goleiro", "elenco", "plano", "oportunidade" };
enum { N_GK, N_EL, N_PL, N_OP };

static struct cl* lclube(uint32_t h)
{
  uint32_t i = (h * 0x9e3779b1u) >> 18;
  for (int k = 0; k < NCL; k++, i = (i + 1) & (NCL - 1)) {
    struct cl* c = &g_cl[i];
    if (c->h == h) return c;
    if (!c->h) { memset(c, 0, sizeof *c); c->h = h; c->dia = -1; c->jan = -1; return c; }
  }
  return 0;
}
static void clube_sujo(uint32_t h) { struct cl* c = lclube(h); if (c) c->sig = 0; }

__declspec(dllexport) int fl26_livres_necessidade_alvo(int n, int gk, int saem, int gks, int ja, int janela, int alvo, int* out4)
{
  int nf = n - saem, gf = gk - gks, tot = 0;
  out4[N_GK] = gf < PISO_G ? PISO_G - gf : 0;
  out4[N_EL] = nf + out4[N_GK] < PISO_N ? PISO_N - nf - out4[N_GK] : 0;
  out4[N_PL] = 0; out4[N_OP] = 0;
  if (janela) {
    int f = nf + out4[N_GK] + out4[N_EL];
    if (alvo > 0) out4[N_PL] = f < alvo ? alvo - f : 0;
    else if (saem > 0 && f < ALVO_PLANO) out4[N_PL] = ALVO_PLANO - f < 2 ? ALVO_PLANO - f : 2;
    if (n <= L_elenco_max - 1) out4[N_OP] = 1;
  }
  for (int k = 0; k < 4; k++) tot += out4[k];
  int lim = L_max_clube - ja;
  for (int k = 0; k < 4; k++) {
    if (k == N_GK && gk == 0) continue;
    if (out4[k] > lim) out4[k] = lim < 0 ? 0 : lim; lim -= out4[k];
  }
  if (n + out4[N_GK] + out4[N_EL] + out4[N_PL] + out4[N_OP] > L_elenco_max + 1) out4[N_OP] = 0;
  tot = 0; for (int k = 0; k < 4; k++) tot += out4[k];
  return tot;
}
__declspec(dllexport) int fl26_livres_necessidade(int n, int gk, int saem, int gks, int ja, int janela, int* out4)
{
  return fl26_livres_necessidade_alvo(n, gk, saem, gks, ja, janela, 0, out4);
}

static int alvo_de(int pais, int div)
{
  if (!g_m1) return 0;
  if (div < 1) div = 1; if (div > 4) div = 4;
  return pais > 0 && pais < 512 && g_alvo[pais][div - 1] ? g_alvo[pais][div - 1] : ALVO_PADRAO;
}

static void faixa(int tipo, int forca, int* lo, int* hi)
{
  *lo = tipo == N_GK ? forca - 18 : tipo == N_OP ? forca - 1 : forca - 12; *hi = tipo == N_OP ? forca + 8 : forca + 6;
  if (g_m1 && tipo == N_PL) { *lo = forca - 10; *hi = forca + 8; }
}
__declspec(dllexport) int fl26_livres_nota(int tipo, int lin, int forca, int ovr, int idade, int pos, int mesmo_pais, int mesma_conf)
{
  int gk = pos == 0;
  if (tipo == N_GK ? !gk : gk) return -1;
  if (tipo != N_GK && lin && LINHA[pos & 15] != lin) return -1;
  int lo, hi; faixa(tipo, forca, &lo, &hi);
  int idmax = tipo == N_GK ? 36 : tipo == N_OP ? 30 : 34;
  if (ovr < lo || ovr > hi || idade > idmax || idade < 17) return -1;
  if (tipo == N_OP && !mesmo_pais) return -1;
  int alvo = tipo == N_OP ? forca + 2 : tipo == N_GK ? forca - 5 : forca - 2, d = ovr - alvo, geo = mesmo_pais ? 40 : mesma_conf ? 15 : 0;
  if (g_m1 && tipo == N_PL) return 100 - 3 * (ovr > forca ? ovr - forca : forca - ovr) + geo - (idade > 31 ? 3 * (idade - 31) : 0);
  return 100 - 3 * (d < 0 ? -d : d) + geo + (!g_m1 && idade <= 27 ? 5 : 0);
}

static void log_livre(uint32_t today, struct cl* c, struct fa* a, int tipo, int32_t sal, int disp, int disputa)
{
  if (g_detail) tsv("livre\t%u-%02u-%02u\t%u\t%llu\t%d\t%d\t%d\t%d\t%d\t%s\t%d\t%d\t%d\t0\t\t\n", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                    c->h >> 14, (unsigned long long)(a->key >> 32), a->idade, a->ovr, c->forca, c->n, a->pos, TIPO[tipo], disp, sal, disputa);
}

static int vetado(const struct nd* q, const struct cl* c, int i)
{
  int me = (int)(q - g_nd);
  if (i == q->ex[0] || i == q->ex[1] || i == q->ex[2]) return 1;
  if (g_dono[i] >= 0 && (g_dono[i] == me || g_nd[g_dono[i]].c == q->c || (g_nd[g_dono[i]].urg && !q->urg))) return 1;
  return q->urg && !g_ult_off && (g_pool[i].key == c->ult[0] || g_pool[i].key == c->ult[1]);
}

static int32_t folga_de(struct cl* c) { if (c->folga == -2) { int cr; eco(c->h, &c->folga, &cr); } return c->folga; }

static int cabe(const struct nd* q, struct cl* c, const struct fa* a)
{
  if (q->tipo > (g_m1 ? N_PL : N_EL) || folga_de(c) < 0) return 1;
  if (++g_nsal > NSAL) return 0;
  return f_sal(a->key, c->h) <= c->folga;
}

static int busca(struct nd* q, struct cl* c)
{
  int best = -1, bs = -1, lo, hi;
  g_nsal = 0;
  faixa(q->tipo, c->forca, &lo, &hi);
  for (int pass = 0; pass < 3 && best < 0; pass++) {
    if (pass >= 1 && q->tipo > N_EL && !(g_m1 && q->tipo == N_PL && pass == 1 && c->div <= 2)) break;
    if (pass == 2 && q->tipo != N_GK) break;
    int gl = q->tipo == N_GK && pass > 0;
    int i = pass == 0 ? (c->pais < 512 ? g_porpais[c->pais] : -1) : gl ? g_gks : (c->conf ? g_porconf[c->conf & 15] : -1);
    for (; i >= 0; i = pass == 0 ? g_prox[i] : gl ? g_proxg[i] : g_proxc[i]) {
      struct fa* a = &g_pool[i];
      if (a->ovr > hi) continue;
      if (a->ovr < lo) break;
      if (vetado(q, c, i)) continue;
      if (pass > 0 && a->nat == c->pais) continue;
      if (gl && pass == 1 && (!c->conf || a->conf != c->conf)) continue;
      if (pass == 2 && c->conf && a->conf == c->conf) continue;
      int s = fl26_livres_nota(q->tipo, q->lin, c->forca, a->ovr, a->idade, a->pos, pass == 0, pass <= 1);
      if (s >= 0 && g_dono[i] >= 0) s -= 25;
      if (s > bs && cabe(q, c, a)) { bs = s; best = i; }
    }
  }
  return best;
}

static int busca_emerg(struct nd* q, struct cl* c)
{
  int best = -1, barato = -1, ns = 0; int32_t sb = 0x7fffffff;
  for (int i = g_gks; i >= 0 && ns < 64; i = g_proxg[i]) {
    struct fa* a = &g_pool[i];
    if (a->ovr > c->forca) continue;
    if (a->idade < 17 || a->idade > 38 || vetado(q, c, i) || g_dono[i] >= 0) continue;
    ns++;
    int32_t s = f_sal(a->key, c->h);
    if (folga_de(c) < 0 || s <= c->folga) { best = i; break; }
    if (s < sb) { sb = s; barato = i; }
  }
  if (best < 0 && barato >= 0 && !c->segura) { best = barato; q->emerg = 1; }
  return best;
}

static void log_gk0(uint32_t today, struct cl* c, struct nd* q, const char* res, int32_t sal)
{
  if (g_detail) tsv("goleiro0\t%u-%02u-%02u\t%u\t%llu\t\t\t%d\t%d\t\tgoleiro\t%s\t%d\t%d\t0\t\t\n", today & 0xffff, (today >> 16) & 0xff, today >> 24,
                    c->h >> 14, q->cand >= 0 ? (unsigned long long)(g_pool[q->cand].key >> 32) : 0ULL, c->forca, c->n, res, sal, c->folga);
}

__declspec(dllexport) int fl26_livres_dia(uint8_t* comp)
{
  if (!L_on || !comp || !f_prop || !g_geo) return 0;
  uint32_t dt = 0, *hj = f_hoje(&dt);
  if (!hj) return 0;
  uint32_t today = *hj; int dn = dia_n(today), mes = (today >> 16) & 0xff, dd = (int)(today >> 24);
  if (dn == g_ldia) return 0;
  int janela = f_jan(hj) != 0;
  if (!janela && dd != 1 && dd != 15) return 0;
  g_ldia = dn;
  void* blk = bloco();
  if (!blk) return 0;
  LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
  int jan = (int)(today & 0xffff) * 2 + (mes >= 7), fecha = janela ? fecha_n(today) : 0;
  uint8_t* idx = comp + O_INDICE;
  uint64_t d0[4] = { LS.sem_candidato, LS.sem_folga, LS.disputas, LS.teto }, e0[4], em0 = LS.emerg, g0 = LS.gk0, gp0 = LS.gk0_prop;
  uint64_t v0 = LS.varridos, pp0 = LS.us_prop, pl0 = LS.us_luvas;
  memcpy(e0, LS.us_et, sizeof e0);

  g_np = 0; memset(g_porpais, 0xff, sizeof g_porpais);
  for (int b = 0; b < 70; b++) {
    uint8_t** v = (uint8_t**)(idx + 0x18 * b);
    for (uint8_t* e = v[0]; e && e < v[1]; e += 0x18) {
      uint32_t h = *(uint32_t*)(e + 8);
      if (h == 0xffffffffu) {
        if (*(uint32_t*)(e + 0x10) && g_np < NPOOL) { struct fa* a = &g_pool[g_np++]; memset(a, 0, sizeof *a); a->key = *(uint64_t*)e; a->b = (uint16_t)b; a->i = (uint32_t)((e - v[0]) / 0x18); a->ovr = (uint8_t)(40 + b); }
        continue;
      }
      struct cl* c = lclube(h);
      if (!c) continue;
      if (c->dia != dn) { c->dia = dn; c->nt = 0; c->cid = (int16_t)*(int32_t*)(e + 0xc); c->hoje = 0; c->n = -1; }
      uint8_t o = (uint8_t)(40 + b);
      if (c->nt < 11) c->top[c->nt++] = o; else { memmove(c->top, c->top + 1, 10); c->top[10] = o; }
    }
  }
  LS.livres += (uint64_t)g_np;
  QueryPerformanceCounter(&t1); LS.us_et[0] += (uint64_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);

  int np = 0;
  for (int i = 0; i < g_np; i++) {
    uint8_t* r = (uint8_t*)f_prec(blk, g_pool[i].key);
    if (!r || *(uint32_t*)(r + R_CLUBE) != 0xffffffffu || (*(uint32_t*)(r + R_ST) >> 26 & 1) || jogador_bl(blk, g_pool[i].key)) continue;
    struct fa a = g_pool[i]; a.idade = r[R_AGE] & 0x3f; a.pos = (uint8_t)pos_de(r); a.nat = *(uint16_t*)(r + R_NAT);
    a.conf = a.nat < 512 ? g_pconf[a.nat] : 0; g_pool[np++] = a;
  }
  g_np = np;
  memset(g_porconf, 0xff, sizeof g_porconf); g_gks = -1;
  for (int i = 0; i < g_np; i++) {
    uint16_t p = g_pool[i].nat; g_dono[i] = -1;
    if (p < 512) { g_prox[i] = g_porpais[p]; g_porpais[p] = i; } else g_prox[i] = -1;
    int cf = g_pool[i].conf & 15; g_proxc[i] = g_porconf[cf]; g_porconf[cf] = i;
    if (g_pool[i].pos == 0) { g_proxg[i] = g_gks; g_gks = i; } else g_proxg[i] = -1;
  }

  g_nn = 0; int nl = 0;
  for (int s = 0; s < NCL; s++) {
    struct cl* c = &g_cl[s];
    if (!c->h || c->dia != dn) continue;
    if (c->jan != jan) { c->jan = jan; c->jn = 0; }
    int gp = 0, gc = 0; c->div = (uint8_t)geo_clube(c->h, c->cid, &gp, &gc);
    if (c->div < 1) continue;
    uint8_t* t = f_trec(blk, c->h);
    if (!t || gestor(t) || (*(uint16_t*)(t + T_COUNT) & 0x7f) < 14) continue;
    c->pais = (uint16_t)gp; c->conf = (uint8_t)gc;
    int sm = 0; for (int k = 0; k < c->nt; k++) sm += c->top[k];
    c->forca = (int16_t)(c->nt ? (sm + c->nt / 2) / c->nt : 0);
    int n = *(uint16_t*)(t + T_COUNT) & 0x7f;
    uint64_t sig = (uint64_t)n * 0x9e3779b97f4a7c15ull + ((uint64_t)(uint32_t)fecha << 20) + (uint64_t)(uint32_t)jan;
    for (int i = 0; i < n && i < 40; i++) sig = (sig ^ *(uint64_t*)(t + T_ROSTER + 8 * i)) * 0x100000001b3ull;
    sig |= 1;
    int varre = sig != c->sig || c->nsai > 8 || !((dn + (int)(c->h >> 14)) % 7);
    c->n = (int16_t)n; c->sig = sig; c->saem = c->gks = 0; memset(c->lsai, 0, sizeof c->lsai);
    if (varre) {
      LS.varridos++; c->gk = 0; c->nsai = 0; memset(c->lin, 0, sizeof c->lin);
      for (int i = 0; i < n && i < 40; i++) {
        uint8_t* r = (uint8_t*)f_prec(blk, *(uint64_t*)(t + T_ROSTER + 8 * i));
        if (!r) continue;
        int l = LINHA[pos_de(r) & 15]; c->lin[l]++; c->gk += l == 0;
        uint32_t ce = *(uint32_t*)(r + R_END);
        if (fecha && (ce & 0xffff) != 0xffff && dia_n(ce) <= fecha) { if (c->nsai < 8) c->sai[c->nsai] = *(uint64_t*)(r + 0x2c); c->nsai++; }
        if (fecha && vence_ate(r, c->h, fecha)) { c->saem++; c->gks += l == 0; c->lsai[l]++; }
      }
    } else {
      for (int i = 0; i < c->nsai; i++) {
        uint8_t* r = (uint8_t*)f_prec(blk, c->sai[i]);
        if (!r || !vence_ate(r, c->h, fecha)) continue;
        int l = LINHA[pos_de(r) & 15]; c->saem++; c->gks += l == 0; c->lsai[l]++;
      }
    }
    LS.clubes++;
    int q[4];
    c->folga = -2; c->segura = 0;
    if (!fl26_livres_necessidade_alvo(c->n, c->gk, c->saem, c->gks, c->jn, janela, alvo_de(c->pais, c->div), q)) continue;

    if (q[N_OP] && (c->op == jan || (dn + (int)(c->h >> 14)) % 7)) q[N_OP] = 0;
    if (!c->gk) LS.gk0++;
    for (int k = 0; k < 4; k++) c->qn[k] = (uint8_t)q[k];
    g_lst[nl++] = s;
  }

  for (int k = 0; k < 4; k++)
    for (int u = k == N_GK; u >= 0; u--)
      for (int x = 0; x < nl && g_nn < NNEED; x++) {
        struct cl* c = &g_cl[g_lst[x]];
        int urg = k == N_GK && c->gk - c->gks <= 0;
        if (k == N_GK && urg != u) continue;
        int lin = 0;
        if (k == N_EL || k == N_PL) {
          int pior = 0; for (int L = 1; L < 4; L++) { int f = c->lin[L] - c->lsai[L] - LIN_MIN[L]; if (f < pior) { pior = f; lin = L; } }
        }
        int dl[4] = { 0 }, al = k == N_PL ? alvo_de(c->pais, c->div) : 0;
        if (al) for (int L = 1; L < 4; L++) dl[L] = (L == 3 ? 25 : 32) * al - 100 * (c->lin[L] - c->lsai[L]);
        for (int j = 0; j < c->qn[k] && g_nn < NNEED; j++) {
          if (al) { lin = 1; for (int L = 2; L < 4; L++) if (dl[L] > dl[lin]) lin = L; dl[lin] -= 100; }
          g_nd[g_nn++] = (struct nd){ g_lst[x], (uint8_t)k, (uint8_t)lin, 0, (uint8_t)urg, 0, { -1, -1, -1 }, -1, -1 };
        }
      }
  LS.necessidades += (uint64_t)g_nn;
  QueryPerformanceCounter(&t1); LS.us_et[1] += (uint64_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);

  for (int i = g_nn - 1; i > 0; i--) { int j = (int)(lrnd() % (uint32_t)(i + 1)); struct nd x = g_nd[i]; g_nd[i] = g_nd[j]; g_nd[j] = x; }
  {

    #define RK(q) ((q).tipo == N_GK ? (!g_cl[(q).c].gk ? 0 : g_cl[(q).c].gk - g_cl[(q).c].gks <= 0 ? 1 : 2) : (q).tipo + 2)
    static struct nd tmp[NNEED]; int cnt[7] = { 0 };
    for (int i = 0; i < g_nn; i++) cnt[RK(g_nd[i]) + 1]++;
    for (int k = 1; k < 7; k++) cnt[k] += cnt[k - 1];
    for (int i = 0; i < g_nn; i++) tmp[cnt[RK(g_nd[i])]++] = g_nd[i];
    #undef RK
    memcpy(g_nd, tmp, (size_t)g_nn * sizeof tmp[0]);
  }

  static int fila[NNEED * 4];
  LARGE_INTEGER tc; QueryPerformanceCounter(&tc);
  int n0 = 0; while (n0 < g_nn && g_nd[n0].urg) n0++;
  int maxd = janela ? L_max_dia : L_max_fora, feitas = 0;
  g_seg = 0;
  for (int fase = 0; fase < 2; fase++) {
    int nf = 0, cab = 0;
    for (int j = fase ? n0 : 0; j < (fase ? g_nn : n0); j++) fila[nf++] = j;
    while (cab < nf) {
      int j = fila[cab++];
      struct nd* q = &g_nd[j]; struct cl* c = &g_cl[q->c];
      if (!(cab & (fase ? 63 : 15))) { QueryPerformanceCounter(&t1); if ((t1.QuadPart - tc.QuadPart) * 1e6 / fq.QuadPart > L_teto_us) { LS.teto++; break; } }
      if (fase && g_seg >= maxd * 3 / 2) break;
      q->emerg = 0;
      int a = busca(q, c);
      if (a < 0 && q->urg && !c->gk) a = busca_emerg(q, c);
      if (a < 0 && q->urg && c->ult[0]) { g_ult_off = 1; a = busca(q, c); if (a < 0 && !c->gk) a = busca_emerg(q, c); g_ult_off = 0; }
      if (a < 0) { LS.sem_candidato++; continue; }
      if (g_dono[a] < 0) { g_dono[a] = j; q->cand = a; c->segura++; g_seg++; continue; }

      LS.disputas++;
      int jo = g_dono[a]; struct nd* o = &g_nd[jo];
      if (o->disp < 0) o->disp = f_disp(g_pool[a].key, g_cl[o->c].h);
      int d = f_disp(g_pool[a].key, c->h), perde = j;
      if (d + (int)(lrnd() % 7) > o->disp + (int)(lrnd() % 7)) { o->cand = -1; o->disp = -1; g_cl[o->c].segura--; q->cand = a; q->disp = d; g_dono[a] = j; c->segura++; perde = jo; }
      struct nd* l = &g_nd[perde];
      if (l->nex < 3) { l->ex[l->nex++] = a; if (nf < NNEED * 4) fila[nf++] = perde; }
    }
  }
  QueryPerformanceCounter(&t1); LS.us_et[2] += (uint64_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);

  double lim = L_teto_prop_us * (double)fq.QuadPart / 1e6;
  int orc = janela && L_max_plano > 0 ? L_max_plano : maxd, fpl = 0, adiados = 0;
  for (int j = 0; j < g_nn && feitas < maxd; j++) {
    struct nd* q = &g_nd[j]; struct cl* c = &g_cl[q->c];
    int gk0 = q->urg && !c->gk;
    if (q->cand < 0) { if (gk0) log_gk0(today, c, q, "sem_candidato", 0); continue; }
    if (q->tipo >= N_PL && fpl >= orc) { adiados++; continue; }
    struct fa* a = &g_pool[q->cand];
    int32_t sal = f_sal(a->key, c->h), folga = folga_de(c);
    if (folga >= 0 && sal > folga && !q->emerg) { LS.sem_folga++; if (gk0) log_gk0(today, c, q, "sem_folga", sal); continue; }
    uint8_t** v = (uint8_t**)(idx + 0x18 * a->b);
    uint8_t* e = v[0] + 0x18 * (size_t)a->i;
    if (!v[0] || e >= v[1] || *(uint64_t*)e != a->key || !*(uint32_t*)(e + 0x10)) { if (gk0) log_gk0(today, c, q, "indice_mudou", sal); continue; }
    struct { uint64_t key; uint32_t buyer, flag, src; } it = { a->key, c->h, 0, 0 };
    LARGE_INTEGER p0, p1, p2; QueryPerformanceCounter(&p0);
    f_prop(comp, &it, 1);
    QueryPerformanceCounter(&p1);
    luvas(a->key, c->h, 0);
    QueryPerformanceCounter(&p2);
    LS.us_prop += (uint64_t)((p1.QuadPart - p0.QuadPart) * 1000000 / fq.QuadPart); LS.us_luvas += (uint64_t)((p2.QuadPart - p1.QuadPart) * 1000000 / fq.QuadPart);
    *(uint32_t*)(e + 0x10) = 0;
    c->jn++; c->hoje++; feitas++; LS.propostas++; LS.tipo[q->tipo]++; fpl += q->tipo >= N_PL;
    if (q->tipo == N_OP) c->op = jan;
    if (q->urg) { c->ult[1] = c->ult[0]; c->ult[0] = a->key; }
    if (gk0) { LS.gk0_prop++; LS.emerg += q->emerg; log_gk0(today, c, q, q->emerg ? "emergencia" : "proposta", sal); }
    log_livre(today, c, a, q->tipo, sal, q->disp, q->disp >= 0);
    QueryPerformanceCounter(&t1);
    if (t1.QuadPart - t0.QuadPart > lim) { LS.teto++; break; }
  }
  QueryPerformanceCounter(&t1);
  uint64_t us = (uint64_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart);
  LS.us_et[3] += us;
  LS.dias++; LS.us += us;
  tsv("resumo_livres\t%u-%02u-%02u\tlivres %d\tnecessidades %d\tpropostas %d\tjanela %d\tus %llu\tgoleiro %llu\telenco %llu\tplano %llu\toportunidade %llu"
      "\tetapas_us %llu/%llu/%llu/%llu\tsem_candidato %llu\tsem_folga %llu\tdisputas %llu\tteto %llu\tsem_goleiro %llu\tsem_goleiro_prop %llu\temergencia %llu\tvarridos %llu\td_us proposta/luvas %llu/%llu\tadiados %d\torcamento %d\n",
      today & 0xffff, mes, dd, g_np, g_nn, feitas, janela, (unsigned long long)us,
      (unsigned long long)LS.tipo[0], (unsigned long long)LS.tipo[1], (unsigned long long)LS.tipo[2], (unsigned long long)LS.tipo[3],
      (unsigned long long)(LS.us_et[0] - e0[0]), (unsigned long long)(LS.us_et[1] - e0[1] - (LS.us_et[0] - e0[0])),
      (unsigned long long)(LS.us_et[2] - e0[2] - (LS.us_et[1] - e0[1])), (unsigned long long)(us - (LS.us_et[2] - e0[2])),
      (unsigned long long)(LS.sem_candidato - d0[0]), (unsigned long long)(LS.sem_folga - d0[1]), (unsigned long long)(LS.disputas - d0[2]),
      (unsigned long long)(LS.teto - d0[3]), (unsigned long long)(LS.gk0 - g0), (unsigned long long)(LS.gk0_prop - gp0), (unsigned long long)(LS.emerg - em0),
      (unsigned long long)(LS.varridos - v0), (unsigned long long)(LS.us_prop - pp0), (unsigned long long)(LS.us_luvas - pl0), adiados, orc);
  if (g_f) fflush(g_f);
  return feitas;
}

__declspec(dllexport) void fl26_renova_teste_metas(int on) { g_metas = on; }

__declspec(dllexport) void fl26_renova_teste_m1(int on, int piso) { g_m1 = on; if (piso) g_m1_piso = piso; }
__declspec(dllexport) void fl26_renova_teste_alvo(int pais, int div, int alvo) { if (pais > 0 && pais < 512 && div >= 1 && div <= 4) g_alvo[pais][div - 1] = (uint8_t)alvo; }
__declspec(dllexport) int fl26_renova_alvo(int pais, int div) { return alvo_de(pais, div); }
__declspec(dllexport) void fl26_renova_teste_jren(void* fn) { f_jren = (jren_fn)fn; g_jren_tried = 1; }

__declspec(dllexport) void fl26_livres_teste_eco(void* teto) { f_teto = (teto_fn)teto; f_ia = 0; g_eco_tried = 1; }

__declspec(dllexport) void fl26_livres_teste_renovou(uint32_t h) { clube_sujo(h); }

__declspec(dllexport) void fl26_livres_luvas(uint64_t* out4) { memcpy(out4, g_luv, sizeof g_luv); }
__declspec(dllexport) void fl26_renova_teste_luvas(void* exig, void* lanc) { f_exig = (exig_fn)exig; f_lanc = (lanc_fn)lanc; g_luv_tried = 1; memset(g_luv, 0, sizeof g_luv); }
__declspec(dllexport) void fl26_livres_etapas(uint64_t* out4) { memcpy(out4, LS.us_et, sizeof LS.us_et); }

__declspec(dllexport) void fl26_livres_stats(uint64_t* out16)
{
  uint64_t v[16] = { LS.dias, LS.clubes, LS.necessidades, LS.livres, LS.propostas, LS.disputas, LS.sem_candidato, LS.sem_folga,
                     LS.teto, LS.us, LS.tipo[0], LS.tipo[1], LS.tipo[2], LS.tipo[3], RS.vistos, RS.mantidos };
  memcpy(out16, v, sizeof v);
}

static const unsigned char SIG_SITE[16] = { @LOCAL_15891716_16@ };
static const unsigned char SIG_BACK[7]  = { @LOCAL_15891878_7@ };
static const unsigned char SIG_THR[7]   = { @LOCAL_15891762_7@ };
static const unsigned char SIG_YRS[8]   = { @LOCAL_15891771_8@ };

static int rel_ok(uint64_t site, uint64_t target)
{
  unsigned char* p = (unsigned char*)(uintptr_t)site;
  return p[0] == 0xe8 && site + 5 + *(int32_t*)(p + 1) == target;
}

static unsigned char* monta_stub(uint64_t decide, uint64_t back)
{
  static const unsigned char pre[] = {
    0x4c,0x89,0xe9,
    0x48,0x89,0xfa,
    0x41,0x89,0xf0,
    0x44,0x8b,0x4d,0xa8,
    0x48,0x83,0xec,0x40,
    0x8b,0x45,0xa0,
    0x89,0x44,0x24,0x20,
    0x8b,0x45,0x50,
    0x89,0x44,0x24,0x28,
    0x48,0x8b,0x45,0xf0,
    0x48,0x89,0x44,0x24,0x30,
    0x48,0x8b,0x45,0xd8,
    0x48,0x89,0x44,0x24,0x38,
    0x48,0xb8 };
  static const unsigned char pos[] = { 0xff,0xd0, 0x48,0x83,0xc4,0x40, 0xff,0x25,0,0,0,0 };
  unsigned char* s = (unsigned char*)VirtualAlloc(0, 0x100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  if (!s) return 0;
  unsigned n = 0;
  memcpy(s, pre, sizeof pre); n = sizeof pre;
  memcpy(s + n, &decide, 8); n += 8;
  memcpy(s + n, pos, sizeof pos); n += sizeof pos;
  memcpy(s + n, &back, 8); n += 8;
  FlushInstructionCache(GetCurrentProcess(), s, n);
  return s;
}

__declspec(dllexport) unsigned char* fl26_renova_stub(uint64_t decide, uint64_t back) { return monta_stub(decide, back); }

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

static const unsigned char SIG_EXP[35] = { @LOCAL_16576615_35@ };
static const unsigned char SIG_PROP[16] = { @LOCAL_2464560_16@ };
static const unsigned char SIG_HOJE[9]  = { @LOCAL_1779456_9@ };
static const unsigned char SIG_JAN[14]  = { @LOCAL_22141248_14@ };
static const unsigned char SIG_TREC[12] = { @LOCAL_4839360_12@ };
static const unsigned char SIG_DISP[15] = { @LOCAL_2652849_15@ };
static const unsigned char SIG_POST[10] = { @LOCAL_1783888_10@ };

static int livres_install(uint64_t b, const char* tsv)
{
  const unsigned char* p = (const unsigned char*)(uintptr_t)b;
  int r = 0;
  char geo[MAX_PATH] = { 0 };
  if (tsv && tsv[0]) {
    strncpy(geo, tsv, sizeof geo - 40);
    char* s = strrchr(geo, '\\'); if (!s) s = strrchr(geo, '/');
    if (s) strcpy(s + 1, "modules\\fl26mercado_geo.tsv");
  }
  g_geo = geo[0] ? load_geo(geo) : 0;
  char alv[MAX_PATH] = { 0 };
  if (geo[0]) { strcpy(alv, geo); char* s = strrchr(alv, '\\'); if (!s) s = strrchr(alv, '/'); if (s) strcpy(s + 1, "fl26renova_alvo.tsv"); }
  int m1 = alv[0] ? load_alvo(alv) : 0;
  int disp_ok = !memcmp(p + F_DISP, SIG_DISP, 15) || (p[F_DISP] == 0xff && p[F_DISP + 1] == 0x25) || p[F_DISP] == 0xe9;
  f_lig = (lig_fn)(uintptr_t)(b + F_LEAGUE); f_rcid = (rcid_fn)(uintptr_t)(b + F_REG_CID);
  f_hoje = (hoje_fn)(uintptr_t)(b + F_HOJE); f_jan = (jan_fn)(uintptr_t)(b + F_JANELA); f_trec = (trec_fn)(uintptr_t)(b + F_TEAMREC);
  if (!g_geo || memcmp(p + F_HOJE, SIG_HOJE, 9) || memcmp(p + F_TEAMREC, SIG_TREC, 12)) {
    elog("fl26renova: livres e rede desligados (geografia %s: %d ligas; HOJE/TEAM %s)", geo, g_geo,
         memcmp(p + F_HOJE, SIG_HOJE, 9) || memcmp(p + F_TEAMREC, SIG_TREC, 12) ? "diferentes" : "ok");
    return 6;
  }
  if (memcmp(p + F_PROPOSTA, SIG_PROP, 16) || memcmp(p + F_JANELA, SIG_JAN, 14) || !disp_ok) { r |= 2; elog("fl26renova: livres desligados (proposta/janela/disposicao diferentes)"); }
  else { f_prop = (prop_fn)(uintptr_t)(b + F_PROPOSTA); f_disp = (disp_fn)(uintptr_t)(b + F_DISP); L_on = 1; }
  g_m1 = m1 && L_on;
  if (g_m1) { L_max_dia = g_m1_max_dia; L_teto_prop_us = g_m1_teto; }
  elog("fl26renova: MERC-M1-RENOVA %s (%s)", g_m1 ? "ligado: alvo de elenco, falta so abaixo do piso" : "desligado (regra 9e64c06a)", alv);
  if (g_m1) elog("fl26renova: M1 piso %d, livres ate %d propostas/dia, teto %d us", g_m1_piso, L_max_dia, L_teto_prop_us);
  uint64_t site = b + EXP_SITE;
  if (memcmp(p + EXP_SITE - 35, SIG_EXP, 35) || !rel_ok(site, b + POST_RVA) || memcmp(p + POST_RVA, SIG_POST, 10)) {
    r |= 4; elog("fl26renova: rede desligada (0x140fcfa8a diferente do esperado: nada tocado)");
  } else {
    unsigned char* st = perto(site);
    DWORD old;
    if (!st || !VirtualProtect((void*)(uintptr_t)site, 5, PAGE_EXECUTE_READWRITE, &old)) { r |= 4; elog("fl26renova: rede desligada (alocacao)"); }
    else {
      g_xstub = monta_xstub(st, (uint64_t)(uintptr_t)fl26_renova_expira, b + POST_RVA);
      *(int32_t*)(uintptr_t)(site + 1) = (int32_t)((int64_t)(uintptr_t)st - (int64_t)(site + 5));
      VirtualProtect((void*)(uintptr_t)site, 5, old, &old);
      FlushInstructionCache(GetCurrentProcess(), (void*)(uintptr_t)site, 5);
      g_rede_on = 1;
    }
  }
  elog("fl26renova: ML-LIVRES -- geografia %d ligas; livres %s (fl26_livres_dia, chamado pelo fl26mercado); rede na expiracao %s",
       g_geo, L_on ? "prontos" : "desligados", g_rede_on ? "ligada em 0x140fcfa8a" : "desligada");
  return r;
}

__declspec(dllexport) int fl26_renova_install(uint64_t exe_base, int politica, const char* tsv_path)
{
  g_base = exe_base;
  if (politica < 0) { elog("fl26renova: desligado"); return 3; }
  g_pol = politica ? 1 : 0;
  uint64_t site = exe_base + SITE_RVA, back = exe_base + BACK_RVA;
  if (memcmp((void*)(uintptr_t)site, SIG_SITE, 16) || memcmp((void*)(uintptr_t)back, SIG_BACK, 7) ||
      memcmp((void*)(uintptr_t)(exe_base + 0x0f28732), SIG_THR, 7) || memcmp((void*)(uintptr_t)(exe_base + 0x0f2873b), SIG_YRS, 8) ||
      !rel_ok(exe_base + 0x0f28719, exe_base + ROLE_RVA) || !rel_ok(exe_base + 0x0f28754, exe_base + RNG_RVA) ||
      !rel_ok(exe_base + 0x0f2879a, exe_base + SAL_RVA) || !rel_ok(exe_base + 0x0f285f9, exe_base + PREC_RVA)) {
    elog("fl26renova: 0x140f28704 (renovacao da IA 0x140f283b0) diferente do esperado: nada foi tocado");
    return 1;
  }
  f_role = (role_fn)(uintptr_t)(exe_base + ROLE_RVA); f_sal = (sal_fn)(uintptr_t)(exe_base + SAL_RVA);
  f_rng = (rng_fn)(uintptr_t)(exe_base + RNG_RVA); f_ovr = (ovr_fn)(uintptr_t)(exe_base + OVR_RVA);
  f_prec = (prec_fn)(uintptr_t)(exe_base + PREC_RVA);
  {
    static const unsigned char SIG_MODO[9] = { @LOCAL_21621488_9@ };
    const unsigned char* m = (const unsigned char*)(uintptr_t)(exe_base + F_MOBJ);
    if (!memcmp((void*)(uintptr_t)(exe_base + F_MODO), SIG_MODO, 9) && m[0] == 0x48 && m[1] == 0x8b && m[2] == 0x05 && m[7] == 0xc3) {
      f_mobj = (void* (*)(void))(uintptr_t)(exe_base + F_MOBJ); f_modo = (int (*)(void*))(uintptr_t)(exe_base + F_MODO);
    } else elog("fl26renova: getter do modo diferente do esperado: Rumo ao Estrelato tratado como Liga Master");
  }
  g_thr = (const int32_t*)(uintptr_t)(exe_base + THR_RVA); g_yrs = (const int32_t*)(uintptr_t)(exe_base + YRS_RVA);
  QueryPerformanceFrequency(&g_freq);
  if (tsv_path && tsv_path[0]) { strncpy(g_path, tsv_path, sizeof g_path - 1); }
  if (!(g_stub = monta_stub((uint64_t)(uintptr_t)fl26_renova_decide, back))) return 2;
  DWORD old; unsigned char* t = (unsigned char*)(uintptr_t)site;
  if (!VirtualProtect(t, 14, PAGE_EXECUTE_READWRITE, &old)) return 2;
  t[0] = 0xff; t[1] = 0x25; *(uint32_t*)(t + 2) = 0; *(uint64_t*)(t + 6) = (uint64_t)(uintptr_t)g_stub;
  VirtualProtect(t, 14, old, &old);
  FlushInstructionCache(GetCurrentProcess(), t, 14);
  g_piso = politica == 2;
  elog("fl26renova: ligado em 0x140f28704 (renovacao da IA 0x140f283b0), politica %s, log %s",
       !g_pol ? "do jogo" : g_piso ? "P10 + piso no laco (ML-RENOVA-PISO)" : "ML-LIVRES (renovacao pelas metas, rede na expiracao, livres)", g_path[0] ? g_path : "(sem arquivo)");
  if (politica == 1) { livres_install(exe_base, tsv_path); g_metas = 1; }
  return 0;
}

__declspec(dllexport) int fl26_renova_log(char* out, int cap)
{
  if (g_run_day) resumo();
  long n = g_log_len < cap ? g_log_len : cap;
  memcpy(out, g_log, n); g_log_len = 0;
  return (int)n;
}

__declspec(dllexport) void fl26_renova_teste(void* role, void* sal, void* rng, void* ovr, void* prec,
                                             const int32_t* thr, const int32_t* yrs, int politica, const char* path)
{
  f_role = (role_fn)role; f_sal = (sal_fn)sal; f_rng = (rng_fn)rng; f_ovr = (ovr_fn)ovr; f_prec = (prec_fn)prec;
  g_thr = thr; g_yrs = yrs; g_pol = politica ? 1 : 0; g_piso = politica == 2; g_metas = 0; g_luv_tried = 1; f_exig = 0; f_lanc = 0; g_jren_tried = 1; f_jren = 0; g_eco_tried = 1; f_teto = 0; f_ia = 0; g_team = 0; g_run_day = 0;
  QueryPerformanceFrequency(&g_freq);
  if (g_f) { fclose(g_f); g_f = 0; }
  g_path[0] = 0; if (path) strncpy(g_path, path, sizeof g_path - 1);
}
