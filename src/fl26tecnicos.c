#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "tec_politica.h"

#define GEN_RVA      0x0fa1af0u
#define CTOR_RVA     0x0f9ff60u
#define WRAPCALL_RVA 0x0fd2807u
#define CUT_RVA      0x0fa20bcu
#define EDITROOT_RVA 0x14b6a60u
#define ROLE_RVA     0x14bb650u
#define ROLE_K_RVA   0x27fb041u
#define STAND_RVA    0x1579b90u
#define STANDP_RVA   0x1579ba0u
#define TEAMREC_RVA  0x14bb580u
#define FORCA_RVA    0x1519780u
#define RNG_RVA      0x15872f0u
#define TODAY_RVA    0x15765e0u
#define ADDDAYS_RVA  0x0b00150u
#define ADDCOACH_RVA 0x14bc270u
#define INVT_RVA     0x351ae44u
#define REGS_INSN    0x0fa1b97u
#define REGCAP_INSN  0x0fa1b80u
#define REGCNT_INSN  0x0fa1b6cu
#define TARR_INSN    0x14bcadeu
#define TCNT_INSN    0x14bcb25u
#define CARR_INSN    0x14bc7cdu
#define CCNT_INSN    0x14bc806u
#define CCAP_INSN    0x14bc285u
#define CCNT2_INSN   0x14bc279u
#define TEAM_STRIDE  0x690
#define COACH_STRIDE 0x258
#define REG_STRIDE   0x314
#define T_COACHKEY   0x28c
#define C_NAME       0x08
#define C_NAMELEN    46
#define C_NAT        0x36

#define STATION_RVA  0x0c78c90u
#define HVALID_RVA   0x0edf7c0u
#define HOBJ_RVA     0x0edf9c0u
#define SBEGIN_RVA   0x0edf970u
#define SEND_RVA     0x0edf760u
#define HREL_RVA     0x0edf4e0u
#define MAXLIGA      2048
#define MAXPOOL      1024
#define MAXMOV       1200

static const unsigned char SIG_GEN[16]  = { @LOCAL_2603520_16@ };
static const unsigned char SIG_GEN2[8]  = { @LOCAL_2518668_8@ };
static const unsigned char SIG_CTOR[24] = { @LOCAL_16381280_24@ };
static const unsigned char SIG_CUT[6]   = { @LOCAL_16389820_6@ };
static const unsigned char SIG_ADD[11]  = { @LOCAL_21739632_11@ };
#ifndef FL26TEC_TEST
static const struct { uint32_t rva; unsigned char b[12]; } SIG_LOTE[6] = {
  { STATION_RVA, { @LOCAL_2258256_12@ } },
  { HVALID_RVA,  { @LOCAL_15592896_12@ } },
  { HOBJ_RVA,    { @LOCAL_15593408_12@ } },
  { SBEGIN_RVA,  { @LOCAL_1786512_12@ } },
  { SEND_RVA,    { @LOCAL_15592800_12@ } },
  { HREL_RVA,    { @LOCAL_2261280_12@ } } };
#endif

typedef uint8_t* (*fn_editroot)(void);
typedef void*    (*fn_role)(void*, uint32_t*, const void*, uint32_t*);
typedef uint8_t* (*fn_stand)(uint32_t);
typedef uint8_t* (*fn_teamrec)(void*, uint32_t);
typedef uint8_t  (*fn_forca)(uint32_t*, int*, int*);
typedef int      (*fn_rng)(uint32_t*);
typedef uint32_t*(*fn_today)(uint32_t*);
typedef void*    (*fn_adddays)(uint32_t*, uint16_t*);
typedef void     (*fn_ctor)(void*, uint32_t*, uint32_t*, uint64_t*, uint32_t);
typedef void     (*fn_addcoach)(void*, void*);
typedef void     (*fn_gen)(void*, int);
typedef struct {
  fn_editroot editroot; fn_role role; fn_stand stand, standp; fn_teamrec teamrec; fn_forca forca; fn_rng rng;
  fn_today today; fn_adddays adddays; fn_ctor ctor; fn_addcoach addcoach;
} tec_engine;
static tec_engine E;

