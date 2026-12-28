# Diseño · Snake de 2 jugadores (SED 2026-27, Grupo 05)

Trabajo de microcontroladores para la placa **STM32F407G-DISC1** (STM32CubeIDE, HAL y C).
Integrantes: Erick Mollinedo Lara, Paula Verdejo Rodríguez e Iker Muñoz Arriero.

Este documento es **el contrato entre los tres**. Cada uno programa sus ficheros con
estas cabeceras (`.h`) exactas, y así las piezas encajan en el bucle del juego sin tocar
nada. Si alguien necesita cambiar una función, un tipo o una constante del contrato, lo
habla antes con el grupo y lo cambia primero aquí.

El plan de cada uno está en `docs/plan_erick.md`, `docs/plan_iker.md` y `docs/plan_paula.md`.

---

## 1. Qué hace el juego

- Se juega en una **pantalla TFT a color de 4"** (480 × 320 píxeles en horizontal,
  controlador ILI9488, por SPI). Arriba va el **marcador**, en el centro el **tablero**, de
  32 × 13 casillas de 15 × 15 píxeles, y abajo una zona para los **carteles**.
- Hay dos serpientes que avanzan **a la vez**, un paso en cada periodo del juego (200 ms).
  J1 empieza a la izquierda mirando a la derecha, y J2 a la derecha mirando a la izquierda.
- Cada jugador tiene **dos botones**: girar a la izquierda y girar a la derecha, respecto a la
  dirección en la que avanza su serpiente. El J1 también puede girar **inclinando la placa** a
  la izquierda o a la derecha (acelerómetro LIS3DSH de la placa).
- Hay una **comida** en una casilla libre. Quien se la come crece un segmento y suma un punto,
  y aparece otra comida en una casilla libre al azar. La comida parpadea para distinguirla.
- Pierde la ronda quien choca con la **pared**, con **su cuerpo** o con el de **la otra
  serpiente**. Si chocan los dos en el mismo paso (también cabeza contra cabeza), es **empate**.
- Gana la **partida** el primero que gana **2 rondas**. Los **LEDs** de la placa son el marcador
  de rondas: verde y naranja para J1, rojo y azul para J2.
- El **botón azul** (B1) empieza cada ronda. El botón negro (RESET) reinicia todo.

```
 y = 0..37     J1 03            1-0            J2 01    <- marcador (Font_16x26)
 y = 38..39   ═══════════════════════════════════════   <- línea blanca (pared de arriba)
 y = 42..236   ■■□                    ■                 <- tablero: 32 x 13 casillas
                              ■■■□                         de 15 x 15 píxeles
 y = 239..240 ═══════════════════════════════════════   <- línea blanca (pared de abajo)
 y = 244..319            PULSA EL AZUL                  <- carteles (Font_16x26)
```

Cada casilla ocupada es un cuadrado de 13 × 13 píxeles de su color (queda un píxel libre
alrededor para que se distingan): **J1 verde**, **J2 cian**, las **cabezas blancas** y la
**comida roja**.

## 2. Convenciones comunes (todos los ficheros)

- **Placa:** STM32F407G-DISC1, a **168 MHz** con el cristal HSE de 8 MHz. Los temporizadores
  TIM2 y TIM3 cuentan a 84 MHz.
- **Ficheros:** cada módulo es `Snake/Core/Src/<modulo>.c` + `Snake/Core/Inc/<modulo>.h`.
  Las cabeceras de la sección 4 se copian **tal cual**, dentro de una guarda de inclusión
  (`#ifndef SNAKE_H` / `#define SNAKE_H` al principio y `#endif` al final), que en la sección 4
  no se escribe para que se lea mejor. Hace falta porque `pantalla.h` incluye `snake.h`, y
  `juego.c` incluye las dos.
- **Módulos sin HAL:** `serpiente`, `comida`, `snake`, `pantalla`, `inclinacion`, `antirrebote` y `fsm` **no incluyen
  `main.h` ni nada de la HAL**. Así se prueban en el ordenador con `bash sim/run.sh <modulo>`
  (sección 5). La `pantalla` solo llama a las funciones `ILI9488_*` de la sección 4.6.
- **Módulos con HAL:** `entradas`, `acel` y `juego`. Se prueban en la placa.
  La librería de la pantalla (`ili9488`) también usa la HAL, pero se prueba en el ordenador con
  una HAL falsa (sección 5).
- **Coordenadas del tablero:** `x` de 0 a 31 (0 = izquierda) e `y` de 0 a 12 (0 = arriba).
- **Direcciones:** `0` = este (x+1), `1` = sur (y+1), `2` = oeste (x-1) y `3` = norte (y-1).
  **Giro:** `-1` = izquierda (`dir - 1`), `+1` = derecha (`dir + 1`), siempre módulo 4.
- **Jugadores:** el índice `0` es J1 y el `1` es J2.
- **Interrupciones:** las variables que comparte una interrupción con el bucle principal son
  `volatile`, y se leen y borran entre `__disable_irq()` y `__enable_irq()`, como en la P4.
  En una interrupción no se usa `HAL_Delay`.
