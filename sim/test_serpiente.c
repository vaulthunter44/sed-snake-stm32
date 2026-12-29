/* Prueba del modulo serpiente en el ordenador: bash sim/run.sh serpiente */
#include <stdio.h>
#include <string.h>
#include "serpiente.h"

static int fallos = 0;
#define CHECK(cond, caso, msg) do { if (!(cond)) { \
    printf("FALLO en %s: %s (linea %d)\n", caso, msg, __LINE__); fallos++; } } while (0)

static serp_t s;

/* 1 si el segmento i de t esta en (x, y) */
static int seg(const serp_t *t, uint16_t i, int x, int y)
{
  uint8_t a, b;
  serp_segmento(t, i, &a, &b);
  return a == x && b == y;
}

/* 1 si la casilla de delante de t es (x, y) */
static int delante(const serp_t *t, int x, int y)
{
  int16_t a, b;
  serp_delante(t, &a, &b);
  return a == x && b == y;
}

int main(void)
{
  int k;

  /* caso "iniciar" */
  memset(&s, 0xAB, sizeof s);
  serp_iniciar(&s, 5, 3, 0, 3);
  CHECK(s.n == 3 && s.cab == 2, "iniciar", "n = 3 y cab = 2");
  CHECK(s.dir == 0 && s.giro == 0 && s.puntos == 0, "iniciar", "dir, giro y puntos a 0");
  CHECK(seg(&s, 0, 5, 3) && seg(&s, 1, 4, 3) && seg(&s, 2, 3, 3), "iniciar", "mirando al este");
  serp_iniciar(&s, 26, 9, 2, 3);
  CHECK(seg(&s, 0, 26, 9) && seg(&s, 1, 27, 9) && seg(&s, 2, 28, 9), "iniciar", "mirando al oeste");
  serp_iniciar(&s, 10, 5, 3, 4);
  CHECK(s.n == 4 && s.cab == 3, "iniciar", "n = 4 y cab = 3");
  CHECK(seg(&s, 0, 10, 5) && seg(&s, 3, 10, 8), "iniciar", "mirando al norte");
  serp_iniciar(&s, 2, 8, 1, 2);
  CHECK(seg(&s, 0, 2, 8) && seg(&s, 1, 2, 7), "iniciar", "mirando al sur");

  /* caso "delante" */
  serp_iniciar(&s, 5, 3, 0, 3);
  CHECK(delante(&s, 6, 3), "delante", "este");
  serp_iniciar(&s, 0, 4, 2, 2);
  CHECK(delante(&s, -1, 4), "delante", "se sale por la izquierda");
  serp_iniciar(&s, 7, 0, 3, 2);
  CHECK(delante(&s, 7, -1), "delante", "se sale por arriba");
  serp_iniciar(&s, 31, 12, 1, 2);
  CHECK(delante(&s, 31, 13), "delante", "se sale por abajo");

  /* caso "girar" */
  serp_iniciar(&s, 5, 3, 0, 3);
  serp_girar(&s, -1);
  CHECK(s.dir == 0 && s.giro == -1 && delante(&s, 6, 3), "girar", "solo se guarda");
  serp_aplicar_giro(&s);
  CHECK(s.dir == 3 && s.giro == 0 && delante(&s, 5, 2), "girar", "a la izquierda: norte");
  serp_aplicar_giro(&s);
  CHECK(s.dir == 3, "girar", "se aplica una sola vez");
  serp_girar(&s, 1);
  serp_aplicar_giro(&s);
  CHECK(s.dir == 0, "girar", "3 + 1 da la vuelta a 0");

  /* caso "ultimo_giro" */
  serp_girar(&s, -1);
  serp_girar(&s, 1);
  serp_aplicar_giro(&s);
  CHECK(s.dir == 1, "ultimo_giro", "vale el ultimo");
  serp_girar(&s, 1);
  serp_girar(&s, 0);
  serp_aplicar_giro(&s);
  CHECK(s.dir == 1, "ultimo_giro", "el 0 borra el pendiente");

  /* caso "avanzar" */
  serp_iniciar(&s, 5, 3, 0, 3);
  serp_avanzar(&s, 6, 3, 0);
  CHECK(s.n == 3 && s.puntos == 0, "avanzar", "sin comer no crece");
  CHECK(seg(&s, 0, 6, 3) && seg(&s, 1, 5, 3) && seg(&s, 2, 4, 3), "avanzar", "se mueve entera");
  serp_avanzar(&s, 7, 3, 1);
  CHECK(s.n == 4 && s.puntos == 1, "avanzar", "al comer crece y suma un punto");
  CHECK(seg(&s, 0, 7, 3) && seg(&s, 3, 4, 3), "avanzar", "al comer la cola se queda");

  /* caso "vuelta" */
  serp_iniciar(&s, 10, 10, 0, 3);
  for (k = 1; k <= 600; k++) {
    serp_avanzar(&s, (uint8_t)(10 + k), 10, 0);
  }
  CHECK(s.cab == 90 && s.n == 3, "vuelta", "cab da la vuelta");
  CHECK(seg(&s, 0, 98, 10) && seg(&s, 1, 97, 10) && seg(&s, 2, 96, 10), "vuelta", "segmentos bien");

  if (fallos) { printf("SERPIENTE: %d fallos\n", fallos); return 1; }
  printf("SERPIENTE: todas las pruebas OK\n");
  return 0;
}