typedef struct {
  void* (*station)(uint64_t*); uint8_t (*valido)(uint64_t*); void* (*obj)(uint64_t*);
  void (*begin)(void*); void (*end)(void*); void (*solta)(uint64_t*);
} tec_lote;
static tec_lote B;
static fn_gen g_orig;
static uint64_t g_base;
static int g_flags;

static char g_log[8192]; static int g_log_len;
static void logf(const char* fmt, ...)
{
  char b[512]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b - 1, fmt, a); va_end(a);
  if (n < 0) return; if (n > (int)sizeof b - 2) n = sizeof b - 2; b[n++] = '\n';
  if (g_log_len + n > (int)sizeof g_log) return;
  memcpy(g_log + g_log_len, b, n); g_log_len += n;
}

typedef struct { uint16_t rid, grupo; int pais, div; float taxa; } tec_cfg;
static tec_cfg g_cfg[MAXLIGA]; static int g_ncfg;
typedef struct { uint32_t id; int nat; char nome[C_NAMELEN]; } tec_poolcfg;
static tec_poolcfg g_pcfg[MAXPOOL]; static int g_npcfg;
static tec_param g_P;
static uint32_t g_stats[12];

static int ler_ligas(const wchar_t* p)
{
  FILE* f = _wfopen(p, L"rb"); if (!f) return -1;
  char l[512]; g_ncfg = 0;
  tec_param_padrao(&g_P);
  while (fgets(l, sizeof l, f) && g_ncfg < MAXLIGA) {
    if (l[0] == '#' && l[1] == '!') {
      for (char* t = strtok(l + 2, " \t\r\n"); t; t = strtok(0, " \t\r\n")) {
        int iv; float fv;
        if (sscanf(t, "max_total=%d", &iv) == 1 && iv >= 0 && iv <= 1000) g_P.max_total = iv;
        else if (sscanf(t, "max_liga=%d", &iv) == 1 && iv >= 0 && iv <= 48) g_P.max_liga = iv;
        else if (sscanf(t, "folga_min=%d", &iv) == 1 && iv >= 0 && iv <= 20) g_P.folga_min = iv;
        else if (sscanf(t, "folga_frac=%f", &fv) == 1 && fv >= 0 && fv <= 1) g_P.folga_frac = fv;
        else if (sscanf(t, "p_pool=%f", &fv) == 1 && fv >= 0 && fv <= 1) g_P.p_pool = fv;
        else if (sscanf(t, "p_poach=%f", &fv) == 1 && fv >= 0 && fv <= 1) g_P.p_poach = fv;
        else if (sscanf(t, "fator=%f", &fv) == 1 && fv >= 0 && fv <= 4) g_P.fator = fv;
      }
      continue;
    }
    if (l[0] == '#') continue;
    unsigned rid, grupo; int pais, div; float taxa;
    if (sscanf(l, "%u\t%u\t%d\t%d\t%f", &rid, &grupo, &pais, &div, &taxa) == 5 && rid < 65536 && taxa >= 0 && taxa <= 1.5f)
      g_cfg[g_ncfg++] = (tec_cfg){ (uint16_t)rid, (uint16_t)grupo, pais, div, taxa };
  }
  fclose(f); return g_ncfg;
}

static int ler_pool(const wchar_t* p)
{
  FILE* f = _wfopen(p, L"rb"); if (!f) return -1;
  char l[512]; g_npcfg = 0;
  while (fgets(l, sizeof l, f) && g_npcfg < MAXPOOL) {
    if (l[0] == '#') continue;
    unsigned id; int nat, k = 0;
    if (sscanf(l, "%u\t%d\t%n", &id, &nat, &k) < 2 || !k) continue;
    char* nm = l + k; size_t n = strcspn(nm, "\r\n"); if (n >= C_NAMELEN) n = C_NAMELEN - 1;
    if (!n || id == 0 || id >= 0xFFFFFF00u) continue;
    tec_poolcfg* c = &g_pcfg[g_npcfg++]; c->id = id; c->nat = nat; memset(c->nome, 0, C_NAMELEN); memcpy(c->nome, nm, n);
  }
  fclose(f); return g_npcfg;
}

