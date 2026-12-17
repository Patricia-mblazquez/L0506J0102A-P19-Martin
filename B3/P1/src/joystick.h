#ifndef JOYSTICK_H
#define JOYSTICK_H

/*----------------- INCLUDES NECESARIOS -----------------*/
#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"
#include <stdbool.h>
#include <stdint.h>

/*----------------- MACROS -----------------*/
#define UP    	1
#define RIGHT 	2
#define DOWN  	3
#define LEFT  	4
#define CENTER 	5

/*----------------- TIPOS DE DATOS -----------------*/
/* Estructuras */
typedef struct {
    uint8_t gesto;
    bool    es_larga;
} mensaje_joystick;

/*----------------- VARIABLES GLOBALES -----------------*/
extern osMessageQueueId_t q_joy;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
int Init_Thjoy(void);
int Init_Thjoy_Test(void);

#endif 