- **Reutilizar en vez de repetir:** el antirrebote, el detector de inclinación y la serpiente
  son estructuras con parámetros (`antirrebote_t`, `inclinacion_t` y `serp_t`), y se crea una
  por botón, por eje o por jugador. `comida_buscar` recibe el tamaño del tablero como parámetro.
  El tamaño del tablero sale de `TAB_ANCHO` y `TAB_ALTO`, y no se escribe a mano en ningún otro sitio.
- **Código:** C99, comentarios en castellano y **sin tildes** dentro de los `.c` y los `.h`,
  como en las prácticas. La compilación no puede dar ningún aviso.

## 3. Bloques y conexiones

```
 PE7..PE10 (EXTI) ─┐
 PA0 azul (EXTI) ──┴─► ENTRADAS ──giros, inicio──┐
                         └ usa ANTIRREBOTE        │
                                                  ▼
 LIS3DSH ─SPI1─► ACEL ─valor─► INCLINACION ──► JUEGO (bucle principal) ◄── TIM3 (IT): periodo
                                                │  ▲      │                   TIM2 (1 us): semilla
                                       giros,   │  │res_t │ estado, victorias
                                       paso     ▼  │      ▼
                     SERPIENTE x2, COMIDA ◄── SNAKE      FSM ──► LEDs PD12..PD15
                                                │         │
                                                ▼         ▼
                                              PANTALLA ─SPI2─► TFT ILI9488
```

| Dato | Sale de | Entra en |
|---|---|---|
| giro pendiente de cada jugador (`-1`, `0`, `+1`) | ENTRADAS (`entradas_coger_giro`) | JUEGO → `snake_girar` |
| pulsación del botón azul | ENTRADAS (`entradas_coger_inicio`) | JUEGO → `fsm_inicio` |
| aceleración lateral | ACEL (`acel_leer`) | INCLINACION (`inclinacion_evento`) |
| giro del J1 por inclinación | INCLINACION | JUEGO → `snake_girar(g, 0, ...)` |
| resultado de cada paso (`res_t`) | SNAKE (`snake_paso`) | JUEGO → `fsm_resultado` |
| tablero, serpientes, comida y puntos (`snake_t`) | SNAKE | PANTALLA (`pantalla_dibujar`) |
| estado y victorias (`fsm_t`) | FSM | JUEGO → `pantalla_info_t` y LEDs |
| número aleatorio | `rand()` (semilla: TIM2 al pulsar el azul) | `snake_paso`, `snake_poner_comida` |

## 4. Módulos (el contrato)

### 4.0 Proyecto base (Erick) · `Snake/`

Proyecto de STM32CubeIDE creado desde el **Board Selector** con la `STM32F407G-DISC1`. Las
funciones de inicialización las genera CubeIDE, con un par `.c/.h` por periférico (`gpio.c`,
`spi.c` y `tim.c`). Cada pin lleva su **etiqueta** (*User Label*), y CubeIDE genera
en `main.h` las constantes `<ETIQUETA>_Pin` y `<ETIQUETA>_GPIO_Port`, que usan los demás.

| Uso | Pin | Configuración | Etiqueta |
|---|---|---|---|
| J1 girar izquierda | PE7 | EXTI, flanco de **bajada**, pull-up | `BTN_J1_IZQ` |
| J1 girar derecha | PE8 | EXTI, flanco de bajada, pull-up | `BTN_J1_DER` |
| J2 girar izquierda | PE9 | EXTI, flanco de bajada, pull-up | `BTN_J2_IZQ` |
| J2 girar derecha | PE10 | EXTI, flanco de bajada, pull-up | `BTN_J2_DER` |
| Botón azul B1 | PA0 | EXTI, flanco de **subida**, sin pull (la placa ya lo tiene) | `BTN_INICIO` |
| LED verde (LD4) | PD12 | salida | `LED_VERDE` |
| LED naranja (LD3) | PD13 | salida | `LED_NARANJA` |
| LED rojo (LD5) | PD14 | salida | `LED_ROJO` |
| LED azul (LD6) | PD15 | salida | `LED_AZUL` |
| CS del acelerómetro | PE3 | salida, nivel inicial **alto** | `ACEL_CS` |
| SPI1 (acelerómetro) | PA5 SCK, PA6 MISO, PA7 MOSI | maestro full-duplex, 8 bits, preescalado 16 (5,25 MHz), CPOL bajo, CPHA 1.er flanco, NSS por software | — |
| SPI2 (pantalla) | PB13 SCK, PB15 MOSI | *Transmit Only Master*, 8 bits, preescalado 4 (10,5 MHz), CPOL bajo, CPHA 1.er flanco, NSS por software | — |
| CS de la pantalla | PD8 | salida, nivel inicial **alto** | `TFT_CS` |
| DC de la pantalla | PD9 | salida | `TFT_DC` |
| RESET de la pantalla | PD10 | salida, nivel inicial **alto** | `TFT_RST` |
| TIM2 (cronómetro) | — | reloj interno, preescalado 84-1 (1 µs), periodo 0xFFFFFFFF, sin interrupción | — |
| TIM3 (periodo del juego) | — | reloj interno, preescalado 8400-1 (0,1 ms), periodo 9999, **interrupción activada** | — |

