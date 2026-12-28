/* Antirrebote por software. Hay un antirrebote_t por boton. No usa la HAL:
   el instante actual (HAL_GetTick) se lo pasa quien lo llama. */
#include "antirrebote.h"

void antirrebote_init(antirrebote_t *a, uint32_t t_min_ms)
{
  a->t_min = t_min_ms;
  a->t_ult = 0;
  a->primera = 1;
}

uint8_t antirrebote_aceptar(antirrebote_t *a, uint32_t ahora_ms)
{
  /* La resta en uint32_t tambien vale cuando HAL_GetTick da la vuelta */
  if (!a->primera && (uint32_t)(ahora_ms - a->t_ult) < a->t_min) {
    return 0;   /* rebote: no se cambia nada */
  }
  a->primera = 0;
  a->t_ult = ahora_ms;
  return 1;
}
