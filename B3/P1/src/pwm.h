#ifndef PWM_H
#define PWM_H

/*----------------- INCLUDES NECESARIOS -----------------*/
#include "cmsis_os2.h"                         
#include "stm32f4xx_hal.h"
#include <stdint.h>                        


/*----------------- TIPOS DE DATOS -----------------*/

/* Enumeraciones */
typedef enum {
    BIP_CORTO_OK = 1,   // 1 pitido agudo (ej. pulsación joystick válida)
    BIP_DOBLE_AVISO,    // 2 pitidos rápidos (ej. cambio de modo)
    BIP_ALARMA          // 1 pitido grave y largo (ej. umbral superado o error)
} TipoBip_t;

/* Estructuras */
typedef struct {
    uint8_t bip;        
} mensaje_PWM;

/*----------------- VARIABLES GLOBALES -----------------*/
extern osMessageQueueId_t q_PWM;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
int Init_ThPWM(void);
int Init_ThPWM_Test (void);
         

#endif /* PWM_H */