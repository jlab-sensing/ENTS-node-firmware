/**
 * @file     sdi12.h
 * @author   Stephen Taylor
 * @brief    Interface for sdi12 sensors
 * @date     4/1/2024
 * Copyright 2024 jLab
 */

/**
 * @ingroup stm32
 * @defgroup sdi12 SDI-12 Sensors
 * @brief Library for interfacing with SDI-12 sensors
 */

#ifndef LIB_SDI12_INCLUDE_SDI12_H_
#define LIB_SDI12_INCLUDE_SDI12_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>

#include "gpio.h"
#include "main.h"
#include "tim.h"
#include "usart.h"

/**
 * @ingroup sdi12
 * @defgroup sdi12Interface Interface
 * @brief Library for interfacing with SDI-12 sensors
 *
 * This library is designed to read measurements from SDI-12 sensors.
 *
 * Protocol Specification: https://www.sdi-12.org/
 * Implemented hardware interface: https://www.osti.gov/servlets/purl/1214143
 *
 * Examples:
 * - @ref example_sdi12.c
 *
 * @{
 */

/** Status codes for the Fram library*/
typedef enum {
  SDI12_OK = 0,
  SDI12_ERROR = -1,
  SDI12_TIMEOUT_ON_READ = -2,
  SDI12_PARSING_ERROR = -3,
} SDI12Status;

/* The returned values from a SDI12 get measurement command*/
typedef struct {
  char Address;
  uint16_t Time;
  uint8_t NumValues;
} SDI12_Measure_TypeDef;

/**
******************************************************************************
* @brief    Wake all sensors on the data line.
*
* @param    void
* @return   void
******************************************************************************
*/
void SDI12WakeSensors(void);

/**
******************************************************************************
* @brief    Send a command via SDI12
*
* @param    const char *, command
* @return   SDI12Status
******************************************************************************
*/
SDI12Status SDI12SendCommand(const char *command, uint8_t size);

/**
******************************************************************************
* @brief    Read data from a TEROS-12 sensor via SDI-12
*
* @param    char *, buffer
* @param    uint16_t, bufferSize
* @param    uint16_t, timeoutMillis
* @param    const char *, command
* @return   SDI12Status
******************************************************************************
*/
SDI12Status SDI12ReadData(char *buffer, uint16_t bufferSize,
                          uint16_t timeoutMillis);

/**
******************************************************************************
* @brief    This is a function to read a measurement from a particular sensor.
*
* @param    char const addr, the device address
* @param    SDI12_Measure_TypeDef, a custom struct to store the measurement
*information returned from start measurement
* @param    char* the measurement data returned
* @param    uint16_t timeoutMillis time out in milliseconds
* @return   SDI12Status
******************************************************************************
*/
SDI12Status SDI12GetMeasurement(uint8_t addr,
                                SDI12_Measure_TypeDef *measurement_info,
                                char *measurement_data, uint16_t timeoutMillis);

/**
 * @brief Starts a measurement and waits until the data is ready.
 *
 * Sends the aM! command, checks the aTTTn response and then blocks until the
 * service request (a\<CR>\<LF>) is received. Unlike SDI12GetMeasurement() the
 * data is not read out, use SDI12GetData() to read each of the aD0! through
 * aD9! data responses. This is required for sensors that return more values
 * than fit in a single data response, such as the TEROS 54.
 *
 * @param addr Address of the sensor
 * @param measurement_info Structure to store the aTTTn response in
 * @param timeoutMillis Timeout of each read in milliseconds
 * @return SDI12Status
 */
SDI12Status SDI12StartMeasurement(uint8_t addr,
                                  SDI12_Measure_TypeDef *measurement_info,
                                  uint16_t timeoutMillis);

/**
 * @brief Reads one data response with the aDn! command.
 *
 * The response is stored as a null terminated string without the trailing
 * \<CR>\<LF>. The first character of the response is the sensor address.
 *
 * @param addr Address of the sensor
 * @param index Index n of the data command (0 to 9)
 * @param buffer Buffer to store the response in
 * @param bufferSize Size of the buffer, at most bufferSize - 1 characters are
 * read
 * @param timeoutMillis Timeout of the read in milliseconds
 * @return SDI12Status
 */
SDI12Status SDI12GetData(uint8_t addr, uint8_t index, char *buffer,
                         uint16_t bufferSize, uint16_t timeoutMillis);

/**
 * @brief Get the address of the current SDI-12 sensor.
 *
 * Only a single sensor can be connected to the bus at a time.
 *
 * @param addr Pointer to a character array where the address will be stored.
 *
 * @return SDI12Status
 */
SDI12Status SDI12GetAddress(char *addr, uint16_t timeoutMillis);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif  // LIB_SDI12_INCLUDE_SDI12_H_
