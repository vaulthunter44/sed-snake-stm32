# Plan de Erick · proyecto base, ENTRADAS, FSM y JUEGO

> **Cómo usar este plan:** es el plan de **Erick Mollinedo Lara**. Se hace tarea por tarea
> y en orden, marcando las casillas (`- [ ]` → `- [x]`). Cada tarea termina con un commit de
> Erick. Las normas del grupo están en `docs/normas.md`. No toques ficheros de Iker ni de Paula.

**Objetivo:** dejar el proyecto de STM32CubeIDE listo para todos, hacer la parte de control
(botones y máquina de estados) y juntar todo en el bucle del juego para probarlo en la placa.

**Arquitectura:** la tarea 0 crea el proyecto con los periféricos, que usan los demás en la
placa. Las tareas 1 y 2 son independientes del resto. La tarea 3 necesita los módulos de Iker
y de Paula ya subidos a `main`.

**Herramientas:** C99, `cc` (`bash sim/run.sh <modulo>`), git, GitHub, STM32CubeIDE y la placa STM32F407G-DISC1.

**Diseño:** `docs/diseno.md`, secciones 2, 3, 4.0 a 4.4 y 5. Las cabeceras de ahí se copian **tal cual**.

## Restricciones globales

- `antirrebote.c` y `fsm.c` no usan la HAL; `entradas.c` y `juego.c` sí.
- Solo `entradas.c` define `HAL_GPIO_EXTI_Callback`, y solo `juego.c` define `HAL_TIM_PeriodElapsedCallback`.
- Las variables que tocan las interrupciones son `volatile`, y se leen y borran entre
  `__disable_irq()` y `__enable_irq()`. En las interrupciones no hay `HAL_Delay`.
- Placa STM32F407G-DISC1 a 168 MHz, con `HSE_VALUE = 8000000`.
- Comentarios sin tildes, sin avisos al compilar y prueba con `CHECK` (diseño, sección 5).
- Cada problema que se resuelva se apunta en `docs/problemas.md`. Es el apartado «Problemas
  resueltos» de la memoria y de la presentación.
- Tu prototipo de noviembre (fuera del repo, para la F411) tiene un `juego.c` con la misma
  estructura (TIM3 monoestable, parpadeos y LEDs). Sirve de punto de partida para la tarea 3,
  pero adaptado a este contrato.

## Puntos delicados (cada uno tiene su prueba en la tarea indicada)

1. **`HSE_VALUE` a 25 MHz:** si sale así, todos los tiempos van más lentos (tarea 0).
2. **`HAL_GetTick()` da la vuelta:** el antirrebote tiene que restar en `uint32_t` (tarea 1).
3. **Rebotes del botón azul al soltar:** solo cuenta si el pin está a nivel alto (tarea 1).
4. **Eventos fuera de su estado:** el azul durante la partida o un resultado en la ESPERA no hacen nada (tarea 2).
5. **El empate no suma:** nadie gana la ronda (tarea 2).

---

### Tarea 0: proyecto base de STM32CubeIDE

Se hace a mano en STM32CubeIDE (en el laboratorio o en un ordenador que lo tenga instalado).

**Ficheros:**
- Crear: la carpeta `Snake/` entera (`.project`, `.cproject`, `.mxproject`, `Snake.ioc`, `Core/`, `Drivers/`, `Startup` y los `.ld`)

**Interfaces:**
- Produce: `hspi1` (en `spi.c/h`), `hi2c1` (en `i2c.c/h`), `htim2` y `htim3` (en `tim.c/h`) y
  las etiquetas de los pines en `main.h`, todo según la sección 4.0 del diseño.

- [ ] **Paso 1: crear el proyecto.** *File → New → STM32 Project → Board Selector*:
  `STM32F407G-DISC1`. De nombre, `Snake`, en el workspace de siempre (fuera del repo). Cuando
  pregunte *Initialize all peripherals with their default Mode?*, responde **No**.
