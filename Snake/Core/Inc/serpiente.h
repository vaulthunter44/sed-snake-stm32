#ifndef SERPIENTE_H
#define SERPIENTE_H

#include <stdint.h>

#define LMAX  512   /* segmentos que caben en la cola circular (potencia de 2) */

typedef struct {
  uint8_t  x[LMAX], y[LMAX];  //cola circular de segmentos                  
  uint16_t cab;               // indice de la cabeza en x[] e y[]             
  uint16_t n;                 // longitud (numero de segmentos)               
  uint8_t  dir;               // 0 = este, 1 = sur, 2 = oeste, 3 = norte      
  int8_t   giro;              // giro pendiente: -1 izquierda, 0 nada, +1 dcha
  uint16_t puntos;            // comidas en esta ronda                        
} serp_t;

void serp_iniciar(serp_t *s, uint8_t x, uint8_t y, uint8_t dir, uint16_t n);
void serp_girar(serp_t *s, int8_t giro);
void serp_aplicar_giro(serp_t *s);
void serp_delante(const serp_t *s, int16_t *x, int16_t *y);
void serp_segmento(const serp_t *s, uint16_t i, uint8_t *x, uint8_t *y);
void serp_avanzar(serp_t *s, uint8_t x, uint8_t y, uint8_t come);

#endif
