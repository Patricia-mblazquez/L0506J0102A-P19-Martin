/***********************************************************
* Módulo: LED RGB
* Módulo encargado de encender/apagar cada color del led RGB
* 
* Autor: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "rgb.h"

/*==========================================================
=                           MACROS                          =
==========================================================*/

#define PIN_LED_R		GPIO_PIN_13
#define PIN_LED_G		GPIO_PIN_12
#define PIN_LED_B		GPIO_PIN_11
#define PUERTO_RGB	GPIOD

 /*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/**** Creación de los Thread y Colas ****/
osThreadId_t tid_ThRGB;                  
osMessageQueueId_t q_RGB;
osThreadId_t tid_ThRGB_Test;


/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilos ----*/
static void ThRGB (void *argument);
static void ThRGB_Test (void *argument);

/*---- Inicializacion RGB ----*/
static void RGB_init(void);
 
/*==========================================================
=                    THREAD DEL LED RGB                     =
==========================================================*/

int Init_ThRGB (void) {
 
	// Crear la cola de mensajes
	q_RGB = osMessageQueueNew(2, sizeof(mensaje_RGB), NULL);
  if (q_RGB == NULL) {
    return (-1);
  }
	
	// Crear el hilo
  tid_ThRGB = osThreadNew(ThRGB, NULL, NULL);
  if (tid_ThRGB == NULL) {
    return(-1);
  }
	
  return(0);
}
 
static void ThRGB (void *argument) {
	(void)argument;
	
	RGB_init();	
	mensaje_RGB msg;
	
	uint8_t estado = 0;
 
  while (1) {
		
		if (osMessageQueueGet(q_RGB, &msg, NULL, 0U) == osOK){
			estado = 0;
		} 
		
		estado = !estado;
		
		HAL_GPIO_WritePin(PUERTO_RGB, PIN_LED_R, ((msg.R&&estado) ? GPIO_PIN_RESET : GPIO_PIN_SET));
		HAL_GPIO_WritePin(PUERTO_RGB, PIN_LED_G, ((msg.G&&estado) ? GPIO_PIN_RESET : GPIO_PIN_SET));
		HAL_GPIO_WritePin(PUERTO_RGB, PIN_LED_B, ((msg.B&&estado) ? GPIO_PIN_RESET : GPIO_PIN_SET));
		
		osDelay (msg.semiperiodo_ms);

  }
}

/*==========================================================
=                      INICIALIZACIÓN                      =
==========================================================*/

static void RGB_init(void){
	
	GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOD_CLK_ENABLE();

  HAL_GPIO_WritePin(PUERTO_RGB, PIN_LED_R | PIN_LED_G | PIN_LED_B, GPIO_PIN_RESET);
	
  GPIO_InitStruct.Pin = PIN_LED_R | PIN_LED_G | PIN_LED_B;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(PUERTO_RGB, &GPIO_InitStruct);

} 

/*==========================================================
=                       HILO DE TEST                       =
==========================================================*/

int Init_ThRGB_Test (void) {
	
	// Crear el hilo Test
	tid_ThRGB_Test = osThreadNew(ThRGB_Test, NULL, NULL);
  if (tid_ThRGB_Test == NULL) {
    return(-1);
  }
	
  return(0);
}

static void ThRGB_Test (void *argument) {
	(void)argument;
	
	mensaje_RGB msg_prueba;
	uint8_t contador = 0;
	
	while (1) {
		osDelay(500);
		
		contador++;
		
		msg_prueba.R = contador & 0x01;
		msg_prueba.G = contador & 0x02;
		msg_prueba.B = contador & 0x04;
		
		osMessageQueuePut(q_RGB, &msg_prueba, 0, 0);
		
	}
}