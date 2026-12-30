/*
 * Pruebas de HyperLogLog: miden el error en lugar de suponerlo.
 *   make pruebas        → 1,024 registros
 *   make pruebas B=14   → 16,384 registros
 */

#include "hll.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define REPETICIONES 400

/* Inserta los IDs desde..hasta-1 del grupo indicado. */
static void insertar(HLL *hll, int grupo, size_t desde, size_t hasta) {
    char id[48];
    for (size_t i = desde; i < hasta; i++) {
        snprintf(id, sizeof(id), "g%d_user_%zu", grupo, i);
        hll_add(hll, id);
    }
}

/* 1. Repite el conteo con muchos conjuntos distintos del mismo tamaño. */
static void medir_error(size_t n) {
    double suma2 = 0.0, peor = 0.0;
    int dentro = 0;
    for (int g = 0; g < REPETICIONES; g++) {
        HLL hll;
        hll_init(&hll);
        insertar(&hll, g, 0, n);
        double e = hll_count(&hll) / (double)n - 1.0;
        suma2 += e * e;
        if (fabs(e) > peor) peor = fabs(e);
        if (fabs(e) <= 0.01) dentro++;
    }
    printf("  %8zu elementos: error estándar %.2f%%, peor caso %.2f%%, "
           "a menos de 1%%: %.0f%% de las veces\n",
           n, 100.0 * sqrt(suma2 / REPETICIONES), 100.0 * peor,
           100.0 * dentro / REPETICIONES);
}

/* 2. Dos días de 5,000 usuarios con 2,000 en común: la unión real es 8,000. */
static int probar_union(void) {
    HLL dia1, dia2, todos;
    hll_init(&dia1);
    hll_init(&dia2);
    hll_init(&todos);
    insertar(&dia1, 0, 0, 5000);
    insertar(&dia2, 0, 3000, 8000);
    insertar(&todos, 0, 0, 8000);

    double e1 = hll_count(&dia1), e2 = hll_count(&dia2);
    hll_merge(&dia1, &dia2);
    int iguales = memcmp(dia1.registers, todos.registers, sizeof(todos.registers)) == 0;

    printf("  Día 1: %.0f (real 5000)  Día 2: %.0f (real 5000)\n", e1, e2);
    printf("  Suma de los días: %.0f  Unión: %.0f  (real 8000)\n", e1 + e2, hll_count(&dia1));
    printf("  Unir los días da lo mismo que contar todo junto: %s\n", iguales ? "sí" : "NO");
    return iguales;
}

/* 3. Registros altos equivalen a muchísimos elementos: el resultado debe ser razonable. */
static int probar_rango_grande(void) {
    HLL hll;
    hll_init(&hll);
    int ok = 1;
    double anterior = 0.0;
    for (int valor = 10; valor <= 40; valor += 10) {
        memset(hll.registers, valor, sizeof(hll.registers));
        double e = hll_count(&hll);
        double esperado = 0.7213 / (1.0 + 1.079 / hll.m) * hll.m * exp2(valor);
        if (!isfinite(e) || e <= anterior || fabs(e / esperado - 1.0) > 0.001) ok = 0;
        anterior = e;
        printf("  Todos los registros en %d: %.4g\n", valor, e);
    }
    printf("  Resultado: %s\n", ok ? "correcto" : "ERROR");
    return ok;
}

int main(void) {
    HLL hll;
    hll_init(&hll);
    printf("%u registros, error estándar teórico %.2f%%\n\n", (unsigned)hll.m,
           100.0 * hll_error_rate(&hll));

    printf("1. Error medido con %d conjuntos distintos por tamaño\n", REPETICIONES);
    medir_error(1000);
    medir_error(10000);
    medir_error(100000);

    puts("\n2. Unir dos días con usuarios en común");
    int ok = probar_union();

    puts("\n3. Cantidades muy grandes");
    ok &= probar_rango_grande();

    return ok ? 0 : 1;
}
