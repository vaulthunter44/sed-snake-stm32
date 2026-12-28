/* Botones por interrupcion (EXTI) con antirrebote. La interrupcion apunta el
   giro o el inicio pendiente y el bucle principal lo recoge cuando le toca. */
#include "main.h"
#include "antirrebote.h"
#include "entradas.h"

#define T_REBOTE_GIRO_MS     40U
#define T_REBOTE_INICIO_MS  150U
#define N_BOTONES             4U

typedef struct {
  uint16_t pin;
  uint8_t  jug;     /* 0 = J1, 1 = J2 */
  int8_t   giro;    /* -1 = izquierda, +1 = derecha */
} boton_t;

static const boton_t botones[N_BOTONES] = {
  { BTN_J1_IZQ_Pin, 0, -1 }, { BTN_J1_DER_Pin, 0, +1 },
  { BTN_J2_IZQ_Pin, 1, -1 }, { BTN_J2_DER_Pin, 1, +1 },
};

static antirrebote_t reb_giro[N_BOTONES];
static antirrebote_t reb_inicio;

static volatile int8_t  giro_pend[2];
static volatile uint8_t inicio_pend;

void entradas_init(void)
{
  uint8_t i;

  __disable_irq();
  for (i = 0; i < N_BOTONES; i++) {
    antirrebote_init(&reb_giro[i], T_REBOTE_GIRO_MS);
  }
  antirrebote_init(&reb_inicio, T_REBOTE_INICIO_MS);
  __enable_irq();
  entradas_borrar();
}

int8_t entradas_coger_giro(uint8_t jug)
{
  int8_t giro;

  __disable_irq();
  giro = giro_pend[jug];
  giro_pend[jug] = 0;
  __enable_irq();
  return giro;
}

uint8_t entradas_coger_inicio(void)
{
  uint8_t inicio;

  __disable_irq();
  inicio = inicio_pend;
  inicio_pend = 0;
  __enable_irq();
  return inicio;
}

void entradas_borrar(void)
{
  __disable_irq();
  giro_pend[0] = 0;
  giro_pend[1] = 0;
  inicio_pend = 0;
  __enable_irq();
}

/* La llama la HAL desde las interrupciones EXTI de los cinco botones */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  uint32_t ahora = HAL_GetTick();
  uint8_t i;

  if (GPIO_Pin == BTN_INICIO_Pin) {
    /* El nivel alto descarta los rebotes al soltar el azul */
    if (HAL_GPIO_ReadPin(BTN_INICIO_GPIO_Port, BTN_INICIO_Pin) == GPIO_PIN_SET &&
        antirrebote_aceptar(&reb_inicio, ahora)) {
      inicio_pend = 1;
    }
    return;
  }

  for (i = 0; i < N_BOTONES; i++) {
    if (GPIO_Pin == botones[i].pin) {
      if (antirrebote_aceptar(&reb_giro[i], ahora)) {
        giro_pend[botones[i].jug] = botones[i].giro;   /* vale el ultimo */
      }
      return;
    }
  }
}