- NVIC: se activan *EXTI line0*, *EXTI line[9:5]*, *EXTI line[15:10]* y *TIM3 global interrupt*.
- Los cuatro pulsadores externos van entre su pin y GND.
- La pantalla: VCC a 5V, GND, CS a PD8, RESET a PD10, DC/RS a PD9, SDI (MOSI) a PB15, SCK a
  PB13 y LED (luz de fondo) a 3V. SDO y los pines `T_*` (táctil) no se conectan.
- En `Core/Inc/stm32f4xx_hal_conf.h`, `HSE_VALUE` tiene que valer `8000000` (en la P4 salía 25 MHz
  y todos los tiempos iban mal).
- Nombres que el proyecto base **no** puede usar, porque son de los módulos:
  `serpiente`, `comida`, `snake`, `pantalla`, `ili9488`, `fonts`, `inclinacion`, `acel`, `antirrebote`, `entradas`, `fsm` y `juego`.

### 4.1 ANTIRREBOTE (Erick) · `antirrebote.c/h` · sin HAL

```c
typedef struct {
  uint32_t t_min;     /* ms minimos entre dos pulsaciones aceptadas */
  uint32_t t_ult;     /* instante (ms) de la ultima pulsacion aceptada */
  uint8_t  primera;   /* 1 hasta que se acepta la primera pulsacion */
} antirrebote_t;

void    antirrebote_init(antirrebote_t *a, uint32_t t_min_ms);
uint8_t antirrebote_aceptar(antirrebote_t *a, uint32_t ahora_ms);  /* 1 = pulsacion buena */
```
- La primera llamada después de `antirrebote_init` siempre se acepta.
- Después, una llamada se acepta si `ahora_ms - t_ult >= t_min`, con la resta en `uint32_t`,
  así que funciona igual cuando `HAL_GetTick()` da la vuelta. Al aceptar, `t_ult = ahora_ms`.
- Una llamada rechazada no cambia nada (es el antirrebote de la P4).

### 4.2 ENTRADAS (Erick) · `entradas.c/h` · con HAL

```c
void    entradas_init(void);               /* antirrebotes a cero y nada pendiente */
int8_t  entradas_coger_giro(uint8_t jug);  /* -1, 0 o +1; lo deja a 0 */
uint8_t entradas_coger_inicio(void);       /* 1 si se ha pulsado el azul; lo deja a 0 */
void    entradas_borrar(void);             /* descarta todo lo pendiente */
```
- `entradas.c` define `HAL_GPIO_EXTI_Callback`. Cada botón tiene su `antirrebote_t`: 40 ms los
  de giro y 150 ms el azul. El azul, además, solo cuenta si `BTN_INICIO` se lee a nivel alto.
- Si llegan dos giros del mismo jugador antes del paso, vale el último.

### 4.3 FSM (Erick) · `fsm.c/h` · sin HAL

```c
#include "snake.h"                     /* res_t */

#define VICTORIAS_PARTIDA 2

typedef enum { E_ESPERA, E_JUGANDO, E_FIN_RONDA, E_FIN_PARTIDA } estado_t;

typedef struct {
  estado_t estado;
  uint8_t  victorias[2];               /* rondas ganadas por J1 y J2 */
  res_t    ultimo;                     /* como acabo la ultima ronda */
} fsm_t;

void fsm_init(fsm_t *f);               /* ESPERA, 0-0, ultimo = RES_SIGUE */
void fsm_inicio(fsm_t *f);             /* boton azul */
void fsm_resultado(fsm_t *f, res_t r); /* resultado de cada paso */
void fsm_fin_animacion(fsm_t *f);      /* ha acabado el parpadeo */
```

| Estado | Evento | Pasa a | Además |
|---|---|---|---|
| ESPERA | `fsm_inicio` | JUGANDO | |
| JUGANDO | `fsm_resultado(RES_SIGUE)` | JUGANDO | |
| JUGANDO | `fsm_resultado(r)`, con `r` distinto de `RES_SIGUE` | FIN_RONDA | `ultimo = r`; suma una victoria al ganador (el empate no suma) |
| FIN_RONDA | `fsm_fin_animacion` | FIN_PARTIDA si alguien tiene `VICTORIAS_PARTIDA`; si no, ESPERA | |
| FIN_PARTIDA | `fsm_fin_animacion` | ESPERA | victorias 0-0 y `ultimo = RES_SIGUE` |

Cualquier otro evento en cualquier otro estado **se ignora** (por ejemplo, el azul durante la partida).

### 4.4 JUEGO (Erick) · `juego.c/h` · con HAL

```c
void juego_run(void);   /* bucle del juego; no retorna. Se llama desde main.c */
```
- Usa TIM3 como **temporizador monoestable** (como en la P4) para el periodo del paso
  (`PERIODO_MS = 200`) y para los parpadeos (`T_PARPADEO_MS = 150`, 8 cambios). Define
  `HAL_TIM_PeriodElapsedCallback`.
- Usa TIM2 (1 µs) para la semilla de `rand()` (el instante de la primera pulsación del azul) y
  para el parpadeo de la comida (bit 18 del contador, unos 260 ms).
