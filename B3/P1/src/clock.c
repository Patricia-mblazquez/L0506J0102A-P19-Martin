/***********************************************************
* Módulo: HORA
* Módulo encargado de la gestión del reloj del sistema
* 
* Autor: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "cmsis_os2.h"
#include "clock.h"

/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

osThreadId_t tid_Thclock;
static osTimerId_t timerclock;
static uint32_t param;

volatile uint32_t segundos;
volatile uint32_t minutos;
volatile uint32_t horas;
 
 
/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilo ----*/
static void Thclock (void *argument);
 
/*---- Timer ----*/
int Init_Timerclock (void);
static void Timerclock_Callback (void const *arg);
 
 
/*==========================================================
=                       THREAD DEL CLOCK                      =
==========================================================*/

int Init_Thclock (void) {
 
  tid_Thclock = osThreadNew(Thclock, NULL, NULL);
  if (tid_Thclock == NULL) {
    return(-1);
  }
	
	Init_Timerclock();
 
  return(0);
}
 
static void Thclock (void *argument) {
	(void)argument;
	
	segundos = 0;
	minutos = 0;
	horas = 0;
	
	osTimerStart(timerclock, 1000);
	
  while (1) {
    osThreadYield();
  }
}


/*==========================================================
=                       TIMER DEL CLOCK                      =
==========================================================*/

int Init_Timerclock (void) {
 
  param = 1;
  timerclock = osTimerNew((osTimerFunc_t)&Timerclock_Callback, osTimerPeriodic, &param, NULL);
  
	if (timerclock == NULL) {
    return -1;
  }
  return 0;
}

static void Timerclock_Callback (void const *arg) {
	(void)arg;
	
	segundos++;
		if(segundos == 60){
			segundos = 0;
			minutos++;
			if(minutos == 60){
				minutos = 0;
				horas++;
			}
		}	
}

