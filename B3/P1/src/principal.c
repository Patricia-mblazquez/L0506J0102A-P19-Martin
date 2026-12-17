/***********************************************************
* Módulo: PRINCIPAL
* Módulo encargado de gestionar el autómata de estados de la
* aplicación y coordinar la comunicación entre todos los
* periféricos mediante colas de mensajes.
* 
* Autoras: Patricia Martín y Ainhoa Álvarez
* Fecha: Diciembre 2026
***********************************************************/

#include "cmsis_os2.h"
#include <stdio.h>

#include "principal.h"


/*==========================================================
=                  ENUMERACIÓN DE ESTADOS                   =
==========================================================*/

typedef enum { MODO_REPOSO, MODO_MEDIDA, MODO_CONFIG } modo_t;
typedef enum { VISTA_IV, VISTA_I_MAXMIN, VISTA_V_MAXMIN,VISTA_P, VISTA_E, NUM_VISTAS } vista_t;	// Tipos de vista en Modo MEDIDA
typedef enum { CAMPO_H, CAMPO_M, CAMPO_S, NUM_CAMPOS } campo_t;		// Tipos de campos horas, min, seg

/*==========================================================
=                           MACROS                          =
==========================================================*/

#define TIMEOUT_I2C_MS     100U

/*==========================================================
=                VARIABLES Y OBJETOS GLOBALES               =
==========================================================*/

/*---- Hilo ----*/
osThreadId_t tid_Th_Principal;  
const osThreadAttr_t Th_Principal_attr = {.stack_size = 2048};

/*---- Enumeración de estados ----*/
static modo_t modo;
static vista_t vista;	
static campo_t campo;

/*---- Medidas ----*/
static float temperatura;
static uint8_t I_extremos_validos = 0;
static uint8_t V_extremos_validos = 0;
static float I_actual, I_max, I_min;
static float V_actual, V_max, V_min;
static float P_actual;

/*---- Hora en edición (Modo CONFIG) ----*/
static uint32_t aux_h, aux_m, aux_s;

/*---- Control del bucle ----*/
static uint32_t ultimo_s = 0xFFFFFFFFU;

/*---- Energía ----*/
static uint8_t energia_activa = 0U;   // 0: parada, 1: contando
static uint32_t energia_seg = 0U;     // Tiempo transcurrido [s]
static float energia_mJ = 0.0f;       // Energía [mJ]


/*==========================================================
=                  DECLARACIÓN DE FUNCIONES                 =
==========================================================*/

/*---- Hilo ----*/
static void Th_Principal(void *argument);

/*---- Cambiar modo ----*/
static void entrar_modo (modo_t nuevo);

/*---- Reloj ----*/
static void leer_hora(uint32_t *h, uint32_t *m, uint32_t *s);
static void escribir_hora(uint32_t h, uint32_t m, uint32_t s);

/*---- Comunicación I2C ----*/
static int ina_escribir(uint8_t reg, uint16_t dato);
static int i2c_leer(I2C_Sensor_t sensor, uint8_t reg, float *valor);

/*---- Entradas de los módulos ----*/
static void atender_joystick(mensaje_joystick *msg_joy);
static void tarea_segundo(void);

/*---- Salidas hacia los módulos ----*/
static void led(uint8_t r, uint8_t g, uint8_t b, uint16_t semiperiodo_ms);
static void bip(TipoBip_t tipo);
static int buffer_LCD(void);
static void enviar_PC(float i, float v);

/*==========================================================
=            CREACIÓN DE HILO           =
==========================================================*/
 
int Init_Th_Principal (void) {
	Init_ThRGB();
	Init_Thclock();
	Init_Th_I2C();
	Init_Thjoy();
	Init_Th_LCD();
	Init_ThPWM();
	Init_Thcom();
	
  tid_Th_Principal= osThreadNew(Th_Principal, NULL, &Th_Principal_attr);
  if (tid_Th_Principal == NULL) {
    return(-1);
  }
 
  return(0);
}
 