- Lee el acelerómetro cada 10 ms durante JUGANDO, y si `acel_init()` ha dado 0, el J1 juega
  solo con botones.
- Cada vez que se entra en ESPERA: `snake_reiniciar`, `snake_poner_comida(rand())` y `entradas_borrar`.
- En cada paso: coge los giros de `entradas`, llama a `snake_girar` y `snake_paso`, y pasa el
  resultado a `fsm_resultado`.
- Al arrancar llama a `pantalla_init()`. Después, rellena `pantalla_info_t` según el estado y
  llama a `pantalla_dibujar` en **cada vuelta del bucle**: la pantalla solo envía lo que ha
  cambiado, así que si no ha cambiado nada no envía nada.

| Estado | `mensaje` | `tablero_visible` | LEDs |
|---|---|---|---|
| ESPERA | `MSG_PULSA` | 1 | victorias |
| JUGANDO | `MSG_NINGUNO` | 1 | victorias |
| FIN_RONDA | `MSG_GANA_J1`, `MSG_GANA_J2` o `MSG_EMPATE` (según `ultimo`) | parpadea | victorias |
| FIN_PARTIDA | `MSG_CAMPEON_J1` o `MSG_CAMPEON_J2` | 1 | parpadean |

- LEDs: verde si J1 tiene ≥ 1 victoria, naranja si tiene 2; rojo si J2 tiene ≥ 1, azul si tiene 2.

### 4.5 SNAKE (Paula) · `serpiente`, `comida` y `snake` · sin HAL

La lógica del juego son **tres módulos**, como los bloques del VHDL: `serpiente` (una
serpiente), `comida` (en qué casilla libre va la comida) y `snake` (el paso del juego con las
dos serpientes, que usa los otros dos). El resto del programa solo usa `snake.h`.

#### 4.5.1 SERPIENTE · `serpiente.c/h`

```c
#include <stdint.h>

#define LMAX  512   /* segmentos que caben en la cola circular (potencia de 2) */

typedef struct {
  uint8_t  x[LMAX], y[LMAX];  /* cola circular de segmentos                  */
  uint16_t cab;               /* indice de la cabeza en x[] e y[]             */
  uint16_t n;                 /* longitud (numero de segmentos)               */
  uint8_t  dir;               /* 0 = este, 1 = sur, 2 = oeste, 3 = norte      */
  int8_t   giro;              /* giro pendiente: -1 izquierda, 0 nada, +1 dcha */
  uint16_t puntos;            /* comidas en esta ronda                        */
} serp_t;

void serp_iniciar(serp_t *s, uint8_t x, uint8_t y, uint8_t dir, uint16_t n);
void serp_girar(serp_t *s, int8_t giro);
void serp_aplicar_giro(serp_t *s);
void serp_delante(const serp_t *s, int16_t *x, int16_t *y);
void serp_segmento(const serp_t *s, uint16_t i, uint8_t *x, uint8_t *y);
void serp_avanzar(serp_t *s, uint8_t x, uint8_t y, uint8_t come);
```
- Una serpiente no sabe nada del tablero: solo guarda sus segmentos. Se crea una por jugador.
- **Cola circular:** el segmento `i` (0 = cabeza, `n-1` = cola) está en el índice
  `(cab - i) & (LMAX - 1)`. Avanzar es `cab = (cab + 1) & (LMAX - 1)`, y no se mueve ningún dato.
- **`serp_iniciar`:** `n` segmentos en línea, con la cabeza en (x, y) y el resto detrás, en el
  sentido contrario a `dir`: el segmento `i` está en (x − i·DX[dir], y − i·DY[dir]), con
  `DX = {1, 0, -1, 0}` y `DY = {0, 1, 0, -1}`. Además, `cab = n - 1`, `giro = 0` y `puntos = 0`.
- **`serp_girar`:** guarda el giro pendiente (`-1`, `0` o `+1`). Si llegan varios antes de
  aplicarlo, vale el último. Con `0` se borra el pendiente.
- **`serp_aplicar_giro`:** `dir = (dir + giro) & 3` y `giro = 0`.
- **`serp_delante`:** la casilla vecina de la cabeza en `dir`. Puede quedar fuera del tablero
  (por ejemplo, `x = -1`), por eso es `int16_t`. No cambia nada.
- **`serp_segmento`:** dónde está el segmento `i`.
- **`serp_avanzar`:** pone la cabeza nueva en (x, y). Si `come`, crece un segmento (`n` sube 1
  y la cola se queda) y suma un punto; si no, la cola antigua deja de contar.

#### 4.5.2 COMIDA · `comida.c/h`

```c
#include <stdint.h>

#define SIN_COMIDA  255U   /* x = y = SIN_COMIDA: no hay comida */

void comida_buscar(const uint8_t *occ, uint8_t ancho, uint8_t alto, uint32_t rnd,
                   uint8_t *x, uint8_t *y);
```
- Sirve para un tablero de **cualquier tamaño**: `occ` son `ancho · alto` casillas guardadas
  fila a fila (la casilla (x, y) es `occ[y · ancho + x]`), y `0` es una casilla libre. Así se
  prueba con tableros pequeños.