- [ ] **Paso 2: configurar el `.ioc`** con la tabla de la sección 4.0:
  - PE7 a PE10: *GPIO_EXTI*, *External Interrupt Mode with Falling edge trigger detection*, *Pull-up*.
  - PA0: *GPIO_EXTI0*, flanco de subida, *No pull-up and no pull-down*.
  - PD12 a PD15 y PE3: *GPIO_Output*; PE3 con *Output level High*.
  - Las etiquetas (clic derecho → *Enter User Label*): `BTN_J1_IZQ`, `BTN_J1_DER`, `BTN_J2_IZQ`,
    `BTN_J2_DER`, `BTN_INICIO`, `LED_VERDE`, `LED_NARANJA`, `LED_ROJO`, `LED_AZUL` y `ACEL_CS`.
  - SPI1: *Full-Duplex Master*, *Prescaler* 16, *CPOL Low*, *CPHA 1 Edge*, *NSS* por software (*Disable*).
  - I2C1: *I2C*, *Fast Mode*, 400 kHz, con SCL en PB6 y SDA en **PB9**.
  - TIM2: *Internal Clock*, *Prescaler* `84-1` y *Counter Period* `4294967295`.
  - TIM3: *Internal Clock*, *Prescaler* `8400-1` y *Counter Period* `9999`, con *TIM3 global interrupt* en el NVIC.
  - NVIC: *EXTI line0*, *EXTI line[9:5]* y *EXTI line[15:10]*.
  - RCC: *HSE* con *Crystal/Ceramic Resonator*. En *Clock Configuration*: entrada de 8 MHz, PLL
    desde HSE, HCLK = 168 MHz, APB1 = 42 MHz y APB2 = 84 MHz.
  - *Project Manager → Code Generator*: marca *Generate peripheral initialization as a pair of '.c/.h' files per peripheral*.
- [ ] **Paso 3: generar el código y comprobar el reloj.** En `Core/Inc/stm32f4xx_hal_conf.h`,
  `HSE_VALUE` tiene que valer `8000000`. Si vale `25000000`, cámbialo en el `.ioc` (*RCC → HSE*
  a 8 MHz) y genera otra vez.
- [ ] **Paso 4: prueba de humo.** En `main.c`, en `USER CODE BEGIN 3`, haz parpadear `LED_VERDE`
  cada 500 ms con `HAL_GPIO_TogglePin` y `HAL_Delay(500)`. Compila y ejecútalo en la placa.
  Resultado esperado: el LED verde cambia dos veces por segundo, cronometrado: si va 3 veces
  más lento, el reloj está mal.
- [ ] **Paso 5: llevar el proyecto al repo.** Copia la carpeta del proyecto, **sin** `Debug/`, a
  `Snake/` dentro del repo. Si Iker o Paula ya han subido ficheros a `Snake/Core`, se
  conservan, porque CubeIDE no genera ficheros con esos nombres. Quita el proyecto del
  workspace (*Delete*, marcando *Delete project contents on disk* solo si ya está copiado) e
  impórtalo desde el repo con *File → Import → Existing Projects into Workspace*, **sin**
  marcar *Copy projects into workspace*. Compila otra vez desde ahí.
- [ ] **Paso 6: commit**

```bash
git add Snake
git status --short      # no tiene que salir nada de Debug/
git commit -m "Añade el proyecto base de STM32CubeIDE para la F407"
git pull --rebase && git push
```

---

### Tarea 1: ANTIRREBOTE y ENTRADAS

**Ficheros:**
- Crear: `Snake/Core/Inc/antirrebote.h`, `Snake/Core/Src/antirrebote.c` y `sim/test_antirrebote.c`
- Crear: `Snake/Core/Inc/entradas.h` y `Snake/Core/Src/entradas.c`

**Interfaces:**
- Consume: las etiquetas `BTN_*` de `main.h` (tarea 0) y `HAL_GetTick()`.
- Produce: `entradas_coger_giro`, `entradas_coger_inicio` y `entradas_borrar`, que usa `juego.c` (tarea 3).

- [ ] **Paso 1: escribir la prueba `test_antirrebote`**

Casos, en este orden (cada número es el `ahora_ms` de una llamada a `antirrebote_aceptar`):
- `primera`: antirrebote `a` de 40 ms; 5 → 1 (la primera siempre vale).
- `rebotes`: 10, 30 y 44 → 0, 0 y 0.
- `limite`: 45 → 1 (45 - 5 = 40, que ya basta).
- `despues`: 84 → 0 y 85 → 1.
- `desbordamiento`: antirrebote `b` de 40 ms; `0xFFFFFFF0` → 1, `0x17` → 0 (han pasado 39 ms) y `0x18` → 1 (40 ms).
- `independientes`: `c` de 40 ms y `d` de 150 ms. `c` con 5 → 1, `d` con 100 → 1, `c` con 60 → 1,
  `d` con 200 → 0 y `d` con 250 → 1.

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh antirrebote`
Resultado esperado: error, porque todavía no existe `antirrebote.c`.

- [ ] **Paso 3: escribir `antirrebote.c`** con la cabecera de la sección 4.1.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh antirrebote`
Resultado esperado: `ANTIRREBOTE: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Inc/antirrebote.h Snake/Core/Src/antirrebote.c sim/test_antirrebote.c
git commit -m "Añade el antirrebote por software con su prueba"
git pull --rebase && git push
```

