# Plan de Iker · pantalla TFT, inclinación y acelerómetro

> **Cómo usar este plan:** es el plan de **Iker Muñoz Arriero**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Iker. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Erick ni de Paula.

**Objetivo:** todo lo que se ve en la pantalla TFT de 2,8" (tablero, marcador y carteles) y el
control del J1 inclinando la placa.

**Arquitectura:** `pantalla` dibuja un `snake_t` con la librería ILI9341 de afiskon. Como la
imagen entera no cabe en la RAM, recuerda qué ha pintado y solo envía lo que cambia. No usa la
HAL directamente, así que se prueba en el ordenador con una pantalla falsa
(`sim/fake_ili9341.c`). `inclinacion` es un detector con histéresis, también sin HAL. `acel` es
el driver del acelerómetro LIS3DSH por SPI1, y se prueba en la placa.

**Herramientas:** C99, `cc` (`bash sim/run.sh <modulo>`), git y, para la tarea 4, STM32CubeIDE, la placa y la pantalla.

**Diseño:** `docs/diseno.md`, secciones 2, 4.0, 4.6, 4.7, 4.8 y 5. Las cabeceras de ahí se copian **tal cual**.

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
  `<string.h>`, `"pantalla.h"` e `"ili9341.h"`, y solo llama a las cuatro funciones `ILI9341_*`
  de la sección 4.6 del diseño.
- `pantalla` usa los tipos de `snake.h`, de Paula (su tarea 1). Si todavía no está en `main`,
  cópialo de la sección 4.5 del diseño **solo para probar y no lo subas**.
- De la librería solo se cambia la configuración de `ili9341.h` (tarea 1, paso 1). El resto se
  copia sin cambios, y su licencia MIT va con ella.
- Los píxeles van en `fake_pix[y][x]`: primero la fila y después la columna.
- Comentarios sin tildes, `cc -std=c99 -Wall -Wextra -Werror` sin avisos y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **Fila y columna al revés:** el píxel (x, y) es `fake_pix[y][x]`. Las casillas de las esquinas lo detectan (tarea 1).
2. **Redibujar de más:** si no cambia nada, no se envía nada; si cambia una casilla, se envía un solo rectángulo (tarea 1).
3. **La cabeza:** la casilla de la cabeza va en blanco, y cuando la serpiente avanza pasa a su color (tarea 1).
4. **Puntos de 3 cifras:** el marcador se queda en 99 y no se descuadra (tarea 1).
5. **Cambiar de cartel:** el texto anterior se borra antes de escribir el nuevo (tarea 2).
6. **Inclinación mantenida:** da un solo giro, y para dar otro hay que volver al centro (tarea 3).
7. **`-32768`:** el valor más negativo no puede desbordar las comparaciones (tarea 3).

---

### Tarea 1: librería de la TFT, pantalla falsa y tablero

**Ficheros:**
- Copiar, desde `github.com/afiskon/stm32-ili9341` (carpeta `Lib/ili9341`): `ili9341.c` y
  `fonts.c` a `Snake/Core/Src/`, `ili9341.h` y `fonts.h` a `Snake/Core/Inc/`, y el `LICENSE`
  del repo como `Snake/Core/LICENSE_ili9341.txt`. Los ficheros táctiles (`ili9341_touch.*`) no hacen falta.
- Crear: `sim/stub/ili9341.h` y `sim/fake_ili9341.c`
- Crear: `Snake/Core/Inc/pantalla.h`, `Snake/Core/Src/pantalla.c` y `sim/test_pantalla.c`

**Interfaces:**
- Consume: `snake_t` y `SIN_COMIDA` (de `snake.h`, de Paula). En la placa, `hspi2`, que crea Erick en el proyecto base.
- Produce: `pantalla_init` y `pantalla_dibujar`, que llama Erick desde `juego.c`.

- [ ] **Paso 1: copiar y configurar la librería, y hacer el commit**

En `ili9341.h`, añade `#include "main.h"` después de `#include <stdbool.h>` (la cabecera usa
`SPI_HandleTypeDef`, que es de la HAL), y deja el bloque *Redefine if necessary* así:

