/***********************************************************
* Módulo: PRINCIPAL (Cabecera)
* Definición de estados del autómata, comandos de control
* remoto por COM-PC, estructura del buffer circular y
* prototipos de funciones del hilo controlador.
* 
* Autoras: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#ifndef PRINCIPAL_H
#define PRINCIPAL_H

/*----------------- INCLUDES NECESARIOS -----------------*/

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"
#include <stdbool.h>
#include <stdint.h>

#include "clock.h"
#include "i2c_bus.h"
#include "joystick.h"
#include "lcd.h"
#include "pwm.h"
#include "com.h"
#include "rgb.h"

/*----------------- FUNCIONES PÚBLICAS -----------------*/

int Init_Th_Principal (void);


#endif