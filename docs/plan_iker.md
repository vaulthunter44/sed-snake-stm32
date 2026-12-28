# Plan de Iker · pantalla TFT, inclinación y acelerómetro

> **Cómo usar este plan:** es el plan de **Iker Muñoz Arriero**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Iker. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Erick ni de Paula.

**Objetivo:** todo lo que se ve en la pantalla TFT de 4" (tablero, marcador y carteles) y el
control del J1 inclinando la placa.

**Arquitectura:** la pantalla lleva el controlador ILI9488. Su librería se hace adaptando la del
ILI9341 de afiskon, y se prueba en el ordenador con una HAL falsa (`sim/hal/`) que apunta los
bytes que se envían. `pantalla` dibuja un `snake_t` con esa librería. Como la imagen entera no
cabe en la RAM, recuerda qué ha pintado y solo envía lo que cambia. No usa la HAL directamente,
así que se prueba en el ordenador con una pantalla falsa (`sim/fake_ili9488.c`). `inclinacion`
es un detector con histéresis, también sin HAL. `acel` es el driver del acelerómetro LIS3DSH
por SPI1, y se prueba en la placa.

**Herramientas:** C99, `cc` (`bash sim/run.sh <modulo>`), git y, para la tarea 5, STM32CubeIDE,
la placa y la pantalla. Las tareas 1 a 4 se hacen enteras en el ordenador, sin la pantalla.

**Diseño:** `docs/diseno.md`, secciones 2, 4.0, 4.6, 4.7, 4.8, 5 y 7. Las cabeceras de ahí se copian **tal cual**.

## Cómo empezar (una sola vez)

```bash
git clone https://github.com/vaulthunter44/sed-snake-stm32.git
cd sed-snake-stm32
git config user.name "Iker Muñoz Arriero"
git config user.email "<el correo de tu cuenta de GitHub>"
cc --version            # si no hay compilador, en Mac: xcode-select --install
```
Después lee `docs/normas.md` y empieza por la tarea 1. Tus ficheros van en
`Snake/Core/Src/` y `Snake/Core/Inc/`. Si esas carpetas todavía no existen (las crea Erick con
el proyecto base), créalas tú.

## Restricciones globales

- `pantalla.c` e `inclinacion.c` no usan la HAL. `pantalla.c` solo incluye `<stdio.h>`,
  `<string.h>`, `"pantalla.h"` e `"ili9488.h"`, y solo llama a las cuatro funciones `ILI9488_*`
  de la sección 4.6 del diseño.
- `pantalla` usa los tipos de `snake.h`, de Paula (su tarea 3), que incluye `serpiente.h` y
  `comida.h` (sus tareas 1 y 2). Si todavía no están en `main`, copia las tres cabeceras de la
  sección 4.5 del diseño **solo para probar y no las subas**.
- De la librería de afiskon solo se cambia lo que dice la tarea 1. Su licencia (MIT) va con ella,
  y se dice de dónde sale en el comentario de arriba de `ili9488.c`.
- Los píxeles van en `fake_pix[y][x]`: primero la fila y después la columna.
- Comentarios sin tildes, `cc -std=c99 -Wall -Wextra -Werror` sin avisos y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **Colores de 3 bytes:** el color hay que convertirlo en **todos** los sitios que envían
   píxeles. Si se olvida en uno, por ejemplo en las letras, ese dibujo sale con colores raros (tarea 1).
2. **Una fila por envío:** si `FillRectangle` envía píxel a píxel, borrar la pantalla tarda más
   de un segundo (tarea 1).
3. **Fila y columna al revés:** el píxel (x, y) es `fake_pix[y][x]`. Las casillas de las esquinas lo detectan (tarea 2).
4. **Redibujar de más:** si no cambia nada, no se envía nada; si cambia una casilla, se envía un solo rectángulo (tarea 2).
5. **La cabeza:** la casilla de la cabeza va en blanco, y cuando la serpiente avanza pasa a su color (tarea 2).
6. **Puntos de 3 cifras:** el marcador se queda en 99 y no se descuadra (tarea 2).
7. **Cambiar de cartel:** el texto anterior se borra antes de escribir el nuevo (tarea 3).
8. **Inclinación mantenida:** da un solo giro, y para dar otro hay que volver al centro (tarea 4).
9. **`-32768`:** el valor más negativo no puede desbordar las comparaciones (tarea 4).

