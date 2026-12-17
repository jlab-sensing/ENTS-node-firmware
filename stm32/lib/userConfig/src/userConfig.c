/**
 ******************************************************************************
 * @file     userConfig.h
 * @author   Ahmed Hassan Falah
 * @brief    This file contains all the function definitions for
 *           the userConfig library.
 *
 * @date     10/13/2024
 ******************************************************************************
 * Copyright [2024] <Ahmed Hassan Falah>
 */

/* Includes ------------------------------------------------------------------*/
#include "userConfig.h"

#include "sys_app.h"

// Stores each byte received via UART interrupt.
static uint8_t charRx;
// Receive buffer for encoded configuration data.
static uint8_t RX_Buffer[UserConfiguration_size];
// Acknowledgment message sent to the GUI.
uint8_t ack[] = "ACK";
// Static variable to store the loaded user configuration in RAM
static UserConfiguration loadedConfig = UserConfiguration_init_zero;
// Request flag: 0x01 = Receive, 0x02 = Send, 0x05 = Initial/Invalid.
static uint8_t RQFlag = 0x05;
// Flag indicating if the request flag byte has been received.
static bool checked;

#ifdef TEST_USER_CONFIG

// List of boards

// MCP
#define MCP_A_WATER_TANK 1
#define MCP_B_WEATHER_STATION 2
#define MCP_C_TUNNEL_1_WEST 3
#define MCP_D_TUNNEL_2_EAST 4
#define MCP_E_FIELD 5
#define MCP_F_BED_20_SOIL 6
#define MCP_G_BED_20_IRRIGATION 7
#define MCP_H_BED_19_SOIL 8
#define MCP_I_BED_19_IRRIGATION 9
#define MCP_L_BED_11_IRRIGATION 10
#define MCP_M_GREENHOUSE 11
#define MCP_N_COMPOST 12

// TFF
#define TFF_IRRIGATION_HEAD 13
#define TFF_HOOP 14
#define TFF_WEATHER 15
#define TFF_IRRIGATION_END 16

// UCSC Farm
#define UCSC_FARM_ROW_6 17
#define UCSC_FARM_ROW_4 18
#define UCSC_FARM_ROW_2 19
#define UCSC_FARM_IRRIGATION 20

// Kearney
#define KARE_ROW_1_RIGHT 21
#define KARE_ROW_2_LEFT 22
#define KARE_ROW_3_RIGHT 23
#define KARE_ROW_4_LEFT 24
#define KARE_ROW_5_LEFT 25
#define KARE_ROW_6_RIGHT 26
#define KARE_IRRIGATION_RED 27
#define KARE_IRRIGATION_BLACK 28

// Kearney Demo
#define KARE_DEMO_WEATHER_STATION 29
#define KARE_DEMO_WATERMARK 30
#define KARE_DEMO_TEROS12 31
#define KARE_DEMO_SOIL_MOISTURE_ATMOSPHERE 32

// Change this define to switch to the hardcoded user config for that board.
#define TEST_USER_CONFIG_CELL KARE_DEMO_WEATHER_STATION

// Put in the wifi hotspot details here (to be applied to all configs).
#define TEST_USER_CONFIG_WIFI_SSID "NodeFlow"
// "Cudy-A0BF-MCP-UCCEP-NodeFlow"
#define TEST_USER_CONFIG_WIFI_PASSWORD "NodeFlow"
// "78070004"

#define TEST_USER_CONFIG_UPLOAD_INTERVAL 60

const static UserConfiguration testConfig = {
#if TEST_USER_CONFIG_CELL == MCP_A_WATER_TANK
    .logger_id = 1324,
    .cell_id = 2768,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_ALSMPM2F, 2768, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_B_WEATHER_STATION
    // #error Change defines in watermark.h to use the resistor divider, then
    // comment out this error. ALSO 4.7 KOHM
    .logger_id = 1033,
    .cell_id = 2769,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_EDU0157, 2769, 0x42},
                                 {EnabledSensor_WATERMARK200TS, 2769, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_C_TUNNEL_1_WEST
    .logger_id = 1425,
    .cell_id = 2770,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2770, 18}},  // and GND p20
#elif TEST_USER_CONFIG_CELL == MCP_D_TUNNEL_2_EAST
    .logger_id = 1426,
    .cell_id = 2771,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2771, 18}},  // and GND p20
