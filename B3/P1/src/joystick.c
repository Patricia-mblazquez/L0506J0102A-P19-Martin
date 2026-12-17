/***********************************************************
* Módulo: JOYSTICK
* Módulo encargado de detectar e identificar una 
* pulsación (corta o larga) en el joystick
* 
* Autor: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "joystick.h"

/*==========================================================
=                           MACROS                          =
==========================================================*/
// Puertos y pines del joystick
#define PORT_UP			GPIOB			
#define PIN_UP			GPIO_PIN_10

#define PORT_RIGHT 	GPIOB
#define PIN_RIGHT		GPIO_PIN_11

#define PORT_DOWN		GPIOE
#define PIN_DOWN		GPIO_PIN_12

#define PORT_LEFT		GPIOE
#define PIN_LEFT		GPIO_PIN_14

#define PORT_CENTER	GPIOE
#define PIN_CENTER	GPIO_PIN_15

#define PINS_JOYSTICK (PIN_UP | PIN_RIGHT | PIN_DOWN | PIN_LEFT | PIN_CENTER)

// Flag usados
#define FLAG_EXTI    			0x01
#define FLAG_REBOTE	0x02
#define FLAG_LARGO	0x04

// Márgenes de tiempo
#define T_LARGA_MS        1000U  // 1 segundo (en ms)
#define T_REBOTE_MS       50U    // 50 ms antirrebote

/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/*---- Hilos y colas ----*/
osThreadId_t tid_Thjoy;                
osThreadId_t tid_Thjoy_Test;
osMessageQueueId_t q_joy;

/*---- Timers ----*/
static osTimerId_t tim_joy;                  
static osTimerId_t tim_long; 

/*---- Control del pulso ----*/
static bool pulsado = false; //Hay una pulsación en curso
static bool larga_notificada = false;
static uint8_t valor_joystick_actual = 0;
  
/* Variable para ver en la ventana Watch de Keil */
volatile mensaje_joystick debug_joy_rx;

/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilos ----*/
static void Thjoy(void *argument); 
static void Thjoy_Test(void *argument);

/*---- Inicializacion Joystick ----*/
static void Init_joy(void);
static uint8_t Joystick_Read(void);

/*---- Interrupciones externas del Joystick ----*/
void EXTI15_10_IRQHandler(void);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

/*---- Timers ----*/
static void Tim_Joy_Callback (void const *arg);
static void Tim_Long_Callback (void const *arg);

/*==========================================================
=            CREACIÓN DE COLA, TIMERS E HILOS           =
==========================================================*/

/******** Thread de Joystick ********/
int Init_Thjoy(void){
	
	// Crear la cola de mensajes
	q_joy = osMessageQueueNew(3, sizeof(mensaje_joystick), NULL);
	if (q_joy == NULL) {
		return (-1);
	}
	
	// Crear el Timer de antirebote
	tim_joy = osTimerNew((osTimerFunc_t)&Tim_Joy_Callback, osTimerOnce, NULL, NULL);
	if (tim_joy == NULL) {
    return -1;
  }
	
	// Crear el Timer de pulsación larga
	tim_long = osTimerNew((osTimerFunc_t)&Tim_Long_Callback, osTimerOnce, NULL, NULL);
	if (tim_long == NULL) {
    return -1;
  }
	
	// Crear el hilo principal del joystick
	tid_Thjoy = osThreadNew(Thjoy, NULL, NULL);
	if (tid_Thjoy == NULL) {
		return(-1);
	}
	
	return 0;
}

