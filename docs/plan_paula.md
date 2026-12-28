# Plan de Paula · SERPIENTE, COMIDA y SNAKE

> **Cómo usar este plan:** es el plan de **Paula Verdejo Rodríguez**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Paula. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Erick ni de Iker.

**Objetivo:** toda la lógica del juego: las dos serpientes, los giros, los choques (pared,
cuerpos, cabeza con cabeza) y la comida.

**Arquitectura:** tres módulos sin HAL, como los bloques del VHDL, cada uno con su prueba:
- `serpiente`: una serpiente como cola circular. No sabe nada del tablero.
- `comida`: en qué casilla libre va la comida, para un tablero de cualquier tamaño.
- `snake`: el paso del juego con las dos serpientes. Usa los otros dos.

El resto del juego solo usa las cuatro funciones de `snake.h`.

**Herramientas:** C99, `cc` (`bash sim/run.sh <modulo>`) y git. No hace falta la placa.

**Diseño:** `docs/diseno.md`, secciones 2, 4.5 y 5. Las cabeceras de ahí se copian **tal cual**.

## Cómo empezar (una sola vez)

```bash
git clone https://github.com/vaulthunter44/sed-snake-stm32.git
cd sed-snake-stm32
git config user.name "Paula Verdejo Rodríguez"
git config user.email "<el correo de tu cuenta de GitHub>"
cc --version            # si no hay compilador, en Mac: xcode-select --install
```
Después lee `docs/normas.md` y empieza por la tarea 1. Tus ficheros van en
`Snake/Core/Src/` (los `.c`), `Snake/Core/Inc/` (los `.h`) y `sim/` (las pruebas). Si las
carpetas `Snake/Core/...` todavía no existen (las crea Erick con el proyecto base), créalas tú.

## Restricciones globales

- Sin HAL: los tres módulos solo incluyen `<stdint.h>`, `<string.h>` y sus propias cabeceras.
- Coordenadas `x` 0..31 (0 = izquierda) e `y` 0..12 (0 = arriba). Direcciones 0 = este, 1 = sur,
  2 = oeste y 3 = norte. Giro `-1` = izquierda (`dir - 1`), `+1` = derecha, módulo 4.
- El segmento `i` (0 = cabeza) está en `(cab - i) & (LMAX - 1)`. Nunca se copian segmentos al avanzar.
- `snake.c` solo toca las serpientes con las funciones `serp_*`: no lee ni escribe `x[]`, `y[]` ni `cab`.
- `occ` tiene que coincidir **siempre** con los segmentos de las dos serpientes.
- Una serpiente que choca no se mueve. La otra, si no choca, sí avanza.
- Comentarios sin tildes, `cc -std=c99 -Wall -Wextra -Werror` sin avisos y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **La cola circular da la vuelta:** después de más de `LMAX` avances, el índice `cab` vuelve a empezar y todo sigue bien (tareas 1 y 3).
2. **Salirse del tablero:** la casilla de delante puede ser `-1`, y por eso es `int16_t` (tarea 1).
3. **Varios giros antes de un paso:** vale el último, y cada giro se aplica una sola vez (tareas 1 y 3).
4. **Tablero lleno:** no hay sitio para la comida, y `comida_buscar` no se queda en un bucle infinito (tarea 2).
5. **Entrar en una cola que se va:** no es choque, salvo que esa serpiente coma o choque con la pared en ese paso (tarea 4).
6. **Cabeza con cabeza y cruce de cabezas:** empate en los dos casos (tarea 4).

---

### Tarea 1: SERPIENTE

**Ficheros:**
- Crear: `Snake/Core/Inc/serpiente.h` (la cabecera del diseño, sección 4.5.1)
- Crear: `Snake/Core/Src/serpiente.c` y `sim/test_serpiente.c`

**Interfaces:**
- Consume: nada.
- Produce: `serp_t` y las funciones `serp_*`, que usa `snake` (tarea 3). `serp_t` también lo usa
  la pantalla de Iker (a través de `snake.h`).