#elif TEST_USER_CONFIG_CELL == MCP_E_FIELD
    .logger_id = 1621,  // 1427
    .cell_id = 2782,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2782, 18},  // and GND p20
                                 {EnabledSensor_SEN0257, 2782, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_F_BED_20_SOIL
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1428,
    .cell_id = 2772,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 5,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2772, 21},  // 15cm
         {EnabledSensor_WATERMARK200SS, 2773, 22},  // 25cm
         {EnabledSensor_WATERMARK200TS, 2772, 24},  // 15cm
         {EnabledSensor_SEN0308, 2772, 16},         // 15cm
         {EnabledSensor_SEN0308, 2773, 18}},        // 25cm
#elif TEST_USER_CONFIG_CELL == MCP_G_BED_20_IRRIGATION
    .logger_id = 1429,
    .cell_id = 2774,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2774, 18},  // and GND p20
                                 {EnabledSensor_SEN0257, 2774, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_H_BED_19_SOIL
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1430,
    .cell_id = 2775,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 5,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2775, 21},  // 15cm
         {EnabledSensor_WATERMARK200SS, 2776, 22},  // 25cm
         {EnabledSensor_WATERMARK200TS, 2775, 24},  // 15cm
         {EnabledSensor_SEN0308, 2775, 16},         // 15cm
         {EnabledSensor_SEN0308, 2776, 18}},        // 25cm
#elif TEST_USER_CONFIG_CELL == MCP_I_BED_19_IRRIGATION
    .logger_id = 1456,  // 1431 old
    .cell_id = 2777,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2777, 18},  // and GND p20
                                 {EnabledSensor_SEN0257, 2777, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_L_BED_11_IRRIGATION
    .logger_id = 1432,
    .cell_id = 2778,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_SEN0257, 2778, 21}},
#elif TEST_USER_CONFIG_CELL == MCP_M_GREENHOUSE
    .logger_id = 1433,
    .cell_id = 2779,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2779, 18}},  // and GND p20
#elif TEST_USER_CONFIG_CELL == MCP_N_COMPOST
    // #error Change defines in watermark.h to use the resistor divider, then
    // comment out this error. ALSO 3.3 KOHM
    .logger_id = 1434,
    .cell_id = 2780,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_WATERMARK200TS, 2780, 21},
                                 {EnabledSensor_WATERMARK200TS, 2781, 22}},
#elif TEST_USER_CONFIG_CELL == TFF_IRRIGATION_HEAD
    .logger_id = 1852,
    .cell_id = 3032,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 3,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 3032, 18},
                                 {EnabledSensor_SEN0257, 3032, 21},
                                 {EnabledSensor_ALSMPM2F, 3032, 22}},
#elif TEST_USER_CONFIG_CELL == TFF_HOOP
    // #error Change defines in watermark.h to use the resistor divider, then
    // comment out this error. ALSO 4.7 KOHM
    .logger_id = 1853,
    .cell_id = 3033,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple =
        {// {EnabledSensor_WATERMARK200SS, 3037, 21}, // 20cm, va3
         //  {EnabledSensor_WATERMARK200SS, 3038, 22}, // 40cm, va3
         {EnabledSensor_WATERMARK200TS, 3033, 24},   // west in air, divider
         {EnabledSensor_WATERMARK200TS, 3036, 18}},  // center in air, divider
#elif TEST_USER_CONFIG_CELL == TFF_WEATHER
    // #error Change defines in watermark.h to use the resistor divider, then
    // comment out this error. ALSO 4.7 KOHM
    .logger_id = 1854,
    .cell_id = 3034,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_EDU0157, 3034, 0x42},
                                 {EnabledSensor_WATERMARK200TS, 3034, 21}},
#elif TEST_USER_CONFIG_CELL == TFF_IRRIGATION_END
    .logger_id = 1855,
    .cell_id = 3035,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_SEN0257, 3035, 21}},
#elif TEST_USER_CONFIG_CELL == UCSC_FARM_ROW_6
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1265,
    .cell_id = 2646,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2504, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2505, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2506, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2646, 18}},
#elif TEST_USER_CONFIG_CELL == UCSC_FARM_ROW_4
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1263,
    .cell_id = 2645,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2507, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2508, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2509, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2645, 18}},
#elif TEST_USER_CONFIG_CELL == UCSC_FARM_ROW_2
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1258,
    .cell_id = 2644,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2510, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2511, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2512, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2646, 18}},
