/*
 * HyperLogLog — Estimación de cardinalidad con correcciones de rango
 * pequeño y grande. Referencia: Flajolet et al., "HyperLogLog: the analysis
 * of a near-optimal cardinality estimation algorithm" (2007).
 */

#include "hll.h"
#include "murmur3.h"
#include <string.h>
#include <math.h>

/* Semilla fija para reproducibilidad; en producción podría ser configurable. */
#define HLL_SEED 0x9747b28c

/*
 * Alpha: factor de corrección de sesgo del estimador raw.
 * Fórmula: alpha = 0.7213 / (1 + 1.079/m) para m >= 128.
 * Con m=1024: 0.7213/(1+1.079/1024) ≈ 0.720597.
 * Sin este factor el estimador raw estaría sesgado; alpha lo corrige
 * para que el valor esperado del estimador coincida con n (cardinalidad).
 */
static double alpha_m(int m) {
    switch (m) {
        case 16:  return 0.673;
        case 32:  return 0.697;
        case 64:  return 0.709;
        case 128: return 0.716;
        case 256: return 0.718;
        case 512: return 0.719;
        case 1024: return 0.720597;
        default:
            return 0.7213 / (1.0 + 1.079 / (double)m);
    }
}

/*
 * rho(w): posición (1-indexed) del primer 1 en los (64-b) bits que siguen
 * al prefijo usado como índice. Intuición: si los hashes están uniformemente
 * distribuidos, la probabilidad de que los primeros k bits sean 0 es 2^(-k);
 * observar un rho alto sugiere muchos elementos distintos en ese bucket.
 * Con b=10, rho está en [1, 54].
 */
static uint8_t rho(uint64_t w, uint8_t b) {
    int bits_rest = 64 - b;
    uint64_t mask = (UINT64_C(1) << bits_rest) - 1;
    uint64_t v = w & mask;
    if (v == 0) return (uint8_t)bits_rest;
    for (int count = 1; count <= bits_rest; count++) {
        if ((v >> (bits_rest - count)) & 1)
            return (uint8_t)count;
    }
    return (uint8_t)bits_rest;
}

void hll_init(HLL *hll) {
    memset(hll->registers, 0, sizeof(hll->registers));
    hll->b = HLL_B;
    hll->m = HLL_NUM_REGISTERS;
}

void hll_add(HLL *hll, const char *item) {
    size_t len = strlen(item);
    uint64_t hash = murmur3_hash64(item, len, HLL_SEED);

    /* Primeros b bits → índice del registro (0 .. m-1). */
    uint32_t idx = (uint32_t)(hash >> (64 - hll->b));
    if (idx >= hll->m) idx = hll->m - 1;

    uint8_t r = rho(hash, hll->b);
    if (r > hll->registers[idx])
        hll->registers[idx] = r;
}

/*
 * Estimación raw: E = alpha * m^2 / Z, con Z = sum(2^(-M[j])).
 * Z es el "momento" que relaciona la distribución de los registros
 * con la cardinalidad; el modelo probabilístico del HLL lleva a esta fórmula.
 */
static double raw_estimate(const HLL *hll) {
    double sum = 0.0;
    uint32_t m = hll->m;
    for (uint32_t j = 0; j < m; j++)
        sum += exp2(-(double)hll->registers[j]);

    if (sum <= 0.0) return 0.0;
    return alpha_m((int)m) * (double)m * (double)m / sum;
}

/*
 * Conteo lineal: cuando la estimación raw es pequeña, el HLL tiene sesgo.
 * Usamos el número V de registros que siguen en 0: bajo la hipótesis de
 * Poisson, m*ln(m/V) estima la cardinalidad. Umbral típico: E_raw <= 2.5*m.
 */
static double linear_count(const HLL *hll) {
    uint32_t v = 0;
    for (uint32_t j = 0; j < hll->m; j++)
        if (hll->registers[j] == 0) v++;
    if (v == 0) return raw_estimate(hll);
    return (double)hll->m * log((double)hll->m / (double)v);
}

double hll_count(const HLL *hll) {
    double E = raw_estimate(hll);
    uint32_t m = hll->m;

    /* Corrección rango pequeño: usar conteo lineal si E <= 2.5*m. */
    if (E <= 2.5 * (double)m) {
        double L = linear_count(hll);
        if (L != 0.0) return L;
    }

    /* Corrección rango grande (Flajolet et al.): para cardinalidades muy altas
     * el estimador raw subestima. Umbral empírico 2^32/30; entonces
     * E* = -2^32 * ln(1 - E/2^32) corrige el sesgo. */
    if (E > (1.0 / 30.0) * (1ULL << 32)) {
        E = -(1ULL << 32) * log1p(-E / (1ULL << 32));
    }

    return E;
}

void hll_merge(HLL *dst, const HLL *src) {
    if (dst->m != src->m) return;
    for (uint32_t j = 0; j < dst->m; j++)
        if (src->registers[j] > dst->registers[j])
            dst->registers[j] = src->registers[j];
}

/*
 * Error estándar teórico: 1.04/sqrt(m). Con m=1024 → ~1.04/32 ≈ 0.0325
 * en tanto por uno (~3.25%). En la práctica con las correcciones suele
 * estar alrededor del 1% para b=10.
 */
double hll_error_rate(const HLL *hll) {
    (void)hll;
    return 1.04 / sqrt((double)HLL_NUM_REGISTERS);
}