---

### Tarea 1: librería de la pantalla (ILI9488) con su prueba

**Ficheros:**
- Copiar, desde `github.com/afiskon/stm32-ili9341` (carpeta `Lib/ili9341`): `fonts.c` a
  `Snake/Core/Src/` y `fonts.h` a `Snake/Core/Inc/`, sin cambios, y el `LICENSE` del repo como
  `Snake/Core/LICENSE_afiskon.txt`. Los ficheros táctiles (`ili9341_touch.*`) no hacen falta.
- Crear a partir de `ili9341.c` y `ili9341.h`: `Snake/Core/Src/ili9488.c` y `Snake/Core/Inc/ili9488.h`
- Crear: `sim/hal/stm32f4xx_hal.h`, `sim/hal/hal_falsa.c` y `sim/test_ili9488.c`

**Interfaces:**
- Consume: `hspi2`, que crea Erick en el proyecto base (solo en la placa; en la prueba lo pone la HAL falsa).
- Produce: `ILI9488_Init`, `ILI9488_FillScreen`, `ILI9488_FillRectangle`, `ILI9488_WriteString`
  y las fuentes (`Font_16x26`), que usa `pantalla`.

- [ ] **Paso 1: copiar la librería tal cual, cambiando solo el nombre, y hacer el commit**

Copia `ili9341.c` como `ili9488.c` y `ili9341.h` como `ili9488.h`, y en los dos cambia
`ILI9341` por `ILI9488` y `ili9341` por `ili9488` (también el `#include` y la guarda). No toques
nada más. Así, en el commit del paso 6 se verá exactamente qué se ha adaptado.

```bash
git add Snake/Core/Src/ili9488.c Snake/Core/Src/fonts.c Snake/Core/Inc/ili9488.h Snake/Core/Inc/fonts.h Snake/Core/LICENSE_afiskon.txt
git commit -m "Añade la librería de pantalla de afiskon, renombrada y sin adaptar"
```
Este commit no hace falta subirlo todavía: se sube junto con el del paso 6.

- [ ] **Paso 2: adaptar `ili9488.h`**

- Añade `#include "stm32f4xx_hal.h"` después de `#include <stdbool.h>`: la cabecera usa
  `SPI_HandleTypeDef`, y `pantalla.c` no incluye la HAL. Tiene que ser `stm32f4xx_hal.h` y no
  `main.h`: las comillas buscan primero en la carpeta de la cabecera, y ahí estará el `main.h`
  de CubeIDE, que la prueba no puede usar.
- Deja el bloque *Redefine if necessary* así (las otras orientaciones se borran):

```c
#define ILI9488_SPI_PORT hspi2
extern SPI_HandleTypeDef ILI9488_SPI_PORT;

#define ILI9488_RES_Pin       GPIO_PIN_10
#define ILI9488_RES_GPIO_Port GPIOD
#define ILI9488_CS_Pin        GPIO_PIN_8
#define ILI9488_CS_GPIO_Port  GPIOD
#define ILI9488_DC_Pin        GPIO_PIN_9
#define ILI9488_DC_GPIO_Port  GPIOD

// horizontal, 480 x 320
#define ILI9488_WIDTH  480
#define ILI9488_HEIGHT 320
#define ILI9488_ROTATION (ILI9488_MADCTL_MV | ILI9488_MADCTL_BGR)

// horizontal girada 180 grados (si la imagen sale boca abajo)
/*
#define ILI9488_ROTATION (ILI9488_MADCTL_MX | ILI9488_MADCTL_MY | ILI9488_MADCTL_MV | ILI9488_MADCTL_BGR)
*/
```
- Borra la declaración de `ILI9488_DrawImage`, que no se usa y enviaría colores de 2 bytes.

- [ ] **Paso 3: adaptar `ili9488.c`**

1. Arriba, debajo de la primera línea, pon de dónde sale:
   ```c
   /* Adaptado de stm32-ili9341 (Aleksander Alekseev, licencia MIT, ver LICENSE_afiskon.txt)
      para el ILI9488: otra secuencia de arranque y colores de 18 bits (3 bytes por pixel). */
   ```
