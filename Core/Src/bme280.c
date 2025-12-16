#include "bme280.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/* Global calibration data – must be filled by Init() */
static bme280_calib_data_t g_calib;

/* Compensation variable used in temperature (like B5_comp in BMP) */
static int32_t t_fine = 0;          /* shared between temp, press & hum */

/* ------------------------------------------------------------------ */
/* I²C helpers – identical to the BMP file. Replace with your HAL calls   */
static bme280_status_t bme280_i2c_read(I2C_HandleTypeDef *hi2c,
                                       uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Read(hi2c, BME280_I2C_ADDRESS << 1, reg,
                         I2C_MEMADD_SIZE_8BIT, buf, len, HAL_MAX_DELAY) != HAL_OK)
        return BME280_ERROR;
    return BME280_OK;
}

static bme280_status_t bme280_i2c_write(I2C_HandleTypeDef *hi2c,
                                        uint8_t reg, const uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Write(hi2c, BME280_I2C_ADDRESS << 1, reg,
                          I2C_MEMADD_SIZE_8BIT, (uint8_t*)buf, len, HAL_MAX_DELAY) != HAL_OK)
        return BME280_ERROR;
    return BME280_OK;
}

/* ------------------------------------------------------------------ */
/* Helper to read the whole calibration block (0x88‑0xA1 + 0xE1‑0xE7) */
static bme280_status_t bme280_read_calib(I2C_HandleTypeDef *hi2c)
{
    uint8_t calib[33];          /* 0x88–0xA1 (26 bytes) + 0xE1–0xE7 (7 bytes) */
    if (bme280_i2c_read(hi2c, 0x88, calib, 26) != BME280_OK)
        return BME280_ERROR;
    if (bme280_i2c_read(hi2c, 0xE1, &calib[26], 7) != BME280_OK)
        return BME280_ERROR;

    g_calib.dig_T1 = ((uint16_t)calib[1] << 8) | calib[0];
    g_calib.dig_T2 = ((int16_t)calib[3] << 8) | calib[2];
    g_calib.dig_T3 = ((int16_t)calib[5] << 8) | calib[4];

    g_calib.dig_P1 = ((uint16_t)calib[7] << 8) | calib[6];
    g_calib.dig_P2 = ((int16_t)calib[9] << 8) | calib[8];
    g_calib.dig_P3 = ((int16_t)calib[11] << 8) | calib[10];
    g_calib.dig_P4 = ((int16_t)calib[13] << 8) | calib[12];
    g_calib.dig_P5 = ((int16_t)calib[15] << 8) | calib[14];
    g_calib.dig_P6 = ((int16_t)calib[17] << 8) | calib[16];
    g_calib.dig_P7 = ((int16_t)calib[19] << 8) | calib[18];
    g_calib.dig_P8 = ((int16_t)calib[21] << 8) | calib[20];
    g_calib.dig_P9 = ((int16_t)calib[23] << 8) | calib[22];

    g_calib.dig_H1 = calib[25];
    g_calib.dig_H2 = ((uint16_t)calib[27] << 8) | calib[26];
    g_calib.dig_H3 = calib[28];
    g_calib.dig_H4 = ((int16_t)(calib[29] << 4) | (calib[30] & 0x0F));
    g_calib.dig_H5 = ((int16_t)(calib[31] << 4) | (calib[30] >> 4));
    g_calib.dig_H6 = (int8_t)calib[32];

    return BME280_OK;
}

/* ------------------------------------------------------------------ */
/* Public API implementation */

bme280_status_t BME280_Init(I2C_HandleTypeDef *hi2c)
{
    /* Reset the sensor */
    uint8_t rst = 0xB6;            /* soft reset command */
    if (bme280_i2c_write(hi2c, BME280_REG_SOFTRESET, &rst, 1) != BME280_OK)
        return BME280_ERROR;
    HAL_Delay(10);                 /* datasheet says > 3 ms */

    /* Verify chip ID */
    uint8_t id = 0;
    if (bme280_i2c_read(hi2c, BME280_REG_CHIP_ID, &id, 1) != BME280_OK)
        return BME280_ERROR;
    if (id != 0x60)   /* BME280 = 0x60, BMP280 = 0x58 */
        return BME280_ERROR;

    /* Read calibration data */
    if (bme280_read_calib(hi2c) != BME280_OK)
        return BME280_ERROR;

    /* Configure oversampling: humidity X1, temp & press X1, normal mode */
    uint8_t ctrl_hum = BME280_OSRS_X1;           /* Humidity oversample 1 */
    if (bme280_i2c_write(hi2c, BME280_REG_CTRL_HUM, &ctrl_hum, 1) != BME280_OK)
        return BME280_ERROR;

    uint8_t ctrl_meas = (BME280_OSRS_X1 << 5) | (BME280_OSRS_X1 << 2) | BME280_MODE_NORMAL;
    if (bme280_i2c_write(hi2c, BME280_REG_CTRL_MEAS, &ctrl_meas, 1) != BME280_OK)
        return BME280_ERROR;

    /* Config register – t_sb=0 (0.5 ms), filter=off, spi3w_en=0 */
    uint8_t cfg = 0x00;
    if (bme280_i2c_write(hi2c, BME280_REG_CONFIG, &cfg, 1) != BME280_OK)
        return BME280_ERROR;

    return BME280_OK;
}