- Cuenta las casillas libres (`L`). Si `L = 0`, devuelve `SIN_COMIDA` en `x` y en `y`. Si no,
  devuelve la casilla libre número `rnd % L` (empezando en 0), recorriendo el tablero fila a
  fila (`y` de 0 a `alto - 1`) y, dentro de cada fila, de izquierda a derecha.
- No cambia `occ`.

#### 4.5.3 SNAKE · `snake.c/h`

```c
#include <stdint.h>
#include "serpiente.h"
#include "comida.h"

#define TAB_ANCHO    32     /* casillas en horizontal: x = 0..31 (0 = izquierda) */
#define TAB_ALTO     13     /* casillas en vertical:   y = 0..12 (0 = arriba)    */
#define LONG_INICIO   3     /* segmentos al empezar la ronda                      */

#if LMAX < TAB_ANCHO * TAB_ALTO
#error "LMAX tiene que ser >= TAB_ANCHO * TAB_ALTO"
#endif

typedef struct {
  serp_t  s[2];                      /* s[0] = J1, s[1] = J2       */
  uint8_t occ[TAB_ALTO][TAB_ANCHO];  /* 0 = libre, 1 = J1, 2 = J2  */
  uint8_t comida_x, comida_y;        /* o SIN_COMIDA               */
} snake_t;

typedef enum { RES_SIGUE, RES_GANA_J1, RES_GANA_J2, RES_EMPATE } res_t;

void  snake_reiniciar(snake_t *g);
void  snake_girar(snake_t *g, uint8_t jug, int8_t giro);
res_t snake_paso(snake_t *g, uint32_t rnd);
void  snake_poner_comida(snake_t *g, uint32_t rnd);
```
- Las serpientes solo se tocan con las funciones `serp_*`, y la comida se busca con
  `comida_buscar`: `snake.c` no lee ni escribe `x[]`, `y[]` ni `cab` directamente.
- **`occ`** siempre coincide con los segmentos de las dos serpientes. Sirve para saber si una
  casilla está libre sin recorrer las serpientes.
- **`snake_reiniciar`:** lo pone todo a cero. J1 es `serp_iniciar(&s[0], 5, 3, 0, LONG_INICIO)`,
  que ocupa (5,3), (4,3) y (3,3). J2 es simétrica, con la cabeza en (`TAB_ANCHO-1-5`,
  `TAB_ALTO-1-3`) = (26,9) y `dir = 2`, y ocupa (26,9), (27,9) y (28,9). Marca las 6 casillas
  en `occ`. No hay comida (`SIN_COMIDA`).
- **`snake_girar`:** `serp_girar` de la serpiente del jugador `jug`.
- **`snake_paso`**, en este orden:
  1. Cada serpiente aplica su giro pendiente (`serp_aplicar_giro`), y su cabeza nueva es
     `serp_delante`. Si esa casilla queda fuera del tablero, la serpiente choca con la
     **pared**. Si es la comida, la serpiente **come**.
  2. **Cuerpos:** una serpiente que no ha chocado con la pared choca si su cabeza nueva cae en
     una casilla ocupada, **salvo** que sea la **cola** de una serpiente que este paso ni come
     ni choca con la pared, porque esa cola se va a mover y la casilla queda libre. Vale igual
     para la propia cola que para la de la otra.
  3. **Cabeza con cabeza:** si las dos siguen vivas y su cabeza nueva es la misma casilla, chocan las dos.
  4. Una serpiente que choca **no se mueve**. Las que siguen vivas avanzan: primero se quitan
     de `occ` las colas de las que no comen, y después se ponen en `occ` todas las cabezas
     nuevas y cada una hace `serp_avanzar` (con `come`), que crece y suma el punto si ha comido.
  5. Si alguien ha comido, `snake_poner_comida(g, rnd)`.
  6. Devuelve `RES_EMPATE` si han chocado las dos, `RES_GANA_J2` si solo J1,
     `RES_GANA_J1` si solo J2, y `RES_SIGUE` si no ha chocado ninguna.
- **`snake_poner_comida`:** `comida_buscar((const uint8_t *)g->occ, TAB_ANCHO, TAB_ALTO, rnd,
  &g->comida_x, &g->comida_y)`.
- Como `LMAX ≥ TAB_ANCHO · TAB_ALTO`, una serpiente siempre cabe en su cola circular.

### 4.6 PANTALLA (Iker) · `pantalla.c/h` · sin HAL