- [ ] **Paso 1: escribir la prueba `test_serpiente`**

Ayudas: `seg(t, i, x, y)` dice si el segmento `i` de `t` está en (x, y) (con `serp_segmento`), y
`delante(t, x, y)` dice si `serp_delante` da (x, y). Casos, en este orden:
- `iniciar`: llena `s` de basura con `memset(&s, 0xAB, sizeof s)` y haz `serp_iniciar(&s, 5, 3, 0, 3)`
  → `n = 3`, `cab = 2`, `dir = 0`, `giro = 0` y `puntos = 0`, y los segmentos 0, 1 y 2 en (5,3),
  (4,3) y (3,3) (mirando al este, el cuerpo queda a la izquierda). Con `(26, 9, 2, 3)` → (26,9),
  (27,9) y (28,9). Con `(10, 5, 3, 4)` → `n = 4`, `cab = 3`, el segmento 0 en (10,5) y el 3 en
  (10,8). Con `(2, 8, 1, 2)` → (2,8) y (2,7).
- `delante`: `(5, 3, 0, 3)` → (6,3). `(0, 4, 2, 2)` → (-1,4): se sale por la izquierda.
  `(7, 0, 3, 2)` → (7,-1). `(31, 12, 1, 2)` → (31,13).
- `girar`: `serp_iniciar(&s, 5, 3, 0, 3)` y `serp_girar(&s, -1)` → solo se guarda: `dir = 0`,
  `giro = -1` y delante sigue en (6,3). `serp_aplicar_giro` → `dir = 3`, `giro = 0` y delante en
  (5,2). Otra vez `serp_aplicar_giro` → sigue `dir = 3` (se aplica una sola vez). `serp_girar(+1)`
  y aplicar → `dir = 0` (3 + 1 da la vuelta).
- `ultimo_giro`: `serp_girar(-1)`, `serp_girar(+1)` y aplicar → `dir = 1`. Después
  `serp_girar(+1)`, `serp_girar(0)` y aplicar → sigue `dir = 1` (el 0 borra el pendiente).
- `avanzar`: `serp_iniciar(&s, 5, 3, 0, 3)` y `serp_avanzar(&s, 6, 3, 0)` → `n = 3`,
  `puntos = 0` y los segmentos en (6,3), (5,3) y (4,3). Después `serp_avanzar(&s, 7, 3, 1)` →
  `n = 4`, `puntos = 1`, el segmento 0 en (7,3) y el 3 en (4,3) (la cola se ha quedado).
- `vuelta`: `serp_iniciar(&s, 10, 10, 0, 3)` y 600 avances sin comer, el `k` (1..600) a
  `((uint8_t)(10 + k), 10)` → `cab = 90` (porque (2 + 600) mod 512 = 90), `n = 3` y los segmentos
  en (98,10), (97,10) y (96,10).

- [ ] **Paso 2: escribir `serpiente.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.5.1. Pon dos tablas `DX[4] = {1, 0, -1, 0}` y
`DY[4] = {0, 1, 0, -1}`. En `serp_delante`, suma en `int16_t` para que el `-1` no se convierta en 255.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh serpiente`
Resultado esperado: `SERPIENTE: todas las pruebas OK`.

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Inc/serpiente.h Snake/Core/Src/serpiente.c sim/test_serpiente.c
git commit -m "Añade la serpiente como cola circular con su prueba"
git pull --rebase && git push
```

---

### Tarea 2: COMIDA

**Ficheros:**
- Crear: `Snake/Core/Inc/comida.h` (la cabecera del diseño, sección 4.5.2)
- Crear: `Snake/Core/Src/comida.c` y `sim/test_comida.c`

**Interfaces:**
- Consume: nada.
- Produce: `comida_buscar` y `SIN_COMIDA`, que usa `snake` (tarea 3). `SIN_COMIDA` también lo
  usan la pantalla de Iker y el juego de Erick (a través de `snake.h`).

- [ ] **Paso 1: escribir la prueba `test_comida`**

Usa este tablero de 3 × 2, con dos casillas ocupadas. Las libres son (0,0), (2,0), (0,1) y (1,1):

```c
const uint8_t t32[6] = { 0, 1, 0,
                         0, 0, 2 };
