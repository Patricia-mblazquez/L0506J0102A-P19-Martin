#ifndef MOD_LCD_H
#define MOD_LCD_H

#include "stm32f4xx_hal.h"

/******** ESTRUCTURAS DE DATOS DEL LCD ********/

typedef struct{
	uint8_t Buf[40];
	uint8_t linea;
}MSGQUEUE_LCD_t;

/******** DECLARACIÓN DE FUNCIONES ********/
int Init_Th_LCD (void);


#endif