typedef struct { uint32_t regs, regcap, regcnt, tarr, tcnt, carr, ccnt, ccap; } tec_layout;
static int layout(tec_layout* L)
{
  const uint8_t* b = (const uint8_t*)(uintptr_t)g_base;
  const uint8_t *r = b + REGS_INSN, *rc = b + REGCAP_INSN, *rn = b + REGCNT_INSN, *ta = b + TARR_INSN, *tc = b + TCNT_INSN,
                *ca = b + CARR_INSN, *cc = b + CCNT_INSN, *cp = b + CCAP_INSN, *c2 = b + CCNT2_INSN;
  if (r[0] != 0x48 || r[1] != 0x81 || r[2] != 0xc3) return 1;
  if (rc[0] != 0x3d) return 2;
  if (rn[0] != 0x44 || rn[1] != 0x39 || rn[2] != 0xbb) return 3;
  if (ta[0] != 0x49 || ta[1] != 0x8d || ta[2] != 0xb8) return 4;
  if (tc[0] != 0x8b || tc[1] != 0x80) return 5;
  if (ca[0] != 0x49 || ca[1] != 0x8d || ca[2] != 0x99) return 6;
  if (cc[0] != 0x8b || cc[1] != 0x81) return 7;
  if (cp[0] != 0x81 || cp[1] != 0xfb) return 8;
  if (c2[0] != 0x8b || c2[1] != 0x99) return 9;
  L->regs = *(const uint32_t*)(r + 3); L->regcap = *(const uint32_t*)(rc + 1); L->regcnt = *(const uint32_t*)(rn + 3);
  L->tarr = *(const uint32_t*)(ta + 3); L->tcnt = *(const uint32_t*)(tc + 2);
  L->carr = *(const uint32_t*)(ca + 3); L->ccnt = *(const uint32_t*)(cc + 2); L->ccap = *(const uint32_t*)(cp + 2);
  if (*(const uint32_t*)(c2 + 2) != L->ccnt) return 10;
  return 0;
}

static int mesmo_time(uint32_t a, uint32_t b) { return ((a ^ b) & 0x3fff) == 0 && ((a ^ b) & 0xffffc000u) == 0; }

static tec_liga g_lig[MAXLIGA];
static uint32_t g_seen[16384]; static uint8_t g_seen_on[16384];
static int seen_add(uint32_t h)
{
  uint32_t i = (h * 2654435761u) & 16383;
  while (g_seen_on[i]) { if (g_seen[i] == h) return 0; i = (i + 1) & 16383; }
  g_seen_on[i] = 1; g_seen[i] = h; return 1;
}

static uint8_t* g_blk; static tec_layout g_L;
static uint8_t* coach_rec(uint64_t key)
{
  uint32_t idx = (uint32_t)(key & 0xffff), id = (uint32_t)(key >> 32), n = *(uint32_t*)(g_blk + g_L.ccnt);
  if (idx >= n || idx >= g_L.ccap) return 0;
  uint8_t* c = g_blk + g_L.carr + (size_t)idx * COACH_STRIDE;
  return *(uint32_t*)(c + 4) == id ? c : 0;
}
static uint64_t key_of(uint32_t h) { uint8_t* t = E.teamrec(g_blk, h); return t ? *(uint64_t*)(t + T_COACHKEY) : ~0ull; }

