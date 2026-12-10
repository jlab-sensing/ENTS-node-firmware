/**
 * @file test_sdi12_multiread.c
 * @brief Tests argument checks of the SDI-12 data read function
 *
 * These tests do not need a sensor on the bus.
 */

#include <stdio.h>
#include <unity.h>

#include "board.h"
#include "gpio.h"
#include "main.h"
#include "sdi12.h"
#include "usart.h"

void setUp(void) {}

void tearDown(void) {}

void test_SDI12GetData_index_above_9(void) {
  char buffer[40];

  // the SDI-12 specification only defines D0 through D9
  TEST_ASSERT_EQUAL(SDI12_ERROR,
                    SDI12GetData('0', 10, buffer, sizeof(buffer), 100));
  TEST_ASSERT_EQUAL(SDI12_ERROR,
                    SDI12GetData('0', 255, buffer, sizeof(buffer), 100));
}

void test_SDI12GetData_buffer_too_small(void) {
  char buffer[3];

  // need space for the address and the null terminator
  TEST_ASSERT_EQUAL(SDI12_ERROR,
                    SDI12GetData('0', 0, buffer, sizeof(buffer), 100));
}

/**
 * @brief Entry point for the SDI-12 multiread test
 * @retval int
 */
int main(void) {
  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  // wait for UART
  WaitForSerial();

  UNITY_BEGIN();
  RUN_TEST(test_SDI12GetData_index_above_9);
  RUN_TEST(test_SDI12GetData_buffer_too_small);
  UNITY_END();
}