#elif TEST_USER_CONFIG_CELL == UCSC_FARM_IRRIGATION
    // #error Ensure that the solenoid is manually configured.
    .logger_id = 1267,
    .cell_id = 2647,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_BME280, 2647, 0x77}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_1_RIGHT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1225,
    .cell_id = 2570,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2570, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2571, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2572, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2573, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_2_LEFT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1226,
    .cell_id = 2574,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2574, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2575, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2576, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2577, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_3_RIGHT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1227,
    .cell_id = 2578,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2578, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2579, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2580, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2581, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_4_LEFT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1228,
    .cell_id = 2582,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2582, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2583, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2584, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2585, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_5_LEFT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1229,
    .cell_id = 2586,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2586, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2587, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2588, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2589, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_ROW_6_RIGHT
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 1230,
    .cell_id = 2590,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 4,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 2590, 21},  // 20cm
         {EnabledSensor_WATERMARK200SS, 2591, 22},  // 40cm
         {EnabledSensor_WATERMARK200SS, 2592, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 2593, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_IRRIGATION_RED
    // #error Enable latching solenoid on pin 15
    .logger_id = 1231,
    .cell_id = 2594,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2594, 18},
                                 {EnabledSensor_SEN0257, 2594, 21}},
#elif TEST_USER_CONFIG_CELL == KARE_IRRIGATION_BLACK
    // #error Enable latching solenoid on pin 15
    .logger_id = 1232,
    .cell_id = 2595,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_D10, 2595, 18},
                                 {EnabledSensor_SEN0257, 2595, 21}},
#elif TEST_USER_CONFIG_CELL == KARE_DEMO_WEATHER_STATION
    .logger_id = 2017,
    .cell_id = 3692,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_EDU0157, 3692, 0x42}},
#elif TEST_USER_CONFIG_CELL == KARE_DEMO_WATERMARK
    // #error Change defines in watermark.h to use the adapter, then comment out
    // this error.
    .logger_id = 2018,
    .cell_id = 3693,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple =
        {{EnabledSensor_WATERMARK200SS, 3693, 21},  // 20cm
         //  {EnabledSensor_WATERMARK200SS, 2591, 22},  // 40cm
         //  {EnabledSensor_WATERMARK200SS, 2592, 24},  // 60cm
         {EnabledSensor_WATERMARK200TS, 3693, 18}},
#elif TEST_USER_CONFIG_CELL == KARE_DEMO_TEROS12
    .logger_id = 2019,
    .cell_id = 3694,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 1,
    .enabled_sensors_multiple = {{EnabledSensor_Teros12, 3694, 21}},
#elif TEST_USER_CONFIG_CELL == KARE_DEMO_SOIL_MOISTURE_ATMOSPHERE
    .logger_id = 2020,
    .cell_id = 3695,
    .Upload_method = Uploadmethod_LoRa,
    .Upload_interval = TEST_USER_CONFIG_UPLOAD_INTERVAL,
    .enabled_sensors_multiple_count = 2,
    .enabled_sensors_multiple = {{EnabledSensor_SEN0308, 3695, 21},
                                 {EnabledSensor_BME280, 3695, 0x77}},

#else
#error Invalid test user config selected.
#endif
    // calibration values are taken from 2.2.3-033
    .Voltage_Slope = -0.00039326,
    .Voltage_Offset = 4.92916378e-05,
    .Current_Slope = -1.18693164e-10,
    .Current_Offset = 4.14518594e-05,
    .WiFi_SSID = TEST_USER_CONFIG_WIFI_SSID,
    .WiFi_Password = TEST_USER_CONFIG_WIFI_PASSWORD,
    .API_Endpoint_URL = "http://dirtviz.jlab.ucsc.edu/api/sensor/",
    // port is not used
    .API_Endpoint_Port = 80};
#endif  // TEST_USER_CONFIG

// Initialize Advance Trace for interrupt-based receiving
void UserConfig_InitAdvanceTrace() {
  // Set up the callback function
  UTIL_ADV_TRACE_StartRxProcess(UserConfig_RxCallback);
}

