#ifndef COM_H
#define COM_H

/*----------------- INCLUDES NECESARIOS -----------------*/

#include "cmsis_os2.h"
#include "stm32f4xx_hal.h"

/*----------------- VARIABLES GLOBALES -----------------*/

// Threads
extern osThreadId_t tid_Thcom;                

// Cola de mensajes entre hilos
extern osMessageQueueId_t q_COM;

/*----------------- FUNCIONES -----------------*/

int Init_Thcom (void);
         
#endif
