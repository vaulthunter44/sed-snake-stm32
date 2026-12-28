#!/bin/bash
# Compila con el compilador del ordenador (cc) la prueba de un modulo y la
# ejecuta. No hace falta la placa.
#   Uso: bash sim/run.sh <modulo>   (serpiente, comida, snake, pantalla, inclinacion, antirrebote, fsm, ili9488)
# sim/stub va primero en los -I: asi la pantalla usa el ili9488.h de pruebas.
# La libreria ili9488 usa la HAL: se prueba con la HAL falsa de sim/hal.
set -e
cd "$(dirname "$0")/.."

m="$1"
if [ -z "$m" ]; then
  echo "Uso: bash sim/run.sh <modulo>   (serpiente, comida, snake, pantalla, inclinacion, antirrebote, fsm, ili9488)"
  exit 1
fi
if ! command -v cc >/dev/null; then
  echo "No hay compilador de C. En Mac: xcode-select --install"
  exit 1
fi

# Carpetas de cabeceras y ficheros extra que necesita cada prueba
inc="-I sim/stub -I Snake/Core/Inc"
case "$m" in
  pantalla)                         extra="sim/fake_ili9488.c Snake/Core/Src/fonts.c" ;;
  ili9488)                          extra="sim/hal/hal_falsa.c Snake/Core/Src/fonts.c"
                                    inc="-I sim/hal -I Snake/Core/Inc" ;;
  snake)                            extra="Snake/Core/Src/serpiente.c Snake/Core/Src/comida.c" ;;
  serpiente|comida|inclinacion|antirrebote|fsm) extra="" ;;
  *) echo "Modulo desconocido: $m"; exit 1 ;;
esac

mkdir -p sim/build
cc -std=c99 -Wall -Wextra -Werror $inc \
   "Snake/Core/Src/$m.c" $extra "sim/test_$m.c" -o "sim/build/test_$m"
"sim/build/test_$m"
