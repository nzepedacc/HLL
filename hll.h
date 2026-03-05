#ifndef HLL_H
#define HLL_H

#include <stdint.h>
#include <stddef.h>

#define HLL_NUM_REGISTERS 1024   /* m = 2^10 */
#define HLL_B 10                 /* bits de precisión → ~1.04/sqrt(m) ≈ 1% error estándar */

/*
 * HyperLogLog: estructura para estimar la cardinalidad (número de elementos
 * distintos) de un multiconjunto usando aproximadamente 1 KB de registros.
 * Cada registro guarda el máximo número de ceros iniciales (rho) visto
 * en el subconjunto de hashes que cae en ese bucket.
 */
typedef struct {
    uint8_t registers[HLL_NUM_REGISTERS];
    uint8_t b;
    uint32_t m;
} HyperLogLog;

typedef HyperLogLog HLL;

/* Inicializa el HLL: todos los registros a 0, b y m fijados. */
void hll_init(HLL *hll);

/* Añade un elemento (cadena): hashea, actualiza el registro correspondiente con rho. */
void hll_add(HLL *hll, const char *item);

/* Devuelve la estimación de cardinalidad (con correcciones de rango pequeño/grande). */
double hll_count(const HLL *hll);

/* Fusiona src en dst: dst[j] = max(dst[j], src[j]). Permite combinar conteos de varios días. */
void hll_merge(HLL *dst, const HLL *src);

/* Error estándar teórico en tanto por uno (p. ej. 0.01 ≈ 1%). */
double hll_error_rate(const HLL *hll);

#endif /* HLL_H */
