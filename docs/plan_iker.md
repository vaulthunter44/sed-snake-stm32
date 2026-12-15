# Plan de Iker · pantalla OLED, inclinación y acelerómetro

> **Cómo usar este plan:** es el plan de **Iker Muñoz Arriero**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Iker. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Erick ni de Paula.

**Objetivo:** todo lo que se ve en la OLED (tablero, marcador y carteles) y el control del J1
inclinando la placa.

**Arquitectura:** `pantalla` dibuja un `snake_t` con la librería SSD1306 de los ejemplos de
clase. No usa la HAL directamente, así que se prueba en el ordenador con una OLED falsa
(`sim/fake_ssd1306.c`). `inclinacion` es un detector con histéresis, también sin HAL. `acel`
es el driver del acelerómetro LIS3DSH por SPI1, y se prueba en la placa.

**Herramientas:** C99, `cc` (`bash sim/run.sh <modulo>`), git y, para la tarea 4, STM32CubeIDE y la placa.

**Diseño:** `docs/diseno.md`, secciones 2, 4.6, 4.7, 4.8 y 5. Las cabeceras de ahí se copian **tal cual**.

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
  `<string.h>`, `"pantalla.h"` y `"ssd1306.h"`, y solo llama a las seis funciones `SSD1306_*`
  de la sección 4.6 del diseño.
- `pantalla` usa los tipos de `snake.h`, de Paula (su tarea 1). Si todavía no está en `main`,
  cópialo de la sección 4.5 del diseño **solo para probar y no lo subas**.
- La librería de la OLED se copia **sin cambios**, con su cabecera de licencia.
- Los píxeles van en `fake_pix[y][x]`: primero la fila y después la columna.
- Comentarios sin tildes, `cc -std=c99 -Wall -Wextra -Werror` sin avisos y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **Fila y columna al revés:** el píxel (x, y) es `fake_pix[y][x]`. Las casillas de las esquinas lo detectan (tarea 1).
2. **Casillas pegadas:** cada casilla usa 3 × 3 píxeles y el cuarto queda apagado; si no, dos segmentos seguidos no se distinguen (tarea 1).
3. **Puntos de 3 cifras:** el marcador se queda en 99 y no se descuadra (tarea 1).
4. **El cartel tapa el tablero:** lo que queda debajo se borra (tarea 2).
5. **Inclinación mantenida:** da un solo giro, y para dar otro hay que volver al centro (tarea 3).
6. **`-32768`:** el valor más negativo no puede desbordar las comparaciones (tarea 3).

---

### Tarea 1: librería de la OLED, OLED falsa y tablero

**Ficheros:**
- Copiar: `ssd1306.c` y `fonts.c` a `Snake/Core/Src/`, y `ssd1306.h` y `fonts.h` a
  `Snake/Core/Inc/`, desde el proyecto `STM32CubeIDE/OLED/abg_oled/Core` del repositorio de
  ejemplos del profesor (si no lo tienes, pídeselo a Erick).
- Crear: `sim/stub/ssd1306.h` y `sim/fake_ssd1306.c`
- Crear: `Snake/Core/Inc/pantalla.h`, `Snake/Core/Src/pantalla.c` y `sim/test_pantalla.c`

**Interfaces:**
- Consume: `snake_t` y `SIN_COMIDA` (de `snake.h`, de Paula). En la placa, `hi2c1`, que crea Erick en el proyecto base.
- Produce: `pantalla_init` y `pantalla_dibujar`, que llama Erick desde `juego.c`.

- [ ] **Paso 1: copiar la librería y hacer el commit**

```bash
git add Snake/Core/Src/ssd1306.c Snake/Core/Src/fonts.c Snake/Core/Inc/ssd1306.h Snake/Core/Inc/fonts.h
git commit -m "Añade la librería de la OLED de los ejemplos de clase"
```

- [ ] **Paso 2: escribir la OLED falsa**

`sim/stub/ssd1306.h` sustituye a la cabecera real en las pruebas. Declara lo mismo que la real
para las seis funciones que usa la pantalla (`SSD1306_Init`, `SSD1306_UpdateScreen`,
`SSD1306_Fill`, `SSD1306_DrawPixel`, `SSD1306_GotoXY` y `SSD1306_Puts`), además de
`SSD1306_COLOR_t`, `FontDef_t` y `extern FontDef_t Font_7x10;`, copiados de `ssd1306.h` y
`fonts.h`. **No** incluye `main.h`. Añade, solo para las pruebas:

