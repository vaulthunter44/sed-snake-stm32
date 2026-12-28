/* Prueba de fsm.c en el ordenador: bash sim/run.sh fsm */
#include <stdio.h>
#include "fsm.h"

static int fallos = 0;
#define CHECK(cond, caso, msg) do { if (!(cond)) { \
    printf("FALLO en %s: %s (linea %d)\n", caso, msg, __LINE__); fallos++; } } while (0)

/* 1 si la maquina esta en el estado e con v1-v2 victorias */
static int esta(const fsm_t *f, estado_t e, uint8_t v1, uint8_t v2)
{
  return f->estado == e && f->victorias[0] == v1 && f->victorias[1] == v2;
}

int main(void)
{
  fsm_t f;

  fsm_init(&f);
  CHECK(esta(&f, E_ESPERA, 0, 0), "init", "empieza en ESPERA, 0-0");
  CHECK(f.ultimo == RES_SIGUE, "init", "ultimo = RES_SIGUE");

  fsm_resultado(&f, RES_GANA_J1);
  CHECK(esta(&f, E_ESPERA, 0, 0), "resultado_en_espera", "se ignora");

  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_ESPERA, 0, 0), "fin_en_espera", "se ignora");

  fsm_inicio(&f);
  CHECK(esta(&f, E_JUGANDO, 0, 0), "empezar", "el azul empieza la ronda");

  fsm_inicio(&f);
  CHECK(esta(&f, E_JUGANDO, 0, 0), "inicio_jugando", "el azul se ignora jugando");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_JUGANDO, 0, 0), "inicio_jugando", "fin_animacion se ignora jugando");

  fsm_resultado(&f, RES_SIGUE);
  CHECK(esta(&f, E_JUGANDO, 0, 0), "sigue", "sin choque se sigue jugando");

  fsm_resultado(&f, RES_GANA_J1);
  CHECK(esta(&f, E_FIN_RONDA, 1, 0), "gana_j1", "FIN_RONDA, 1-0");
  CHECK(f.ultimo == RES_GANA_J1, "gana_j1", "ultimo = RES_GANA_J1");

  fsm_inicio(&f);
  CHECK(esta(&f, E_FIN_RONDA, 1, 0), "fin_ronda_ignora", "el azul se ignora");
  fsm_resultado(&f, RES_GANA_J2);
  CHECK(esta(&f, E_FIN_RONDA, 1, 0), "fin_ronda_ignora", "otro resultado se ignora");
  CHECK(f.ultimo == RES_GANA_J1, "fin_ronda_ignora", "ultimo no cambia");

  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_ESPERA, 1, 0), "a_espera", "vuelve a ESPERA con 1-0");

  fsm_inicio(&f);
  fsm_resultado(&f, RES_EMPATE);
  CHECK(esta(&f, E_FIN_RONDA, 1, 0), "empate", "el empate no suma");
  CHECK(f.ultimo == RES_EMPATE, "empate", "ultimo = RES_EMPATE");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_ESPERA, 1, 0), "empate", "vuelve a ESPERA con 1-0");

  fsm_inicio(&f);
  fsm_resultado(&f, RES_GANA_J1);
  CHECK(esta(&f, E_FIN_RONDA, 2, 0), "gana_partida", "FIN_RONDA, 2-0");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_FIN_PARTIDA, 2, 0), "gana_partida", "con 2 victorias, FIN_PARTIDA");
  fsm_inicio(&f);
  CHECK(esta(&f, E_FIN_PARTIDA, 2, 0), "gana_partida", "el azul se ignora");
  fsm_resultado(&f, RES_GANA_J2);
  CHECK(esta(&f, E_FIN_PARTIDA, 2, 0), "gana_partida", "otro resultado se ignora");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_ESPERA, 0, 0), "gana_partida", "partida nueva, 0-0");
  CHECK(f.ultimo == RES_SIGUE, "gana_partida", "ultimo = RES_SIGUE");

  /* caso "gana_j2": J2, J1 y J2 */
  fsm_inicio(&f);
  fsm_resultado(&f, RES_GANA_J2);
  CHECK(esta(&f, E_FIN_RONDA, 0, 1), "gana_j2", "primera ronda, 0-1");
  fsm_fin_animacion(&f);
  fsm_inicio(&f);
  fsm_resultado(&f, RES_GANA_J1);
  CHECK(esta(&f, E_FIN_RONDA, 1, 1), "gana_j2", "segunda ronda, 1-1");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_ESPERA, 1, 1), "gana_j2", "con 1-1 se sigue");
  fsm_inicio(&f);
  fsm_resultado(&f, RES_GANA_J2);
  CHECK(esta(&f, E_FIN_RONDA, 1, 2), "gana_j2", "tercera ronda, 1-2");
  fsm_fin_animacion(&f);
  CHECK(esta(&f, E_FIN_PARTIDA, 1, 2), "gana_j2", "J2 gana la partida");

  if (fallos) { printf("FSM: %d fallos\n", fallos); return 1; }
  printf("FSM: todas las pruebas OK\n");
  return 0;
}