- [ ] **Paso 6: escribir `entradas.c`** con la cabecera de la sección 4.2. Usa una tabla de
  botones `{pin, jugador, giro}` y un `antirrebote_t` por botón, para no repetir código.
  `HAL_GPIO_EXTI_Callback` mira qué pin ha saltado, pasa por su antirrebote y guarda el giro o
  el inicio en variables `volatile`. Las funciones `entradas_coger_*` los leen y borran con las
  interrupciones desactivadas.

- [ ] **Paso 7: probar en la placa** con un cambio **temporal** en `main.c`: en el `while (1)`,
  cada giro cambia un LED (J1 izquierda → verde, J1 derecha → naranja, J2 izquierda → rojo,
  J2 derecha → azul) y el azul los apaga todos. Resultado esperado: cada pulsación cambia su LED
  **una sola vez** (sin rebotes), aunque se mantenga pulsado, y el azul no hace nada al soltarlo.
  Después, deja `main.c` como estaba.

- [ ] **Paso 8: commit**

```bash
git add Snake/Core/Inc/entradas.h Snake/Core/Src/entradas.c
git commit -m "Añade las entradas de los botones con EXTI"
git pull --rebase && git push
```

---

### Tarea 2: FSM

**Ficheros:**
- Crear: `Snake/Core/Inc/fsm.h`, `Snake/Core/Src/fsm.c` y `sim/test_fsm.c`

**Interfaces:**
- Consume: `res_t` (de `snake.h`, de Paula). Si todavía no está en `main`, cópialo de la
  sección 4.5 del diseño **solo para probar y no lo subas**.
- Produce: `fsm_t` y sus funciones, que usa `juego.c` (tarea 3).

- [ ] **Paso 1: escribir la prueba `test_fsm`**

El estado se escribe como (estado, victorias J1-J2). Casos, en este orden:
- `init`: (ESPERA, 0-0) y `ultimo = RES_SIGUE`.
- `resultado_en_espera`: `fsm_resultado(RES_GANA_J1)` → sigue (ESPERA, 0-0).
- `fin_en_espera`: `fsm_fin_animacion` → sigue en ESPERA.
- `empezar`: `fsm_inicio` → (JUGANDO, 0-0).
- `inicio_jugando`: otro `fsm_inicio` → sigue en JUGANDO; `fsm_fin_animacion` → sigue en JUGANDO.
- `sigue`: `fsm_resultado(RES_SIGUE)` → sigue (JUGANDO, 0-0).
- `gana_j1`: `fsm_resultado(RES_GANA_J1)` → (FIN_RONDA, 1-0) y `ultimo = RES_GANA_J1`.
- `fin_ronda_ignora`: `fsm_inicio` y `fsm_resultado(RES_GANA_J2)` → sigue (FIN_RONDA, 1-0).
- `a_espera`: `fsm_fin_animacion` → (ESPERA, 1-0).
- `empate`: inicio y `RES_EMPATE` → (FIN_RONDA, 1-0) y `ultimo = RES_EMPATE`; fin → (ESPERA, 1-0).
- `gana_partida`: inicio y `RES_GANA_J1` → (FIN_RONDA, 2-0); fin → (FIN_PARTIDA, 2-0); inicio y
  `RES_GANA_J2` → sigue (FIN_PARTIDA, 2-0); fin → (ESPERA, 0-0) y `ultimo = RES_SIGUE`.
- `gana_j2`: tres rondas, J2, J1 y J2 (inicio, resultado y fin) → después del tercer resultado,
  (FIN_RONDA, 1-2); fin → (FIN_PARTIDA, 1-2).

- [ ] **Paso 2: ejecutarla y ver que falla**

Ejecuta: `bash sim/run.sh fsm`
Resultado esperado: error, porque todavía no existe `fsm.c`.

- [ ] **Paso 3: escribir `fsm.c`**

Usa la cabecera y la tabla de la sección 4.3. Cada función mira el estado actual con un `switch`
(o un `if`), y no hace nada si el evento no toca en ese estado.

- [ ] **Paso 4: ejecutarla y ver que pasa**

Ejecuta: `bash sim/run.sh fsm`
Resultado esperado: `FSM: todas las pruebas OK`.

- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Inc/fsm.h Snake/Core/Src/fsm.c sim/test_fsm.c
git commit -m "Añade la máquina de estados del juego con su prueba"
git pull --rebase && git push
```

---

### Tarea 3: JUEGO y prueba en la placa

Empieza cuando estén en `main` los módulos de Paula (`snake`) y de Iker (`pantalla`,
`inclinacion` y `acel`), todos con su prueba en verde.

**Ficheros:**
- Crear: `Snake/Core/Inc/juego.h` y `Snake/Core/Src/juego.c`
- Modificar: `Snake/Core/Src/main.c` (solo dentro de los `USER CODE`)

**Interfaces:**
- Consume: todos los módulos de la sección 4 del diseño.
- Produce: `juego_run`, que llama `main.c`.

- [ ] **Paso 1: escribir `juego.c`** siguiendo la sección 4.4:
  - `temporizador_ms(ms)` con TIM3 monoestable (10 ticks por ms) y `flag_timeout` desde
    `HAL_TIM_PeriodElapsedCallback`, como en la P4.
  - Arranque: TIM2 en marcha, `pantalla_init`, `acel_init` (si da 0, el J1 solo usa botones),
    `inclinacion_init(&det, ACEL_UMBRAL_ALTO, ACEL_UMBRAL_BAJO)`, `entradas_init`, `fsm_init` y entrar en ESPERA.
  - Bucle con un `switch` sobre `f.estado`:
    - ESPERA: si `entradas_coger_inicio()`, la semilla `srand` con el contador de TIM2 (solo la
      primera vez), `fsm_inicio` y `temporizador_ms(PERIODO_MS)`.
    - JUGANDO: en cada timeout, giros de `entradas` → `snake_girar`, `snake_paso(&g, rand())` →
      `fsm_resultado`. Cada 10 ms, `inclinacion_evento(&det, acel_leer())` y, si no da 0, `snake_girar(&g, 0, ...)`.
    - FIN_RONDA: 8 cambios de `tablero_visible` cada 150 ms y después `fsm_fin_animacion`.
    - FIN_PARTIDA: 8 cambios de los LEDs cada 150 ms y después `fsm_fin_animacion`.
  - Cada vez que se entra en ESPERA: `snake_reiniciar`, `snake_poner_comida(&g, rand())` y `entradas_borrar`.
  - Rellenar `pantalla_info_t` y los LEDs con la tabla de la sección 4.4, y llamar a
    `pantalla_dibujar` solo cuando algo haya cambiado.
- [ ] **Paso 2: llamarlo desde `main.c`.** `#include "juego.h"` en `USER CODE BEGIN Includes`, y
  `juego_run();` en `USER CODE BEGIN 2`. Quita el parpadeo de la tarea 0.
- [ ] **Paso 3: compilar** en STM32CubeIDE. Resultado esperado: sin errores ni avisos.
- [ ] **Paso 4: probar en la placa** y apuntar el resultado de cada punto:
  - Al encender o con RESET: el tablero inicial (J1 a la izquierda, J2 a la derecha), la comida
    parpadeando, el cartel `PULSA EL AZUL` y los LEDs apagados.
  - Azul: las dos serpientes empiezan a avanzar, un paso cada 200 ms.
  - Botones: cada pulsación gira una vez a su lado; mantenerlo pulsado no repite.
  - Inclinar la placa: el J1 gira una vez; para volver a girar hay que ponerla plana.
  - Comer: la serpiente crece y su número del marcador sube.
  - Chocar con la pared, con un cuerpo o cabeza con cabeza: el tablero parpadea, sale
    `GANA J1`, `GANA J2` o `EMPATE`, y se enciende el LED que toca (ninguno si es empate).
  - Segunda victoria de un jugador: `CAMPEON: J1` o `CAMPEON: J2`, los LEDs parpadean y se vuelve a 0-0 con `PULSA EL AZUL`.
  - Sin acelerómetro (si `acel_init` falla): se juega igual con los botones.
- [ ] **Paso 5: commit**

```bash
git add Snake/Core/Inc/juego.h Snake/Core/Src/juego.c Snake/Core/Src/main.c
git commit -m "Junta todos los módulos en el bucle del juego"
git pull --rebase && git push
```

---

### Tarea 4: memoria

- [ ] Monta la memoria en Overleaf (con el preámbulo de las memorias de las prácticas):
  introducción, requisitos de la propuesta y cambios (placa y pantalla, sección 7 del diseño),
  diagrama de bloques (sección 3), tus apartados (proyecto base y periféricos, ENTRADAS con el
  antirrebote, FSM con su diagrama de estados, JUEGO y la prueba en la placa) y los apartados que
  te pasen Iker y Paula. Al final, las 3 mejoras (las ampliaciones) y los 3 problemas resueltos
  (de `docs/problemas.md`).

### Después: ampliación (cuando la base funcione en la placa)

**Velocidad creciente:** el periodo baja 10 ms por cada comida (de las dos serpientes), hasta
90 ms. Va en una función nueva de `fsm`, con su prueba: cuidado con que la resta no dé la vuelta
en un `unsigned`. La concretamos entre los tres, junto con las ampliaciones de Iker y Paula.