2. Antes de `ILI9488_Init`, añade la conversión del color. El ILI9488 toma los 6 bits altos de cada byte:
   ```c
   // RGB565 -> 3 bytes (R, G, B). Por SPI el ILI9488 solo acepta 18 bits por pixel
   // y usa los 6 bits altos de cada byte.
   static void ILI9488_Color(uint16_t color, uint8_t rgb[3]) {
       rgb[0] = (color >> 8) & 0xF8;
       rgb[1] = (color >> 3) & 0xFC;
       rgb[2] = (color << 3) & 0xF8;
   }
   ```
3. En `ILI9488_Init`, cambia todo lo que hay entre `ILI9488_Reset();` y `// EXIT SLEEP` por el
   reset por software (comando `0x01` y `HAL_Delay(150)`) y estos comandos, en este orden. Son
   los de la librería TFT_eSPI para el ILI9488 (`TFT_Drivers/ILI9488_Init.h`). Cada uno se envía
   como los de la librería: `ILI9488_WriteCommand` y después `ILI9488_WriteData` con sus datos.

   | Comando | Datos | Qué es |
   |---|---|---|
   | `0xE0` | `00 03 09 08 16 0A 3F 78 4C 09 0A 08 16 1A 0F` | gamma positiva |
   | `0xE1` | `00 16 19 03 0F 05 32 45 46 04 0E 0D 35 37 0F` | gamma negativa |
   | `0xC0` | `17 15` | control de alimentación 1 |
   | `0xC1` | `41` | control de alimentación 2 |
   | `0xC5` | `00 12 80` | VCOM |
   | `0x3A` | `66` | formato del píxel: **18 bits** |
   | `0xB0` | `00` | modo de la interfaz |
   | `0xB1` | `A0` | frecuencia de refresco |
   | `0xB4` | `02` | inversión |
   | `0xB6` | `02 02 3B` | función de la pantalla |
   | `0xB7` | `C6` | modo de entrada |
   | `0xF7` | `A9 51 2C 82` | ajuste 3 |

   Lo de después (`EXIT SLEEP`, `TURN ON DISPLAY` y `MADCTL` con `ILI9488_ROTATION`) se queda igual.
4. `ILI9488_DrawPixel`: envía 3 bytes, `uint8_t data[3]` rellenado con `ILI9488_Color`.
5. `ILI9488_WriteChar`: convierte `color` y `bgcolor` una vez al principio (`uint8_t fg[3], bg[3]`)
   y envía `fg` o `bg` en cada píxel.
6. `ILI9488_FillRectangle`: después del recorte, cambia el resto por esto, que envía una fila
   entera de una vez:
   ```c
       // una fila entera del color, para enviarla de una vez
       static uint8_t fila[ILI9488_WIDTH * 3];
       uint8_t rgb[3];
       uint16_t i;

       ILI9488_Color(color, rgb);
       for(i = 0; i < w; i++) {
           fila[3*i]     = rgb[0];
           fila[3*i + 1] = rgb[1];
           fila[3*i + 2] = rgb[2];
       }

       ILI9488_Select();
       ILI9488_SetAddressWindow(x, y, x+w-1, y+h-1);
       for(i = 0; i < h; i++) {
           ILI9488_WriteData(fila, 3 * w);
       }
       ILI9488_Unselect();
   ```
7. Borra `ILI9488_DrawImage`.

- [ ] **Paso 4: escribir la HAL falsa**

`sim/hal/stm32f4xx_hal.h` tiene lo justo para compilar la librería en el ordenador:
- Los tipos `SPI_HandleTypeDef` y `GPIO_TypeDef` (dos `struct` con un `int` dentro),
  `GPIO_PinState` (`GPIO_PIN_RESET = 0` y `GPIO_PIN_SET`) y `HAL_StatusTypeDef` (`HAL_OK = 0`).
- `HAL_MAX_DELAY` (`0xFFFFFFFFU`), `GPIO_PIN_8`, `GPIO_PIN_9` y `GPIO_PIN_10` con sus valores
  de la HAL (`0x0100`, `0x0200` y `0x0400`), y `GPIOD`, que es la dirección de una variable
  `extern GPIO_TypeDef puerto_d`.