```c
#define ILI9341_SPI_PORT hspi2
extern SPI_HandleTypeDef ILI9341_SPI_PORT;

#define ILI9341_RES_Pin       GPIO_PIN_10
#define ILI9341_RES_GPIO_Port GPIOD
#define ILI9341_CS_Pin        GPIO_PIN_8
#define ILI9341_CS_GPIO_Port  GPIOD
#define ILI9341_DC_Pin        GPIO_PIN_9
#define ILI9341_DC_GPIO_Port  GPIOD

// rotate right (horizontal, 320 x 240)
#define ILI9341_WIDTH  320
#define ILI9341_HEIGHT 240
#define ILI9341_ROTATION (ILI9341_MADCTL_MX | ILI9341_MADCTL_MY | ILI9341_MADCTL_MV | ILI9341_MADCTL_BGR)
```
La orientación vertical que trae por defecto (*default orientation*) se comenta.

```bash
git add Snake/Core/Src/ili9341.c Snake/Core/Src/fonts.c Snake/Core/Inc/ili9341.h Snake/Core/Inc/fonts.h Snake/Core/LICENSE_ili9341.txt
git commit -m "Añade la librería de la pantalla TFT ILI9341"
```

- [ ] **Paso 2: escribir la pantalla falsa**

`sim/stub/ili9341.h` sustituye a la cabecera real en las pruebas. **No** incluye `main.h`:
incluye `<stdint.h>` y `"fonts.h"` (el de la librería, que no usa la HAL) y declara, igual que
la real, `ILI9341_Init`, `ILI9341_FillScreen`, `ILI9341_FillRectangle` y `ILI9341_WriteString`.
Añade, solo para las pruebas:

```c
typedef struct { uint16_t x, y, color; char txt[32]; } fake_texto_t;
extern uint16_t     fake_pix[240][320];  /* [y][x], color RGB565        */
extern fake_texto_t fake_textos[32];     /* textos escritos              */
extern int          fake_n_textos;       /* cuantos hay en fake_textos   */
extern int          fake_n_rect;         /* llamadas a FillRectangle     */
extern int          fake_n_init;         /* llamadas a Init              */
```

`sim/fake_ili9341.c` hace lo siguiente:
- `ILI9341_Init`: `fake_n_init++`.
- `ILI9341_FillScreen(c)`: todos los píxeles del color `c` (no cuenta como rectángulo).
- `ILI9341_FillRectangle(x, y, w, h, c)`: recorta como la real (si `x >= 320` o `y >= 240` no
  hace nada; si se sale, acorta `w` o `h`), pinta y hace `fake_n_rect++`.
- `ILI9341_WriteString(x, y, str, font, color, bgcolor)`: apunta `{x, y, color, str}` en
  `fake_textos` (si cabe) y suma 1 a `fake_n_textos`. Además, pinta un rectángulo de
  `strlen(str) · font.width` × `font.height` del color `color`: en la pantalla falsa, un texto se
  ve como un bloque de su color.

Las pruebas ponen `fake_n_rect = fake_n_textos = 0` justo antes de la llamada que quieren contar.
Los parámetros que no uses, márcalos con `(void)bgcolor;` para que no haya avisos.

- [ ] **Paso 3: escribir la prueba `test_pantalla`**

Escribe estas ayudas:
- `limpiar()`: deja `g` a cero sin comida, con las cabezas fuera del tablero
  (`s[j].cab = 0` y `s[j].x[0] = s[j].y[0] = 255`), e `info` con `tablero_visible = 1`,
  `comida_visible = 1` y `MSG_NINGUNO`.
- `poner(j, x, y)`: pone `occ[y][x] = j + 1`.
- `cabeza(j, x, y)`: hace `poner` y pone ahí la cabeza de `j` (`cab = 0`, `x[0] = x` e `y[0] = y`).
- `cuenta(color, x0, y0, x1, y1)`: cuenta los píxeles de ese color en el rectángulo, con los bordes incluidos.
- `reinicio()`: `pantalla_init()`, `limpiar()`, un `pantalla_dibujar` y contadores a 0.

