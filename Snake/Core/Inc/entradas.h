#ifndef ENTRADAS_H
#define ENTRADAS_H

#include <stdint.h>

void    entradas_init(void);               /* antirrebotes a cero y nada pendiente */
int8_t  entradas_coger_giro(uint8_t jug);  /* -1, 0 o +1; lo deja a 0 */
uint8_t entradas_coger_inicio(void);       /* 1 si se ha pulsado el azul; lo deja a 0 */
void    entradas_borrar(void);             /* descarta todo lo pendiente */

#endif