- `HAL_GPIO_WritePin`, `HAL_SPI_Transmit` y `HAL_Delay`, con los parámetros de la HAL de verdad.
- Lo que la prueba mira:
  ```c
  #define SPI_MAX 4096
  extern uint8_t spi_byte[SPI_MAX];  /* bytes enviados (los SPI_MAX primeros)            */
  extern uint8_t spi_dato[SPI_MAX];  /* 1 si se envio con DC alto (dato), 0 si es comando */
  extern long    spi_n;              /* bytes enviados en total                          */
  extern long    spi_envios;         /* llamadas a HAL_SPI_Transmit                      */
  extern long    spi_sin_cs;         /* bytes enviados con CS alto (deberia ser 0)       */
  extern int     cs_nivel;           /* nivel actual de CS                               */
  extern long    espera_ms;          /* suma de los HAL_Delay                            */
  ```

`sim/hal/hal_falsa.c` define `puerto_d`, `hspi2` y esas variables (CS empieza a 1), y:
- `HAL_GPIO_WritePin`: si el pin es `GPIO_PIN_8` guarda el nivel en `cs_nivel`, y si es
  `GPIO_PIN_9`, en el nivel de DC (una variable `static`).
- `HAL_SPI_Transmit`: suma 1 a `spi_envios` y, por cada byte, lo guarda con el nivel de DC si
  `spi_n < SPI_MAX`, suma 1 a `spi_sin_cs` si CS está alto y suma 1 a `spi_n`.
- `HAL_Delay`: suma los milisegundos a `espera_ms`.

- [ ] **Paso 5: escribir la prueba `test_ili9488`**

Ayudas: `cero()` pone a 0 `spi_n`, `spi_envios`, `spi_sin_cs` y `espera_ms`; `comando(i, c)` dice
si el byte `i` es el comando `c`; `datos(i, d, n)` dice si los `n` bytes desde `i` son datos e
iguales a `d`. Los bytes de un rectángulo son 11 de la ventana (`0x2A` + 4, `0x2B` + 4 y
`0x2C`) y después 3 por píxel. Casos, en este orden:
- `init`: `ILI9488_Init()` → el primer byte es el comando `0x01`; en algún sitio está el comando
  `0x3A` seguido del dato `0x66`; los dos últimos bytes son el comando `0x36` y el dato `0x28`; y
  `spi_sin_cs = 0` y `cs_nivel = 1`.
- `rectangulo`: `ILI9488_FillRectangle(0, 0, 2, 1, 0xF800)` → exactamente 17 bytes: comando
  `0x2A` con `00 00 00 01`, comando `0x2B` con `00 00 00 00`, comando `0x2C` y los datos
  `F8 00 00 F8 00 00`. Con `spi_sin_cs = 0` y `cs_nivel = 1`.
- `colores`: un rectángulo de 1 × 1 en (0, 0) envía 14 bytes, y los 3 últimos son: `0x07E0` →
  `00 FC 00`; `0x001F` → `00 00 F8`; `0xFFFF` → `F8 FC F8`; `0xFFE0` → `F8 FC 00`; `0x0000` → `00 00 00`.
- `recorte`: `FillRectangle(470, 315, 100, 100, 0x07E0)` → se queda en 10 × 5: 161 bytes, y la
  ventana de columnas es `01 D6 01 DF` (470 a 479). `FillRectangle(480, 0, 5, 5, ...)` → no envía nada.
- `pantalla_entera`: `ILI9488_FillScreen(0x0000)` → 11 + 480 · 320 · 3 = 460 811 bytes, en
  **como mucho 330** llamadas a `HAL_SPI_Transmit` (una fila por envío).
- `texto`: `ILI9488_WriteString(8, 6, "J1", Font_16x26, 0x07E0, 0x0000)` → 2 · (11 + 16 · 26 · 3) =
  2518 bytes, todos con CS bajo.

- [ ] **Paso 6: ejecutarla y hacer el commit**

Ejecuta: `bash sim/run.sh ili9488`
Resultado esperado: `ILI9488: todas las pruebas OK`.

```bash
git add Snake/Core/Src/ili9488.c Snake/Core/Inc/ili9488.h sim/hal/stm32f4xx_hal.h sim/hal/hal_falsa.c sim/test_ili9488.c
git commit -m "Adapta la librería de la pantalla al ILI9488 con su prueba"
git pull --rebase && git push
```

---

