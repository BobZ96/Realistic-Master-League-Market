#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fl26valor_params.h"

#define MV_RVA     0x1569090u
#define SITE_RVA   0x15691bcu
#define BASE_RVA   0x1566ad0u
#define TAIL_RVA   0x1569234u
#define RESUME_RVA 0x15691c1u
#define ROOT_RVA   0x14b6a60u
#define PGET_RVA   0x14c66c0u
#define STAR_RVA   0x1517bc0u
#define AWARD_RVA  0x1568d00u
#define RANK_RVA   0x0de2310u
#define RANKD_RVA  0x15673f9u
#define HINV_RVA   0x351ae44u

static const unsigned char SIG_MV[14] = { @LOCAL_22447760_14@ };
static const unsigned char SIG_SITE[6] = { @LOCAL_1096961_6@ };
static const unsigned char SIG_TAIL[5] = { @LOCAL_15645033_5@ };
static const unsigned char SIG_RANKD[3] = { @LOCAL_91267_3@ };

#define P_POP    0x13c
#define P_CAPS   0x149
#define P_FLAGS  0x14a
#define P_LOAN   0x160
#define TEAMS    (1u << 18)
#define SEM_ANC  INT16_MIN

typedef char     (*pget_fn)(void* rec, int idx, int* out);
typedef int      (*star_fn)(void* rec);
typedef float    (*award_fn)(uint64_t key);
typedef void*    (*rank_fn)(void* tab, const uint32_t* h);
typedef void*    (*root_fn)(void);
typedef int      (*eco_fn)(uint32_t h, int32_t* out8);
typedef int      (*rep_fn)(uint32_t h, int32_t* out4);
typedef int      (*hype_fn)(void* rec);

typedef struct {
  int ovr, idade, pos, star, pop, classe, ancora;
  int rs, r0;
  int rep, rep0;
  int hype;
  float premios;
} vin_t;

static uint64_t g_base; static int g_modo = -1, g_din = 1;
static int16_t* g_anc; static int g_anc_med = 4200, g_nanc;
static pget_fn f_pget; static star_fn f_star; static award_fn f_award; static rank_fn f_rank; static root_fn f_root;
static uint32_t g_rankd; static uint32_t* g_hinv;
static volatile eco_fn f_eco; static volatile rep_fn f_rep; static volatile hype_fn f_hype; static volatile LONG g_busca;
static volatile LONG64 g_n, g_nnat, g_neco, g_nrep, g_nhype, g_nlivre;
static char g_log[2048];

static void elog(const char* fmt, ...)
{
  va_list ap; va_start(ap, fmt);
  size_t L = strlen(g_log);
  if (L < sizeof g_log - 2) { vsnprintf(g_log + L, sizeof g_log - L - 1, fmt, ap); strcat(g_log, "\n"); }
  va_end(ap);
}

static float spline(float x, const float* nos, int n, const float* k)
{
  float s = k[0] * x;
  for (int j = 0; j < n; j++) if (x > nos[j]) s += k[j + 1] * (x - nos[j]);
  return s;
}

static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

__declspec(dllexport) int fl26_valor_potencial(int ovr, int idade, int pos, int star)
{
  int s = clampi(star, 0, 7), alvo = ovr + POSC[clampi(pos, 0, 12)][clampi(idade - 15, 0, 25)];
  int mx = STARP[s][idade < 27 ? 2 : 1];
  return clampi(alvo, STARP[s][0], mx < STARP[s][0] ? STARP[s][0] : mx);
}

static float grupo(int pos)
{
  return pos == 0 ? V_GK : pos <= 4 ? V_DEF : pos <= 9 ? 0.0f : V_FWD;
}

