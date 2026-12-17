
#ifndef RGB_H
#define RGB_H

/*----------------- INCLUDES NECESARIOS -----------------*/

#include "cmsis_os2.h"                         
#include "stm32f4xx_hal.h"


/*----------------- TIPOS DE DATOS -----------------*/
/* Estructuras */
typedef struct {                               
  uint8_t R;
	uint8_t G;
	uint8_t B;
	uint16_t semiperiodo_ms;
} mensaje_RGB;

/*----------------- VARIABLES GLOBALES -----------------*/

extern osMessageQueueId_t q_RGB;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
 
int Init_ThRGB (void);
int Init_ThRGB_Test(void);


#endif