```
Ayuda: `en(occ, ancho, alto, rnd, x, y)` llama a `comida_buscar` y dice si da (x, y). Casos, en este orden:
- `orden`: `rnd = 0` → (0,0); `rnd = 1` → (2,0) (se salta (1,0), ocupada); `rnd = 2` → (0,1) (pasa a la fila 1); `rnd = 3` → (1,1).
- `modulo`: `rnd = 4` → (0,0), como `rnd = 0`, porque hay 4 libres; `rnd = 1000003` → (1,1); `rnd = 0xFFFFFFFF` → (1,1).
- `no_toca`: después de todo eso, `t32` sigue igual (compáralo con una copia usando `memcmp`).
- `lleno`: un tablero de 3 × 2 todo a 1 → `SIN_COMIDA` en `x` y en `y`.
- `ancho`: un tablero de 2 × 3 (ancho 2, alto 3) todo libre → `rnd = 3` da (1,1) y `rnd = 4` da (0,2).
- `una_casilla`: un tablero de 1 × 1 libre y `rnd = 12345` → (0,0).

- [ ] **Paso 2: escribir `comida.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.5.2. Primero cuenta las libres y, si hay, recorre
otra vez hasta la libre número `rnd % L`. La casilla número `i` del recorrido es
(`i % ancho`, `i / ancho`). Haz las cuentas en `uint32_t`.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh comida`
Resultado esperado: `COMIDA: todas las pruebas OK`.

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Inc/comida.h Snake/Core/Src/comida.c sim/test_comida.c
git commit -m "Añade la búsqueda de casilla para la comida con su prueba"
git pull --rebase && git push
```

---

### Tarea 3: SNAKE: movimiento, paredes y comida

**Ficheros:**
- Crear: `Snake/Core/Inc/snake.h` (la cabecera del diseño, sección 4.5.3)
- Crear: `Snake/Core/Src/snake.c` y `sim/test_snake.c`

**Interfaces:**
- Consume: `serp_*` (tarea 1) y `comida_buscar` (tarea 2).
- Produce: `snake.h` entero, que usan Iker (`pantalla`) y Erick (`fsm` y `juego`).

Ayudas para la prueba, al principio de `sim/test_snake.c`:

```c
static snake_t g;

/* 1 si el segmento i del jugador j esta en (x, y) */
static int seg_en(uint8_t j, uint16_t i, int x, int y)
{
  uint8_t a, b;
  serp_segmento(&g.s[j], i, &a, &b);
  return a == x && b == y;
}
#define cab_en(j, x, y) seg_en(j, 0, x, y)

/* casillas ocupadas en occ */
static int ocupadas(const snake_t *t)
{
  int x, y, n = 0;
  for (y = 0; y < TAB_ALTO; y++)
    for (x = 0; x < TAB_ANCHO; x++)
      n += t->occ[y][x] != 0;
  return n;
}
```

- [ ] **Paso 1: escribir la prueba `test_snake`**

Casos, en este orden:
- `reiniciar`: llena `g` de basura con `memset(&g, 0xAB, sizeof g)` y llama a `snake_reiniciar`.
  J1: `n = 3`, `dir = 0`, cabeza en (5,3) y cola (segmento 2) en (3,3). J2: `n = 3`, `dir = 2`,
  cabeza en (26,9) y cola en (28,9). Hay exactamente 6 casillas ocupadas en `occ`, `occ[3][4] = 1`
  y `occ[9][27] = 2`. Sin comida (`comida_x = SIN_COMIDA`), `puntos = 0` y `giro = 0`.