__declspec(dllexport) int fl26_valor_calc(const vin_t* v, int* ln1000)
{
  float idade = (float)v->idade, ovr = (float)v->ovr;
  int pot = fl26_valor_potencial(v->ovr, v->idade, v->pos, v->star);
  float w = v->idade <= 23 ? 1.0f : v->idade <= 26 ? 0.3f : 0.0f;
  float ln = V_B0 + spline(ovr, NOS_OVR, 7, K_OVR) + spline(idade, NOS_IDADE, 6, K_IDADE) + V_POT * (float)(pot > v->ovr ? pot - v->ovr : 0) * w
           + grupo(v->pos) + V_CLASSE * (float)clampi(v->classe, 0, 9) + V_POP * logf(1.0f + (float)clampi(v->pop, 0, 4095))
           + (float)v->ancora / 1000.0f;
  if (v->rs > 0 && v->r0 > 0) ln += V_RECEITA * fminf(fmaxf(logf((float)v->rs / (float)v->r0), -3.5f), 3.5f);
  if (v->rep > 0 && v->rep0 > 0) ln += (v->rs > 0 && v->r0 > 0 ? V_RHO : V_RHO_A) * (float)clampi(v->rep - v->rep0, -500, 500) / 10.0f;
  ln += (float)clampi(v->hype, -1100, 1100) / 1000.0f;
  if (v->premios > 0) ln += logf(1.0f + v->premios);
  if (ln1000) *ln1000 = (int)lrintf(ln * 1000.0f);
  double e = exp((double)ln) / 100.0;
  return e < 1.0 ? 1 : e > 99999900.0 ? 99999900 : (int)e;
}

__declspec(dllexport) int fl26_valor_hype_mes(int h, int sat, int ovr, int ovr12, int idade, int rclube, int hist)
{
  int jov = idade <= 21 ? 10 : idade <= 24 ? 7 : idade <= 28 ? 4 : 2;
  int t = 12 * (clampi(sat, 0, 100) - 50) + 10 * jov * clampi(ovr - ovr12, -8, 8) + (rclube > 0 && hist > 0 ? 2 * clampi(rclube - hist, -150, 150) : 0);
  t = clampi(t, -1100, 1100);
  return clampi(h + (t - h) / 6, -1100, 1100);
}

static void* bloco(void) { void* r = f_root(); return r ? *(void**)((char*)r + 0x48) : 0; }

static int valido(uint32_t h) { return h && h != 0xffffffffu && (h >> 14) && h != *g_hinv; }

static void dinamicas(void)
{
  if (!g_din || (f_eco && f_rep && f_hype)) return;
  if ((InterlockedIncrement(&g_busca) & 0x3ff) != 1) return;
  HMODULE e = GetModuleHandleA("fl26economia.dll"), j = GetModuleHandleA("fl26jogador.dll");
  if (e && !f_eco) f_eco = (eco_fn)(uintptr_t)GetProcAddress(e, "fl26_economia_dinamica_clube");
  if (j && !f_rep) f_rep = (rep_fn)(uintptr_t)GetProcAddress(j, "fl26_jogador_reputacao_clube");
  if (j && !f_hype) f_hype = (hype_fn)(uintptr_t)GetProcAddress(j, "fl26_jogador_valor_h");
}

int valor_c(uint64_t key, unsigned char* rec, uint32_t clube, uint32_t ovr)
{
  if (g_modo != 1 || !rec) return -1;
  int idade = 0x14, pos = 0xc;
  f_pget(rec, 0x2d, &idade); idade &= 0xff;
  if (!idade) { InterlockedIncrement64(&g_nnat); return -1; }
  f_pget(rec, 0, &pos);
  vin_t v; memset(&v, 0, sizeof v);
  v.ovr = (int)(ovr & 0xff); v.idade = idade; v.pos = clampi(pos, 0, 12); v.star = f_star(rec);
  v.pop = (int)((*(uint32_t*)(rec + P_POP) >> 6) & 0xfff);
  uint32_t h = clube;
  if (!valido(h)) { h = *(uint32_t*)(rec + P_LOAN); InterlockedIncrement64(&g_nlivre); }
  int a = SEM_ANC;
  if (valido(h)) {
    void* blk = bloco();
    unsigned char* r = blk ? (unsigned char*)f_rank((char*)blk + g_rankd, &h) : 0;
    v.classe = r ? r[0xe] : 0;
    a = g_anc[(h >> 14) & (TEAMS - 1)];
    dinamicas();
    int32_t o[8];
    if (f_eco && f_eco(h, o) && o[0] > 0 && o[2] > 0) { v.rs = o[0]; v.r0 = o[2]; InterlockedIncrement64(&g_neco); }
    if (f_rep && f_rep(h, o) && o[0] > 0 && o[3] > 0) { v.rep = o[0]; v.rep0 = o[3]; InterlockedIncrement64(&g_nrep); }
  }
  v.ancora = a == SEM_ANC ? g_anc_med : a;
  if (f_hype) { v.hype = f_hype(rec); if (v.hype) InterlockedIncrement64(&g_nhype); }
  if (v.star > 4) v.premios = f_award(key);
  InterlockedIncrement64(&g_n);
  return fl26_valor_calc(&v, 0);
}

