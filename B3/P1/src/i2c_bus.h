#ifndef I2C_BUS_H
#define I2C_BUS_H

/*----------------- INCLUDES NECESARIOS -----------------*/
#include "cmsis_os2.h"
#include <stdint.h>

/*----------------- MACROS -----------------*/
/* Registros: se usan como campo "command" de los mensajes */
#define LM75B_REG_TEMP					0x00		// Registro interno para lee la temperatura	
#define INA226_REG_CONFIG       0x00    // Registro de configuración
#define INA226_REG_BUS_VOLTAGE	0x02		// Registro para leer la tensión del bus
#define INA226_REG_POWER 				0x03		// Registro para leer la potencia
#define INA226_REG_CURRENT			0x04		// Registro para leer la corriente
#define INA226_REG_CALIBRATION	0x05		// Registro para escribir la calibración
#define INA226_CAL_VALUE        0x5000  // Valor de calibración para R_shunt = 0.1 Ohm y Current_LSB = 0.0025 mA (20480 = 0x5000)
#define INA226_CFG_CONT         0x4127  // Valor de modo continuo
#define INA226_CFG_PWEDOWN			0x4120	// Valor de modo bajo consumo

/*----------------- TIPOS DE DATOS -----------------*/

/* Enumeraciones */
typedef enum {
    SENSOR_LM75B,
    SENSOR_INA226
} I2C_Sensor_t;

typedef enum {
    I2C_READ,
    I2C_WRITE
} I2C_Operation_t;

/* Estructuras */
typedef struct {
    I2C_Operation_t operation;
    I2C_Sensor_t    sensor;
    uint8_t         command;
    uint16_t        data_tx;
} I2C_MsgIn_t;

typedef struct {
    I2C_Sensor_t    sensor;
    uint8_t         command;
    float           data_rx;
} I2C_MsgOut_t;

/*----------------- VARIABLES GLOBALES -----------------*/
extern osMessageQueueId_t q_I2C_in;
extern osMessageQueueId_t q_I2C_out;

/*----------------- FUNCIONES PÚBLICAS -----------------*/
int Init_Th_I2C(void);
int Init_Th_I2C_Test (void);

#endif