#ifndef ANTIRREBOTE_H
#define ANTIRREBOTE_H

#include <stdint.h>

typedef struct {
  uint32_t t_min;     /* ms minimos entre dos pulsaciones aceptadas */
  uint32_t t_ult;     /* instante (ms) de la ultima pulsacion aceptada */
  uint8_t  primera;   /* 1 hasta que se acepta la primera pulsacion */
} antirrebote_t;

void    antirrebote_init(antirrebote_t *a, uint32_t t_min_ms);
uint8_t antirrebote_aceptar(antirrebote_t *a, uint32_t ahora_ms);  /* 1 = pulsacion buena */

#endif
