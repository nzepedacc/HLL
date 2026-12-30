#ifndef HLL_VIZ_H
#define HLL_VIZ_H

#include "hll.h"
#include <stddef.h>

/*
 * Opciones para la visualización: si real_count > 0 se muestran
 * estimación, conteo real, error % y memoria junto al heatmap.
 */
typedef struct {
    size_t real_count;   /* 0 = no mostrar conteo real ni error % */
    size_t memory_bytes; /* memoria usada por el HLL (p. ej. sizeof(HLL)) */
} HLLVizOptions;

/*
 * Dibuja el heatmap ASCII de los 1024 registros en una cuadrícula 32x32
 * y una leyenda. Cada celda es el valor del registro mapeado a un carácter:
 * 0 → '·', 1-2 → '░', 3-5 → '▒', 6-9 → '▓', 10+ → '█'.
 * Si opts != NULL y real_count > 0, imprime también estimación, conteo real,
 * error % y memoria debajo del heatmap.
 * Un valor alto no significa que el bucket recibió más elementos, sino que
 * recibió al menos un hash poco común, con muchos ceros iniciales.
 */
void hll_draw(const HLL *hll, const HLLVizOptions *opts);

#endif /* HLL_VIZ_H */
