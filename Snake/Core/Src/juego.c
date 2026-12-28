/* Bucle principal del juego. Junta las entradas, el acelerometro, la serpiente,
   la maquina de estados y la pantalla.
     TIM3: temporizador monoestable para el paso del juego y los parpadeos.
     TIM2: cronometro de 1 us para la semilla de rand() y el parpadeo de la comida. */
#include <stdlib.h>
#include "main.h"
#include "tim.h"
#include "snake.h"
#include "pantalla.h"
#include "inclinacion.h"
#include "acel.h"
#include "entradas.h"
#include "fsm.h"
#include "juego.h"

#define PERIODO_MS          200U   /* un paso de las serpientes                 */
#define T_PARPADEO_MS       150U
#define N_PARPADEOS           8U   /* par: al acabar todo queda encendido       */
#define T_ACEL_MS            10U   /* cada cuanto se lee el acelerometro        */
#define BIT_COMIDA           18U   /* bit de TIM2 que cambia cada 262 ms        */
#define TIM3_TICKS_POR_MS    10U   /* TIM3 cuenta a 10 kHz                      */

static snake_t       g;
static fsm_t         f;
static inclinacion_t det;

static uint8_t  acel_ok;           /* 0: el J1 juega solo con los botones       */
static uint32_t t_acel;            /* ultima lectura del acelerometro           */
static uint8_t  semilla_ok;        /* 1 cuando ya se ha llamado a srand         */
static uint8_t  tablero_visible;   /* parpadeo del fin de ronda                 */
static uint8_t  leds_visibles;     /* parpadeo del fin de partida               */
static uint8_t  n_parpadeos;       /* cambios que lleva el parpadeo             */

static volatile uint8_t flag_timeout;

/* ------------------------------------------------------------ Temporizador */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM3) {
    HAL_TIM_Base_Stop_IT(&htim3);          /* monoestable: salta una sola vez */
    flag_timeout = 1;
  }
}

static void temporizador_ms(uint32_t ms)
{
  HAL_TIM_Base_Stop_IT(&htim3);
  __HAL_TIM_SET_COUNTER(&htim3, 0);
  __HAL_TIM_SET_AUTORELOAD(&htim3, ms * TIM3_TICKS_POR_MS - 1U);
  __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_UPDATE);
  flag_timeout = 0;
  HAL_TIM_Base_Start_IT(&htim3);
}

/* 1 si ha acabado el tiempo; lo deja a 0 */
static uint8_t coger_timeout(void)
{
  uint8_t t;

  __disable_irq();
  t = flag_timeout;
  flag_timeout = 0;
  __enable_irq();
  return t;
}

/* ----------------------------------------------------------------- Salidas */

