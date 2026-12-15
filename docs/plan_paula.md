# Plan de Paula · lógica del Snake

> **Cómo usar este plan:** es el plan de **Paula Verdejo Rodríguez**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Paula. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Erick ni de Iker.

**Objetivo:** toda la lógica del juego: las dos serpientes como colas circulares, los giros,
los choques (pared, cuerpos, cabeza con cabeza) y la comida.

**Arquitectura:** un solo módulo sin HAL, `snake.c`, que crece en cada tarea: primero el
movimiento y las paredes, después los choques entre cuerpos y al final la comida. Cada tarea
añade casos a la misma prueba, `sim/test_snake.c`. El resto del juego solo usa las cuatro
funciones de `snake.h`.

**Herramientas:** C99, `cc` (`bash sim/run.sh snake`) y git. No hace falta la placa.

**Diseño:** `docs/diseno.md`, secciones 2, 4.5 y 5. La cabecera de ahí se copia **tal cual**.

## Cómo empezar (una sola vez)

```bash
git clone https://github.com/vaulthunter44/sed-snake-stm32.git
cd sed-snake-stm32
git config user.name "Paula Verdejo Rodríguez"
git config user.email "<el correo de tu cuenta de GitHub>"
cc --version            # si no hay compilador, en Mac: xcode-select --install
```
Después lee `docs/normas.md` y empieza por la tarea 1. Tus ficheros van en
`Snake/Core/Src/snake.c`, `Snake/Core/Inc/snake.h` y `sim/test_snake.c`. Si las carpetas
`Snake/Core/...` todavía no existen (las crea Erick con el proyecto base), créalas tú.

## Restricciones globales

- Sin HAL: `snake.c` y `snake.h` solo incluyen `<stdint.h>` y `<string.h>`.
- Coordenadas `x` 0..31 (0 = izquierda) e `y` 0..12 (0 = arriba). Direcciones 0 = este, 1 = sur,
  2 = oeste y 3 = norte. Giro `-1` = izquierda (`dir - 1`), `+1` = derecha, módulo 4.
- El segmento `i` (0 = cabeza) está en `(cab - i) & (LMAX - 1)`. Nunca se copian segmentos al avanzar.
- `occ` tiene que coincidir **siempre** con los segmentos de las dos serpientes.
- Una serpiente que choca no se mueve. La otra, si no choca, sí avanza.
- Comentarios sin tildes, `cc -std=c99 -Wall -Wextra -Werror` sin avisos y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **La cola circular da la vuelta:** después de más de `LMAX` pasos, el índice `cab` vuelve a empezar y todo sigue bien (tarea 1).
2. **Varios giros antes de un paso:** vale el último, y cada giro se aplica una sola vez (tarea 1).
3. **Entrar en una cola que se va:** no es choque, salvo que esa serpiente coma o choque con la pared en ese paso (tareas 2 y 3).
4. **Cabeza con cabeza y cruce de cabezas:** empate en los dos casos (tarea 2).
5. **Tablero lleno:** no hay sitio para la comida, y `snake_poner_comida` no se queda en un bucle infinito (tarea 3).

## Ayudas para las pruebas

En las tareas 2 y 3 hace falta colocar serpientes a mano. Copia estas funciones al principio
de `sim/test_snake.c`. Usan solo lo que dice el contrato:

```c
static snake_t g;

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

/* 1 si la cabeza del jugador j esta en (x, y) */
static int cab_en(uint8_t j, int x, int y)
{
  uint16_t k = g.s[j].cab;
  return g.s[j].x[k] == x && g.s[j].y[k] == y;
}
```

---

### Tarea 1: movimiento, giros y paredes

**Ficheros:**
- Crear: `Snake/Core/Inc/snake.h` (la cabecera completa del diseño, sección 4.5)
- Crear: `Snake/Core/Src/snake.c`
- Crear: `sim/test_snake.c`

**Interfaces:**
- Consume: nada.
- Produce: `snake.h` entero, que usan Iker (`pantalla`) y Erick (`fsm` y `juego`). Súbelo en
  esta tarea aunque `snake_poner_comida` todavía no haga nada.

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

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: error, porque todavía no existe `snake.c`.