### Tarea 2: pantalla falsa y tablero

**Ficheros:**
- Crear: `sim/stub/ili9488.h` y `sim/fake_ili9488.c`
- Crear: `Snake/Core/Inc/pantalla.h`, `Snake/Core/Src/pantalla.c` y `sim/test_pantalla.c`

**Interfaces:**
- Consume: `snake_t` y `SIN_COMIDA` (de `snake.h`, de Paula), y las cuatro funciones de la tarea 1.
- Produce: `pantalla_init` y `pantalla_dibujar`, que llama Erick desde `juego.c`.

- [ ] **Paso 1: escribir la pantalla falsa**

`sim/stub/ili9488.h` sustituye a la cabecera de la librería en la prueba de la pantalla. **No**
incluye la HAL: incluye `<stdint.h>` y `"fonts.h"` y declara, igual que la de verdad,
`ILI9488_Init`, `ILI9488_FillScreen`, `ILI9488_FillRectangle` y `ILI9488_WriteString`. Añade,
solo para las pruebas:

```c
typedef struct { uint16_t x, y, color; char txt[32]; } fake_texto_t;
extern uint16_t     fake_pix[320][480];  /* [y][x], color RGB565        */
extern fake_texto_t fake_textos[32];     /* textos escritos              */
extern int          fake_n_textos;       /* cuantos hay en fake_textos   */
extern int          fake_n_rect;         /* llamadas a FillRectangle     */
extern int          fake_n_init;         /* llamadas a Init              */
```

`sim/fake_ili9488.c` hace lo siguiente:
- `ILI9488_Init`: `fake_n_init++`.
- `ILI9488_FillScreen(c)`: todos los píxeles del color `c` (no cuenta como rectángulo).
- `ILI9488_FillRectangle(x, y, w, h, c)`: recorta como la de verdad (si `x >= 480` o `y >= 320`
  no hace nada; si se sale, acorta `w` o `h`), pinta y hace `fake_n_rect++`.
- `ILI9488_WriteString(x, y, str, font, color, bgcolor)`: apunta `{x, y, color, str}` en
  `fake_textos` (si cabe) y suma 1 a `fake_n_textos`. Además, pinta un rectángulo de
  `strlen(str) · font.width` × `font.height` del color `color`: en la pantalla falsa, un texto se
  ve como un bloque de su color.

Las pruebas ponen `fake_n_rect = fake_n_textos = 0` justo antes de la llamada que quieren contar.
Los parámetros que no uses, márcalos con `(void)bgcolor;` para que no haya avisos.

- [ ] **Paso 2: escribir la prueba `test_pantalla`**

Escribe estas ayudas:
- `limpiar()`: deja `g` a cero sin comida, con las cabezas fuera del tablero
  (`s[j].cab = 0` y `s[j].x[0] = s[j].y[0] = 255`), e `info` con `tablero_visible = 1`,
  `comida_visible = 1` y `MSG_NINGUNO`.
- `poner(j, x, y)`: pone `occ[y][x] = j + 1`.
- `cabeza(j, x, y)`: hace `poner` y pone ahí la cabeza de `j` (`cab = 0`, `x[0] = x` e `y[0] = y`).
- `cuenta(color, x0, y0, x1, y1)`: cuenta los píxeles de ese color en el rectángulo, con los bordes incluidos.
- `reinicio()`: `pantalla_init()`, `limpiar()`, un `pantalla_dibujar` y contadores a 0.

El tablero en píxeles, entre las dos líneas, es (0..479, 40..238). Cada casilla ocupada es un
cuadrado de 13 × 13 = 169 píxeles. Casos, en este orden (los puntos son (x, y)):
- `init`: pon `fake_pix` entero a `0x1234` → `pantalla_init()` → `fake_n_init = 1`; (0,0),
  (479,319) y (100,40) en `COLOR_FONDO`; las filas 38-39 y 239-240, 960 píxeles `COLOR_LINEA`
  cada pareja, y ningún otro píxel `COLOR_LINEA`.
- `marcador`: `limpiar()` y `pantalla_dibujar` → exactamente 3 textos: `"J1 00"` en (8,6) con
  `COLOR_J1`, `"0-0"` en (216,6) con `COLOR_LINEA` y `"J2 00"` en (392,6) con `COLOR_J2`.
  Ningún rectángulo, y todo el tablero en `COLOR_FONDO`.
