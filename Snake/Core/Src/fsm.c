/* Maquina de estados de la partida: ESPERA, JUGANDO, FIN_RONDA y FIN_PARTIDA.
   No usa la HAL. Un evento que no toca en el estado actual no hace nada. */
#include "fsm.h"

void fsm_init(fsm_t *f)
{
  f->estado = E_ESPERA;
  f->victorias[0] = 0;
  f->victorias[1] = 0;
  f->ultimo = RES_SIGUE;
}

void fsm_inicio(fsm_t *f)
{
  if (f->estado == E_ESPERA) {
    f->estado = E_JUGANDO;
  }
}

void fsm_resultado(fsm_t *f, res_t r)
{
  if (f->estado != E_JUGANDO || r == RES_SIGUE) {
    return;
  }
  f->ultimo = r;
  if (r == RES_GANA_J1) {
    f->victorias[0]++;
  } else if (r == RES_GANA_J2) {
    f->victorias[1]++;
  }                                    /* el empate no suma */
  f->estado = E_FIN_RONDA;
}

void fsm_fin_animacion(fsm_t *f)
{
  switch (f->estado) {
    case E_FIN_RONDA:
      if (f->victorias[0] >= VICTORIAS_PARTIDA || f->victorias[1] >= VICTORIAS_PARTIDA) {
        f->estado = E_FIN_PARTIDA;
      } else {
        f->estado = E_ESPERA;
      }
      break;
    case E_FIN_PARTIDA:
      fsm_init(f);                     /* partida nueva: ESPERA y 0-0 */
      break;
    default:                           /* en ESPERA y JUGANDO no hay animacion */
      break;
  }
}