bme280_status_t BME280_ReadRaw(I2C_HandleTypeDef *hi2c, int32_t *rawTemp, int32_t *rawPres, int32_t *rawHum)
{
    uint8_t buf[8];
    if (bme280_i2c_read(hi2c, BME280_REG_PRESS_MSB, buf, 8) != BME280_OK)
        return BME280_ERROR;
    *rawPres = ((int32_t)buf[0] << 12) | ((int32_t)buf[1] << 4) | (buf[2] >> 4);
    *rawTemp = ((int32_t)buf[3] << 12) | ((int32_t)buf[4] << 4) | (buf[5] >> 4);
    *rawHum = ((int32_t)buf[6] << 8) | (int32_t)buf[7];

    return BME280_OK;
}


/* Raw data helpers – just read the registers */
bme280_status_t BME280_ReadRawTemperature(I2C_HandleTypeDef *hi2c, int32_t *rawTemp)
{
    uint8_t buf[3];
    if (bme280_i2c_read(hi2c, BME280_REG_TEMP_MSB, buf, 3) != BME280_OK)
        return BME280_ERROR;
    *rawTemp = ((int32_t)buf[0] << 12) | ((int32_t)buf[1] << 4) | (buf[2] >> 4);
    return BME280_OK;
}

bme280_status_t BME280_ReadRawPressure(I2C_HandleTypeDef *hi2c, int32_t *rawPres)
{
    uint8_t buf[3];
    if (bme280_i2c_read(hi2c, BME280_REG_PRESS_MSB, buf, 3) != BME280_OK)
        return BME280_ERROR;
    *rawPres = ((int32_t)buf[0] << 12) | ((int32_t)buf[1] << 4) | (buf[2] >> 4);
    return BME280_OK;
}

bme280_status_t BME280_ReadRawHumidity(I2C_HandleTypeDef *hi2c, uint16_t *rawHum)
{
    uint8_t buf[2];
    if (bme280_i2c_read(hi2c, BME280_REG_HUM_MSB, buf, 2) != BME280_OK)
        return BME280_ERROR;
    *rawHum = ((uint16_t)buf[0] << 8) | buf[1];
    return BME280_OK;
}

/* ------------------------------------------------------------------ */
/* Compensation algorithms – taken straight from the datasheet (section 5.4–5.6) */

float BME280_GetCompensatedTemperature(int32_t rawTemp)
{
    int32_t var1, var2;
	float T;

	var1 = ((((rawTemp >> 3) - ((int32_t)g_calib.dig_T1 << 1))) * ((int32_t)g_calib.dig_T2)) >> 11;
	var2 = (((((rawTemp >> 4) - ((int32_t)g_calib.dig_T1)) * ((rawTemp >> 4) - ((int32_t)g_calib.dig_T1))) >> 12) * ((int32_t)g_calib.dig_T3)) >> 14;

    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T / 100.0f;
}

uint32_t BME280_GetCompensatedPressure(int32_t rawPres)
{
    int64_t var1, var2, p;

	var1 = ((int64_t)t_fine) - 128000;
	var2 = var1 * var1 * (int64_t)g_calib.dig_P6;
	var2 = var2 + ((var1 * (int64_t)g_calib.dig_P5) << 17);
	var2 = var2 + (((int64_t)g_calib.dig_P4) << 35);
	var1 = ((var1 * var1 * (int64_t)g_calib.dig_P3) >> 8) + ((var1 * (int64_t)g_calib.dig_P2) << 12);
	var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)g_calib.dig_P1) >> 33;

	if (var1 == 0) {
		return 0; // avoid exception caused by division by zero
	}

	p = 1048576 - rawPres;
	p = (((p << 31) - var2) * 3125) / var1;
	var1 = (((int64_t)g_calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
	var2 = (((int64_t)g_calib.dig_P8) * p) >> 19;

	p = ((p + var1 + var2) >> 8) + (((int64_t)g_calib.dig_P7) << 4);
	return (uint32_t)p;
}

float BME280_GetCompensatedHumidity(int32_t rawHum)
{
    int32_t v_x1_u32r;
	float h;

	v_x1_u32r = (t_fine - ((int32_t)76800));
	v_x1_u32r = (((((rawHum << 14) - (((int32_t)g_calib.dig_H4) << 20) - (((int32_t)g_calib.dig_H5) * v_x1_u32r)) + ((int32_t)16384)) >> 15) *
	(((((((v_x1_u32r * ((int32_t)g_calib.dig_H6)) >> 10) * (((v_x1_u32r * ((int32_t)g_calib.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) * ((int32_t)g_calib.dig_H2) + 8192) >> 14));
	v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)g_calib.dig_H1)) >> 4));
	v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
	v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
	h = (v_x1_u32r >> 12) / 1024.0;
	if (h > 100.0) {
		h = 100.0;
	} else if (h < 0.0) {
		h = 0.0;
	}
	return h;
}

/* ------------------------------------------------------------------ */
/* Convenience wrapper that reads all three raw values and returns compensated results */

bme280_status_t BME280_ReadAll(I2C_HandleTypeDef *hi2c,
                               float *temperature, uint32_t *pressure,
                               float *humidity)
{
    int32_t rawTemp = 0, rawPres = 0, rawHum = 0;

    if (BME280_ReadRaw(hi2c, &rawTemp, &rawPres, &rawHum) != BME280_OK)
    	return BME280_ERROR;

    if (temperature) *temperature = BME280_GetCompensatedTemperature(rawTemp);
    if (pressure)   *pressure   = BME280_GetCompensatedPressure(rawPres);
    if (humidity)   *humidity   = BME280_GetCompensatedHumidity(rawHum);

    return BME280_OK;
}