- [ ] **Paso 3: escribir `snake.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.5. Pon dos tablas `DX[4] = {1, 0, -1, 0}` y
`DY[4] = {0, 1, 0, -1}`. En esta tarea, `snake_paso` hace los puntos 1, 4 y 6 de la sección 4.5
(giro, pared, avanzar y resultado) sin mirar cuerpos ni comida. Deja `snake_poner_comida`
vacía, con `(void)g; (void)rnd;`, hasta la tarea 3. Con `rnd` en `snake_paso`, igual.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: `SNAKE: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Inc/snake.h Snake/Core/Src/snake.c sim/test_snake.c
git commit -m "Añade el movimiento de las serpientes con su prueba"
git pull --rebase && git push
```

---

### Tarea 2: choques entre cuerpos

**Ficheros:**
- Modificar: `Snake/Core/Src/snake.c` y `sim/test_snake.c`

**Interfaces:**
- Consume y produce lo mismo que la tarea 1. La cabecera no cambia.

- [ ] **Paso 1: añadir casos a `test_snake`** (con `vaciar` y `colocar` de las ayudas)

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
- `cola_de_la_otra_que_choca`: J1 = (10,2) (9,2) (8,2) con `dir = 0`; J2 = (11,0) (11,1) (11,2)
  con `dir = 3`. J2 choca con la pared, así que su cola no se va, y J1, que entra en ella, también
  choca → `RES_EMPATE`, con J1 en (10,2) y J2 en (11,0).
- `cabeza_con_cabeza`: J1 = (10,5) (9,5) (8,5) con `dir = 0`; J2 = (12,5) (13,5) (14,5) con
  `dir = 2`. Las dos van a (11,5) → `RES_EMPATE`, nadie se mueve y `occ[5][11] = 0`.
- `cruce_de_cabezas`: J1 igual; J2 = (11,5) (12,5) (13,5) con `dir = 2`. Cada una va a la cabeza de la otra → `RES_EMPATE`.
- `cabezas_en_cola_libre`: J1 = (5,5) (6,5) (6,6) (5,6) con `dir = 2`, girando a la izquierda;
  J2 = (4,6) (3,6) (2,6) con `dir = 0`. Las dos van a (5,6), la cola de J1, que se va →
  `RES_EMPATE` (cabeza con cabeza).

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: fallan casos nuevos (por ejemplo, `muerde_su_cuerpo`), porque `snake_paso` todavía no mira los cuerpos.

- [ ] **Paso 3: añadir los choques a `snake_paso`**

Son los puntos 2 y 3 de la sección 4.5. Guarda en dos arrays `pared[2]` y `muerta[2]` quién ha
chocado y con qué. Para saber si la casilla es la cola de la otra serpiente `q`, compara con su
segmento `n-1`. Recuerda que esa cola solo se va si `q` no come ni choca con la pared (en esta
tarea nadie come todavía).

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: `SNAKE: todas las pruebas OK` (también los casos de la tarea 1).

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Src/snake.c sim/test_snake.c
git commit -m "Añade los choques entre serpientes"
git pull --rebase && git push
```

---

### Tarea 3: comida

**Ficheros:**
- Modificar: `Snake/Core/Src/snake.c` y `sim/test_snake.c`

**Interfaces:**
- Produce: `snake_poner_comida`, que usa Erick en `juego.c` al empezar cada ronda.

- [ ] **Paso 1: añadir casos a `test_snake`**

Casos, en este orden:
- `poner_comida`: después de `snake_reiniciar` hay 410 casillas libres. `rnd = 0` → (0,0);
  `rnd = 99` → (6,3), porque en la fila 3 se salta a J1; `rnd = 409` → (31,12); `rnd = 410` → (0,0).