```c
typedef struct { uint16_t x, y; char txt[32]; } fake_texto_t;
extern uint8_t      fake_pix[64][128];  /* [y][x]: 1 = blanco, 0 = negro      */
extern fake_texto_t fake_textos[16];    /* textos escritos desde el ultimo Fill */
extern int          fake_n_textos;
extern int          fake_n_updates;     /* veces que se ha llamado a UpdateScreen */
```

`sim/fake_ssd1306.c` define `Font_7x10 = {7, 10, 0}` y hace lo siguiente:
- `SSD1306_Init`: todo en negro, sin textos, y devuelve 1.
- `SSD1306_Fill(c)`: todos los píxeles del color `c` y **borra la lista de textos**.
- `SSD1306_DrawPixel(x, y, c)`: si `x < 128` e `y < 64`, `fake_pix[y][x] = (c == SSD1306_COLOR_WHITE)`; si no, nada.
- `SSD1306_GotoXY(x, y)`: guarda la posición.
- `SSD1306_Puts(str, font, c)`: apunta el texto con la posición guardada (no pinta píxeles),
  avanza la `x` en `strlen(str) · FontWidth` y devuelve 0.
- `SSD1306_UpdateScreen`: `fake_n_updates++`.

Los parámetros que no uses, márcalos con `(void)c;` para que no haya avisos.

- [ ] **Paso 3: escribir la prueba `test_pantalla`**

Escribe dos ayudas: `limpiar()`, que deja `g` a cero sin comida e `info` con
`tablero_visible = 1`, `comida_visible = 1` y `MSG_NINGUNO`, y `blancos(x0, y0, x1, y1)`, que
cuenta los píxeles blancos de un rectángulo (con los bordes incluidos). Casos, en este orden:
- `init`: pon `fake_pix` entero a 1 y `fake_n_updates = 0` → `pantalla_init()` devuelve 1, hay 1 update y todo está en negro.
- `marcador`: `limpiar()` y `pantalla_dibujar` → un update más y un único texto,
  `"J1 00  0-0  J2 00"`, en (4, 0). La fila `y = 10` tiene 128 píxeles blancos y de `y = 11` a `63` no hay ninguno.
- `j1`: `occ[0][0] = 1` → los 9 píxeles de (0..2, 12..14) blancos; (3,12), (0,15) y (3,15) negros.
- `j2`: `occ[12][31] = 2` → 8 blancos en (124..126, 60..62), y negros (125,61), que es el centro, (127,60) y (124,63).
- `comida`: comida en (10,5) → blancos (41,32), (40,33), (41,33), (42,33) y (41,34), y solo esos 5
  en (40..42, 32..34). Con `comida_visible = 0` → ninguno.
- `tablero_apagado`: `occ[0][0] = 1`, comida en (10,5) y `tablero_visible = 0` → nada blanco de
  `y = 11` a `63`, pero siguen la línea y el texto del marcador.
- `puntos`: `s[0].puntos = 7`, `s[1].puntos = 12` y victorias 1-0 → `"J1 07  1-0  J2 12"`. Con
  `s[0].puntos = 150` → `"J1 99  1-0  J2 12"`.
- `cuenta_pixeles`: J1 en (3,3), (4,3) y (5,3), J2 en (26,9), (27,9) y (28,9) y la comida en (0,0)
  → 56 píxeles blancos en el tablero (3·9 + 3·8 + 5).

- [ ] **Paso 4: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: error, porque todavía no existe `pantalla.c`.

- [ ] **Paso 5: escribir `pantalla.c`** (sin los carteles, que son la tarea 2)

Usa la cabecera de `docs/diseno.md`, sección 4.6, y sigue los pasos 1 a 4 y 6 de
`pantalla_dibujar`. Haz una función `celda(cx, cy, tipo)` que dibuje los 3 × 3 píxeles de una
casilla según el tipo (J1, J2 o comida), y escribe el marcador con `snprintf` en un `char txt[32]`.

- [ ] **Paso 6: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: `PANTALLA: todas las pruebas OK`.

- [ ] **Paso 7: commit**