static void escribir_led(GPIO_TypeDef *puerto, uint16_t pin, uint8_t encendido)
{
  HAL_GPIO_WritePin(puerto, pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/* Verde y naranja: victorias del J1. Rojo y azul: victorias del J2 */
static void actualizar_leds(void)
{
  escribir_led(LED_VERDE_GPIO_Port,   LED_VERDE_Pin,   leds_visibles && f.victorias[0] >= 1);
  escribir_led(LED_NARANJA_GPIO_Port, LED_NARANJA_Pin, leds_visibles && f.victorias[0] >= 2);
  escribir_led(LED_ROJO_GPIO_Port,    LED_ROJO_Pin,    leds_visibles && f.victorias[1] >= 1);
  escribir_led(LED_AZUL_GPIO_Port,    LED_AZUL_Pin,    leds_visibles && f.victorias[1] >= 2);
}

static mensaje_t mensaje_actual(void)
{
  switch (f.estado) {
    case E_ESPERA:
      return MSG_PULSA;
    case E_FIN_RONDA:
      if (f.ultimo == RES_GANA_J1) { return MSG_GANA_J1; }
      if (f.ultimo == RES_GANA_J2) { return MSG_GANA_J2; }
      return MSG_EMPATE;
    case E_FIN_PARTIDA:
      return (f.victorias[0] >= VICTORIAS_PARTIDA) ? MSG_CAMPEON_J1 : MSG_CAMPEON_J2;
    default:
      return MSG_NINGUNO;
  }
}

static void actualizar_pantalla(void)
{
  pantalla_info_t info;

  info.victorias[0] = f.victorias[0];
  info.victorias[1] = f.victorias[1];
  info.tablero_visible = tablero_visible;
  info.comida_visible = (uint8_t)((__HAL_TIM_GET_COUNTER(&htim2) >> BIT_COMIDA) & 1U);
  info.mensaje = mensaje_actual();
  pantalla_dibujar(&g, &info);             /* solo envia lo que ha cambiado */
}

/* ----------------------------------------------------------------- Estados */

/* Se llama cada vez que se entra en ESPERA: tablero nuevo y nada pendiente */
static void preparar_ronda(void)
{
  snake_reiniciar(&g);
  snake_poner_comida(&g, (uint32_t)rand());
  entradas_borrar();
  tablero_visible = 1;
  leds_visibles = 1;
}

static void empezar_parpadeo(void)
{
  n_parpadeos = 0;
  temporizador_ms(T_PARPADEO_MS);
}

/* Cambia *visible en cada timeout. Devuelve 1 cuando ha hecho todos los cambios */
static uint8_t parpadear(uint8_t *visible)
{
  if (!coger_timeout()) {
    return 0;
  }
  *visible = !*visible;
  n_parpadeos++;
  if (n_parpadeos >= N_PARPADEOS) {
    return 1;
  }
  temporizador_ms(T_PARPADEO_MS);
  return 0;
}

static void estado_espera(void)
{
  if (!entradas_coger_inicio()) {
    return;
  }
  if (!semilla_ok) {
    /* La semilla es el instante de la primera pulsacion. La comida que ya
       habia salia siempre en el mismo sitio, asi que se vuelve a poner. */
    srand(__HAL_TIM_GET_COUNTER(&htim2));
    semilla_ok = 1;
    snake_poner_comida(&g, (uint32_t)rand());
  }
  entradas_borrar();                       /* giros pulsados antes de empezar */
  t_acel = HAL_GetTick();
  fsm_inicio(&f);
  temporizador_ms(PERIODO_MS);
}

static void estado_jugando(void)
{
  uint8_t jug;
  int8_t  giro;

  /* El J1 tambien gira inclinando la placa */
  if (acel_ok && (HAL_GetTick() - t_acel) >= T_ACEL_MS) {
    t_acel = HAL_GetTick();
    giro = inclinacion_evento(&det, acel_leer());
    if (giro != 0) {
      snake_girar(&g, 0, giro);
    }
  }

  if (!coger_timeout()) {
    return;
  }
  temporizador_ms(PERIODO_MS);             /* antes del paso: periodo constante */

  for (jug = 0; jug < 2; jug++) {
    giro = entradas_coger_giro(jug);
    if (giro != 0) {                       /* un 0 borraria el giro por inclinacion */
      snake_girar(&g, jug, giro);
    }
  }
  fsm_resultado(&f, snake_paso(&g, (uint32_t)rand()));
  if (f.estado == E_FIN_RONDA) {
    empezar_parpadeo();
  }
}

static void estado_fin_ronda(void)
{
  if (!parpadear(&tablero_visible)) {
    return;
  }
  fsm_fin_animacion(&f);
  if (f.estado == E_FIN_PARTIDA) {
    empezar_parpadeo();
  } else {
    preparar_ronda();
  }
}

static void estado_fin_partida(void)
{
  if (!parpadear(&leds_visibles)) {
    return;
  }
  fsm_fin_animacion(&f);
  preparar_ronda();
}

/* ------------------------------------------------------------------- Bucle */

void juego_run(void)
{
  HAL_TIM_Base_Start(&htim2);
  pantalla_init();
  acel_ok = acel_init();
  inclinacion_init(&det, ACEL_UMBRAL_ALTO, ACEL_UMBRAL_BAJO);
  entradas_init();
  fsm_init(&f);
  preparar_ronda();

  while (1) {
    switch (f.estado) {
      case E_ESPERA:      estado_espera();      break;
      case E_JUGANDO:     estado_jugando();     break;
      case E_FIN_RONDA:   estado_fin_ronda();   break;
      case E_FIN_PARTIDA: estado_fin_partida(); break;
    }
    actualizar_leds();
    actualizar_pantalla();
  }
}