static void Thjoy (void *argument) {
	(void)argument;
	
	Init_joy();
	
	uint32_t flags;
	uint8_t valor_joystick;
	mensaje_joystick msg;
	
	while (1) {
		flags = osThreadFlagsWait(FLAG_EXTI |FLAG_REBOTE | FLAG_LARGO, osFlagsWaitAny, osWaitForever);
		
		/* NUEVA INTERRUPCIÓN */
		if(flags & FLAG_EXTI){ 	
			osTimerStart(tim_joy, T_REBOTE_MS);
		}
		
		/* ESTADO ESTABLE TRAS REBOTES: ver si se ha soltado o pulsado */
		if(flags & FLAG_REBOTE){
			valor_joystick = Joystick_Read();
			
			if(!pulsado){
				// Inicio de pulsación
				if(valor_joystick != 0){
					pulsado = true;
					larga_notificada = false;
					valor_joystick_actual = valor_joystick;
	
					osTimerStop(tim_long);
					osTimerStart(tim_long, T_LARGA_MS);
				}
			} else{
				// Pulsación en curso: se ha soltado?
				if (valor_joystick != valor_joystick_actual) {
					osTimerStop(tim_long);
					if(!larga_notificada){
						msg.gesto = valor_joystick_actual;
						msg.es_larga = false;
						osMessageQueuePut(q_joy, &msg, 0, 0);
						
					}
					
					pulsado = false;
					larga_notificada = false;
					valor_joystick_actual = 0;
				}
			}
		}
		
		/* VENCIÓ EL TIEMPO DE PULSACIÓN LARGA */
		if(flags & FLAG_LARGO){
			if (pulsado && !larga_notificada){
				larga_notificada = true;
				msg.gesto = valor_joystick_actual;
				msg.es_larga = true;
				osMessageQueuePut(q_joy, &msg, 0, 0);
						
			}
		}    
	}
}

/*==========================================================
=                INICIALIZACIÓN JOYSTICK                   =
==========================================================*/

static void Init_joy(void){
	GPIO_InitTypeDef GPIO_InitStruct = {0};   
	
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
	GPIO_InitStruct.Pull = GPIO_PULLDOWN;	
	
	GPIO_InitStruct.Pin = PIN_UP | PIN_RIGHT;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = PIN_DOWN | PIN_LEFT | PIN_CENTER;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	
}

/******** LECTURA DEL JOYSTICK ********/
static uint8_t Joystick_Read(void){
	if(HAL_GPIO_ReadPin(PORT_UP, 		PIN_UP)  		== GPIO_PIN_SET) return UP;
	if(HAL_GPIO_ReadPin(PORT_RIGHT, PIN_RIGHT)	== GPIO_PIN_SET) return RIGHT;
	if(HAL_GPIO_ReadPin(PORT_DOWN, 	PIN_DOWN)		== GPIO_PIN_SET) return DOWN;
	if(HAL_GPIO_ReadPin(PORT_LEFT, 	PIN_LEFT)		== GPIO_PIN_SET) return LEFT;
	if(HAL_GPIO_ReadPin(PORT_CENTER,PIN_CENTER)	== GPIO_PIN_SET) return CENTER;
	
	return 0;
}

/*==========================================================
=              INTERRUPCIONES EXTERNAS (EXTI)               =
==========================================================*/

void EXTI15_10_IRQHandler(void){
	HAL_GPIO_EXTI_IRQHandler(PIN_UP);
	HAL_GPIO_EXTI_IRQHandler(PIN_RIGHT);
	HAL_GPIO_EXTI_IRQHandler(PIN_DOWN);
	HAL_GPIO_EXTI_IRQHandler(PIN_LEFT);
	HAL_GPIO_EXTI_IRQHandler(PIN_CENTER);
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){

	if ((tid_Thjoy != NULL) && (GPIO_Pin & PINS_JOYSTICK)){
		osThreadFlagsSet(tid_Thjoy, FLAG_EXTI);
  }
	
}

/*==========================================================
=                    TIMERS DEL JOYSTICK                    =
==========================================================*/

// --- Timer para eliminar el ruido (al pulsar y al soltar) --- //
static void Tim_Joy_Callback (void const *arg) {
	(void)arg;
	
	osThreadFlagsSet(tid_Thjoy, FLAG_REBOTE);
}

// --- Timer para distinguir pulsación CORTA (<1000 ms) vs LARGA (>=1000 ms) --- //
static void Tim_Long_Callback (void const *arg) {
	(void)arg;
	
	osThreadFlagsSet(tid_Thjoy, FLAG_LARGO);
}

/*==========================================================
=                       HILO DE TEST                       =
==========================================================*/

int Init_Thjoy_Test(void){
	
	// Crear el hilo de test del joystick
	tid_Thjoy_Test = osThreadNew(Thjoy_Test, NULL, NULL);
	if (tid_Thjoy_Test == NULL) {
		return(-1);
	}
	
	return 0;
}

static void Thjoy_Test(void *argument) {
	(void)argument;
	mensaje_joystick rx;
	
	while (1) {
		if (osMessageQueueGet(q_joy, &rx, NULL, osWaitForever) == osOK) {
			debug_joy_rx = rx;
		}
	}
}