static void Th_Principal(void *argument) {
	(void)argument;
	
	mensaje_joystick msg_joy;
	uint32_t h, m, s;
	uint8_t refrescar = 1U; // 1 = hay algo nuevo que pintar en el LCD
	
	ina_escribir(INA226_REG_CALIBRATION, INA226_CAL_VALUE);		// Calibración necesaria para leer la corriente
	entrar_modo(MODO_REPOSO);
	
	while(1){
		if (osMessageQueueGet(q_joy, &msg_joy, NULL, 50U) == osOK){
			atender_joystick(&msg_joy);
			refrescar = 1;
		}
		
		leer_hora(&h, &m, &s);
		if(s != ultimo_s){
			ultimo_s = s;
			tarea_segundo();
			refrescar = 1U;
		}
		
		// Solo se pinta si hay algo nuevo.
		if (refrescar){
			refrescar = !buffer_LCD();
		}
		
	}
}

/*==========================================================
=            CAMBIO DE MODO           =
==========================================================*/

static void entrar_modo (modo_t nuevo){
	
	uint32_t h, m, s;
	
	modo = nuevo;
	
	switch(modo){
		case MODO_REPOSO:
			ina_escribir(INA226_REG_CONFIG, INA226_CFG_PWEDOWN);	// Modo bajo consumo
			led(1U, 0U, 0U, 1000U); 	// Led RGB parpadeando en ROJO. 1 s encendido, 1 s apagado
			break;
		case MODO_MEDIDA:
			vista = VISTA_IV;
			ina_escribir(INA226_REG_CONFIG, INA226_CFG_CONT);	// Modo continuo
			osDelay(10U);		// Margen para la primera conversión ( evita leer valores antiguos)
			led(0U, 1U, 0U, 500U); 		// Led RGB parpadeando en VERDE. 500 ms encendido, 500 ms apagado
			ultimo_s = 0xFFFFFFFFU;
			break;
		case MODO_CONFIG:
			campo = CAMPO_H; 			//Se empieza editando las horas
			leer_hora(&h, &m, &s);
			aux_h = h;
			aux_m = m;
			aux_s = s;
			ina_escribir(INA226_REG_CONFIG, INA226_CFG_PWEDOWN);	// Modo bajo consumo
			led(0U, 0U, 1U, 300U); 		// Led RGB parpadeando en AZUL. 300 ms encendido, 300 ms apagado
			break;
	}
}

/*==========================================================
=            RELOJ (acceso h/m/s)           =
==========================================================*/

static void leer_hora(uint32_t *h, uint32_t *m, uint32_t *s){
	osKernelLock();
	*h = horas;
	*m = minutos;
	*s = segundos;
	osKernelUnlock();
}

static void escribir_hora(uint32_t h, uint32_t m, uint32_t s){
	osKernelLock();
	horas = h;
	minutos = m;
	segundos= s;
	osKernelUnlock();
}

/*==========================================================
=            COMUNICACIÓN I2C           =
==========================================================*/
 
static int ina_escribir(uint8_t reg, uint16_t dato){
	I2C_MsgIn_t peticion;
	I2C_MsgOut_t respuesta;
	
	peticion.operation = I2C_WRITE;
	peticion.sensor = SENSOR_INA226;
	peticion.command = reg;
	peticion.data_tx = dato;
	
	osMessageQueueReset(q_I2C_out);	// Descarta respuestas atrasadas de peticiones anteriores
	
	if (osMessageQueuePut(q_I2C_in, &peticion, 0U, TIMEOUT_I2C_MS) != osOK){
		return 0;
	}	
	if (osMessageQueueGet(q_I2C_out, &respuesta, NULL, TIMEOUT_I2C_MS) != osOK){
		return 0;
	}
	if(respuesta.sensor == SENSOR_INA226 && respuesta.command == reg){
		return 1;
	}
	
	return 0;	
}

static int i2c_leer(I2C_Sensor_t sensor, uint8_t reg, float *valor){
	I2C_MsgIn_t peticion;
	I2C_MsgOut_t respuesta;
	
	peticion.operation = I2C_READ;
	peticion.sensor = sensor;
	peticion.command = reg;
	peticion.data_tx = 0U;
	
	osMessageQueueReset(q_I2C_out);	// Descarta respuestas atrasadas de peticiones anteriores
	
	if (osMessageQueuePut(q_I2C_in, &peticion, 0U, TIMEOUT_I2C_MS) != osOK){
		return 0;
	}	
	if (osMessageQueueGet(q_I2C_out, &respuesta, NULL, TIMEOUT_I2C_MS) != osOK){
		return 0;
	}
	if(respuesta.sensor == sensor && respuesta.command == reg){
		*valor = respuesta.data_rx;		
		return 1;
	}
	
	return 0;	
}