static int executar(void* comp)
{
  LARGE_INTEGER q0, q1, qf; QueryPerformanceCounter(&q0);
  uint8_t* root = E.editroot(); if (!root) return 0;
  g_blk = *(uint8_t**)(root + 0x48); if (!g_blk) return 0;
  int e = layout(&g_L); if (e) { logf("layout not as expected (%d): native generator kept", e); return 0; }
  uint32_t inv = *(uint32_t*)(uintptr_t)(g_base + INVT_RVA);
  uint32_t user = inv, tmp = 0;
  E.role(g_blk, &user, (const void*)(uintptr_t)(g_base + ROLE_K_RVA), &tmp);
  uint32_t nreg = *(uint32_t*)(g_blk + g_L.regcnt); if (nreg > g_L.regcap) nreg = g_L.regcap;
  uint32_t ntm = *(uint32_t*)(g_blk + g_L.tcnt), nco = *(uint32_t*)(g_blk + g_L.ccnt);
  if (nco > g_L.ccap || ntm > 65536) { logf("counts out of range (teams %u coaches %u)", ntm, nco); return 0; }

  static uint8_t presente[65536]; memset(presente, 0, sizeof presente);
  for (uint32_t i = 0; i < nreg; i++) presente[*(uint16_t*)(g_blk + g_L.regs + (size_t)i * REG_STRIDE)] = 1;

  static uint8_t ref[65536]; memset(ref, 0, sizeof ref);
  uint64_t ukey = user != inv ? key_of(user) : ~0ull;
  for (uint32_t i = 0; i < ntm; i++) {
    uint64_t k = *(uint64_t*)(g_blk + g_L.tarr + (size_t)i * TEAM_STRIDE + T_COACHKEY);
    if (coach_rec(k)) ref[k & 0xffff] = 1;
  }

  int added = 0;
  if ((g_flags & 2) && g_npcfg) {
    static uint8_t tem[MAXPOOL]; memset(tem, 0, sizeof tem);
    for (uint32_t i = 0; i < nco; i++) {
      uint32_t id = *(uint32_t*)(g_blk + g_L.carr + (size_t)i * COACH_STRIDE + 4);
      for (int j = 0; j < g_npcfg; j++) if (g_pcfg[j].id == id) tem[j] = 1;
    }
    for (int j = 0; j < g_npcfg; j++) {
      if (tem[j]) continue;
      uint32_t n = *(uint32_t*)(g_blk + g_L.ccnt);
      if (n + 1 >= g_L.ccap || n >= 65535) { logf("coach array full (%u of %u): pool not extended", n, g_L.ccap); break; }
      uint8_t* tpl = 0;
      for (uint32_t i = 0; i < n && !tpl; i++) {
        uint8_t* c = g_blk + g_L.carr + (size_t)i * COACH_STRIDE;
        if (ref[i] && (*(uint16_t*)(c + C_NAT) & 0x1ff) == (uint32_t)g_pcfg[j].nat) tpl = c;
      }
      if (!tpl) tpl = g_blk + g_L.carr;
      uint8_t rec[COACH_STRIDE]; memcpy(rec, tpl, COACH_STRIDE);
      *(uint16_t*)rec = (uint16_t)n; *(uint16_t*)(rec + 2) = 0; *(uint32_t*)(rec + 4) = g_pcfg[j].id;
      memcpy(rec + C_NAME, g_pcfg[j].nome, C_NAMELEN);
      *(uint16_t*)(rec + C_NAT) = (uint16_t)((*(uint16_t*)(rec + C_NAT) & ~0x1ff) | (g_pcfg[j].nat & 0x1ff));
      E.addcoach(g_blk, rec);
      uint8_t* c = g_blk + g_L.carr + (size_t)n * COACH_STRIDE;
      if (*(uint32_t*)(g_blk + g_L.ccnt) != n + 1 || *(uint32_t*)(c + 4) != g_pcfg[j].id || *(uint16_t*)c != n) {
        logf("native coach add refused %u (%s): pool not extended", g_pcfg[j].id, g_pcfg[j].nome); break;
      }
      added++;
    }
    nco = *(uint32_t*)(g_blk + g_L.ccnt);
  }
  static int pool_nat[MAXPOOL]; static uint64_t pool_key[MAXPOOL]; static uint8_t pool_livre[MAXPOOL]; static uint32_t pool_id[MAXPOOL];
  int npool = 0;
  for (uint32_t i = 0; i < nco && npool < MAXPOOL; i++) {
    uint8_t* c = g_blk + g_L.carr + (size_t)i * COACH_STRIDE;
    uint32_t id = *(uint32_t*)(c + 4);
    if (ref[i] || *(uint16_t*)c != i || id == 0 || id >= 0xFFFFFF00u || !c[C_NAME]) continue;
    if (((uint64_t)id << 32 | i) == ukey) continue;
    pool_nat[npool] = *(uint16_t*)(c + C_NAT) & 0x1ff; pool_key[npool] = (uint64_t)id << 32 | i; pool_id[npool] = id; pool_livre[npool] = 1; npool++;
  }

  memset(g_seen_on, 0, sizeof g_seen_on);
  int nl = 0;
  for (int k = 0; k < g_ncfg && nl < MAXLIGA; k++) {
    const tec_cfg* cf = &g_cfg[k];
    if (!presente[cf->rid]) continue;
    uint8_t* t = E.stand(cf->rid);
    if (t && *(uint32_t*)(t + 0x3c0) > 0 && ((*(uint32_t*)(t + 4) + 1) & ~1u) == 0) t = E.standp(cf->rid);
    if (!t) continue;
    uint32_t rows = *(uint32_t*)(t + 0x3c0); if (rows > TEC_ROWS) rows = TEC_ROWS;
    if (rows < 4) continue;
    tec_liga* g = &g_lig[nl]; g->pais = cf->pais; g->div = cf->div; g->taxa = cf->taxa; g->n = 0;
    for (uint32_t i = 0; i < rows; i++) {
      uint8_t* row = t + i * 20;
      if (*(int32_t*)(row + 4) == -1) continue;
      uint32_t h = *(uint32_t*)row;
      if (mesmo_time(h, inv) || !seen_add(h)) continue;
      uint8_t* tr = E.teamrec(g_blk, h);
      int six = 6, zero = 0; uint32_t hh = h;
      tec_clube* c = &g->c[g->n++];
      c->h = h; c->forca = E.forca(&hh, &six, &zero);
      c->user = user != inv && mesmo_time(h, user);
      c->ok = tr && coach_rec(*(uint64_t*)(tr + T_COACHKEY)) != 0;
    }
    if (g->n >= 4) nl++;
  }

  uint32_t max = 0x7fffffff, seed = (uint32_t)E.rng(&max) ^ ((uint32_t)E.rng(&max) << 7);
  static tec_mov mv[MAXMOV]; static uint32_t toc[2048]; tec_res R;
  int nm = tec_planejar(g_lig, nl, pool_nat, pool_livre, npool, &seed, &g_P, mv, MAXMOV, &R, toc, 2048);
  int bad = tec_conferir(mv, nm, pool_id);
  if (bad) { logf("plan inconsistent (%d): no contract issued", bad); return 0; }

  uint32_t date = 0, ten = 10; E.today(&date);
  uint16_t dd = (uint16_t)E.rng(&ten); E.adddays(&date, &dd);
  int issued = 0;
  uint64_t h = 0; void* st = 0;
  if (B.station && nm > 0) { B.station(&h); if (B.valido(&h) && (st = B.obj(&h)) != 0) B.begin(st); }
  for (int i = 0; i < nm; i++) {
    uint32_t para = mv[i].para, de = mv[i].de == TEC_NONE ? inv : mv[i].de;
    uint64_t key = mv[i].pool >= 0 ? pool_key[mv[i].pool] : key_of(mv[i].de);
    if (!coach_rec(key)) { logf("move %d: coach does not resolve, skipped", i); continue; }
    if ((g_flags & 4) && i < 40) {
      uint8_t* c = coach_rec(key); uint8_t* o = coach_rec(key_of(para));
      logf("  %s -> club %u (was %s)%s", (char*)(c + C_NAME), para >> 14, o ? (char*)(o + C_NAME) : "?",
           mv[i].kind == 0 ? " [unemployed]" : mv[i].kind == 1 ? " [from below]" : mv[i].kind == 2 ? " [swap]" : " [ring]");
    }
    E.ctor(comp, &para, &de, &key, date);
    issued++;
  }
  if (st) B.end(st);
  if (B.station && nm > 0) B.solta(&h);
  QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&qf);
  uint32_t ms = (uint32_t)((q1.QuadPart - q0.QuadPart) * 1000 / (qf.QuadPart ? qf.QuadPart : 1));
  g_stats[0]++; g_stats[1] += R.demitidos; g_stats[2] += R.pool; g_stats[3] += R.poach; g_stats[4] += R.swap;
  g_stats[5] += R.anel; g_stats[6] += R.cancelados; g_stats[7] += added; g_stats[9] = ms; g_stats[10] = npool; g_stats[11] += issued;
  logf("run %u: %d tables, %d candidates, %d sacked (unemployed %d, from below %d, swap %d, ring %d, not sacked %d); "
       "%d contracts; pool %d (+%d added); %u ms%s", g_stats[0], nl, R.candidatos, R.demitidos, R.pool, R.poach, R.swap,
       R.anel, R.cancelados, issued, npool, added, ms, st ? "; one contract bracket" : "");
  return 1;
}

