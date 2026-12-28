/* Prueba de antirrebote.c en el ordenador: bash sim/run.sh antirrebote */
#include <stdio.h>
#include "antirrebote.h"

static int fallos = 0;
#define CHECK(cond, caso, msg) do { if (!(cond)) { \
    printf("FALLO en %s: %s (linea %d)\n", caso, msg, __LINE__); fallos++; } } while (0)

int main(void)
{
  antirrebote_t a, b, c, d;

  /* caso "primera" */
  antirrebote_init(&a, 40);
  CHECK(antirrebote_aceptar(&a, 5) == 1, "primera", "la primera siempre vale");

  /* caso "rebotes" */
  CHECK(antirrebote_aceptar(&a, 10) == 0, "rebotes", "a los 5 ms es un rebote");
  CHECK(antirrebote_aceptar(&a, 30) == 0, "rebotes", "a los 25 ms es un rebote");
  CHECK(antirrebote_aceptar(&a, 44) == 0, "rebotes", "a los 39 ms es un rebote");

  /* caso "limite" */
  CHECK(antirrebote_aceptar(&a, 45) == 1, "limite", "a los 40 ms justos ya vale");

  /* caso "despues": ahora se cuenta desde 45 */
  CHECK(antirrebote_aceptar(&a, 84) == 0, "despues", "a los 39 ms de la segunda es un rebote");
  CHECK(antirrebote_aceptar(&a, 85) == 1, "despues", "a los 40 ms de la segunda vale");

  /* caso "desbordamiento": HAL_GetTick da la vuelta entre las dos */
  antirrebote_init(&b, 40);
  CHECK(antirrebote_aceptar(&b, 0xFFFFFFF0u) == 1, "desbordamiento", "la primera siempre vale");
  CHECK(antirrebote_aceptar(&b, 0x17u) == 0, "desbordamiento", "han pasado 39 ms");
  CHECK(antirrebote_aceptar(&b, 0x18u) == 1, "desbordamiento", "han pasado 40 ms");

  /* caso "independientes": cada boton lleva su cuenta y su tiempo */
  antirrebote_init(&c, 40);
  antirrebote_init(&d, 150);
  CHECK(antirrebote_aceptar(&c, 5) == 1, "independientes", "primera de c");
  CHECK(antirrebote_aceptar(&d, 100) == 1, "independientes", "primera de d");
  CHECK(antirrebote_aceptar(&c, 60) == 1, "independientes", "c no depende de d");
  CHECK(antirrebote_aceptar(&d, 200) == 0, "independientes", "d necesita 150 ms");
  CHECK(antirrebote_aceptar(&d, 250) == 1, "independientes", "d a los 150 ms vale");

  if (fallos) { printf("ANTIRREBOTE: %d fallos\n", fallos); return 1; }
  printf("ANTIRREBOTE: todas las pruebas OK\n");
  return 0;
}