- `lleno`: `memset(g.occ, 1, sizeof g.occ)` y `snake_poner_comida(&g, 5)` → `comida_x` y `comida_y` valen `SIN_COMIDA`.
- `comer`: reinicia y pon la comida a mano en (6,3). Un paso con `rnd = 0` → `RES_SIGUE`, J1
  con `n = 4`, `puntos = 1`, cabeza en (6,3) y la cola sigue en (3,3) (`occ[3][3] = 1`). La
  comida nueva está en (0,0), y J2 sigue con `n = 3` y `puntos = 0`.
- `crecer_y_seguir`: otro paso → J1 sigue con `n = 4` y `puntos = 1`, `occ[3][3] = 0` y `occ[3][4] = 1`.
- `cola_de_la_otra_que_come`: como `cola_de_la_otra` de la tarea 2, pero con la comida en
  (11,2). J2 come, su cola no se va y J1 choca con ella → `RES_GANA_J2`, J2 con `n = 4` y
  `puntos = 1`, y `occ[5][11] = 2`.
- `comida_libre`: para 50 valores de `rnd` distintos (por ejemplo, `k * 7919`): reinicia, pon la
  comida en (6,3) y da un paso con ese `rnd` → la comida nueva existe y está en una casilla libre.

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: fallan casos nuevos (por ejemplo, `poner_comida`).

- [ ] **Paso 3: escribir `snake_poner_comida` y añadir la comida a `snake_paso`**

`snake_poner_comida` cuenta las casillas libres y después recorre el tablero hasta la libre
número `rnd % L` (sección 4.5). En `snake_paso`: una serpiente come si su cabeza nueva es la
comida, y entonces no se quita su cola, suma un punto y, al final del paso, se pone otra comida
con `rnd`. Repasa la regla de la cola que se libera: ahora una serpiente que come tampoco la libera.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh snake`
Resultado esperado: `SNAKE: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Src/snake.c sim/test_snake.c
git commit -m "Añade la comida y el crecimiento de las serpientes"
git pull --rebase && git push
```

---

### Tarea 4: partida aleatoria

Una prueba larga que juega sola y comprueba en cada paso que el tablero sigue bien.

**Ficheros:**
- Modificar: `sim/test_snake.c` (y `snake.c` solo si la prueba encuentra un fallo)

- [ ] **Paso 1: añadir una función `invariantes(const snake_t *t)` a la prueba**

Reconstruye una matriz `occ` a partir de los segmentos de las dos serpientes (con la fórmula de
la cola circular) y comprueba que:
- ninguna casilla tiene dos segmentos;
- la matriz reconstruida es igual que `t->occ` (con `memcmp`);
- si hay comida, está en una casilla libre;
- las dos serpientes tienen `n >= 3`.

- [ ] **Paso 2: añadir el caso `partida_aleatoria`**

`srand(1)`, `snake_reiniciar` y `snake_poner_comida(&g, rand())`. Después, 20 000 pasos. Antes
de cada paso, cada jugador gira con probabilidad 1/8 a la izquierda, 1/8 a la derecha y 6/8
nada (`rand() % 8`). El `rnd` de cada paso es `rand()`.
- Si el paso da `RES_SIGUE`, llama a `invariantes`.
- Si no, cuenta una ronda más y empieza otra (`snake_reiniciar` + `snake_poner_comida(&g, rand())`).

Al final, comprueba que se ha comido al menos una vez en total; si no, la prueba no estaría
probando el crecimiento. Escribe cuántas rondas y comidas ha habido. Con `srand(1)` salen más de mil rondas.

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

### Tarea 5: tu parte de la memoria

- [ ] Escribe un apartado sobre la lógica del Snake: qué hace, la estructura `snake_t` (con un
  dibujo de la cola circular), cómo se decide un paso (las reglas de la sección 4.5, con un
  ejemplo de cada choque) y cómo se ha probado (los casos de la prueba y la partida aleatoria,
  con la salida de `bash sim/run.sh snake`). Pásaselo a Erick, que junta la memoria en Overleaf.

### Después: ampliación (cuando la base funcione en la placa)

**Tablero sin paredes:** un modo en el que la serpiente que sale por un borde entra por el
contrario. La concretamos entre los tres cuando el juego funcione, porque añade una función al contrato.