static void hook(void* comp, int flag)
{
  if ((g_flags & 1) && g_ncfg > 0 && executar(comp)) return;
  g_stats[8]++;
  g_orig(comp, flag);
}

static void* wrap(unsigned char* target, int stolen, void* handler)
{
  unsigned char* t = (unsigned char*)VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
  if (!t) return 0;
  memcpy(t, target, stolen);
  t[stolen] = 0xFF; t[stolen + 1] = 0x25; *(uint32_t*)(t + stolen + 2) = 0;
  *(uint64_t*)(t + stolen + 6) = (uint64_t)(uintptr_t)(target + stolen);
  DWORD old;
  if (!VirtualProtect(target, stolen, PAGE_EXECUTE_READWRITE, &old)) return 0;
  target[0] = 0xFF; target[1] = 0x25; *(uint32_t*)(target + 2) = 0;
  *(uint64_t*)(target + 6) = (uint64_t)(uintptr_t)handler;
  for (int i = 14; i < stolen; i++) target[i] = 0xCC;
  VirtualProtect(target, stolen, old, &old);
  FlushInstructionCache(GetCurrentProcess(), target, stolen);
  return t;
}

static void engine_nativo(uint64_t b)
{
  E.editroot = (fn_editroot)(uintptr_t)(b + EDITROOT_RVA); E.role = (fn_role)(uintptr_t)(b + ROLE_RVA);
  E.stand = (fn_stand)(uintptr_t)(b + STAND_RVA); E.standp = (fn_stand)(uintptr_t)(b + STANDP_RVA);
  E.teamrec = (fn_teamrec)(uintptr_t)(b + TEAMREC_RVA); E.forca = (fn_forca)(uintptr_t)(b + FORCA_RVA);
  E.rng = (fn_rng)(uintptr_t)(b + RNG_RVA); E.today = (fn_today)(uintptr_t)(b + TODAY_RVA);
  E.adddays = (fn_adddays)(uintptr_t)(b + ADDDAYS_RVA); E.ctor = (fn_ctor)(uintptr_t)(b + CTOR_RVA);
  E.addcoach = (fn_addcoach)(uintptr_t)(b + ADDCOACH_RVA);
#ifndef FL26TEC_TEST
  B.station = (void*)(uintptr_t)(b + STATION_RVA); B.valido = (void*)(uintptr_t)(b + HVALID_RVA);
  B.obj = (void*)(uintptr_t)(b + HOBJ_RVA); B.begin = (void*)(uintptr_t)(b + SBEGIN_RVA);
  B.end = (void*)(uintptr_t)(b + SEND_RVA); B.solta = (void*)(uintptr_t)(b + HREL_RVA);
  for (int i = 0; i < 6; i++)
    if (memcmp((void*)(uintptr_t)(b + SIG_LOTE[i].rva), SIG_LOTE[i].b, 12)) {
      memset(&B, 0, sizeof B); logf("contract bracket 0x%x not as expected: one bracket per contract (slow)", SIG_LOTE[i].rva); break;
    }
#endif
}