static int le_clubes(const char* path)
{
  wchar_t w[MAX_PATH];
  if (!path || !MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH)) return 0;
  FILE* f = _wfopen(w, L"rb"); if (!f) return 0;
  if (!g_anc) g_anc = (int16_t*)malloc(TEAMS * sizeof(int16_t));
  if (!g_anc) { fclose(f); return 0; }
  for (uint32_t i = 0; i < TEAMS; i++) g_anc[i] = SEM_ANC;
  char ln[128]; int n = 0; long long soma = 0;
  while (fgets(ln, sizeof ln, f)) {
    int t, a;
    if (ln[0] == '#' || sscanf(ln, "%d\t%d", &t, &a) != 2 || t <= 0 || t >= (int)TEAMS || a < -20000 || a > 20000) continue;
    g_anc[t] = (int16_t)a; n++; soma += a;
  }
  fclose(f);
  if (n) g_anc_med = (int)(soma / n);
  return g_nanc = n;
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

static int monta_stub(unsigned char* s, uint64_t b)
{
  static const unsigned char A[] = {
    0x48, 0x8b, 0x4c, 0x24, 0x60,
    0x48, 0x89, 0xfa,
    0x41, 0x89, 0xd8,
    0x45, 0x0f, 0xb6, 0xcf,
    0x48, 0x83, 0xec, 0x20,
    0x48, 0xb8 };
  static const unsigned char B[] = {
    0xff, 0xd0,
    0x48, 0x83, 0xc4, 0x20,
    0x85, 0xc0,
    0x78, 0x10,
    0x89, 0xc1,
    0xff, 0x25, 0, 0, 0, 0 };
  static const unsigned char C[] = {
    0x48, 0x8b, 0x4c, 0x24, 0x60,
    0xff, 0x25, 0, 0, 0, 0 };
  int n = 0;
  memcpy(s + n, A, sizeof A); n += sizeof A; *(uint64_t*)(s + n) = (uint64_t)(uintptr_t)valor_c; n += 8;
  memcpy(s + n, B, sizeof B); n += sizeof B; *(uint64_t*)(s + n) = b + TAIL_RVA; n += 8;
  memcpy(s + n, C, sizeof C); n += sizeof C; *(uint64_t*)(s + n) = b + RESUME_RVA; n += 8;
  return n;
}

static void le_cfg(const char* tsv)
{
  char p[MAX_PATH]; const char* a = strrchr(tsv, '\\'); const char* b2 = strrchr(tsv, '/');
  if (b2 > a) a = b2;
  int n = a ? (int)(a - tsv) + 1 : 0;
  if (n + 14 >= MAX_PATH) return;
  memcpy(p, tsv, n); strcpy(p + n, "fl26valor.txt");
  wchar_t w[MAX_PATH]; FILE* f = MultiByteToWideChar(CP_UTF8, 0, p, -1, w, MAX_PATH) ? _wfopen(w, L"rb") : 0;
  if (!f) return;
  char ln[128], k[32]; int v;
  while (fgets(ln, sizeof ln, f))
    if (ln[0] != '#' && sscanf(ln, "%31s %d", k, &v) == 2 && !strcmp(k, "dinamica")) g_din = v ? 1 : 0;
  fclose(f);
}

