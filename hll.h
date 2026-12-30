#ifndef HLL_H
#define HLL_H

#include <stdint.h>
#include <stddef.h>

/*
 * Bits que eligen el registro. Más bits = menos error y más memoria:
 *   b = 10 → 1,024 registros  → error estándar 3.25%
 *   b = 12 → 4,096 registros  → error estándar 1.62%
 *   b = 14 → 16,384 registros → error estándar 0.81%
 * Se puede cambiar al compilar, p. ej. "make pruebas B=14".
 */
#ifndef HLL_B
#define HLL_B 10
#endif
#define HLL_NUM_REGISTERS (1u << HLL_B)   /* m = 2^b */

/*
 * HyperLogLog: estructura para estimar la cardinalidad (número de elementos
 * distintos) de un multiconjunto. Con b = 10 usa aproximadamente 1 KB.
 * Cada registro guarda el máximo rho visto en los hashes que caen en ese
 * bucket. rho es la posición del primer 1: los ceros iniciales más uno.
 * Un registro en 0 significa que ningún hash cayó en él.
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

/* Devuelve la estimación de cardinalidad (con corrección de rango pequeño). */
double hll_count(const HLL *hll);

/* Fusiona src en dst: dst[j] = max(dst[j], src[j]). Permite combinar conteos de varios días. */
void hll_merge(HLL *dst, const HLL *src);

/* Error estándar teórico en tanto por uno (p. ej. 0.0325 = 3.25%). */
double hll_error_rate(const HLL *hll);

#endif /* HLL_H */