// UART interrupt callback function. Handles incoming data based on RQFlag.
void UserConfig_RxCallback(uint8_t *pData, uint16_t Size, uint8_t Error) {
  if (Error == 0 && Size == 1) {
    charRx = *pData;

    if (!checked) {
      RQFlag = charRx;  // First byte received
      checked = true;
      if (RQFlag == 0x01) return;  // Early return to avoid unnecessary checks.
    }

    switch (RQFlag) {
      case 0x01:  // Receive configuration data from GUI.
        UserConfig_InterruptHandler();
        break;
      case 0x02:  // Send current configuration data to GUI.
        UserConfig_SendCurrentUserConfig();
        break;
    }
  }
}

// Sends the current user configuration stored in FRAM to the GUI.
UserConfigStatus UserConfig_SendCurrentUserConfig(void) {
  uint16_t data_length;
  uint8_t length_buf[2];

  // Send ACK to the GUI
  HAL_UART_Transmit(&huart2, ack, sizeof(ack) - 1, HAL_MAX_DELAY);

  // Read the length of the encoded data from FRAM
  if (UserConfig_ReadFromFRAM(USER_CONFIG_LEN_ADDR, 2, length_buf) !=
      USERCONFIG_OK) {
    return USERCONFIG_FRAM_ERROR;
  }

  // Convert length bytes to integer
  data_length = (length_buf[0] << 8) | length_buf[1];

  // Send the encoded data length to the GUI
  HAL_UART_Transmit(&huart2, length_buf, 2, HAL_MAX_DELAY);

  // Read the encoded data from FRAM
  if (UserConfig_ReadFromFRAM(USER_CONFIG_START_ADDRESS, data_length,
                              RX_Buffer) != USERCONFIG_OK) {
    return USERCONFIG_FRAM_ERROR;
  }

  // Send the encoded data to the GUI
  HAL_UART_Transmit(&huart2, RX_Buffer, data_length, HAL_MAX_DELAY);
  checked = false;
  RQFlag = 0x05;
  NVIC_SystemReset();
  return USERCONFIG_OK;
}

// Handles the reception of new configuration data from the GUI via interrupt.
void UserConfig_InterruptHandler(void) {
  // buffer to store length in bytes
  static uint8_t length_buf[2];
  // length of received data after converting it
  static uint16_t data_length = 0;
  static uint16_t index = 0;
  static bool length_received = false;

  if (!length_received) {
    length_buf[index++] = charRx;
    if (index == 2) {
      data_length = (length_buf[0] << 8) | length_buf[1];
      index = 0;
      length_received = true;

      if (data_length > sizeof(RX_Buffer)) {
        uint8_t error_msg[] = "Data too large";
        HAL_UART_Transmit(&huart2, error_msg, strlen((char *)error_msg),
                          HAL_MAX_DELAY);
        length_received = false;
        checked = false;
      }
    }
  } else {
    // Accumulate incoming data into rx_buf based on received length
    RX_Buffer[index++] = charRx;
    if (index == data_length) {
      length_received = false;
      index = 0;
      HAL_UART_Transmit(&huart2, ack, sizeof(ack) - 1, HAL_MAX_DELAY);

      UserConfigStatus status = UserConfig_WriteToFRAM(
          USER_CONFIG_START_ADDRESS, RX_Buffer, data_length);

      if (status == USERCONFIG_OK) {
        uint8_t length_to_send[2] = {(data_length >> 8) & 0xFF,
                                     data_length & 0xFF};
        // Save encoded userconfig Length in the FRAM
        if (UserConfig_WriteToFRAM(USER_CONFIG_LEN_ADDR, length_to_send, 2) !=
            USERCONFIG_OK) {
          uint8_t error_msg[] = "FRAM Error";
          HAL_UART_Transmit(&huart2, error_msg, strlen((char *)error_msg),
                            HAL_MAX_DELAY);
        }
        // Send encoded userconfig Length back to GUI
        HAL_UART_Transmit(&huart2, length_to_send, 2, HAL_MAX_DELAY);
        // Read the received encoded data from FRAM
        UserConfig_ReadFromFRAM(USER_CONFIG_START_ADDRESS, data_length,
                                RX_Buffer);
        // Send the received data back to the GUI for confirmation
        HAL_UART_Transmit(&huart2, RX_Buffer, data_length, HAL_MAX_DELAY);
        checked = false;
        NVIC_SystemReset();
      } else {
        uint8_t error_msg[] = "FRAM Error";
        HAL_UART_Transmit(&huart2, error_msg, strlen((char *)error_msg),
                          HAL_MAX_DELAY);
      }
    }
  }
}

