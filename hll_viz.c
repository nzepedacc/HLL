/*
 * Visualizador ASCII del HyperLogLog: cuadrícula 32x32 donde cada celda
 * es un registro. El valor del registro (máximo rho visto en ese bucket) se
 * mapea a un carácter de “densidad”. Un valor alto indica que cayó al menos un
 * hash poco común, no que el bucket haya recibido más elementos.
 */

#include "hll_viz.h"
#include <stdio.h>
#include <math.h>

#define ROWS 32
#define COLS 32

#if HLL_B != 10
#error "El heatmap de 32x32 necesita b = 10 (1024 registros)"
#endif

/* Caracteres UTF-8 de densidad (varios bytes); no caben en un solo char. */
static const char *density_str(uint8_t value) {
    if (value == 0) return "\xc2\xb7";     /* · (U+00B7) */
    if (value <= 2) return "\xe2\x96\x91"; /* ░ (U+2591) */
    if (value <= 5) return "\xe2\x96\x92"; /* ▒ (U+2592) */
    if (value <= 9) return "\xe2\x96\x93"; /* ▓ (U+2593) */
    return "\xe2\x96\x88";                  /* █ (U+2588) */
}

void hll_draw(const HLL *hll, const HLLVizOptions *opts) {
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            int idx = row * COLS + col;
            fputs(density_str(hll->registers[idx]), stdout);
        }
        putchar('\n');
    }

    puts("\n  Leyenda: . vacio  [1-2] bajo  [3-5] medio  [6-9] alto  [10+] muy alto");

    if (opts != NULL && opts->real_count > 0) {
        double est = hll_count(hll);
        double err_pct = 100.0 * fabs(est - (double)opts->real_count) / (double)opts->real_count;
        printf("  Estimación: %.0f  |  Real: %zu  |  Error: %.2f%%  |  Memoria: %zu bytes\n",
               est, opts->real_count, err_pct, opts->memory_bytes);
    } else if (opts != NULL && opts->memory_bytes > 0) {
        double est = hll_count(hll);
        printf("  Estimación: %.0f  |  Memoria: %zu bytes\n", est, opts->memory_bytes);
    }
}
