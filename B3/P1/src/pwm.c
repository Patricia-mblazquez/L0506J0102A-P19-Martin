/***********************************************************
* Módulo: PWM OUTPUT
* Método de sincronización: MessageQueue
* Thread a la espera de cola de mensajes que indique qué tipo
* de bip generar en el altavoz (PE9 / TIM1_CH1) de la tarjeta
* de aplicaciones.
* 
* Autor: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "pwm.h"

/*==========================================================
=                         MACROS                          =
==========================================================*/

#define BIP_DURACION_CORTA  100U            
#define BIP_DURACION_LARGA  300U


/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/*---- Hilos y colas ----*/
static osThreadId_t tid_ThPWM;              
osMessageQueueId_t q_PWM;
static osThreadId_t tid_ThPWM_Test;  

/*---- Inicialización del PWM ----*/
static GPIO_InitTypeDef GPIO_InitStruct;
static TIM_HandleTypeDef htim1;
static TIM_OC_InitTypeDef TIM_Channel_InitStruct;                 


/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilos ----*/
static void ThPWM (void *argument);
static void ThPWM_Test (void *argument);

// Inicialización del TIM1_CH1
static void tim1_PWM_Init(void);

// Control de PWM
static void pwm_set_frecuencia(uint32_t freq_hz); // Cambiar el tono del bip


/*==========================================================
=                CREACIÓN DE COLA  E HILOS                 =
==========================================================*/

int Init_ThPWM (void) {
	tim1_PWM_Init();
	
	// Crear la cola de mensajes
	q_PWM = osMessageQueueNew(2, sizeof(mensaje_PWM), NULL);
	if (q_PWM == NULL) {
		return(-1);
	}
 
	// Crear el hilo principal del PWM
	tid_ThPWM = osThreadNew(ThPWM, NULL, NULL);
	if (tid_ThPWM == NULL) {
		return(-1);
	}
 
	return(0);
}
 
static void ThPWM (void *argument) {
	(void)argument;                          
	mensaje_PWM mensaje;
	
	while (1) {
		osMessageQueueGet(q_PWM, &mensaje, NULL, osWaitForever);
		
		switch (mensaje.bip) {
			case BIP_CORTO_OK:
				pwm_set_frecuencia(2000U);            // Tono agudo (2 kHz)
				HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
				osDelay(BIP_DURACION_CORTA);
				HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
				break;
				
			case BIP_DOBLE_AVISO:
				pwm_set_frecuencia(1500U);            // Tono medio (1.5 kHz), dos pitidos
				HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
				osDelay(BIP_DURACION_CORTA);
				HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
				osDelay(80U);
				HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
				osDelay(BIP_DURACION_CORTA);
				HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
				break;
				
			case BIP_ALARMA:
				pwm_set_frecuencia(600U);             // Tono grave (600 Hz) y largo
				HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
				osDelay(BIP_DURACION_LARGA);
				HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
				break;
				
			default:                                // Si se envía otro valor, hace el bip estándar de 1 kHz
				pwm_set_frecuencia(1000U);
				HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
				osDelay(BIP_DURACION_CORTA);
				HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
				break;
		}
	}
}

/*==========================================================
=               INICIALIZACIÓN TIM1_CH1 -> PE9              =
==========================================================*/

static void tim1_PWM_Init(void){
	
	// Reloj APB2 Timer = 168 MHz -> Prescaler 167 => reloj de cuenta = 1 MHz (1 us por tick)
	uint32_t prescaler = 167;
	uint32_t period = 999;    // 1000 us -> 1 kHz por defecto
	uint32_t pulse = 500;     // 50 % duty cycle (volumen máximo en altavoz piezoeléctrico)
	
	/* === Inicialización GPIO PE9 === */
	__HAL_RCC_GPIOE_CLK_ENABLE();
	
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Pin = GPIO_PIN_9;
	GPIO_InitStruct.Alternate = GPIO_AF1_TIM1;
	
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	/* === Inicialización TIM1 === */
	__HAL_RCC_TIM1_CLK_ENABLE();

	htim1.Instance = TIM1;
	htim1.Init.Prescaler = prescaler;
	htim1.Init.Period = period;
	htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	
	htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim1.Init.RepetitionCounter = 0;
	htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	
	HAL_TIM_PWM_Init(&htim1);
	
	/* === Inicialización CH1 === */
	TIM_Channel_InitStruct.OCMode = TIM_OCMODE_PWM1;
	TIM_Channel_InitStruct.Pulse = pulse;
	TIM_Channel_InitStruct.OCPolarity = TIM_OCPOLARITY_HIGH;
	TIM_Channel_InitStruct.OCFastMode = TIM_OCFAST_DISABLE;
	
	HAL_TIM_PWM_ConfigChannel(&htim1, &TIM_Channel_InitStruct, TIM_CHANNEL_1);
}

/*==========================================================
=                      CONTROL DE PWM                       =
==========================================================*/

//Cambia la frecuencia manteniendo el 50% de ciclo de trabajo (base de tiempo = 1 MHz)
static void pwm_set_frecuencia(uint32_t freq_hz) {
	if (freq_hz == 0U) return;
	uint32_t nuevo_periodo = (1000000U / freq_hz) - 1U;
	__HAL_TIM_SET_AUTORELOAD(&htim1, nuevo_periodo);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (nuevo_periodo + 1U) / 2U);
	__HAL_TIM_SET_COUNTER(&htim1, 0U);
}

/*==========================================================
=                       HILO DE TEST                       =
==========================================================*/

int Init_ThPWM_Test (void) {
	
	// Crear el hilo de prueba del PWM
	tid_ThPWM_Test = osThreadNew(ThPWM_Test, NULL, NULL);
	if (tid_ThPWM_Test == NULL) {
		return(-1);
	}	
 
	return(0);
}

static void ThPWM_Test (void *argument) {
	(void)argument;                           
	mensaje_PWM mensaje_prueba;
	uint8_t tipo = BIP_CORTO_OK;              
	
	while (1) {
		osDelay(3000);
		mensaje_prueba.bip = tipo;             
		osMessageQueuePut(q_PWM, &mensaje_prueba, 0, 0);
		
		tipo++;
		if (tipo > BIP_ALARMA) {
			tipo = BIP_CORTO_OK;
		}
	}
}
