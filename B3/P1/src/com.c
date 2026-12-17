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
#include "Driver_USART.h"

/*==========================================================
=                           MACROS                          =
==========================================================*/

#define FLAG_UART_TX_DONE		0x01U

/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/*---- Hilos y colas ----*/
osThreadId_t tid_Thcom;                       
osMessageQueueId_t q_COM;
osThreadId_t tid_Thcom_Test;

/*---- Inicialización del UART ----*/
extern ARM_DRIVER_USART Driver_USART3;
static ARM_DRIVER_USART *USARTdrv = &Driver_USART3;

/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilos ----*/
void Thcom (void *argument);                  
void Thcom_Test (void *argument);

/*---- Inicialización del UART ----*/
void UART_Init(void);
static void USAR_Callback(uint32_t event);

/*==========================================================
=                  CREACIÓN DE COLA E HILOS                =
==========================================================*/

/******** Thread de COM-PC ********/
int Init_Thcom (void) {
 
	// Crear la cola de mensajes
	q_COM = osMessageQueueNew(8, sizeof(char[64]), NULL);
	if (q_COM == NULL) {
    return(-1);
  }
	
	// Crear el hilo principal del COM-PC
  tid_Thcom = osThreadNew(Thcom, NULL, NULL);
  if (tid_Thcom == NULL) {
    return(-1);
  }
	
  return(0);
}
 
void Thcom (void *argument) {
	(void)argument;
	
	char mensaje[64];
	
	UART_Init();
	
  while (1) {
    osMessageQueueGet(q_COM, mensaje, NULL, osWaitForever);
		
		USARTdrv -> Send(mensaje, strlen(mensaje));
		osThreadFlagsWait(FLAG_UART_TX_DONE, osFlagsWaitAll, osWaitForever); 
		
  }
}

/*==========================================================
=                    INICIALIZACIÓN UART                   =
==========================================================*/

void UART_Init(void){
	USARTdrv->Initialize(USAR_Callback);
	USARTdrv->PowerControl(ARM_POWER_FULL);
	USARTdrv->Control(ARM_USART_MODE_ASYNCHRONOUS | ARM_USART_DATA_BITS_8 | ARM_USART_PARITY_NONE | 
			ARM_USART_STOP_BITS_1 | ARM_USART_FLOW_CONTROL_NONE, 9600); 
	USARTdrv->Control(ARM_USART_CONTROL_TX, 1);
	USARTdrv->Control(ARM_USART_CONTROL_RX, 1);
}


static void USAR_Callback(uint32_t event){
	if(event & ARM_USART_EVENT_SEND_COMPLETE){
		osThreadFlagsSet(tid_Thcom, FLAG_UART_TX_DONE);
	}
}

/*==========================================================
=                       HILO DE TEST                       =
==========================================================*/

int Init_Thcom_Test (void) {
	
	// Crear el hilo de prueba del COM-PC
	tid_Thcom_Test = osThreadNew(Thcom_Test, NULL, NULL);
  if (tid_Thcom_Test == NULL) {
    return(-1);
  }
	
  return(0);
}

void Thcom_Test (void *argument) {
	(void)argument;
 
	char mensaje[64]= "Mensaje de prueba\r\n";
	
  while (1) {
    osMessageQueuePut(q_COM, mensaje, 0, 0);
		osDelay(1000);
  }
}