__declspec(dllexport) int fl26_valor_install(uint64_t exe_base, int modo, const char* clubes_tsv)
{
  g_base = exe_base;
  if (modo != 1) { elog("fl26valor: desligado (modo %d): valor de mercado nativo", modo); return 3; }
  unsigned char* site = (unsigned char*)(uintptr_t)(exe_base + SITE_RVA);
  if (memcmp((void*)(uintptr_t)(exe_base + MV_RVA), SIG_MV, 14) || memcmp(site, SIG_SITE, 6) ||
      (uint64_t)(exe_base + SITE_RVA + 10 + *(int32_t*)(site + 6)) != exe_base + BASE_RVA ||
      memcmp((void*)(uintptr_t)(exe_base + TAIL_RVA), SIG_TAIL, 5) || memcmp((void*)(uintptr_t)(exe_base + RANKD_RVA), SIG_RANKD, 3)) {
    elog("fl26valor: 0x141569090 / 0x1415691bc / 0x141569234 diferentes do esperado: nada foi tocado");
    return 1;
  }
  if (le_clubes(clubes_tsv) < 1000) { elog("fl26valor: %s sem clubes (%d): nada foi tocado", clubes_tsv ? clubes_tsv : "-", g_nanc); return 4; }
  le_cfg(clubes_tsv);
  f_pget = (pget_fn)(uintptr_t)(exe_base + PGET_RVA); f_star = (star_fn)(uintptr_t)(exe_base + STAR_RVA);
  f_award = (award_fn)(uintptr_t)(exe_base + AWARD_RVA); f_rank = (rank_fn)(uintptr_t)(exe_base + RANK_RVA);
  f_root = (root_fn)(uintptr_t)(exe_base + ROOT_RVA); g_hinv = (uint32_t*)(uintptr_t)(exe_base + HINV_RVA);
  g_rankd = *(uint32_t*)(uintptr_t)(exe_base + RANKD_RVA + 3);
  unsigned char* st = perto(exe_base + SITE_RVA);
  if (!st) return 2;
  monta_stub(st, exe_base);
  FlushInstructionCache(GetCurrentProcess(), st, 0x80);
  DWORD old;
  if (!VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) return 2;
  site[0] = 0xe9; *(int32_t*)(site + 1) = (int32_t)((int64_t)(uintptr_t)st - (int64_t)(exe_base + SITE_RVA + 5));
  VirtualProtect(site, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), site, 5);
  g_modo = 1;
  elog("fl26valor: ligado -- formula de 0x141569090 em 0x1415691bc, %d clubes (ancora media %d), tabela de classe +0x%x, dinamica %s",
       g_nanc, g_anc_med, g_rankd, g_din ? "P8 + reputacao + estado do P5 quando presentes" : "desligada");
  return 0;
}

__declspec(dllexport) int fl26_valor_log(char* out, int cap)
{
  int n = (int)strlen(g_log);
  if (out && cap > 0) { int k = n < cap - 1 ? n : cap - 1; memcpy(out, g_log, k); out[k] = 0; g_log[0] = 0; }
  return n;
}

__declspec(dllexport) void fl26_valor_stats(int64_t* out6)
{
  out6[0] = g_n; out6[1] = g_nnat; out6[2] = g_neco; out6[3] = g_nrep; out6[4] = g_nhype; out6[5] = g_nlivre;
}

__declspec(dllexport) void fl26_valor_teste(uint64_t base, void* pget, void* star, void* award, void* rank, void* root, uint32_t* hinv,
                                            uint32_t rankd, void* eco, void* rep, void* hype, const char* clubes_tsv)
{
  g_base = base; f_pget = (pget_fn)pget; f_star = (star_fn)star; f_award = (award_fn)award; f_rank = (rank_fn)rank;
  f_root = (root_fn)root; g_hinv = hinv; g_rankd = rankd; f_eco = (eco_fn)eco; f_rep = (rep_fn)rep; f_hype = (hype_fn)hype;
  g_din = 0; le_clubes(clubes_tsv); g_modo = 1;
}
__declspec(dllexport) int fl26_valor_teste_valor(uint64_t key, unsigned char* rec, uint32_t clube, uint32_t ovr) { return valor_c(key, rec, clube, ovr); }
__declspec(dllexport) int fl26_valor_teste_stub(unsigned char* out, uint64_t base) { return monta_stub(out, base); }

__declspec(dllexport) double fl26_valor_bench(int n)
{
  LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
  vin_t v = { 70, 24, 5, 4, 300, 5, 4500, 1000, 900, 500, 480, 0, 0.0f }; volatile int s = 0;
  for (int i = 0; i < n; i++) { v.ovr = 50 + (i & 31); v.idade = 17 + (i & 15); v.pos = i % 13; s += fl26_valor_calc(&v, 0); }
  QueryPerformanceCounter(&b);
  return (double)(b.QuadPart - a.QuadPart) * 1e9 / (double)f.QuadPart;
}