__declspec(dllexport) int fl26_tec_install(uint64_t exe_base, int flags, const wchar_t* dir)
{
  g_base = exe_base; g_flags = flags;
  unsigned char* gen = (unsigned char*)(uintptr_t)(exe_base + GEN_RVA);
  const unsigned char* call = (const unsigned char*)(uintptr_t)(exe_base + WRAPCALL_RVA);
  if (memcmp(gen, SIG_GEN, 16) || memcmp(gen + 16, SIG_GEN2, 8)) { logf("generator 0x140fa1af0 not as expected: off"); return 2; }
  if (memcmp((void*)(uintptr_t)(exe_base + CTOR_RVA), SIG_CTOR, 24)) { logf("contract ctor not as expected: off"); return 3; }
  if (memcmp((void*)(uintptr_t)(exe_base + CUT_RVA), SIG_CUT, 6)) { logf("native cut of 3 not as expected: off"); return 4; }
  if (call[0] != 0xe8 || exe_base + WRAPCALL_RVA + 5 + *(const int32_t*)(call + 1) != exe_base + GEN_RVA) { logf("caller 0x140fd2807 not as expected: off"); return 5; }
  if (memcmp((void*)(uintptr_t)(exe_base + ADDCOACH_RVA), SIG_ADD, 11)) { logf("native coach add not as expected: pool off"); g_flags &= ~2; }
  engine_nativo(exe_base);
  wchar_t p[MAX_PATH];
  _snwprintf(p, MAX_PATH, L"%ls\\fl26tecnicos_ligas.tsv", dir); p[MAX_PATH - 1] = 0;
  int nl = ler_ligas(p);
  _snwprintf(p, MAX_PATH, L"%ls\\fl26tecnicos_pool.tsv", dir); p[MAX_PATH - 1] = 0;
  int np = ler_pool(p);
  if (nl <= 0) { logf("fl26tecnicos_ligas.tsv missing or empty: native generator kept"); return 6; }
  g_orig = (fn_gen)wrap(gen, 16, (void*)hook);
  if (!g_orig) { logf("could not wrap the generator"); return 7; }
  logf("on: %d league tables, %d unemployed coaches in the pool file, flags %d, at most %d sacked a run", nl, np < 0 ? 0 : np, g_flags, g_P.max_total);
  return 0;
}