El tablero en píxeles es (0..319, 30..165). Casos, en este orden (los puntos son (x, y)):
- `init`: pon `fake_pix` entero a `0x1234` → `pantalla_init()` → `fake_n_init = 1`; (0,0),
  (319,239) y (100,30) en `COLOR_FONDO`; las filas 28-29 y 166-167, 640 píxeles `COLOR_LINEA` cada pareja.
- `marcador`: `limpiar()` y `pantalla_dibujar` → exactamente 3 textos: `"J1 00"` en (4,4) con
  `COLOR_J1`, `"0-0"` en (144,4) con `COLOR_LINEA` y `"J2 00"` en (261,4) con `COLOR_J2`.
  Ningún rectángulo, y todo el tablero en `COLOR_FONDO`.
- `sin_cambios`: otra llamada igual → 0 rectángulos y 0 textos.
- `cuerpo_y_cabeza`: `poner(0, 0, 0)` y `cabeza(0, 1, 0)` → 64 píxeles `COLOR_J1` en (1..8, 35..42)
  y 64 `COLOR_CABEZA` en (11..18, 35..42), con exactamente 2 rectángulos. Los huecos (0,34),
  (9,34), (10,35) y (1,43) siguen en `COLOR_FONDO`.
- `j2`: `reinicio()`, `poner(1, 31, 12)` y `cabeza(1, 30, 12)` → 64 `COLOR_J2` en (311..318, 155..162)
  y 64 `COLOR_CABEZA` en (301..308, 155..162).
- `comida`: `reinicio()` y la comida en (10,5) → 64 `COLOR_COMIDA` en (101..108, 85..92), con
  1 rectángulo. Con `comida_visible = 0` → esos 64 en `COLOR_FONDO`, con 1 rectángulo.
- `borrar`: `reinicio()`, `poner(0, 0, 0)` y dibujar; después `occ[0][0] = 0` y dibujar →
  (1..8, 35..42) en `COLOR_FONDO`, con 1 rectángulo.
- `tablero_apagado`: `reinicio()`, J1 en (3,3) y (4,3) con la cabeza en (5,3), la comida en (0,0),
  y dibujar; después `tablero_visible = 0` → todo el tablero en `COLOR_FONDO`, con 4
  rectángulos y 0 textos, y la línea de abajo sigue igual.
- `puntos`: `reinicio()`, `s[0].puntos = 7`, `s[1].puntos = 12` y victorias 1-0 → 3 textos:
  `"J1 07"`, `"1-0"` y `"J2 12"`. Después, `s[0].puntos = 150` → **un solo** texto, `"J1 99"`.
- `colores`: `reinicio()`, J1 en (3,3) y (4,3) con la cabeza en (5,3), J2 en (27,9) y (28,9) con
  la cabeza en (26,9), y la comida en (0,0) → en el tablero hay 128 píxeles `COLOR_J1`, 128
  `COLOR_J2`, 128 `COLOR_CABEZA` y 64 `COLOR_COMIDA`, con 7 rectángulos.

- [ ] **Paso 4: escribir `pantalla.c`** (sin los carteles, que son la tarea 2)

Usa la cabecera de `docs/diseno.md`, sección 4.6, y sigue `pantalla_init` y los pasos 1 y 2 de
`pantalla_dibujar`. Guarda lo pintado en `static uint8_t pintada[TAB_ALTO][TAB_ANCHO]` (un
código por contenido: vacía, J1, J2, cabeza o comida) y `static char marcador[3][24]`. Escribe
los textos con `snprintf` en un `char txt[24]`: con un búfer más pequeño, `gcc` avisa de que
podría no caber.

- [ ] **Paso 5: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: `PANTALLA: todas las pruebas OK`.

- [ ] **Paso 6: commit**

```bash
git add sim/stub/ili9341.h sim/fake_ili9341.c Snake/Core/Inc/pantalla.h Snake/Core/Src/pantalla.c sim/test_pantalla.c
git commit -m "Añade la pantalla del tablero y el marcador con su prueba"
git pull --rebase && git push
```

---

### Tarea 2: carteles

**Ficheros:**
- Modificar: `Snake/Core/Src/pantalla.c` y `sim/test_pantalla.c`

**Interfaces:**
- Produce: el campo `mensaje` de `pantalla_info_t`, que rellena Erick según el estado del juego.

