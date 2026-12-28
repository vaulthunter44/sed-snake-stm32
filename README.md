# Snake de 2 jugadores

Trabajo final de microcontroladores de **Sistemas Electrónicos Digitales** (ETSIDI, curso 2026-27),
Grupo 05: Erick Mollinedo Lara, Paula Verdejo Rodríguez e Iker Muñoz Arriero.

Juego para la **STM32F407G-DISC1** con una pantalla **TFT a color de 4"** (ILI9488, 480 × 320): dos serpientes
avanzan a la vez y compiten por la comida. Cada jugador gira con dos botones, y el J1 también
inclinando la placa (acelerómetro LIS3DSH). Gana la partida el primero que gana 2 rondas, y los
LEDs de la placa llevan el marcador.

- Diseño y contrato entre módulos: [`docs/diseno.md`](docs/diseno.md)
- Normas del grupo: [`docs/normas.md`](docs/normas.md)
- Plan de cada integrante: [`docs/plan_erick.md`](docs/plan_erick.md), [`docs/plan_iker.md`](docs/plan_iker.md), [`docs/plan_paula.md`](docs/plan_paula.md)
- Problemas resueltos durante el trabajo: [`docs/problemas.md`](docs/problemas.md)

## Estructura

```
Snake/        proyecto de STM32CubeIDE (Core/Src y Core/Inc: un .c/.h por módulo)
sim/          pruebas en el ordenador (test_<modulo>.c), pantalla y HAL falsas, y run.sh
docs/         diseño, normas, planes y problemas resueltos
```

## Probar un módulo en el ordenador

```bash
xcode-select --install    # en Mac, una sola vez, si no hay compilador de C
bash sim/run.sh snake     # compila y ejecuta sim/test_snake.c
```

Para la placa, abre `Snake/` en STM32CubeIDE con *File → Import → Existing Projects into Workspace*.