/*==========================================================
=            ENTRADAS DE LOS MÓDULOS          =
==========================================================*/

static void atender_joystick(mensaje_joystick *msg_joy){
		
	// Cambiar de MODO con pulsación larga de CENTER
	if(msg_joy->es_larga == 1 && msg_joy->gesto == CENTER){	/* REPOSO -> MEDIDA -> CONFIG -> REPOSO*/
		bip(BIP_DOBLE_AVISO);
		if(modo == MODO_REPOSO){
			entrar_modo(MODO_MEDIDA);
		} else if(modo == MODO_MEDIDA){
			entrar_modo(MODO_CONFIG);
		} else{ // MODO_CONFIG
			entrar_modo(MODO_REPOSO);
		}
		return;
	}
	
	// Las demás pulsaciones largas se ignoran
	if(msg_joy->es_larga == 1){
		return;
	}

	bip(BIP_CORTO_OK);	// Bip en cualquier pulsación
	
	// Funciones del Modo MEDIDA
	if (modo == MODO_MEDIDA){
		switch(msg_joy->gesto){
			case RIGHT:		/* 1->2->3... */
				vista = (vista_t)((vista + 1U) % NUM_VISTAS); 
				break;		
			case LEFT:		/* 3->2->1... */
				vista = (vista_t)((vista + NUM_VISTAS - 1U) % NUM_VISTAS);
				break;
			case UP:			/* Borrar I MaxMin*/	
				I_max = 0; I_min = 0;
				I_extremos_validos = 0;
				break;
			case DOWN:		/* Borrar V MaxMin */
				V_max = 0; V_min = 0;
				V_extremos_validos = 0;
				break;
			case CENTER: 
				energia_activa = !energia_activa; 
				break;
			default: 
				break; 
		}
	} 
	// Funciones del Modo CONFIGURACION
	else if(modo == MODO_CONFIG){
		switch(msg_joy->gesto){
			case RIGHT: 	/* hora->min->seg->hora */ 
				campo = (campo_t)((campo + 1U) % NUM_CAMPOS); 
				break;	
			case LEFT:		/* seg->min->hora->seg */
				campo = (campo_t)((campo + NUM_CAMPOS - 1U) % NUM_CAMPOS);
				break;
			case UP:			/* Incrementa */	
				if (campo == CAMPO_H) 
					aux_h = (aux_h + 1U) % 24U;
				else if (campo == CAMPO_M)
					aux_m = (aux_m + 1U) % 60U;
				else 
					aux_s = (aux_s + 1U) % 60U;
				break;
			case DOWN:		/* Decrementa */
				if (campo == CAMPO_H) 
					aux_h = (aux_h + 23U) % 24U;
				else if (campo == CAMPO_M)
					aux_m = (aux_m + 59U) % 60U;
				else 
					aux_s = (aux_s + 59U) % 60U;
				break;
			case CENTER:	/* Se actualiza  el reloj*/
				escribir_hora(aux_h, aux_m, aux_s);
				break;
			default:
				break;
		}
	}
}

static void tarea_segundo(void){
	float temp, i, v, p;
	uint8_t ok_i = 0U;
	
	if (modo == MODO_CONFIG){
		return; 	// No hay adquisición ni envios
	}
	
	// Leer la temperatura (REPOSO y MEDIDA)
	if (i2c_leer(SENSOR_LM75B, LM75B_REG_TEMP, &temp)){
		temperatura = temp;
	}
	
	// 
	if (modo == MODO_MEDIDA){
		// Leer la corriente
		if(i2c_leer(SENSOR_INA226, INA226_REG_CURRENT, &i)){
			I_actual = i;
			ok_i = 1U;
			
			if (!I_extremos_validos){	
				I_max = i;
				I_min = i;
				I_extremos_validos = 1;
			}else{
				if (I_max < I_actual)
					I_max = I_actual;
				if (I_min > I_actual)
					I_min = I_actual;
			}
		}
		
		// Leer la tensión
		if(i2c_leer(SENSOR_INA226, INA226_REG_BUS_VOLTAGE, &v)){
			V_actual = v;
			
			// Enviar al PC solo si la corriente de este segundo también es válida
			if(ok_i){
				enviar_PC(I_actual, V_actual);
			}
			
			if (!V_extremos_validos){
				V_max = v;
				V_min = v;
				V_extremos_validos = 1;
			}else{
				if (V_max < V_actual)
					V_max = V_actual;
				if (V_min > V_actual)
					V_min = V_actual;
			}
		}
		
		if (i2c_leer(SENSOR_INA226, INA226_REG_POWER, &p)) {
			P_actual = p;
			
			if (energia_activa) {
				energia_seg++;
				energia_mJ = P_actual * (float)energia_seg;
			}	
		}
	}
}