```c
#include <stdint.h>
#include "snake.h"

#define CELDA        15     /* pixeles de lado de una casilla           */
#define TAB_Y0       42     /* fila de pixeles donde empieza el tablero  */
#define CARTEL_Y0   244     /* fila donde empieza la zona de carteles    */

#define COLOR_FONDO   0x0000  /* colores en RGB565: negro    */
#define COLOR_LINEA   0xFFFF  /* blanco                      */
#define COLOR_J1      0x07E0  /* verde                       */
#define COLOR_J2      0x07FF  /* cian                        */
#define COLOR_CABEZA  0xFFFF  /* blanco                      */
#define COLOR_COMIDA  0xF800  /* rojo                        */
#define COLOR_CARTEL  0xFFE0  /* amarillo                    */

typedef enum {
  MSG_NINGUNO, MSG_PULSA, MSG_GANA_J1, MSG_GANA_J2, MSG_EMPATE,
  MSG_CAMPEON_J1, MSG_CAMPEON_J2
} mensaje_t;

typedef struct {
  uint8_t   victorias[2];     /* rondas ganadas por J1 y J2                 */
  uint8_t   tablero_visible;  /* 0: tablero apagado (parpadeo fin de ronda) */
  uint8_t   comida_visible;   /* 0: la comida no se dibuja (parpadeo)       */
  mensaje_t mensaje;          /* cartel de abajo, o MSG_NINGUNO             */
} pantalla_info_t;

void pantalla_init(void);
void pantalla_dibujar(const snake_t *g, const pantalla_info_t *info);
```
- Usa la librería **ILI9341 de afiskon** (`github.com/afiskon/stm32-ili9341`, licencia MIT)
  **adaptada al ILI9488**: `ili9488.c/h` y `fonts.c/h` (las fuentes, sin cambios). La adapta
  Iker en su tarea 1, y su plan dice exactamente qué cambia:
  - Las funciones pasan a llamarse `ILI9488_*`, con los mismos parámetros.
  - Otra secuencia de arranque, la del ILI9488.
  - Colores de **18 bits**: por SPI el ILI9488 no acepta los de 16, así que cada píxel son
    3 bytes. Los colores se siguen dando en RGB565 (`uint16_t`) y la librería los convierte al enviarlos.
  - `FillRectangle` envía una fila entera de una vez en vez de píxel a píxel.
  - `ili9488.h` incluye `stm32f4xx_hal.h` y usa `hspi2`, los pines PD10 (RESET), PD8 (CS) y
    PD9 (DC) y la orientación horizontal de 480 × 320.
- `pantalla.c` **solo** puede llamar a `ILI9488_Init`, `ILI9488_FillScreen`,
  `ILI9488_FillRectangle` y `ILI9488_WriteString` (con `Font_16x26`).
- **Dibujo incremental.** No cabe una imagen entera en la RAM (sección 7), así que `pantalla.c`
  recuerda **qué ha pintado** (el contenido de cada casilla, los tres textos del marcador y el
  cartel) y en cada llamada solo envía lo que ha cambiado. Si nada ha cambiado, no llama a la librería.
- **`pantalla_init`:** `ILI9488_Init()`, `ILI9488_FillScreen(COLOR_FONDO)` y las dos líneas
  blancas: `FillRectangle(0, 38, 480, 2)` y `FillRectangle(0, 239, 480, 2)`. Después olvida
  lo pintado: todas las casillas vacías, ningún texto del marcador y ningún cartel.
- **`pantalla_dibujar`**, en este orden:
  1. **Casillas.** El contenido de la casilla (x, y) es: vacía si `tablero_visible = 0`; si no,
     **cabeza** si es la cabeza de la serpiente que la ocupa (el segmento 0), **J1** o **J2**
     según `occ`, **comida** si es la comida y `comida_visible`, y vacía en otro caso. Cada
     casilla cuyo contenido ha cambiado se pinta con **un solo**
     `ILI9488_FillRectangle(CELDA·x + 1, TAB_Y0 + CELDA·y + 1, 13, 13, color)`, con
     `COLOR_FONDO`, `COLOR_J1`, `COLOR_J2`, `COLOR_CABEZA` o `COLOR_COMIDA`.
  2. **Marcador**, con `Font_16x26` en `y = 6` y fondo `COLOR_FONDO`. Son tres textos, y cada
     uno se escribe solo si ha cambiado desde la última vez:

     | Texto | x | Color |
     |---|---|---|
     | `"J1 %02u"` con los puntos de J1 (como mucho 99) | 8 | `COLOR_J1` |
     | `"%u-%u"` con las victorias de J1 y J2 | 216 | `COLOR_LINEA` |
     | `"J2 %02u"` con los puntos de J2 (como mucho 99) | 392 | `COLOR_J2` |

  3. **Cartel**, solo si `mensaje` ha cambiado desde la última vez:
     `FillRectangle(0, CARTEL_Y0, 480, 76, COLOR_FONDO)` y, si no es `MSG_NINGUNO`, el texto
     con `Font_16x26`, `COLOR_CARTEL` y fondo `COLOR_FONDO` en `(240 - (largo · 16) / 2, 269)`:

     | `mensaje` | Texto | x |
     |---|---|---|
     | `MSG_PULSA` | `PULSA EL AZUL` | 136 |
     | `MSG_GANA_J1` / `MSG_GANA_J2` | `GANA J1` / `GANA J2` | 184 |
     | `MSG_EMPATE` | `EMPATE` | 192 |
     | `MSG_CAMPEON_J1` / `MSG_CAMPEON_J2` | `CAMPEON: J1` / `CAMPEON: J2` | 152 |

  El cartel va debajo del tablero, así que nunca tapa casillas.

### 4.7 INCLINACION (Iker) · `inclinacion.c/h` · sin HAL