- `sin_cambios`: otra llamada igual → 0 rectángulos y 0 textos.
- `cuerpo_y_cabeza`: `poner(0, 0, 0)` y `cabeza(0, 1, 0)` → 169 píxeles `COLOR_J1` en
  (1..13, 43..55) y 169 `COLOR_CABEZA` en (16..28, 43..55), con exactamente 2 rectángulos. Los
  huecos (0,42), (14,43), (15,43) y (1,56) siguen en `COLOR_FONDO`.
- `j2`: `reinicio()`, `poner(1, 31, 12)` y `cabeza(1, 30, 12)` → 169 `COLOR_J2` en
  (466..478, 223..235) y 169 `COLOR_CABEZA` en (451..463, 223..235). (479,235) y (478,236)
  siguen en `COLOR_FONDO`.
- `comida`: `reinicio()` y la comida en (10,5) → 169 `COLOR_COMIDA` en (151..163, 118..130),
  con 1 rectángulo. Con `comida_visible = 0` → esos 169 en `COLOR_FONDO`, con 1 rectángulo.
- `borrar`: `reinicio()`, `poner(0, 0, 0)` y dibujar; después `occ[0][0] = 0` y dibujar →
  (1..13, 43..55) en `COLOR_FONDO`, con 1 rectángulo.
- `tablero_apagado`: `reinicio()`, J1 en (3,3) y (4,3) con la cabeza en (5,3), la comida en (0,0),
  y dibujar; después `tablero_visible = 0` → todo el tablero en `COLOR_FONDO`, con 4
  rectángulos y 0 textos, y la línea de abajo sigue igual.
- `puntos`: `reinicio()`, `s[0].puntos = 7`, `s[1].puntos = 12` y victorias 1-0 → 3 textos:
  `"J1 07"`, `"1-0"` y `"J2 12"`. Después, `s[0].puntos = 150` → **un solo** texto, `"J1 99"`.
- `colores`: `reinicio()`, J1 en (3,3) y (4,3) con la cabeza en (5,3), J2 en (27,9) y (28,9) con
  la cabeza en (26,9), y la comida en (0,0) → en el tablero hay 338 píxeles `COLOR_J1`, 338
  `COLOR_J2`, 338 `COLOR_CABEZA` y 169 `COLOR_COMIDA`, con 7 rectángulos.

- [ ] **Paso 3: escribir `pantalla.c`** (sin los carteles, que son la tarea 3)

Usa la cabecera de `docs/diseno.md`, sección 4.6, y sigue `pantalla_init` y los pasos 1 y 2 de
`pantalla_dibujar`. Guarda lo pintado en `static uint8_t pintada[TAB_ALTO][TAB_ANCHO]` (un
código por contenido: vacía, J1, J2, cabeza o comida) y `static char marcador[3][24]`. Escribe
los textos con `snprintf` en un `char txt[24]`: con un búfer más pequeño, `gcc` avisa de que
podría no caber.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: `PANTALLA: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add sim/stub/ili9488.h sim/fake_ili9488.c Snake/Core/Inc/pantalla.h Snake/Core/Src/pantalla.c sim/test_pantalla.c
git commit -m "Añade la pantalla del tablero y el marcador con su prueba"
git pull --rebase && git push
```

---

### Tarea 3: carteles

**Ficheros:**
- Modificar: `Snake/Core/Src/pantalla.c` y `sim/test_pantalla.c`

**Interfaces:**
- Produce: el campo `mensaje` de `pantalla_info_t`, que rellena Erick según el estado del juego.

- [ ] **Paso 1: añadir casos a `test_pantalla`**

Casos, en este orden:
- `pulsa`: `reinicio()` y `MSG_PULSA` → un texto, `"PULSA EL AZUL"`, en (136, 269) con `COLOR_CARTEL`, y el píxel (136,269) es `COLOR_CARTEL`.
- `sin_repetir`: otra llamada igual → 0 rectángulos y 0 textos.
- `quitar`: `MSG_NINGUNO` → toda la zona (0..479, 244..319) en `COLOR_FONDO`, con 1 rectángulo y 0 textos.
- `textos`: después de `reinicio()`, cada mensaje da un texto en `y = 269` con `COLOR_CARTEL`:
  `GANA J1` (x = 184), `GANA J2` (184), `EMPATE` (192), `CAMPEON: J1` (152) y `CAMPEON: J2` (152).