__declspec(dllexport) int fl26_tec_log(char* out, int cap)
{
  int n = g_log_len; if (n > cap - 1) n = cap - 1; if (n < 0) n = 0;
  memcpy(out, g_log, n); out[n] = 0;
  if (n < g_log_len) { memmove(g_log, g_log + n, g_log_len - n); g_log_len -= n; } else g_log_len = 0;
  return n;
}
__declspec(dllexport) void fl26_tec_stats(uint32_t* out) { memcpy(out, g_stats, sizeof g_stats); }

#ifdef FL26TEC_TEST
__declspec(dllexport) int fl26tec_planejar(const tec_liga* L, int nl, const int* pool_nat, uint8_t* pool_livre, int npool,
                                           uint32_t* rng, const tec_param* P, tec_mov* out, int maxout, tec_res* res)
{ static uint32_t toc[4096]; tec_param Q; if (!P) { tec_param_padrao(&Q); P = &Q; }
  return tec_planejar(L, nl, pool_nat, pool_livre, npool, rng, P, out, maxout, res, toc, 4096); }
__declspec(dllexport) int fl26tec_conferir(const tec_mov* m, int nm) { return tec_conferir(m, nm, 0); }
__declspec(dllexport) void fl26tec_param(tec_param* P) { tec_param_padrao(P); }
__declspec(dllexport) int fl26tec_sizes(int* s) { s[0] = sizeof(tec_liga); s[1] = sizeof(tec_mov); s[2] = sizeof(tec_param); s[3] = sizeof(tec_res); s[4] = sizeof(tec_engine); return 0; }

__declspec(dllexport) void fl26tec_engine(const tec_engine* m)
{ void** d = (void**)&E; void* const* s = (void* const*)m; for (unsigned i = 0; i < sizeof E / sizeof(void*); i++) if (s[i]) d[i] = s[i]; }
__declspec(dllexport) void fl26tec_hook(void* comp, int flag) { hook(comp, flag); }
__declspec(dllexport) void fl26tec_lote(const tec_lote* m) { B = *m; }
__declspec(dllexport) void* fl26tec_trampoline(void) { return (void*)g_orig; }
#endif