- `avanzar`: un `snake_paso(&g, 0)` → `RES_SIGUE`. Cabeza de J1 en (6,3) y de J2 en (25,9);
  `occ[3][3] = 0`, `occ[3][6] = 1` y `occ[9][28] = 0`. Las dos siguen con `n = 3` y 6 casillas ocupadas.
- `girar`: reinicia. `snake_girar(&g, 0, -1)` y un paso → J1 con `dir = 3`, cabeza en (5,2).
  `snake_girar(&g, 0, +1)` y un paso → `dir = 0`, cabeza en (6,2). Otro paso sin girar →
  sigue con `dir = 0`, cabeza en (7,2): el giro se aplica una sola vez.
- `ultimo_giro`: reinicia. `snake_girar(&g, 0, -1)` y después `snake_girar(&g, 0, +1)`, y un paso → `dir = 1`, cabeza en (5,4).
- `pared`: reinicia, J1 gira a la izquierda (hacia el norte) y da 3 pasos → `RES_SIGUE` los
  tres. El cuarto → `RES_GANA_J2`. J1 no se ha movido (cabeza en (5,0), `n = 3`) y J2 sí
  (cabeza en (22,9)).
- `empate_paredes`: reinicia, J1 gira a la izquierda (norte) y J2 a la izquierda (sur).
  3 pasos → `RES_SIGUE` y J2 con la cabeza en (26,12). El cuarto → `RES_EMPATE`.
- `cola_circular`: reinicia y da 640 pasos. Antes de cada paso `k` (0..639) con `k % 4 == 3`,
  gira las dos a la derecha. Así cada una da vueltas a un cuadrado sin tocar nada. Todos los
  pasos dan `RES_SIGUE`. Al final: J1 con la cabeza en (5,3) y `dir = 0`, J2 con la cabeza en
  (26,9) y `dir = 2`, 6 casillas ocupadas, y `occ[3][5]`, `occ[3][4]` y `occ[4][4]` a 1.
- `poner_comida`: después de `snake_reiniciar` hay 410 casillas libres. `rnd = 0` → (0,0);
  `rnd = 99` → (6,3), porque en la fila 3 se salta a J1; `rnd = 409` → (31,12); `rnd = 410` → (0,0).
- `lleno`: `memset(g.occ, 1, sizeof g.occ)` y `snake_poner_comida(&g, 5)` → `comida_x` y `comida_y` valen `SIN_COMIDA`.
- `comer`: reinicia y pon la comida a mano en (6,3). Un paso con `rnd = 0` → `RES_SIGUE`, J1
  con `n = 4`, `puntos = 1`, cabeza en (6,3) y la cola sigue en (3,3) (`occ[3][3] = 1`). La
  comida nueva está en (0,0), y J2 sigue con `n = 3` y `puntos = 0`.
- `crecer_y_seguir`: otro paso → J1 sigue con `n = 4` y `puntos = 1`, `occ[3][3] = 0` y `occ[3][4] = 1`.
- `comida_libre`: para 50 valores de `rnd` distintos (`k * 7919`, con `k` de 0 a 49): reinicia,
  pon la comida en (6,3) y da un paso con ese `rnd` → la comida nueva existe y está en una casilla libre.

- [ ] **Paso 2: escribir `snake.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.5.3. En esta tarea, `snake_paso` hace los puntos
1, 4, 5 y 6 (giro, pared, comida, avanzar y resultado) sin mirar cuerpos: eso es la tarea 4.
Para poner la cola en `occ` y quitarla, usa `serp_segmento` con `i = n - 1`.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: `SNAKE: todas las pruebas OK`. El script compila también `serpiente.c` y `comida.c`.

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Inc/snake.h Snake/Core/Src/snake.c sim/test_snake.c
git commit -m "Añade el paso del juego con movimiento, paredes y comida"
git pull --rebase && git push
```

---

### Tarea 4: SNAKE: choques entre cuerpos

**Ficheros:**
- Modificar: `Snake/Core/Src/snake.c` y `sim/test_snake.c`