- `cambiar`: `reinicio()`, `MSG_GANA_J1` y dibujar; después `MSG_EMPATE` → el píxel (184,269),
  donde empezaba `GANA J1`, vuelve a `COLOR_FONDO` y el (192,269) es `COLOR_CARTEL`, con 1 rectángulo y 1 texto.
- `no_toca_el_tablero`: `reinicio()`, `poner(0, 0, 12)` y dibujar; después `MSG_PULSA` → siguen
  los 169 `COLOR_J1` en (1..13, 223..235).

- [ ] **Paso 2: añadir el cartel a `pantalla_dibujar`**

Es el paso 3 de la sección 4.6: los textos en una tabla `const char *` indexada por
`mensaje_t`, `static mensaje_t` para recordar el último cartel, y el texto centrado con la fórmula del diseño.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: `PANTALLA: todas las pruebas OK`.

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Src/pantalla.c sim/test_pantalla.c
git commit -m "Añade los carteles de la pantalla"
git pull --rebase && git push
```

---

### Tarea 4: INCLINACION

**Ficheros:**
- Crear: `Snake/Core/Inc/inclinacion.h`, `Snake/Core/Src/inclinacion.c` y `sim/test_inclinacion.c`

**Interfaces:**
- Consume: un valor de aceleración (en la placa, el de `acel_leer`; en la prueba lo das tú).
- Produce: `inclinacion_init` e `inclinacion_evento`, que usa Erick en `juego.c` para girar el J1.

- [ ] **Paso 1: escribir la prueba `test_inclinacion`** (detector `d` con umbrales 6000 y 2000)

Casos, en este orden (cada número es una llamada a `inclinacion_evento` y su resultado):
- `reposo`: 0, 500, -1500, 5999 y -5999 → 0 en todas.
- `izquierda`: -6000 → **-1** (el umbral cuenta); después -7000 y -6500 → 0 y 0 (inclinación mantenida).
- `histeresis`: -3000 → 0 y -2000 → 0 (todavía no se rearma, porque tiene que ser **menor** que
  2000); 6500 → 0 (pasar de golpe a la derecha sin volver al centro no da giro).
- `rearme`: -1999 → 0 (se rearma); 6000 → **+1**.
- `extremos`: 1999 → 0; -32768 → -1; 0 → 0; 32767 → +1.
- `umbrales`: un detector `e` con (3000, 1000) y `d` otra vez con (6000, 2000). `e` con 3000 → +1 y
  `d` con 3000 → 0; `e` con 1500 → 0 y con -3000 → 0 (no se ha rearmado); `d` con -6000 → -1.
  Así se comprueba que dos detectores no se mezclan.

- [ ] **Paso 2: escribir `inclinacion.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.7. Pasa el valor a `int32_t` antes de comparar.

- [ ] **Paso 3: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh inclinacion`
Resultado esperado: `INCLINACION: todas las pruebas OK`.

- [ ] **Paso 4: commit**

```bash
git add Snake/Core/Inc/inclinacion.h Snake/Core/Src/inclinacion.c sim/test_inclinacion.c
git commit -m "Añade el detector de inclinación con su prueba"
git pull --rebase && git push
```

---

### Tarea 5: ACEL y prueba en la placa

Empieza cuando esté en `main` el proyecto base de Erick (su tarea 0), porque hacen falta
`hspi1`, `hspi2` y la etiqueta `ACEL_CS`. Para la parte de la pantalla hace falta tenerla.

**Ficheros:**
- Crear: `Snake/Core/Inc/acel.h` y `Snake/Core/Src/acel.c`
- Probar (sin subirlo): un cambio temporal en `Snake/Core/Src/main.c`

**Interfaces:**
- Consume: `hspi1` (de `spi.h`) y `ACEL_CS_GPIO_Port`/`ACEL_CS_Pin` (de `main.h`), que crea Erick.
- Produce: `acel_init`, `acel_leer` y las constantes `ACEL_*`, que usa Erick en `juego.c`.

- [ ] **Paso 1: escribir `acel.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.8. Haz dos funciones internas, `escribir_reg` y
`leer_reg`, como en el ejemplo SPI de clase (CS a 0, `HAL_SPI_Transmit`, `HAL_SPI_Receive`, CS a 1).