// Processes incoming user configuration data via UART using polling.
void UserConfig_ProcessDataPolling(void) {
  uint8_t length_buf[2];     // Buffer to store received data length in bytes
  uint16_t data_length = 0;  // Length received data

  // Poll to receive the length of the encoded data (2 bytes)
  if (HAL_UART_Receive(&huart2, length_buf, 2, 30000) == HAL_OK) {
    // Convert 2 bytes to length
    data_length = (length_buf[0] << 8) | length_buf[1];
    // Receive the actual encoded data of the received length
    if (HAL_UART_Receive(&huart2, RX_Buffer, data_length, HAL_MAX_DELAY) ==
        HAL_OK) {
      // Send acknowledgment ("ACK") to the GUI
      HAL_UART_Transmit(&huart2, ack, sizeof(ack) - 1, HAL_MAX_DELAY);
      // Write the received data to FRAM
      UserConfigStatus status = UserConfig_WriteToFRAM(
          USER_CONFIG_START_ADDRESS, RX_Buffer, data_length);

      if (status == USERCONFIG_OK) {
        uint8_t length_to_send[2] = {(data_length >> 8) & 0xFF,
                                     data_length & 0xFF};
        // Save encoded userconfig Length in the FRAM
        if (UserConfig_WriteToFRAM(USER_CONFIG_LEN_ADDR, length_to_send, 2) !=
            USERCONFIG_OK) {
          uint8_t error_msg[] = "FRAM Error";
          HAL_UART_Transmit(&huart2, error_msg, strlen((char *)error_msg),
                            HAL_MAX_DELAY);
        }
        // Send the received data back to the GUI for confirmation
        HAL_UART_Transmit(&huart2, length_to_send, 2, HAL_MAX_DELAY);
        UserConfig_ReadFromFRAM(USER_CONFIG_START_ADDRESS, data_length,
                                RX_Buffer);
        HAL_UART_Transmit(&huart2, RX_Buffer, data_length, HAL_MAX_DELAY);
      } else {
        // Handle FRAM write error
        uint8_t error_msg[] = "FRAM Error";
        HAL_UART_Transmit(&huart2, error_msg, strlen((char *)error_msg),
                          HAL_MAX_DELAY);
      }
      checked = false;
    }
  }
}

// Write data to FRAM
UserConfigStatus UserConfig_WriteToFRAM(uint16_t fram_addr, uint8_t *data,
                                        uint16_t length) {
  FramStatus status = FramWrite(fram_addr, data, length);
  return (status == FRAM_OK) ? USERCONFIG_OK : USERCONFIG_FRAM_ERROR;
}

// Read data from FRAM
UserConfigStatus UserConfig_ReadFromFRAM(uint16_t fram_addr, uint16_t length,
                                         uint8_t *data) {
  FramStatus status = FramRead(fram_addr, length, data);
  return (status == FRAM_OK) ? USERCONFIG_OK : USERCONFIG_FRAM_ERROR;
}

// Load user configuration data from FRAM to RAM
UserConfigStatus UserConfigLoad(void) {
#ifdef TEST_USER_CONFIG
  return USERCONFIG_OK;
#else
  uint16_t data_length = 0;
  uint8_t length_buf[2];

  // Read the length of the user configuration data from FRAM
  if (UserConfig_ReadFromFRAM(USER_CONFIG_LEN_ADDR, 2, length_buf) !=
      USERCONFIG_OK) {
    return USERCONFIG_FRAM_ERROR;
  }

  // Convert length bytes to integer
  data_length = (length_buf[0] << 8) | length_buf[1];

  if (data_length == 0) {
    return USERCONFIG_EMPTY_CONFIG;
  }

  // check the length for errors
  if (data_length > UserConfiguration_size) {
    return USERCONFIG_FRAM_ERROR;
  }

  // Read the encoded configuration data from FRAM into RX_Buffer
  if (UserConfig_ReadFromFRAM(USER_CONFIG_START_ADDRESS, data_length,
                              RX_Buffer) != USERCONFIG_OK) {
    return USERCONFIG_FRAM_ERROR;
  }

  // Decode the user configuration from RX_Buffer into loadedConfig struct
  if (DecodeUserConfiguration(RX_Buffer, data_length, &loadedConfig) !=
      USERCONFIG_OK) {
    // Return an error if decoding fails
    return USERCONFIG_DECODE_ERROR;
  }

  return USERCONFIG_OK;  // Return success if decoding is successful
#endif  // TEST_USER_CONFIG
}

