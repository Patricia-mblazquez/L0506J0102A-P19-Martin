#ifndef PWM_H
#define PWM_H

/*----------------- INCLUDES NECESARIOS -----------------*/
#include "cmsis_os2.h"                         
#include "stm32f4xx_hal.h"
#include <stdint.h>                        

/*----------------- DEFINICIONES Y CONSTANTES -----------------*/
// Duración base de los bips que los diferenciaremos dependiendo de lo que ocurra en el .c
#define BIP_DURACION_CORTA  100U            
#define BIP_DURACION_LARGA  300U

typedef enum {
    BIP_CORTO_OK = 1,   // 1 pitido agudo (ej. pulsación joystick válida)
    BIP_DOBLE_AVISO,    // 2 pitidos rápidos (ej. cambio de modo)
    BIP_ALARMA          // 1 pitido grave y largo (ej. umbral superado o error)
} TipoBip_t;

/*----------------- TIPOS DE DATOS (STRUCTS) -----------------*/
// Mensaje que se enviará por la cola de PWM
typedef struct {
    uint8_t bip;        
} mensaje_PWM;

/*----------------- VARIABLES GLOBALES -----------------*/
//Cola de mensajes entre hilos
extern osMessageQueueId_t q_PWM;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
int Init_ThPWM(void);
         

#endif /* PWM_H */