- [ ] **Paso 2: compilar en STM32CubeIDE** (*Project → Build Project*)

Resultado esperado: sin errores, y sin avisos en tus ficheros.

- [ ] **Paso 3: probar en la placa** con un cambio **temporal** en `main.c`. Conecta la pantalla
  como dice la sección 4.0 del diseño. En `USER CODE BEGIN 2`, llama a `pantalla_init()`, dibuja
  un tablero hecho a mano (J1 en (3,3) y (4,3) con la cabeza en (5,3), J2 en (27,9) y (28,9) con
  la cabeza en (26,9), la comida en (10,5), victorias 1-0 y `MSG_PULSA`) y guarda en una
  variable global lo que devuelve `acel_init()`. En el `while (1)`, copia `acel_leer()` a una
  variable global `volatile int16_t valor` cada 50 ms. Después, con el depurador y las *Live
  Expressions*, apunta el resultado de cada punto:
  - En menos de un segundo, la pantalla queda en negro con las dos líneas blancas, J1 en verde,
    J2 en cian, las cabezas en blanco, la comida en rojo, el marcador `J1 00   1-0   J2 00`
    arriba y `PULSA EL AZUL` en amarillo abajo.
    - Si la pantalla se queda en blanco: revisa CS, DC, RESET, SCK y MOSI. Si el cableado está
      bien y sigue en blanco, puede que el módulo traiga un ST7796S en vez del ILI9488 (se
      venden con el mismo aspecto). Avisa a Erick antes de tocar la librería.
    - Si sale boca abajo: usa la orientación girada 180 grados de `ili9488.h`.
    - Si el rojo sale azul (y al revés): cambia `ILI9488_MADCTL_BGR` por `ILI9488_MADCTL_RGB`.
    - Si los colores salen invertidos (el fondo blanco en vez de negro): añade
      `ILI9488_InvertColors(true);` al final de `ILI9488_Init`.
  - `acel_init()` da 1.
  - Con la placa plana, `valor` está cerca de 0. Inclinada unos 25° a la izquierda baja de -6000,
    y a la derecha sube de 6000. Si va al revés, `ACEL_SIGNO = -1`. Si no cambia al inclinarla a
    los lados pero sí hacia delante y atrás, `ACEL_EJE = 1`.

  Cuando acabes, deja `main.c` como estaba: `git checkout Snake/Core/Src/main.c`. Si has tenido
  que cambiar la orientación o los colores en la librería, ese cambio **sí** se sube, y
  `bash sim/run.sh ili9488` tiene que seguir en verde (si cambias la orientación, actualiza el
  `0x28` del caso `init`).

- [ ] **Paso 4: commit** (con `ACEL_EJE` y `ACEL_SIGNO` ya ajustados en la placa)

```bash
git add Snake/Core/Inc/acel.h Snake/Core/Src/acel.c
git commit -m "Añade el driver del acelerómetro LIS3DSH"
git pull --rebase && git push
```

---

### Tarea 6: tu parte de la memoria

- [ ] Escribe un apartado por módulo (librería ILI9488, PANTALLA, INCLINACION y ACEL): qué hace,
  su cabecera, cómo funciona por dentro y cómo se ha probado. Incluye la salida de
  `bash sim/run.sh ili9488`, `bash sim/run.sh pantalla` y `bash sim/run.sh inclinacion`, una foto
  de la pantalla y los valores del acelerómetro al inclinar la placa. Explica también:
  - qué se cambió de la librería de afiskon y por qué (el commit de la tarea 1, paso 6, lo enseña
    entero), y por qué los colores van en 3 bytes;
  - el dibujo incremental (por qué no cabe la imagen entera);
  - la histéresis;
  - por qué la pantalla se prueba con una pantalla falsa y la librería con una HAL falsa.

  Pásaselo a Erick, que junta la memoria en Overleaf.

### Después: ampliación (cuando la base funcione en la placa)

**Sensibilidad de la inclinación:** tres niveles de umbral que se eligen en la ESPERA y se ven
en la pantalla. La concretamos entre los tres cuando el juego funcione, porque cambia el contrato.
