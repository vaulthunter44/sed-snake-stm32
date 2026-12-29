/* Una serpiente guardada como cola circular. No sabe nada del tablero. */
#include "serpiente.h"

/* Cuanto cambian x e y al avanzar: este, sur, oeste, norte */
static const int8_t DX[4] = { 1, 0, -1, 0 };
static const int8_t DY[4] = { 0, 1, 0, -1 };

/* Posicion en x[] e y[] del segmento i (0 = cabeza) */
static uint16_t indice(const serp_t *s, uint16_t i)
{
  return (uint16_t)((s->cab - i) & (LMAX - 1));
}

void serp_iniciar(serp_t *s, uint8_t x, uint8_t y, uint8_t dir, uint16_t n)
{
  uint16_t i;

  s->cab = (uint16_t)(n - 1);
  s->n = n;
  s->dir = dir;
  s->giro = 0;
  s->puntos = 0;
  for (i = 0; i < n; i++) {                /* el cuerpo queda detras de la cabeza */
    s->x[indice(s, i)] = (uint8_t)(x - i * DX[dir]);
    s->y[indice(s, i)] = (uint8_t)(y - i * DY[dir]);
  }
}

void serp_girar(serp_t *s, int8_t giro)
{
  s->giro = giro;                          /* si habia otro pendiente, lo cambia */
}

void serp_aplicar_giro(serp_t *s)
{
  s->dir = (uint8_t)((s->dir + s->giro) & 3);   /* & 3: modulo 4 */
  s->giro = 0;
}

void serp_delante(const serp_t *s, int16_t *x, int16_t *y)
{
  *x = (int16_t)(s->x[s->cab] + DX[s->dir]);    /* puede ser -1: fuera del tablero */
  *y = (int16_t)(s->y[s->cab] + DY[s->dir]);
}

void serp_segmento(const serp_t *s, uint16_t i, uint8_t *x, uint8_t *y)
{
  *x = s->x[indice(s, i)];
  *y = s->y[indice(s, i)];
}

void serp_avanzar(serp_t *s, uint8_t x, uint8_t y, uint8_t come)
{
  s->cab = (uint16_t)((s->cab + 1) & (LMAX - 1));
  s->x[s->cab] = x;
  s->y[s->cab] = y;
  if (come) {                              /* crece: la cola se queda */
    s->n++;
    s->puntos++;
  }
}
