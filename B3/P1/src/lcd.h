#ifndef MOD_LCD_H
#define MOD_LCD_H

/*----------------- INCLUDES NECESARIOS -----------------*/

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

/*----------------- TIPOS DE DATOS -----------------*/
/* Estructuras */
typedef struct{
	uint8_t Buf[40];
	uint8_t linea;
	uint8_t subrayado; // 0: nada, 1: horas, 2: minutos, 3: segundos
}MSGQUEUE_LCD_t;

/*----------------- VARIABLES GLOBALES -----------------*/

extern osMessageQueueId_t q_lcd;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
int Init_Th_LCD (void);
int Init_Th_LCD_Test (void);


#endif
