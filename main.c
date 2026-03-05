/*
 * Demo de HyperLogLog: tres escenarios con heatmap en vivo, merge de dos HLLs
 * y comparación de memoria frente a un “HashSet” ingenuo.
 */

#include "hll.h"
#include "hll_viz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define INSERTS_1   1000
#define INSERTS_2  100000
#define INSERTS_DAY 5000

/* ANSI: mueve cursor a (1,1) y borra pantalla para redibujar en el mismo lugar. */
#define ANSI_HOME_CLEAR "\033[H\033[2J"

static void draw_frame(const HLL *hll, size_t real_count, size_t inserted,
                       size_t total_to_insert, const char *title) {
    HLLVizOptions opts = {
        .real_count = real_count,
        .memory_bytes = sizeof(HLL),
    };
    printf(ANSI_HOME_CLEAR);
    printf("%s\n  Progreso: %zu / %zu (%.0f%%)\n\n", title, inserted, total_to_insert,
           total_to_insert > 0 ? 100.0 * (double)inserted / (double)total_to_insert : 100.0);
    hll_draw(hll, &opts);
    fflush(stdout);
    usleep(50000);
}

static void scenario_1(void) {
    HLL hll;
    hll_init(&hll);

    printf(ANSI_HOME_CLEAR);
    puts("Escenario 1: 1,000 IDs únicos\n");
    draw_frame(&hll, INSERTS_1, 0, INSERTS_1, "Escenario 1: 1,000 IDs únicos");

    size_t next_trigger = INSERTS_1 / 10;
    for (size_t i = 0; i < INSERTS_1; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "user_%zu", i);
        hll_add(&hll, buf);

        if (i + 1 >= next_trigger || i + 1 == INSERTS_1) {
            draw_frame(&hll, INSERTS_1, i + 1, INSERTS_1, "Escenario 1: 1,000 IDs únicos");
            next_trigger += INSERTS_1 / 10;
        }
    }

    double est = hll_count(&hll);
    double err = 100.0 * (est - (double)INSERTS_1) / (double)INSERTS_1;
    printf("\n  [Fin escenario 1] Estimación: %.0f  Real: %d  Error: %.2f%%\n",
           est, INSERTS_1, err);
    printf("  Pulsa Enter para continuar...");
    fflush(stdout);
    getchar();
}

static void scenario_2(void) {
    HLL hll;
    hll_init(&hll);

    printf(ANSI_HOME_CLEAR);
    puts("Escenario 2: 100,000 IDs únicos\n");
    draw_frame(&hll, INSERTS_2, 0, INSERTS_2, "Escenario 2: 100,000 IDs únicos");

    size_t next_trigger = INSERTS_2 / 10;
    for (size_t i = 0; i < INSERTS_2; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "user_%zu", i);
        hll_add(&hll, buf);

        if (i + 1 >= next_trigger || i + 1 == INSERTS_2) {
            draw_frame(&hll, INSERTS_2, i + 1, INSERTS_2, "Escenario 2: 100,000 IDs únicos");
            next_trigger += INSERTS_2 / 10;
        }
    }

    double est = hll_count(&hll);
    double err = 100.0 * (est - (double)INSERTS_2) / (double)INSERTS_2;
    printf("\n  [Fin escenario 2] Estimación: %.0f  Real: %d  Error: %.2f%%\n",
           est, INSERTS_2, err);
    printf("  Pulsa Enter para continuar...");
    fflush(stdout);
    getchar();
}

static void scenario_3(void) {
    HLL day1, day2, merged;

    hll_init(&day1);
    hll_init(&day2);

    printf(ANSI_HOME_CLEAR);
    puts("Escenario 3: Dos días de datos → merge\n");
    printf("  Insertando día 1 (%d IDs)...\n", INSERTS_DAY);
    fflush(stdout);
    for (size_t i = 0; i < INSERTS_DAY; i++) {
        char buf[40];
        snprintf(buf, sizeof(buf), "user_%zu_day1", i);
        hll_add(&day1, buf);
    }

    printf("  Insertando día 2 (%d IDs, distintos)...\n", INSERTS_DAY);
    for (size_t i = 0; i < INSERTS_DAY; i++) {
        char buf[40];
        snprintf(buf, sizeof(buf), "user_%zu_day2", i);
        hll_add(&day2, buf);
    }

    memcpy(&merged, &day1, sizeof(HLL));
    hll_merge(&merged, &day2);

    printf(ANSI_HOME_CLEAR);
    puts("  Día 1 (estimación):");
    HLLVizOptions o1 = { .real_count = INSERTS_DAY, .memory_bytes = sizeof(HLL) };
    hll_draw(&day1, &o1);
    printf("\n  Pulsa Enter para ver Día 2...");
    fflush(stdout);
    getchar();

    printf(ANSI_HOME_CLEAR);
    puts("  Día 2 (estimación):");
    HLLVizOptions o2 = { .real_count = INSERTS_DAY, .memory_bytes = sizeof(HLL) };
    hll_draw(&day2, &o2);
    printf("\n  Pulsa Enter para ver Merge...");
    fflush(stdout);
    getchar();

    size_t real_merged = (size_t)INSERTS_DAY * 2;
    printf(ANSI_HOME_CLEAR);
    puts("  Merge Día 1 + Día 2 (estimación cardinalidad unión):");
    HLLVizOptions om = { .real_count = real_merged, .memory_bytes = sizeof(HLL) };
    hll_draw(&merged, &om);

    double est_m = hll_count(&merged);
    double err_m = 100.0 * (est_m - (double)real_merged) / (double)real_merged;
    printf("\n  [Fin escenario 3] Estimación merge: %.0f  Real (unión): %zu  Error: %.2f%%\n",
           est_m, real_merged, err_m);
    printf("  Pulsa Enter para ver comparación de memoria...");
    fflush(stdout);
    getchar();
}

int main(void) {
    printf(ANSI_HOME_CLEAR);
    puts("=== Demo HyperLogLog (heatmap en vivo) ===\n");
    puts("  Escenario 1: 1,000 IDs únicos");
    puts("  Escenario 2: 100,000 IDs únicos");
    puts("  Escenario 3: Merge de dos HLLs (2 días)\n");
    puts("  Pulsa Enter para iniciar escenario 1...");
    fflush(stdout);
    getchar();

    scenario_1();
    scenario_2();
    scenario_3();

    printf(ANSI_HOME_CLEAR);
    puts("=== Comparación de memoria ===\n");
    size_t hll_bytes = sizeof(HLL);
    size_t naive_1k = INSERTS_1 * (sizeof(void *) + 32);
    size_t naive_100k = INSERTS_2 * (sizeof(void *) + 32);
    printf("  HyperLogLog (1024 registros):     %zu bytes\n", hll_bytes);
    printf("  “HashSet” ingenuo 1,000 IDs:      ~%zu bytes (estimado)\n", naive_1k);
    printf("  “HashSet” ingenuo 100,000 IDs:     ~%zu bytes (estimado)\n", naive_100k);
    printf("\n  El HLL mantiene ~1%% de error con ~1 KB independiente del cardinal.\n");
    printf("  Pulsa Enter para salir...");
    fflush(stdout);
    getchar();

    return 0;
}
