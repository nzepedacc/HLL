#ifndef MURMUR3_H
#define MURMUR3_H

#include <stdint.h>
#include <stddef.h>

/*
 * MurmurHash3 — Función hash no criptográfica de Austin Appleby (dominio público).
 *
 * Por qué MurmurHash3 en HyperLogLog:
 * - Buena distribución: los bits del hash deben ser estadísticamente
 *   independientes para que el índice del bucket y el patrón de ceros
 *   iniciales se comporten como espera el modelo probabilístico del HLL.
 * - Rápida en CPU: operaciones en bloque de 64 bits, mezcla con rotaciones
 *   y multiplicaciones; ideal para grandes volúmenes de datos.
 * - Reproducible: mismo mensaje y semilla → mismo hash (útil para merge
 *   y pruebas).
 *
 * Esta cabecera declara la variante x64 de 128 bits; usamos los primeros
 * 64 bits como salida única para indexar y calcular rho en el HLL.
 */
void MurmurHash3_x64_128(const void *key, int len, uint32_t seed, void *out);

/*
 * Devuelve el hash de 64 bits (parte baja del resultado 128-bit) para
 * usar como entrada del HyperLogLog: primeros b bits → índice del registro,
 * resto → conteo de ceros iniciales (rho).
 */
uint64_t murmur3_hash64(const void *key, size_t len, uint32_t seed);

#endif /* MURMUR3_H */