**Interfaces:**
- Consume y produce lo mismo que la tarea 3. La cabecera no cambia.

- [ ] **Paso 1: añadir casos a `test_snake`**

Para colocar serpientes dobladas a mano, añade estas dos ayudas:

```c
/* tablero vacio y sin comida */
static void vaciar(snake_t *t)
{
  memset(t, 0, sizeof(*t));
  t->comida_x = t->comida_y = SIN_COMIDA;
}

/* pone la serpiente jug con los segmentos seg[i] = {x, y}, la cabeza primero */
static void colocar(snake_t *t, uint8_t jug, const uint8_t seg[][2], uint8_t n, uint8_t dir)
{
  serp_t *s = &t->s[jug];
  uint8_t i;
  s->n = n; s->dir = dir; s->giro = 0; s->puntos = 0;
  s->cab = 100;                                    /* cualquiera: no deberia importar */
  for (i = 0; i < n; i++)
  {
    uint16_t k = (uint16_t)((s->cab - i) & (LMAX - 1));
    s->x[k] = seg[i][0];
    s->y[k] = seg[i][1];
    t->occ[seg[i][1]][seg[i][0]] = (uint8_t)(jug + 1);
  }
}
```

Los segmentos se escriben con la cabeza primero. Casos, en este orden:
- `muerde_su_cuerpo`: J1 = (5,5) (6,5) (6,6) (5,6) (4,6) con `dir = 2`; J2 = (20,2) (21,2) (22,2)
  con `dir = 2`. J1 gira a la izquierda (al sur, hacia (5,6), que no es su cola) → `RES_GANA_J2`,
  J1 sigue en (5,5) con `n = 5` y J2 avanza a (19,2).
- `su_cola`: J1 = (5,5) (6,5) (6,6) (5,6) con `dir = 2`, y la misma J2. J1 gira a la izquierda,
  hacia (5,6), que es **su cola** → `RES_SIGUE`, cabeza en (5,6), `n = 4`, `occ[6][6] = 1` y `occ[5][5] = 1`.
- `choca_con_la_otra`: J1 = (10,5) (9,5) (8,5) con `dir = 0`; J2 = (11,4) (11,5) (11,6) con
  `dir = 3`. J1 va a (11,5), el cuerpo de J2 → `RES_GANA_J2`, J1 sigue en (10,5) y J2 avanza a (11,3).
- `cola_de_la_otra`: J1 igual; J2 = (11,3) (11,4) (11,5) con `dir = 3`. J1 va a (11,5), la cola
  de J2, que se va → `RES_SIGUE`, `occ[5][11] = 1`, `occ[5][8] = 0` y `occ[2][11] = 2`.
- `cola_de_la_otra_que_come`: lo mismo, pero con la comida en (11,2). J2 come, su cola no se va
  y J1 choca con ella → `RES_GANA_J2`, J2 con `n = 4` y `puntos = 1`, y `occ[5][11] = 2`.
- `cola_de_la_otra_que_choca`: J1 = (10,2) (9,2) (8,2) con `dir = 0`; J2 = (11,0) (11,1) (11,2)
  con `dir = 3`. J2 choca con la pared, así que su cola no se va, y J1, que entra en ella, también
  choca → `RES_EMPATE`, con J1 en (10,2) y J2 en (11,0).
- `cabeza_con_cabeza`: J1 = (10,5) (9,5) (8,5) con `dir = 0`; J2 = (12,5) (13,5) (14,5) con
  `dir = 2`. Las dos van a (11,5) → `RES_EMPATE`, nadie se mueve y `occ[5][11] = 0`.
- `cruce_de_cabezas`: J1 igual; J2 = (11,5) (12,5) (13,5) con `dir = 2`. Cada una va a la cabeza de la otra → `RES_EMPATE`.
- `cabezas_en_cola_libre`: J1 = (5,5) (6,5) (6,6) (5,6) con `dir = 2`, girando a la izquierda;
  J2 = (4,6) (3,6) (2,6) con `dir = 0`. Las dos van a (5,6), la cola de J1, que se va →
  `RES_EMPATE` (cabeza con cabeza).

