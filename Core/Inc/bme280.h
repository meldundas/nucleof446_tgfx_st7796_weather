#ifndef __BME280_H
#define __BME280_H

#include <stdint.h>
#include "stm32f4xx_hal.h"          // I2C_HandleTypeDef comes from your HAL

/* ------------------------------------------------------------------ */
/* BME280 I²C address (0x76 or 0x77 – pick the one on your board)   */
#define BME280_I2C_ADDRESS      0x76            /* 7‑bit address */

/* ------------------------------------------------------------------ */
/* Register map (only what we need for this demo)                     */
#define BME280_REG_CHIP_ID          0xD0
#define BME280_REG_SOFTRESET        0xE0
#define BME280_REG_STATUS           0xF3
#define BME280_REG_CTRL_HUM         0xF2
#define BME280_REG_CTRL_MEAS        0xF4
#define BME280_REG_CONFIG           0xF5

/* Data registers – they are contiguous so we can read them in one burst */
#define BME280_REG_PRESS_MSB        0xF7      /* 3 bytes pressure   */
#define BME280_REG_TEMP_MSB         0xFA      /* 3 bytes temperature */
#define BME280_REG_HUM_MSB          0xFD      /* 2 bytes humidity    */

/* ------------------------------------------------------------------ */
/* Oversampling and mode bits – same as the BMP driver but with more options */
typedef enum {
    BME280_OSRS_SKIPPED = 0,
    BME280_OSRS_X1      = 1,
    BME280_OSRS_X2      = 2,
    BME280_OSRS_X4      = 3,
    BME280_OSRS_X8      = 4,
    BME280_OSRS_X16     = 5
} bme280_osrs_t;

typedef enum {
    BME280_MODE_SLEEP   = 0,
    BME280_MODE_FORCED  = 1,
    BME280_MODE_NORMAL  = 3
} bme280_mode_t;

/* ------------------------------------------------------------------ */
/* Calibration data structure – see the datasheet section 5.2.4        */
typedef struct {
    uint16_t dig_T1;   int16_t dig_T2;  int16_t dig_T3;
    uint16_t dig_P1;   int16_t dig_P2;  int16_t dig_P3;
    int16_t  dig_P4;   int16_t dig_P5;  int16_t dig_P6;
    int16_t  dig_P7;   int16_t dig_P8;  int16_t dig_P9;
    uint8_t  dig_H1;   uint16_t dig_H2; uint8_t  dig_H3;
    int16_t  dig_H4;   int16_t dig_H5;  int8_t  dig_H6;
} bme280_calib_data_t;

/* ------------------------------------------------------------------ */
/* Public driver API ------------------------------------------------- */
typedef enum {
    BME280_OK      = 0,
    BME280_ERROR   = 1,
    BME280_TIMEOUT = 2
} bme280_status_t;

bme280_status_t BME280_Init(I2C_HandleTypeDef *hi2c);
bme280_status_t BME280_ReadRawTemperature(I2C_HandleTypeDef *hi2c, int32_t *rawTemp);
bme280_status_t BME280_ReadRawPressure(I2C_HandleTypeDef *hi2c, int32_t *rawPres);
bme280_status_t BME280_ReadRawHumidity(I2C_HandleTypeDef *hi2c, uint16_t *rawHum);
bme280_status_t BME280_ReadRaw(I2C_HandleTypeDef *hi2c, int32_t *rawTemp, int32_t *rawPres, int32_t *rawHum);

float BME280_GetCompensatedTemperature(int32_t rawTemp);
uint32_t BME280_GetCompensatedPressure(int32_t rawPres);
float BME280_GetCompensatedHumidity(int32_t rawHum);

/* If you want a single helper that does everything: */
bme280_status_t BME280_ReadAll(I2C_HandleTypeDef *hi2c,
                               float *temperature, uint32_t *pressure,
                               float *humidity);

#endif /* __BME280_H */