```c
typedef struct {
  int16_t umbral_alto;   /* desde aqui (en valor absoluto) hay giro       */
  int16_t umbral_bajo;   /* por debajo de este valor absoluto se rearma    */
  uint8_t armado;        /* 1: listo para dar el siguiente giro           */
} inclinacion_t;

void   inclinacion_init(inclinacion_t *d, int16_t umbral_alto, int16_t umbral_bajo);
int8_t inclinacion_evento(inclinacion_t *d, int16_t valor);  /* -1, 0 o +1 */
```
- Detector con **histéresis**. `inclinacion_init` lo deja armado.
- Armado: `valor <= -umbral_alto` devuelve `-1` (izquierda) y lo desarma; `valor >= umbral_alto`
  devuelve `+1` (derecha) y lo desarma. En otro caso devuelve 0.
- Desarmado: siempre devuelve 0, y se rearma cuando `|valor| < umbral_bajo` (estrictamente menor).
  Así, una inclinación mantenida da **un solo giro**, y para dar otro hay que volver al centro.
- Las comparaciones se hacen en `int32_t`, porque `-(-32768)` no cabe en un `int16_t`.

### 4.8 ACEL (Iker) · `acel.c/h` · con HAL

```c
#define ACEL_EJE          0     /* 0 = X, 1 = Y: el eje que da izquierda/derecha  */
#define ACEL_SIGNO        1     /* -1 si izquierda y derecha salen al reves       */
#define ACEL_UMBRAL_ALTO  6000  /* unos 0,36 g (unos 20 grados de inclinacion)    */
#define ACEL_UMBRAL_BAJO  2500  /* unos 0,15 g                                    */

uint8_t acel_init(void);   /* 1 si el LIS3DSH responde y queda configurado */
int16_t acel_leer(void);   /* aceleracion lateral cruda; negativa = inclinada a la izquierda */
```
- **LIS3DSH** de la placa por **SPI1** (`hspi1`, de `spi.h`), con el CS en `ACEL_CS` (PE3) a 0
  durante toda la trama. Escribir es enviar `{registro, valor}`. Leer es enviar
  `0x80 | registro` y recibir el dato, como en el ejemplo SPI de clase.
- **`acel_init`:** `WHO_AM_I` (`0x0F`) tiene que valer `0x3F`. Se escribe `CTRL_REG4`
  (`0x20`) = `0x67` (100 Hz, ejes X, Y y Z) y se relee para comprobarlo. Si falla algo, devuelve 0.
- **`acel_leer`:** lee `OUT_L` y `OUT_H` del eje `ACEL_EJE` (`0x28 + 2·ACEL_EJE` y el siguiente)
  en dos tramas de un byte, junta `(H << 8) | L` en un `int16_t` y lo multiplica por `ACEL_SIGNO`.
  El valor `-32768` con signo `-1` se deja en `32767`. En reposo da unos 0, y con 1 g unos 16 000.

## 5. Cómo se prueba cada módulo

- **Sin HAL, en el ordenador:** cada módulo tiene su prueba en `sim/test_<modulo>.c`, que es un
  `main` con casos y la macro `CHECK`. La prueba es buena si sale `<MODULO>: todas las pruebas
  OK` y el programa termina con código 0. Si algo falla, escribe `FALLO en <caso>: ...` y termina con 1.
  ```c
  #include <stdio.h>
  #include "<modulo>.h"

  static int fallos = 0;
  #define CHECK(cond, caso, msg) do { if (!(cond)) { \
      printf("FALLO en %s: %s (linea %d)\n", caso, msg, __LINE__); fallos++; } } while (0)

  int main(void)
  {
    /* caso "reposo" */
    CHECK(inclinacion_evento(&d, 0) == 0, "reposo", "sin giro en el centro");
    ...
    if (fallos) { printf("<MODULO>: %d fallos\n", fallos); return 1; }
    printf("<MODULO>: todas las pruebas OK\n");
    return 0;
  }
  ```
- Se ejecuta con `bash sim/run.sh <modulo>` (`serpiente`, `comida`, `snake`, `pantalla`,
  `inclinacion`, `antirrebote`, `fsm` o `ili9488`). El script compila con `cc -std=c99 -Wall -Wextra -Werror`, así que **un aviso
  también es un fallo**. Hace falta un compilador de C: en Mac, `xcode-select --install`; en
  Windows, WSL con `sudo apt install gcc`.
- **La pantalla en el ordenador:** `sim/stub/ili9488.h` sustituye a la cabecera de la librería
  (el script busca primero en `sim/stub`), y `sim/fake_ili9488.c` hace de pantalla falsa: guarda
  los píxeles en `fake_pix[320][480]`, apunta cada texto con su posición y su color, y cuenta
  los rectángulos, para comprobar que solo se dibuja lo que cambia. La prueba también compila el
  `fonts.c` de la librería, que no usa la HAL. Los dos ficheros los hace Iker (su plan, tarea 2).