```bash
git add sim/stub/ssd1306.h sim/fake_ssd1306.c Snake/Core/Inc/pantalla.h Snake/Core/Src/pantalla.c sim/test_pantalla.c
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
- `pulsa`: `MSG_PULSA` → 2 textos, el segundo `"PULSA EL AZUL"` en (19, 33). Blancos (14,26),
  (113,26), (14,49), (113,49), (60,26) y (14,40); negros (15,27) y (112,48). En el rectángulo
  (14..113, 26..49) hay exactamente 244 blancos, que es el borde (2·100 + 2·22).
- `tapa_el_tablero`: `occ[0][0] = 1`, `occ[5][5] = 1` y `MSG_GANA_J1` → la casilla (5,5),
  que cae debajo del cartel, queda en negro (0 blancos en (20..22, 32..34)), y la (0,0) se sigue viendo (9 blancos).
- `textos`: cada mensaje da su texto y su `x` en `y = 33`: `GANA J1` (40), `GANA J2` (40),
  `EMPATE` (43), `CAMPEON: J1` (26) y `CAMPEON: J2` (26).
- `con_tablero_apagado`: `tablero_visible = 0` y `MSG_EMPATE` → el cartel sale igual (`"EMPATE"` en (43, 33) y (14,26) blanco).

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: fallan los casos nuevos.

- [ ] **Paso 3: añadir el cartel a `pantalla_dibujar`**

Es el paso 5 de la sección 4.6: los textos en una tabla `const char *` indexada por
`mensaje_t`, el rectángulo con `SSD1306_DrawPixel` y el texto centrado con la fórmula del diseño.
`SSD1306_Puts` pide un `char *`, así que copia el texto a tu `char txt[32]` antes.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh pantalla`
Resultado esperado: `PANTALLA: todas las pruebas OK`.

- [ ] **Paso 5: commit**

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

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh inclinacion`
Resultado esperado: error, porque todavía no existe `inclinacion.c`.

- [ ] **Paso 3: escribir `inclinacion.c`**

Usa la cabecera de `docs/diseno.md`, sección 4.7. Pasa el valor a `int32_t` antes de comparar.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh inclinacion`
Resultado esperado: `INCLINACION: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Inc/inclinacion.h Snake/Core/Src/inclinacion.c sim/test_inclinacion.c
git commit -m "Añade el detector de inclinación con su prueba"
git pull --rebase && git push
```

---

### Tarea 4: ACEL y prueba en la placa

Empieza cuando esté en `main` el proyecto base de Erick (su tarea 0), porque hacen falta
`hspi1`, `hi2c1` y la etiqueta `ACEL_CS`.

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

Resultado esperado: sin errores ni avisos en tus ficheros.

- [ ] **Paso 3: probar en la placa** con un cambio **temporal** en `main.c`. Conecta la OLED
  (VCC a 3V, GND, SCL a PB6 y SDA a PB9). En `USER CODE BEGIN 2`, dibuja un tablero hecho a mano
  (J1 en (3..5, 3), J2 en (26..28, 9), la comida en (10,5), victorias 1-0 y `MSG_PULSA`) y guarda
  en variables globales lo que devuelven `pantalla_init()` y `acel_init()`. En el `while (1)`,
  copia `acel_leer()` a una variable global `volatile int16_t valor` cada 50 ms. Después, con el
  depurador y las *Live Expressions*, apunta el resultado de cada punto:
  - `pantalla_init()` da 1, y la OLED muestra `J1 00  1-0  J2 00`, la línea, las dos serpientes,
    la cruz de la comida y el cartel `PULSA EL AZUL`. Si da 0: revisa los cables y prueba la
    dirección `0x7A` en `SSD1306_I2C_ADDR`.
  - `acel_init()` da 1.
  - Con la placa plana, `valor` está cerca de 0. Inclinada unos 25° a la izquierda baja de -6000,
    y a la derecha sube de 6000. Si va al revés, `ACEL_SIGNO = -1`. Si no cambia al inclinarla a
    los lados pero sí hacia delante y atrás, `ACEL_EJE = 1`.

  Cuando acabes, deja `main.c` como estaba: `git checkout Snake/Core/Src/main.c`.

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
  y `bash sim/run.sh inclinacion`, una foto de la OLED y la gráfica o los valores del
  acelerómetro al inclinar la placa. Explica también la histéresis y por qué la OLED se prueba
  con una pantalla falsa. Pásaselo a Erick, que junta la memoria en Overleaf.

### Después: ampliación (cuando la base funcione en la placa)

**Sensibilidad de la inclinación:** tres niveles de umbral que se eligen en la ESPERA y se ven
en la pantalla. La concretamos entre los tres cuando el juego funcione, porque cambia el contrato.
