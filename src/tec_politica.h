#ifndef TEC_POLITICA_H
#define TEC_POLITICA_H
#include <stdint.h>
#include <string.h>

#define TEC_ROWS 48
#define TEC_NONE 0xFFFFFFFFu
#define TEC_MAXL 2048

typedef struct { uint32_t h; int16_t forca; uint8_t user, ok; } tec_clube;
typedef struct { int pais, div; float taxa; int n; tec_clube c[TEC_ROWS]; } tec_liga;
typedef struct { uint32_t para, de; int pool; int kind; } tec_mov;
typedef struct { int folga_min; float folga_frac; float p_pool, p_poach; int max_liga, max_total, execs; float fator; } tec_param;
typedef struct { int candidatos, demitidos, pool, poach, swap, anel, cancelados, ligas; } tec_res;

static uint32_t tec_rand(uint32_t* s) { uint32_t x = *s ? *s : 0x9e3779b9u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static float tec_unif(uint32_t* s) { return (tec_rand(s) >> 8) * (1.0f / 16777216.0f); }

static void tec_param_padrao(tec_param* P)
{
  P->folga_min = 1; P->folga_frac = 0.20f; P->p_pool = 0.55f; P->p_poach = 0.35f;
  P->max_liga = 8; P->max_total = 600; P->execs = 2; P->fator = 1.5f;
}

static void tec_esperada(const tec_liga* L, int* esp)
{
  for (int i = 0; i < L->n; i++) {
    int r = 1;
    for (int j = 0; j < L->n; j++)
      if (L->c[j].forca > L->c[i].forca || (L->c[j].forca == L->c[i].forca && j < i)) r++;
    esp[i] = r;
  }
}

typedef struct { uint32_t h; int pais, div; } tec_dem;

static int tec_pool_escolher(const int* nat, const uint8_t* livre, int n, int pais, uint32_t* rng)
{
  int livres = 0, mesmos = 0;
  for (int x = 0; x < n; x++) { livres += livre[x]; mesmos += livre[x] && nat[x] == pais; }
  if (!livres) return -1;
  int alvo = (int)(tec_rand(rng) % (uint32_t)(mesmos ? mesmos : livres));
  for (int x = 0; x < n; x++) if (livre[x] && (!mesmos || nat[x] == pais) && alvo-- == 0) return x;
  return -1;
}

static int tec_tem(const uint32_t* v, int n, uint32_t h) { for (int i = 0; i < n; i++) if (v[i] == h) return 1; return 0; }

static int tec_planejar(const tec_liga* L, int nl, const int* pool_nat, uint8_t* pool_livre, int npool,
                        uint32_t* rng, const tec_param* P, tec_mov* out, int maxout, tec_res* res,
                        uint32_t* tocados, int max_tocados)
{
  memset(res, 0, sizeof *res);
  int nt = 0, nm = 0, nd = 0;
  static tec_dem dem[1024];
  int maxd = P->max_total < 1024 ? P->max_total : 1024;

  static int16_t cdef[TEC_MAXL][TEC_ROWS]; static uint8_t cidx[TEC_MAXL][TEC_ROWS]; static int ccnt[TEC_MAXL], kq[TEC_MAXL];
  int nlx = nl < TEC_MAXL ? nl : TEC_MAXL, alta = 0, baixa = 0;
  for (int li = 0; li < nlx; li++) {
    const tec_liga* g = &L[li]; ccnt[li] = kq[li] = 0;
    if (g->n < 4) continue;
    res->ligas++;
    int esp[TEC_ROWS];
    tec_esperada(g, esp);

    int folga = (int)(g->n * P->folga_frac * (1.0f - (g->taxa < 0.9f ? g->taxa : 0.9f)) + 0.5f); if (folga < P->folga_min) folga = P->folga_min;
    for (int i = 0; i < g->n; i++) {
      int dv = (i + 1) - esp[i] - folga;
      if (i >= g->n - 3 && esp[i] < g->n - 2) dv += 1;
      if (dv > 0 && !g->c[i].user && g->c[i].ok) { cdef[li][ccnt[li]] = (int16_t)dv; cidx[li][ccnt[li]++] = (uint8_t)i; }
    }
    res->candidatos += ccnt[li];
    float q = P->fator * g->taxa * g->n / (P->execs > 0 ? P->execs : 1);
    int k = (int)q; if (tec_unif(rng) < q - k) k++;
    if (k > ccnt[li]) k = ccnt[li];
    if (k > P->max_liga) k = P->max_liga;
    kq[li] = k; if (g->div <= 2) alta += k; else baixa += k;
  }
  if (alta + baixa > maxd) {
    int resta = maxd;
    for (int nv = 1; nv <= 3; nv++) {
      int soma = 0;
      for (int li = 0; li < nlx; li++) if ((L[li].div < 3 ? L[li].div : 3) == nv) soma += kq[li];
      float f = soma <= resta ? 1.0f : (float)resta / soma;
      for (int li = 0; li < nlx; li++) {
        if ((L[li].div < 3 ? L[li].div : 3) != nv || f >= 1.0f) continue;
        float q = kq[li] * f; int k = (int)q; if (tec_unif(rng) < q - k) k++; kq[li] = k;
      }
      soma = 0; for (int li = 0; li < nlx; li++) if ((L[li].div < 3 ? L[li].div : 3) == nv) soma += kq[li];
      resta = resta > soma ? resta - soma : 0;
    }
  }
  for (int li = 0; li < nlx && nd < maxd; li++) {
    const tec_liga* g = &L[li]; int nc = ccnt[li];
    for (int s = 0; s < kq[li] && nd < maxd; s++) {
      int tot = 0; for (int j = 0; j < nc; j++) tot += cdef[li][j];
      if (tot <= 0) break;
      int r = (int)(tec_unif(rng) * tot), j = 0;
      for (; j < nc - 1; j++) { r -= cdef[li][j]; if (r < 0) break; }
      int i = cidx[li][j]; cdef[li][j] = cdef[li][nc - 1]; cidx[li][j] = cidx[li][nc - 1]; nc--;
      if (tec_tem(tocados, nt, g->c[i].h)) continue;
      dem[nd].h = g->c[i].h; dem[nd].pais = g->pais; dem[nd].div = g->div; nd++;
      if (nt < max_tocados) tocados[nt++] = g->c[i].h;
    }
  }
  res->demitidos = nd;

  for (int i = nd - 1; i > 0; i--) { int j = (int)(tec_rand(rng) % (uint32_t)(i + 1)); tec_dem t = dem[i]; dem[i] = dem[j]; dem[j] = t; }

  static uint32_t anel[1024]; int na = 0;
  for (int d = 0; d < nd; d++) {
    int livres = 0; for (int j = 0; j < npool; j++) livres += pool_livre[j];
    float r = tec_unif(rng);
    int j = -1;
    if (livres && r < P->p_pool) j = tec_pool_escolher(pool_nat, pool_livre, npool, dem[d].pais, rng);
    if (j >= 0) {
      if (nm >= maxout) break;
      pool_livre[j] = 0; out[nm++] = (tec_mov){ dem[d].h, TEC_NONE, j, 0 }; res->pool++;
      continue;
    }

    uint32_t b = TEC_NONE;
    if (r < P->p_pool + P->p_poach || !livres) {
      for (int pass = 0; pass < 2 && b == TEC_NONE; pass++) {
        int want = dem[d].div + (pass == 0 ? 1 : 0), nb = 0; uint32_t opt[64];
        for (int li = 0; li < nl; li++) {
          const tec_liga* g = &L[li];
          if (g->pais != dem[d].pais || g->div != want || g->n < 4) continue;
          int esp[TEC_ROWS]; tec_esperada(g, esp);
          for (int i = 0; i < g->n && i < g->n / 2; i++)
            if ((i + 1) < esp[i] && !g->c[i].user && g->c[i].ok && !tec_tem(tocados, nt, g->c[i].h) && nb < 64) opt[nb++] = g->c[i].h;
        }
        if (nb) b = opt[tec_rand(rng) % (uint32_t)nb];
      }
    }
    if (b != TEC_NONE && nm + 2 <= maxout) {
      if (nt < max_tocados) tocados[nt++] = b;
      int jb = tec_pool_escolher(pool_nat, pool_livre, npool, dem[d].pais, rng);
      if (jb >= 0) {
        pool_livre[jb] = 0; out[nm++] = (tec_mov){ b, TEC_NONE, jb, 0 }; res->pool++;
        out[nm++] = (tec_mov){ dem[d].h, b, -1, 1 }; res->poach++;
      } else {
        out[nm++] = (tec_mov){ dem[d].h, b, -1, 2 };
        out[nm++] = (tec_mov){ b, dem[d].h, -1, 2 }; res->swap++;
      }
      continue;
    }
    anel[na++] = dem[d].h;
  }

  if (na >= 2 && nm + na <= maxout) {
    for (int i = 0; i < na; i++) out[nm++] = (tec_mov){ anel[(i + 1) % na], anel[i], -1, 3 };
    res->anel = na;
  } else res->cancelados = na;
  return nm;
}

static int tec_conferir(const tec_mov* m, int nm, const uint32_t* pool_id)
{
  for (int i = 0; i < nm; i++)
    for (int j = i + 1; j < nm; j++) {
      if (m[i].para == m[j].para) return 1;
      if (m[i].de != TEC_NONE && m[i].de == m[j].de) return 2;
      if (m[i].pool >= 0 && m[i].pool == m[j].pool) return 3;
    }
  for (int i = 0; i < nm; i++) {
    if (m[i].para == TEC_NONE) return 4;
    if (m[i].de == m[i].para) return 5;
    if (m[i].pool >= 0 && pool_id && pool_id[m[i].pool] == TEC_NONE) return 6;
  }

  for (int i = 0; i < nm; i++) if (m[i].de != TEC_NONE) {
    int ok = 0; for (int j = 0; j < nm; j++) if (m[j].para == m[i].de) ok = 1;
    if (!ok) return 7;
  }
  return 0;
}
#endif
