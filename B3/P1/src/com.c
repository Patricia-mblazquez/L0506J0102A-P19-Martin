/***********************************************************
* Módulo: COM-PC
* Módulo encargado de la comunicación con el PC a través
* de la línea serie integrada en el USB
* 
* Autor: Patricia Martín y y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "com.h"
#include <string.h>

/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/*---- Hilos y colas ----*/
osThreadId_t tid_Thcom;                       
osMessageQueueId_t q_COM;
osThreadId_t tid_Thcom_Test;

/*---- Inicialización del UART ----*/
static UART_HandleTypeDef huart3;

/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilos ----*/
void Thcom (void *argument);                  
void Thcom_Test (void *argument);

/*---- Inicialización del UART ----*/
void UART_Init(void);

/*==========================================================
=                  CREACIÓN DE COLA E HILOS                =
==========================================================*/

/******** Thread de COM-PC ********/
int Init_Thcom (void) {
	
	UART_Init();
 
	// Crear la cola de mensajes
	q_COM = osMessageQueueNew(10, sizeof(char[64]), NULL);
	if (q_COM == NULL) {
    return(-1);
  }
	
	// Crear el hilo principal del COM-PC
  tid_Thcom = osThreadNew(Thcom, NULL, NULL);
  if (tid_Thcom == NULL) {
    return(-1);
  }
	
	// Crear el hilo de prueba del COM-PC
	tid_Thcom_Test = osThreadNew(Thcom_Test, NULL, NULL);
  if (tid_Thcom_Test == NULL) {
    return(-1);
  }
	
  return(0);
}
 
void Thcom (void *argument) {
	(void)argument;
	
	char mensaje[64];
	
  while (1) {
    osMessageQueueGet(q_COM, mensaje, NULL, osWaitForever);
		
		HAL_UART_Transmit(&huart3, (uint8_t*)mensaje, strlen(mensaje), HAL_MAX_DELAY);
		
  }
}
 
void Thcom_Test (void *argument) {
	(void)argument;
 
	char mensaje[]= "Mensaje de prueba\r\n";
	
  while (1) {
    osMessageQueuePut(q_COM, mensaje, 0, 0);
		osDelay(1000);
  }
}


/*==========================================================
=                    INICIALIZACIÓN UART                   =
==========================================================*/

void UART_Init(void){
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_USART3_CLK_ENABLE();
	
	GPIO_InitTypeDef GPIO_InitStruct;
	
	GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF7_USART3;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
	
	huart3.Instance = USART3;
	huart3.Init.BaudRate = 9600;
	huart3.Init.WordLength = UART_WORDLENGTH_8B;
	huart3.Init.StopBits = UART_STOPBITS_1;
	huart3.Init.Parity = UART_PARITY_NONE;
	huart3.Init.Mode = UART_MODE_TX_RX;
	
	HAL_UART_Init(&huart3);
}