- [ ] **Paso 1: añadir casos a `test_pantalla`**

Casos, en este orden:
- `pulsa`: `reinicio()` y `MSG_PULSA` → un texto, `"PULSA EL AZUL"`, en (56, 190) con `COLOR_CARTEL`, y el píxel (56,190) es `COLOR_CARTEL`.
- `sin_repetir`: otra llamada igual → 0 rectángulos y 0 textos.
- `quitar`: `MSG_NINGUNO` → toda la zona (0..319, 172..239) en `COLOR_FONDO`, con 1 rectángulo y 0 textos.
- `textos`: después de `reinicio()`, cada mensaje da un texto en `y = 190` con `COLOR_CARTEL`:
  `GANA J1` (x = 104), `GANA J2` (104), `EMPATE` (112), `CAMPEON: J1` (72) y `CAMPEON: J2` (72).
- `cambiar`: `reinicio()`, `MSG_GANA_J1` y dibujar; después `MSG_EMPATE` → el píxel (104,190),
  donde empezaba `GANA J1`, vuelve a `COLOR_FONDO` y el (112,190) es `COLOR_CARTEL`, con 1 rectángulo y 1 texto.
- `no_toca_el_tablero`: `reinicio()`, `poner(0, 0, 12)` y dibujar; después `MSG_PULSA` → siguen
  los 64 `COLOR_J1` en (1..8, 155..162).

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

### Tarea 3: INCLINACION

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

### Tarea 4: ACEL y prueba en la placa

Empieza cuando esté en `main` el proyecto base de Erick (su tarea 0), porque hacen falta
`hspi1`, `hspi2` y las etiquetas `ACEL_CS` y `TFT_*`.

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
  - Después de un segundo, más o menos, la pantalla queda en negro con las dos líneas blancas,
    J1 en verde, J2 en cian, las cabezas en blanco, la comida en rojo, el marcador
    `J1 00   1-0   J2 00` arriba y `PULSA EL AZUL` en amarillo abajo.
    - Si la pantalla se queda blanca o no cambia: revisa CS, DC, RESET, SCK y MOSI.
    - Si sale boca abajo: usa la orientación *rotate left* de `ili9341.h`.
    - Si el rojo sale azul (y al revés): cambia `ILI9341_MADCTL_BGR` por `ILI9341_MADCTL_RGB`.
  - `acel_init()` da 1.
  - Con la placa plana, `valor` está cerca de 0. Inclinada unos 25° a la izquierda baja de -6000,
    y a la derecha sube de 6000. Si va al revés, `ACEL_SIGNO = -1`. Si no cambia al inclinarla a
    los lados pero sí hacia delante y atrás, `ACEL_EJE = 1`.

  Cuando acabes, deja `main.c` como estaba: `git checkout Snake/Core/Src/main.c`. Si has tenido
  que cambiar la orientación o los colores de `ili9341.h`, ese cambio **sí** se sube.

- [ ] **Paso 4: commit** (con `ACEL_EJE` y `ACEL_SIGNO` ya ajustados en la placa)

```bash
git add Snake/Core/Inc/acel.h Snake/Core/Src/acel.c
git commit -m "Añade el driver del acelerómetro LIS3DSH"
git pull --rebase && git push
```

---

### Tarea 5: tu parte de la memoria

- [ ] Escribe un apartado por módulo (PANTALLA, INCLINACION y ACEL): qué hace, su cabecera,
  cómo funciona por dentro y cómo se ha probado. Incluye la salida de `bash sim/run.sh pantalla`
  y `bash sim/run.sh inclinacion`, una foto de la pantalla y los valores del acelerómetro al
  inclinar la placa. Explica también el dibujo incremental (por qué no cabe la imagen entera),
  la histéresis y por qué la pantalla se prueba con una pantalla falsa. Pásaselo a Erick, que
  junta la memoria en Overleaf.

### Después: ampliación (cuando la base funcione en la placa)

**Sensibilidad de la inclinación:** tres niveles de umbral que se eligen en la ESPERA y se ven
en la pantalla. La concretamos entre los tres cuando el juego funcione, porque cambia el contrato.