- [ ] **Paso 2: añadir los choques a `snake_paso`**

Son los puntos 2 y 3 de la sección 4.5.3. Guarda en tres arrays `pared[2]`, `come[2]` y
`muerta[2]` qué le pasa a cada una. Para saber si la casilla es la cola de la serpiente `q` que
la ocupa, compárala con su segmento `n-1` (`serp_segmento`). Esa cola solo se va si `q` no come
ni choca con la pared.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: `SNAKE: todas las pruebas OK` (también los casos de la tarea 3).

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Src/snake.c sim/test_snake.c
git commit -m "Añade los choques entre serpientes"
git pull --rebase && git push
```

---

### Tarea 5: partida aleatoria

Una prueba larga que juega sola y comprueba en cada paso que el tablero sigue bien.

**Ficheros:**
- Modificar: `sim/test_snake.c` (y `snake.c` solo si la prueba encuentra un fallo)

- [ ] **Paso 1: añadir una función `invariantes(const snake_t *t)` a la prueba**

Reconstruye una matriz `occ` a partir de los segmentos de las dos serpientes (con
`serp_segmento`) y comprueba que:
- ninguna casilla tiene dos segmentos y todos están dentro del tablero;
- la matriz reconstruida es igual que `t->occ` (con `memcmp`);
- si hay comida, está en una casilla libre;
- las dos serpientes tienen `n >= 3`.

- [ ] **Paso 2: añadir el caso `partida_aleatoria`**

`srand(1)`, `snake_reiniciar` y `snake_poner_comida(&g, rand())`. Después, 20 000 pasos. Antes
de cada paso, cada jugador gira con probabilidad 1/8 a la izquierda, 1/8 a la derecha y 6/8
nada (`rand() % 8`). El `rnd` de cada paso es `rand()`.
- Si el paso da `RES_SIGUE`, llama a `invariantes` y suma a un contador las comidas de ese paso
  (lo que han subido los `puntos` de las dos).
- Si no, cuenta una ronda más y empieza otra (`snake_reiniciar` + `snake_poner_comida(&g, rand())`).

Al final, comprueba que se ha comido al menos una vez en total; si no, la prueba no estaría
probando el crecimiento. Escribe cuántas rondas y comidas ha habido. En un Mac, con `srand(1)`,
salen 1638 rondas y 94 comidas. En otro sistema `rand()` da otros números, pero también deberían
salir del orden de mil rondas y alguna comida.

- [ ] **Paso 3: ejecutarla**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: el número de rondas y de comidas, y `SNAKE: todas las pruebas OK`. Si
falla, busca el fallo en `snake.c`, arréglalo y apúntalo en `docs/problemas.md`.

- [ ] **Paso 4: commit**

```bash
git add sim/test_snake.c
git commit -m "Añade una partida aleatoria a la prueba del snake"
git pull --rebase && git push
```

---

### Tarea 6: tu parte de la memoria

- [ ] Escribe un apartado por módulo (SERPIENTE, COMIDA y SNAKE): qué hace, su cabecera, cómo
  funciona por dentro y cómo se ha probado, con la salida de `bash sim/run.sh serpiente`,
  `bash sim/run.sh comida` y `bash sim/run.sh snake`. Incluye:
  - un dibujo de la cola circular;
  - las reglas de un paso (sección 4.5.3), con un ejemplo de cada choque;
  - por qué la lógica va en tres módulos y por qué la comida recibe el tamaño del tablero
    (se prueba con tableros pequeños);
  - la partida aleatoria.

  Pásaselo a Erick, que junta la memoria en Overleaf.

### Después: ampliación (cuando la base funcione en la placa)

**Tablero sin paredes:** un modo en el que la serpiente que sale por un borde entra por el
contrario. La concretamos entre los tres cuando el juego funcione, porque añade una función al contrato.
