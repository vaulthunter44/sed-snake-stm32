#!/bin/bash
# Compila con el compilador del ordenador (cc) la prueba de un modulo sin HAL
# y la ejecuta. No hace falta la placa.
#   Uso: bash sim/run.sh <modulo>   (snake, pantalla, inclinacion, antirrebote, fsm)
# sim/stub va primero en los -I: asi la pantalla usa el ili9341.h de pruebas.
set -e
cd "$(dirname "$0")/.."

m="$1"
if [ -z "$m" ]; then
  echo "Uso: bash sim/run.sh <modulo>   (snake, pantalla, inclinacion, antirrebote, fsm)"
  exit 1
fi
if ! command -v cc >/dev/null; then
  echo "No hay compilador de C. En Mac: xcode-select --install"
  exit 1
fi

# Ficheros extra que necesita cada prueba
case "$m" in
  pantalla)                         extra="sim/fake_ili9341.c Snake/Core/Src/fonts.c" ;;
  snake|inclinacion|antirrebote|fsm) extra="" ;;
  *) echo "Modulo desconocido: $m"; exit 1 ;;
esac

mkdir -p sim/build
cc -std=c99 -Wall -Wextra -Werror -I sim/stub -I Snake/Core/Inc \
   "Snake/Core/Src/$m.c" $extra "sim/test_$m.c" -o "sim/build/test_$m"
"sim/build/test_$m"