// Get a reference to the loaded user configuration data in RAM.
const UserConfiguration *UserConfigGet(void) {
#ifdef TEST_USER_CONFIG
  return &testConfig;
#else
  return &loadedConfig;
#endif  // TEST_USER_CONFIG
}

UserConfigStatus UserConfigSave(const UserConfiguration *config) {
  if (config == NULL) {
    return USERCONFIG_NULL_CONFIG;
  }

  uint8_t encoded_data[UserConfiguration_size];
  size_t encoded_length = EncodeUserConfiguration(config, encoded_data);
  if (encoded_length == -1) {
    return USERCONFIG_ENCODE_ERROR;
  }

  // Write the length of the encoded data to FRAM
  uint8_t length_buf[2] = {(encoded_length >> 8) & 0xFF, encoded_length & 0xFF};
  UserConfigStatus status =
      UserConfig_WriteToFRAM(USER_CONFIG_LEN_ADDR, length_buf, 2);
  if (status != USERCONFIG_OK) {
    return status;
  }

  // Write the encoded data to FRAM
  status = UserConfig_WriteToFRAM(USER_CONFIG_START_ADDRESS, encoded_data,
                                  encoded_length);
  if (status != USERCONFIG_OK) {
    return status;
  }

  return USERCONFIG_OK;
}

void UserConfigPrintAny(const UserConfiguration *config) {
  // Print each member of the UserConfiguration
  APP_PRINTF("Logger ID: %u\r\n", config->logger_id);
  APP_PRINTF("Cell ID: %u\r\n", config->cell_id);

  if (config->Upload_method == 0) {
    APP_PRINTF("Upload Method: %u \"LoRa\"\r\n", config->Upload_method);
  } else {
    APP_PRINTF("Upload Method: %u \"WiFi\"\r\n", config->Upload_method);
  }

  APP_PRINTF("Upload Interval: %u\r\n", config->Upload_interval);

  for (int i = 0; i < config->enabled_sensors_multiple_count; i++) {
    APP_PRINTF(
        "Enabled Sensor %d: %s\r\n", i + 1,
        EnabledSensor_name(config->enabled_sensors_multiple[i].enabled_sensor));
    APP_PRINTF("\tCell ID: %d\r\n",
               config->enabled_sensors_multiple[i].cell_id);
    APP_PRINTF("\tIndex: %d\r\n", config->enabled_sensors_multiple[i].index);
  }

  char float_str[100];

  snprintf(float_str, sizeof(float_str), "%e", config->Voltage_Slope);
  APP_PRINTF("Calibration V Slope: %s\r\n", float_str);

  snprintf(float_str, sizeof(float_str), "%e", config->Voltage_Offset);
  APP_PRINTF("Calibration V Offset: %s\r\n", float_str);

  snprintf(float_str, sizeof(float_str), "%e", config->Current_Slope);
  APP_PRINTF("Calibration I Slope: %s\r\n", float_str);

  snprintf(float_str, sizeof(float_str), "%e", config->Current_Offset);
  APP_PRINTF("Calibration I Offset: %s\r\n", float_str);

  APP_PRINTF("WiFi SSID: %s\r\n", config->WiFi_SSID);

  APP_PRINTF("WiFi Password: %s\r\n", config->WiFi_Password);

  APP_PRINTF("API Endpoint URL: %s\r\n", config->API_Endpoint_URL);

  APP_PRINTF("API Port: %u\r\n", config->API_Endpoint_Port);
}

void UserConfigPrint(void) {
  const UserConfiguration *config = UserConfigGet();

  UserConfigPrintAny(config);
}

UserConfigStatus UserConfigClear(void) {
  FramStatus status = FRAM_OK;
  const uint8_t length[2] = {};
  const uint8_t empty[UserConfiguration_size] = {};
  status = FramWrite(USER_CONFIG_LEN_ADDR, length, sizeof(length));
  if (status != FRAM_OK) {
    return USERCONFIG_FRAM_ERROR;
  }
  status = FramWrite(USER_CONFIG_START_ADDRESS, empty, sizeof(empty));
  if (status != FRAM_OK) {
    return USERCONFIG_FRAM_ERROR;
  }
  return USERCONFIG_OK;
}