- **La librería de la pantalla en el ordenador:** usa la HAL, pero solo para mover tres pines y
  enviar bytes por el SPI. `sim/hal/` tiene una HAL falsa (`stm32f4xx_hal.h` y `hal_falsa.c`)
  que apunta cada byte enviado y si iba como comando o como dato. Así `bash sim/run.sh ili9488`
  comprueba la secuencia de arranque, la conversión de los colores a 3 bytes y el recorte antes
  de tener la pantalla. La hace Iker (su plan, tarea 1).
- **Con HAL, en la placa:** `entradas`, `acel` y `juego`. Cada plan dice qué hay que ver en la
  placa. Para mirar variables mientras corre el programa se usan las *Live Expressions* del
  depurador, como en las prácticas.

## 6. Ampliaciones (cuando la base funcione en la placa)

Se concretan al acabar la base, entre los tres:
- **Velocidad creciente** (Erick, de la propuesta): el periodo baja 10 ms por cada comida, hasta 90 ms.
- **Sensibilidad de la inclinación** (Iker, de la propuesta): tres niveles de umbral que se eligen
  en la ESPERA y se ven en la pantalla.
- **Tablero sin paredes** (Paula): un modo en el que la serpiente que sale por un borde entra por el contrario.

## 7. Decisiones y alternativas

- **Placa.** La propuesta decía STM32F411E-DISCO con giroscopio, pero en el laboratorio
  tenemos la **STM32F407G-DISC1**, que en su lugar tiene un **acelerómetro** (LIS3DSH) en el
  mismo SPI1 y con el mismo CS (PE3). El J1 gira **inclinando** la placa en vez de girándola.
- **Pantalla.** Una **TFT de 4" a color** (ILI9488, 480 × 320): los dos jugadores se distinguen
  por el color y se ve bien en la presentación. Se valoraron la OLED SSD1306 de los ejemplos de
  clase (tiene librería, pero es pequeña y de un solo color), la TFT de 2,8" con ILI9341 (más
  pequeña, aunque con una librería que sirve tal cual) y una matriz de LEDs (se descartó porque
  queríamos una pantalla de verdad, con texto). Se usa el **módulo** con los 14 pines a
  2,54 mm, no el panel suelto con conector de cinta, que habría que soldar.
- **Librería adaptada.** En clase no hay librería para el ILI9488. Se parte de una conocida para
  STM32 con HAL, la del ILI9341 de afiskon (licencia MIT), y se adapta. Los dos controladores
  usan casi los mismos comandos; cambian la secuencia de arranque y el formato del color. Por SPI
  el ILI9488 solo acepta **18 bits por píxel** (3 bytes), así que la pantalla sigue trabajando en
  RGB565 y la librería convierte cada color al enviarlo. Como la librería usa la HAL, se prueba
  con una HAL falsa que apunta los bytes enviados (sección 5).
- **SPI2 para la pantalla.** SPI1 ya lo usa el acelerómetro. Con un bus para cada uno, ninguno
  tiene que esperar al otro y cada bus va a su velocidad.
- **Dibujo incremental.** Una imagen entera de 480 × 320 a 3 bytes por píxel ocupa 450 KB y no
  cabe en los 128 KB de RAM de la F407. Además, enviarla entera por el SPI a 10,5 MHz tarda unos
  0,35 s, más que un paso del juego (200 ms). Por eso la pantalla recuerda qué ha pintado y
  solo envía lo que cambia: en un paso normal, unas pocas casillas (las cabezas nuevas, las
  colas que se van y la comida).
- **Lógica separada de la HAL.** Toda la lógica (`snake`, `fsm`, `antirrebote`, `inclinacion` y el
  dibujo de `pantalla`) es C puro, para probarla en el ordenador como los testbenches del VHDL.
  En la placa solo quedan por probar los drivers y el bucle del juego.
- **La lógica del Snake en tres módulos.** Como los bloques del VHDL: `serpiente` (una
  serpiente, sin saber nada del tablero), `comida` (con el tamaño del tablero como parámetro) y
  `snake`, que las junta y decide cada paso. Cada uno tiene su prueba. La de la comida usa
  tableros pequeños, en los que se ve a mano cuál es la casilla buena.
- **Cola circular.** Avanzar es mover el índice de la cabeza, sin copiar el cuerpo. La matriz
  `occ` dice en O(1) si una casilla está ocupada.
- **Cola que se libera.** Se puede entrar en la casilla de una cola en el mismo paso en que
  esa cola se va, igual que en el Snake clásico. Para no tener casos circulares, se decide
  solo con la pared y la comida: la cola se queda si su serpiente choca con la pared o come.
  En el caso raro de que la dueña de la cola muera ese paso contra un cuerpo, la cola cuenta
  como libre.
- **`LMAX = 512`.** Como es mayor que las 416 casillas del tablero, una serpiente nunca se
  queda sin sitio en su cola circular, y no hace falta ningún caso especial al comer.
- **Velocidad fija en la base.** El periodo es fijo (200 ms). La velocidad creciente es una
  ampliación (sección 6), para poder enseñarla como mejora.
- **Los botones van por interrupción**, así que no se pierde ninguna pulsación mientras se dibuja.
- **Reparto:** cada uno tiene módulos que se prueban sin los de los otros (sección 4), y
  `juego.c` los junta al final.
