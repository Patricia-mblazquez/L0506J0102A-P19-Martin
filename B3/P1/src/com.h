#ifndef COM_H
#define COM_H

/*----------------- INCLUDES NECESARIOS -----------------*/

#include "cmsis_os2.h"

/*----------------- VARIABLES GLOBALES -----------------*/

extern osMessageQueueId_t q_COM;

/*----------------- FUNCIONES PÚBLICAS -----------------*/

int Init_Thcom (void);
int Init_Thcom_Test (void);
         
#endif