/*==========================================================
=            SALIDAS HACIA LOS MODULOS           =
==========================================================*/

static void led(uint8_t r, uint8_t g, uint8_t b, uint16_t semiperiodo_ms){
	mensaje_RGB msg = { .R = r, .G = g, .B = b, .semiperiodo_ms = semiperiodo_ms };
	osMessageQueuePut(q_RGB, &msg, 0U, 10U);
}

static void bip(TipoBip_t tipo){
	mensaje_PWM msg = { .bip = tipo };
	osMessageQueuePut(q_PWM, &msg, 0U, 0U);
}

static void enviar_PC(float i, float v){
	char msg[64];
	uint32_t h, m, s;
	
	leer_hora(&h, &m, &s);
	sprintf((char*)msg, "%02u:%02u:%02u-->I:%.2f mA V:%.2f V\r\n", (unsigned)h, (unsigned)m, (unsigned)s, i, v);
	osMessageQueuePut(q_COM, msg, 0, 0);
}

static int buffer_LCD(void){
	
	MSGQUEUE_LCD_t msg;
	uint32_t h, m, s;
	
	leer_hora(&h, &m, &s);
	
	switch(modo){
		case MODO_REPOSO:
			sprintf((char*)msg.Buf, "SBM 2026 T: %.1f C", temperatura);
			msg.linea = 1;
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U) != osOK) 
				return 0;
			sprintf((char*)msg.Buf, "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);	// poner (unsigned)hora...??
			msg.linea = 2;
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U) != osOK)
				return 0;
			break;
		
		case MODO_MEDIDA:
			sprintf((char*)msg.Buf, "%02u:%02u:%02u T: %.1f C", (unsigned)h, (unsigned)m, (unsigned)s, temperatura);
			msg.linea = 1;
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U) != osOK)
				return 0;
		
			if (vista == VISTA_IV) {
				sprintf((char*)msg.Buf, "I: %.1fmA  V: %.2fV", I_actual, V_actual);
			} else if (vista == VISTA_I_MAXMIN) {
				sprintf((char*)msg.Buf, "Imax:%.1fmA Imin:%.1fmA", I_max, I_min);
			} else if (vista == VISTA_V_MAXMIN){ 
				sprintf((char*)msg.Buf, "Vmax:%.2fV Vmin:%.2fV", V_max, V_min);
			} else if (vista == VISTA_P) {
				sprintf((char*)msg.Buf, "P: %.2fmW", P_actual);
			} else { //VISTA_E
				sprintf((char*)msg.Buf, "t: %02us E: %.2fmJ", energia_seg, energia_mJ);
			}
			msg.linea = 2;
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U) != osOK)
				return 0;
			break;
			
		case MODO_CONFIG:
			sprintf((char*)msg.Buf, "PROGRAMAR HORA");
			msg.linea = 1;
			msg.subrayado = 0;
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U) != osOK)
				return 0;
			sprintf((char*)msg.Buf, "%02u:%02u:%02u", (unsigned)aux_h, (unsigned)aux_m, (unsigned)aux_s);
			msg.linea = 2;
			if (campo == CAMPO_H)      msg.subrayado = 1;
			else if (campo == CAMPO_M) msg.subrayado = 2;
			else                       msg.subrayado = 3;
			
			if (osMessageQueuePut(q_lcd, &msg, 0U, 50U)!= osOK)
				return 0;
			break;
			
	}
	return 1;
}

