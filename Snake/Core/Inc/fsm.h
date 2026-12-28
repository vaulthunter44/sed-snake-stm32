#ifndef FSM_H
#define FSM_H

#include <stdint.h>
#include "snake.h"                     /* res_t */

#define VICTORIAS_PARTIDA 2

typedef enum { E_ESPERA, E_JUGANDO, E_FIN_RONDA, E_FIN_PARTIDA } estado_t;

typedef struct {
  estado_t estado;
  uint8_t  victorias[2];               /* rondas ganadas por J1 y J2 */
  res_t    ultimo;                     /* como acabo la ultima ronda */
} fsm_t;

void fsm_init(fsm_t *f);               /* ESPERA, 0-0, ultimo = RES_SIGUE */
void fsm_inicio(fsm_t *f);             /* boton azul */
void fsm_resultado(fsm_t *f, res_t r); /* resultado de cada paso */
void fsm_fin_animacion(fsm_t *f);      /* ha acabado el parpadeo */

#endif
