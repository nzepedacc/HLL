# HyperLogLog (HLL)
**Nelson** · Fundador y CDO · [Simov Labs](https://simov.io)
---

Este documento describe **qué es** HyperLogLog, **dónde se usa** en la industria, **por qué es útil** y, al final, **cómo está resuelto el ejercicio** en este repositorio (estructura, archivos y uso).

---

## 1. ¿Qué es HyperLogLog?

**HyperLogLog** es un **esquema de conteo aproximado** que estima el **número de elementos distintos** (cardinalidad) de un multiconjunto muy grande usando **muy poca memoria** (del orden de kilobytes) y con un **error estándar** típico de alrededor del **1–2%**.

- **Origen:** Lo describieron Philippe Flajolet, Éric Fusy, Olivier Gandouet y Frédéric Meunier en el artículo *“HyperLogLog: the analysis of a near-optimal cardinality estimation algorithm”* (AofA 2007). Se basa en ideas anteriores (LogLog, contar ceros iniciales en hashes).
- **Idea central:** En lugar de guardar todos los elementos (como en un HashSet), se usa una **función hash** y se mantiene un **pequeño sketch** (un conjunto de registros). A partir de ese sketch se **infiere** la cardinalidad con fórmulas probabilísticas.

Por eso se suele decir que HLL es un **sketch de cardinalidad** o un **estimador probabilístico**.

### 1.1 Elementos conceptuales (resumen)

- **Cardinalidad:** número de elementos distintos en un multiconjunto.
- **Sketch:** estructura de tamaño fijo que resume el conjunto (no guarda los elementos).
- **Hash:** función que convierte cada elemento en un número (p. ej. 64 bits) con distribución uniforme.
- **Buckets / registros (m):** divisiones del espacio de hash; cada hash cae en un bucket según sus primeros b bits.
- **ρ (rho):** en cada bucket, máximo número de ceros iniciales vistos en el resto de bits del hash.
- **Estimador raw:** E = α · m² / Σ 2^(-M[j]); relaciona la distribución de los ρ con la cardinalidad.
- **α (alpha):** constante de corrección de sesgo (depende de m); sin ella el estimador estaría sesgado.
- **Corrección rango pequeño:** cuando E es bajo (E ≤ 2.5·m), usar conteo lineal (registros en 0) para mayor precisión.
- **Corrección rango grande:** cuando E es muy alto (E > 2³²/30), fórmula E* = -2³²·ln(1 - E/2³²) para corregir subestimación.
- **Merge:** fusionar dos HLLs tomando el máximo por registro → estima la cardinalidad de la **unión** de ambos conjuntos.
- **Error estándar:** teóricamente 1.04/√m (con m = 1024 → ~3.25%; en la práctica con correcciones suele verse ~1%).

---

## 2. El problema que resuelve: estimación de cardinalidad

### 2.1 ¿Qué es la cardinalidad?

La **cardinalidad** de un multiconjunto es el **número de elementos distintos** (sin repetir).

**Ejemplos:**

- Conjunto {A, B, A, B, C} → cardinalidad = **3** (A, B, C).
- Número de **usuarios únicos** que visitaron una web en un día.
- Número de **IPs distintas** que tocaron un servidor.
- Número de **búsquedas distintas** en un buscador.

### 2.2 Por qué no siempre se puede contar “exacto”

Contar exactamente los distintos implica **recordar** cada elemento visto (por ejemplo en un HashSet o en una tabla con clave única):

- **Memoria:** Crece con la cardinalidad. Millones o miles de millones de elementos → gigabytes o más.
- **Coste:** Alta memoria y ancho de banda; difícil en tiempo real o en sistemas distribuidos.

**Objetivo de HLL:** Dar una **estimación** de la cardinalidad con **memoria acotada** (p. ej. 1 KB o menos) y **error acotado** (~1%), sin almacenar los elementos.

---

## 3. Intuición matemática: de los bits al estimador

### 3.1 Hash y “ceros iniciales”

Supón que tienes una función hash que devuelve números de 64 bits **bien distribuidos** (casi como aleatorios). Para cada elemento distinto obtienes un valor distinto (con alta probabilidad).

- Si miras los **primeros bits** del hash, la probabilidad de que los primeros **k** bits sean 0 es \(2^{-k}\).
- Es decir: **cuanto más “raro” es el patrón (muchos ceros al inicio), menos probable es verlo por casualidad** → si lo ves, es una señal de que ha pasado algo “inusual”, asociado a haber visto muchos valores distintos.

HyperLogLog **no guarda los hashes**. Solo guarda, para cada “cubo” (bucket), el **máximo número de ceros iniciales** que hemos visto en los hashes que cayeron en ese cubo. Ese máximo es lo que en el algoritmo se llama **ρ (rho)**.

### 3.2 De un solo registro a muchos (LogLog / HyperLogLog)

- **LogLog:** Se divide el espacio de hashes en **m** cubos (p. ej. con los primeros **b** bits del hash). En cada cubo se guarda el **máximo** de “ceros iniciales” en los bits restantes. Con **m** cubos se promedian esas señales y se corrige con una constante **α** para obtener un estimador casi insesgado.
- **HyperLogLog:** Mejora el estimador usando una **media armónica** en lugar de una media aritmética de \(2^{\rho}\), lo que reduce la varianza y hace el algoritmo “casi óptimo” en un sentido preciso (por eso “near-optimal” en el título del artículo).

En resumen: **hash → dividir en m cubos → en cada cubo guardar el máximo ρ → combinar con α y correcciones → estimación de n (cardinalidad)**.

### 3.3 Parámetros típicos

- **m = 2^b** número de registros (cubos). En este proyecto: **b = 10 → m = 1024**.
- **Error estándar** teórico ≈ **1.04 / √m**. Con m = 1024 → ≈ 1.04/32 ≈ **3.25%** en términos teóricos; con las correcciones empíricas (rango pequeño y grande) en la práctica suele estar alrededor del **1%**.
- **Memoria:** m registros de pocos bits (p. ej. 6 bits por registro para ρ) → **del orden de 1 KB** para m = 1024.

---

## 4. Beneficios y trade-offs

| Beneficio | Descripción |
|-----------|-------------|
| **Memoria fija** | El tamaño del sketch no depende del número de elementos; solo de **m** (y del número de bits por registro). |
| **Error acotado** | Error estándar ~1.04/√m; con m = 1024 se suele ver ~1% de error en muchos escenarios. |
| **Mergeable** | Dos sketches (p. ej. de dos días o dos nodos) se pueden fusionar tomando el **máximo por registro**. Muy útil en sistemas distribuidos y agregaciones temporales. |
| **Una pasada (streaming)** | Cada elemento se procesa una vez (hash + actualizar un registro); no hace falta guardar el stream. |
| **Velocidad** | Solo un hash y unas pocas operaciones por elemento; muy rápido en CPU. |

**Trade-offs:**

- Es una **estimación**, no un conteo exacto (salvo en implementaciones híbridas que usan conteo exacto para cardinalidades muy pequeñas).
- No permite listar los elementos ni responder “¿está este elemento?” (no es una estructura de pertenencia como un Bloom filter, aunque a veces se combina con otras estructuras).

---

## 5. Dónde se usa HyperLogLog (sistemas reales)

HyperLogLog (o variantes como HyperLogLog++) está integrado en muchos sistemas de análisis y bases de datos. Aquí se citan algunos y el tipo de uso.

### 5.1 Google BigQuery

- **Uso:** Estimación de cardinalidad en agregaciones sobre conjuntos enormes (p. ej. `COUNT(DISTINCT ...)` en consultas analíticas).
- **Función:** `APPROX_COUNT_DISTINCT` (o variantes) que internamente pueden usar ideas tipo HLL para dar una aproximación con menor coste de memoria y tiempo que un `COUNT(DISTINCT)` exacto sobre columnas con muchos valores distintos.

### 5.2 Apache Spark

- **Uso:** Agregaciones aproximadas en grandes volúmenes de datos (Spark SQL, streaming).
- **Detalle:** Se usan estructuras de sketch (incluyendo HLL o similares) para estimar cardinalidades en jobs distribuidos sin tener que materializar todos los valores distintos; los sketches se pueden combinar entre particiones (merge).

### 5.3 Facebook (Meta)

- **Uso:** Métricas de alcance y “reach” (usuarios únicos que vieron un contenido, campaña, etc.) a escala.
- **Motivo:** Contar exactamente cada usuario único en eventos de miles de millones sería muy costoso; los sketches permiten estimaciones en tiempo (casi) real con poco almacenamiento.

### 5.4 Apache Cassandra

- **Uso:** Estimación de cardinalidad en tablas distribuidas (p. ej. número de filas distintas por partición o por consulta).
- **Detalle:** Reduce la necesidad de escanear y deduplicar enormes conjuntos; los nodos pueden mantener sketches y fusionarlos.

### 5.5 Redis

- **Estructura:** Tipo de dato **HyperLogLog** (`PFADD`, `PFCOUNT`, `PFMERGE`).
- **Uso:** Contar elementos distintos (p. ej. visitas únicas por día, usuarios únicos por campaña) con muy poca memoria; los sketches se pueden fusionar entre claves (días, segmentos).

### 5.6 PostgreSQL

- **Extensión:** `hyperloglog` (o variantes en extensiones de análisis).
- **Uso:** Estimación de `COUNT(DISTINCT col)` en columnas con alta cardinalidad sin tener que hacer agregaciones exactas costosas.

### 5.7 Amazon Redshift, Elasticsearch, Druid, etc.

- Muchos almacenes analíticos ofrecen **agregaciones aproximadas** o **distinct count aproximado**; en bastantes casos detrás hay algoritmos tipo HyperLogLog (o HyperLogLog++) para mantener un error bajo con memoria constante.

### 5.8 Resumen por tipo de uso

- **Analytics / BI:** BigQuery, Redshift, Spark, Druid — conteo aproximado de distintos en consultas.
- **Métricas y monitoreo:** Facebook, sistemas de reach/impressions — usuarios únicos, eventos únicos.
- **Bases de datos y cachés:** Redis, Cassandra, PostgreSQL — estructuras nativas o extensiones para cardinalidad.
- **Streaming y distribución:** Spark, Kafka (en pipelines que usan sketches) — agregar cardinalidad entre particiones o ventanas temporales.

En todos estos casos el valor de HLL es el mismo: **cardinalidad aproximada con memoria fija y error controlado**, y la posibilidad de **fusionar sketches** (por tiempo, por nodo, por partición).

---

## 6. Ejemplos de uso típicos

- **Visitantes únicos por día/semana:** Cada evento de visita se hashea y se añade al HLL del día; al final del día se hace `count()` sobre el sketch.
- **Deduplicación aproximada en streams:** En un stream de clics o logs, se mantiene un HLL por ventana temporal; no se guardan los IDs, solo el sketch.
- **Unión de conjuntos:** Dos HLLs (p. ej. día 1 y día 2) se fusionan con `merge`; el resultado estima la cardinalidad de la **unión** (usuarios únicos en cualquiera de los dos días).
- **Dashboards en tiempo real:** Actualizar un HLL con cada evento y mostrar “≈ N usuarios únicos” sin almacenar N identificadores.
- **A/B testing:** Estimar cuántos usuarios únicos vieron cada variante usando un HLL por variante; los sketches son pequeños y se pueden combinar.

---

## 7. Descripción del ejercicio en este repositorio

Este proyecto implementa **HyperLogLog en C** desde cero: hash (MurmurHash3), registros, estimación con correcciones de rango pequeño y grande, merge y un **visualizador ASCII** (heatmap) de los 1024 registros. Sirve para ver cómo se “llenan” los cubos según llegan elementos y para comparar estimación vs. valor real.

### 7.1 Objetivos del ejercicio

- Implementar la estructura HLL con **m = 2^10 = 1024** registros.
- Usar **MurmurHash3** como función hash (implementada en el proyecto, sin librerías externas).
- Implementar la función **ρ (rho)** (conteo de ceros iniciales en los bits relevantes).
- Aplicar **correcciones de rango pequeño** (conteo lineal cuando la estimación raw es baja) y **rango grande** (corrección cuando la cardinalidad es muy alta).
- Ofrecer un **error teórico** ~1% (típico de HLL con m = 1024).
- Incluir **merge** de dos HLLs (para simular, p. ej., unir dos días).
- Visualizar los 1024 registros en un **heatmap 32×32** y mostrar **estimación, real, error % y memoria** en la demo.

---

## 8. Estructura del código y qué hace cada componente

### 8.1 Árbol de archivos

```
HLL/
├── README.md          ← Este documento
├── Makefile           ← Compilación (make → ./hll_demo)
├── murmur3.h          ← Cabecera del hash
├── murmur3.c          ← Implementación MurmurHash3 (64 bits para HLL)
├── hll.h              ← Estructura HyperLogLog y API
├── hll.c              ← Lógica HLL: init, add, count, merge, correcciones
├── hll_viz.h          ← API del visualizador
├── hll_viz.c          ← Heatmap ASCII 32×32 y estadísticas
└── main.c             ← Demo: 3 escenarios con animación y comparación de memoria
```

### 8.2 MurmurHash3 (`murmur3.h` / `murmur3.c`)

- **Qué es:** Implementación en C de **MurmurHash3** (variante x64, 128 bits); para HLL se usa solo la **mitad baja de 64 bits** (`murmur3_hash64`).
- **Por qué MurmurHash3:** Buena distribución de bits (importante para que el modelo probabilístico del HLL se cumpla), rápida en CPU y reproducible (misma entrada y semilla → mismo hash), lo que permite merge y pruebas consistentes.
- **Uso en el ejercicio:** Cada elemento (cadena) se hashea con `murmur3_hash64`; los primeros **b** bits eligen el registro (bucket) y el resto se usan para calcular **ρ** (ceros iniciales).

### 8.3 HyperLogLog (`hll.h` / `hll.c`)

- **Estructura:**  
  - `registers[1024]`: un byte por registro (valor máximo de ρ visto en ese bucket).  
  - `b = 10`, `m = 1024`.
- **Funciones:**
  - **`hll_init(HLL*)`** — Pone todos los registros a 0 e inicializa b y m.
  - **`hll_add(HLL*, char* item)`** — Hashea el elemento, calcula el índice del registro y ρ, y actualiza el registro con el máximo entre el valor actual y ρ.
  - **`hll_count(HLL*)`** — Calcula la estimación:  
    - Estimador raw: α · m² / Σ 2^(-M[j]).  
    - **Rango pequeño:** Si la estimación raw ≤ 2.5·m, se usa **conteo lineal** (basado en el número de registros que siguen en 0).  
    - **Rango grande:** Si la estimación raw > 2³²/30, se aplica la corrección E* = -2³² · ln(1 - E/2³²).
  - **`hll_merge(HLL* dst, HLL* src)`** — Para cada registro j, `dst[j] = max(dst[j], src[j])`. Así se “suman” dos sketches en el sentido de la unión de conjuntos.
  - **`hll_error_rate(HLL*)`** — Devuelve el error estándar teórico (1.04/√m).
- **Constantes importantes en el código:** α (alpha) para m = 1024 (~0.7206), umbral 2.5·m para conteo lineal y umbral 2³²/30 para la corrección de rango grande; todo documentado en comentarios en `hll.c`.

### 8.4 Visualizador (`hll_viz.h` / `hll_viz.c`)

- **Qué hace:** Dibuja los **1024 registros** en una cuadrícula **32×32** (una celda por registro).
- **Densidad:** El valor del registro (0–hasta 54 en teoría) se mapea a un carácter de “bloque” para que se vea la carga de cada bucket:
  - 0 → vacío (·)
  - 1–2 → bajo (░)
  - 3–5 → medio (▒)
  - 6–9 → alto (▓)
  - 10+ → saturado (█)
- **Leyenda:** Se imprime debajo del grid.
- **Estadísticas opcionales:** Si se pasan opciones con `real_count > 0` y `memory_bytes`, se muestran **estimación**, **conteo real**, **error %** y **memoria** debajo del heatmap.
- **Interpretación:** Regiones más “llenas” en el heatmap corresponden a buckets que han recibido hashes con **ρ** alto (muchos ceros iniciales), típico cuando hay muchos elementos distintos; así se ve de un vistazo cómo se distribuyen los hashes en los 1024 cubos.

### 8.5 Demo (`main.c`)

- **Flujo general:** Tres escenarios secuenciales; entre escenarios se pide **Enter** para continuar. Entre frames del heatmap se usa **`usleep(50000)`** (50 ms) y **códigos ANSI** (`\033[H\033[2J`) para borrar y redibujar en el mismo lugar (animación “en vivo”).

**Escenario 1 — 1.000 IDs únicos**

- Se insertan 1.000 cadenas `"user_0"` … `"user_999"`.
- El heatmap se redibuja **cada 10%** de las inserciones (y al final).
- Se muestra progreso, heatmap, estimación, real (1.000), error % y memoria.

**Escenario 2 — 100.000 IDs únicos**

- Igual que el anterior pero con 100.000 elementos (`"user_0"` … `"user_99999"`).
- Permite ver cómo se “saturan” más celdas del heatmap y cómo la estimación se mantiene cercana al valor real con la misma memoria.

**Escenario 3 — Merge de dos HLLs (dos “días”)**

- **Día 1:** 5.000 IDs `"user_X_day1"`.
- **Día 2:** 5.000 IDs `"user_X_day2"` (distintos de día 1).
- Se muestran el heatmap del día 1, luego el del día 2, luego el **merge** (copia de día 1 y `hll_merge` con día 2).
- La cardinalidad real de la unión es 10.000; la estimación del HLL fusionado debe estar cerca de ese valor.
- Se muestra estimación del merge, real (10.000) y error %.

**Al final de la demo**

- **Comparación de memoria:**  
  - Tamaño del HLL (p. ej. `sizeof(HLL)` ≈ 1 KB + algo de metadatos).  
  - Estimación de memoria de un “HashSet ingenuo” para 1.000 y 100.000 elementos (puntero + cadena), para resaltar que el HLL usa **memoria fija** independiente del cardinal.

---

## 9. Cómo compilar y ejecutar

### Requisitos

- Compilador **clang** (habitual en macOS).
- Opcional: terminal con soporte UTF-8 para los caracteres del heatmap (· ░ ▒ ▓ █).

### Comandos

```bash
cd HLL
make
./hll_demo
```

- **`make`** compila `murmur3.c`, `hll.c`, `hll_viz.c` y `main.c` y genera el ejecutable **`hll_demo`**.
- **`./hll_demo`** arranca la demo: hay que ir pulsando **Enter** para avanzar por los escenarios y por cada pantalla del escenario 3. Entre actualizaciones del heatmap en escenarios 1 y 2 hay una pausa de 50 ms.

### Limpieza

```bash
make clean
```

Elimina los `.o` y el binario `hll_demo`.

---

## 10. Resumen

- **HyperLogLog** es un algoritmo de **estimación de cardinalidad** con **memoria fija** y **error estándar** ~1.04/√m (~1% con m = 1024), basado en hashes y en el máximo de “ceros iniciales” (ρ) por bucket.
- Se usa en **Google BigQuery, Apache Spark, Facebook, Cassandra, Redis, PostgreSQL** y muchos otros sistemas para contar distintos de forma aproximada y fusionar conteos entre nodos o períodos.
- Este **ejercicio** implementa HLL en C (MurmurHash3, 1024 registros, correcciones de rango pequeño y grande, merge), un **heatmap 32×32** de los registros y una **demo** con tres escenarios (1K, 100K y merge de dos días) y comparación de memoria con un conteo exacto ingenuo.

