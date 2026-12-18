/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    lora_app.c
 * @author  MCD Application Team
 * @brief   Application of the LRWAN Middleware
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
 * All rights reserved.
 * * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "lora_app.h"

#include "LmHandler.h"
#include "LoRaMac.h"
#include "adc_if.h"
#include "app_version.h"
#include "flash_if.h"
#include "lora_info.h"
#include "platform.h"
#include "stm32_seq.h"
#include "stm32_timer.h"
#include "sys_app.h"
#include "utilities_def.h"

/* USER CODE BEGIN Includes */
#include <time.h>

#include "LmhpClockSync.h"
#include "lora_downlink.h"
#include "lora_size.h"
#include "payload.h"
#include "sensors.h"
#include "solenoid.h"
#include "status_led.h"
#include "userConfig.h"
#include "user_config.h"
#include "utilities.h"

/* USER CODE END Includes */

/* External variables
 * ---------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Private typedef -----------------------------------------------------------*/
/**
 * @brief LoRa State Machine states
 */
typedef enum TxEventType_e {
  /**
   * @brief Appdata Transmission issue based on timer every TxDutyCycleTime
   */
  TX_ON_TIMER,
  /**
   * @brief Appdata Transmission external event plugged on OnSendEvent( )
   */
  TX_ON_EVENT
  /* USER CODE BEGIN TxEventType_t */

  /* USER CODE END TxEventType_t */
} TxEventType_t;

/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/**
 * LEDs period value of the timer in ms
 */
#define LED_PERIOD_TIME 500

/**
 * Join switch period value of the timer in ms
 */
#define JOIN_TIME 5000

/*---------------------------------------------------------------------------*/
/*                             LoRaWAN NVM configuration                     */
/*---------------------------------------------------------------------------*/
/**
 * @brief LoRaWAN NVM Flash address
 * @note last 2 sector of a 128kBytes device
 */
#define LORAWAN_NVM_BASE_ADDRESS ((void *)0x0803F000UL)

/* USER CODE BEGIN PD */
#define TIMESYNC_PERIOD 1000
#define JOIN_BACKOFF_MIN_MS 10000UL
#define JOIN_BACKOFF_MAX_MS 3600000UL
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private function prototypes -----------------------------------------------*/
/**
 * @brief  LoRa End Node send request
 */
static void SendTxData(void);

/**
 * @brief  TX timer callback function
 * @param  context ptr of timer context
 */
static void OnTxTimerEvent(void *context);

/**
 * @brief  join event callback function
 * @param  joinParams status of join
 */
static void OnJoinRequest(LmHandlerJoinParams_t *joinParams);

/**
 * @brief callback when LoRaWAN application has sent a frame
 * @brief  tx event callback function
 * @param  params status of last Tx
 */
static void OnTxData(LmHandlerTxParams_t *params);

/**
 * @brief callback when LoRaWAN application has received a frame
 * @param appData data received in the last Rx
 * @param params status of last Rx
 */
static void OnRxData(LmHandlerAppData_t *appData, LmHandlerRxParams_t *params);

/**
 * @brief callback when LoRaWAN Beacon status is updated
 * @param params status of Last Beacon
 */
static void OnBeaconStatusChange(LmHandlerBeaconParams_t *params);

/**
 * @brief callback when system time has been updated
 */
static void OnSysTimeUpdate(void);

/**
 * @brief callback when LoRaWAN application Class is changed
 * @param deviceClass new class
 */
static void OnClassChange(DeviceClass_t deviceClass);

/**
 * @brief  LoRa store context in Non Volatile Memory
 */
static void StoreContext(void);

/**
 * @brief  stop current LoRa execution to switch into non default Activation
 * mode
 */
static void StopJoin(void);

/**
 * @brief  Join switch timer callback function
 * @param  context ptr of Join switch context
 */
static void OnStopJoinTimerEvent(void *context);

/**
 * @brief  Notifies the upper layer that the NVM context has changed
 * @param  state Indicates if we are storing (true) or restoring (false) the NVM
 * context
 */
static void OnNvmDataChange(LmHandlerNvmContextStates_t state);

/**
 * @brief  Store the NVM Data context to the Flash
 * @param  nvm ptr on nvm structure
 * @param  nvm_size number of data bytes which were stored
 */
static void OnStoreContextRequest(void *nvm, uint32_t nvm_size);

/**
 * @brief  Restore the NVM Data context from the Flash
 * @param  nvm ptr on nvm structure
 * @param  nvm_size number of data bytes which were restored
 */
static void OnRestoreContextRequest(void *nvm, uint32_t nvm_size);

/**
 * Will be called each time a Radio IRQ is handled by the MAC layer
 *
 */
static void OnMacProcessNotify(void);

/**
 * @brief Change the periodicity of the uplink frames
 * @param periodicity uplink frames period in ms
 * @note Compliance test protocol callbacks
 */
static void OnTxPeriodicityChanged(uint32_t periodicity);

/**
 * @brief Change the confirmation control of the uplink frames
 * @param isTxConfirmed Indicates if the uplink requires an acknowledgement
 * @note Compliance test protocol callbacks
 */
static void OnTxFrameCtrlChanged(LmHandlerMsgTypes_t isTxConfirmed);

/**
 * @brief Change the periodicity of the ping slot frames
 * @param pingSlotPeriodicity ping slot frames period in ms
 * @note Compliance test protocol callbacks
 */
static void OnPingSlotPeriodicityChanged(uint8_t pingSlotPeriodicity);

/**
 * @brief Will be called to reset the system
 * @note Compliance test protocol callbacks
 */
static void OnSystemReset(void);

/* USER CODE BEGIN PFP */
/* USER CODE END PFP */

/* Private variables ---------------------------------------------------------*/
/**
 * @brief LoRaWAN default activation type
 */
static ActivationType_t ActivationType = LORAWAN_DEFAULT_ACTIVATION_TYPE;

/**
 * @brief LoRaWAN force rejoin even if the NVM context is restored
 */
static bool ForceRejoin = LORAWAN_FORCE_REJOIN_AT_BOOT;

/**
 * @brief LoRaWAN handler Callbacks
 */
static LmHandlerCallbacks_t LmHandlerCallbacks = {
    .GetBatteryLevel = GetBatteryLevel,
    .GetTemperature = GetTemperatureLevel,
    .GetUniqueId = GetUniqueId,
    .GetDevAddr = GetDevAddr,
    .OnRestoreContextRequest = OnRestoreContextRequest,
    .OnStoreContextRequest = OnStoreContextRequest,
    .OnMacProcess = OnMacProcessNotify,
    .OnNvmDataChange = OnNvmDataChange,
    .OnJoinRequest = OnJoinRequest,
    .OnTxData = OnTxData,
    .OnRxData = OnRxData,
    .OnBeaconStatusChange = OnBeaconStatusChange,
    .OnSysTimeUpdate = OnSysTimeUpdate,
    .OnClassChange = OnClassChange,
    .OnTxPeriodicityChanged = OnTxPeriodicityChanged,
    .OnTxFrameCtrlChanged = OnTxFrameCtrlChanged,
    .OnPingSlotPeriodicityChanged = OnPingSlotPeriodicityChanged,
    .OnSystemReset = OnSystemReset,
};

/**
 * @brief LoRaWAN handler parameters
 */
static LmHandlerParams_t LmHandlerParams = {
    .ActiveRegion = ACTIVE_REGION,
    .DefaultClass = LORAWAN_DEFAULT_CLASS,
    .AdrEnable = LORAWAN_ADR_STATE,
    .IsTxConfirmed = LORAWAN_DEFAULT_CONFIRMED_MSG_STATE,
    .TxDatarate = LORAWAN_DEFAULT_DATA_RATE,
    .TxPower = LORAWAN_DEFAULT_TX_POWER,
    .PingSlotPeriodicity = LORAWAN_DEFAULT_PING_SLOT_PERIODICITY,
    .RxBCTimeout = LORAWAN_DEFAULT_CLASS_B_C_RESP_TIMEOUT};

/**
 * @brief Type of Event to generate application Tx
 */
static TxEventType_t EventType = TX_ON_TIMER;

/**
 * @brief Timer to handle the application Tx
 */
static UTIL_TIMER_Object_t TxTimer;

/**
 * @brief Tx Timer period
 *
 * Gets overwritten in init function from user configuration
 */
static UTIL_TIMER_Time_t TxPeriodicity = APP_TX_DUTYCYCLE;

/**
 * @brief Join Timer period
 */
static UTIL_TIMER_Object_t StopJoinTimer;

/* USER CODE BEGIN PV */

/**
 * @brief User application buffer
 */
static uint8_t AppDataBuffer[LORAWAN_APP_DATA_BUFFER_MAX_SIZE];

/**
 * @brief User application data structure
 */
static LmHandlerAppData_t AppData = {0, 0, AppDataBuffer};

/**
 * @brief Flag tracking whether the application clock has been synced after join
 */
static bool clock_synced = false;

/**
 * @brief Number of consecutive failed join attempts for exponential backoff
 */
static uint32_t join_retry_count = 0;

/* USER CODE END PV */

/* Exported functions
 * ---------------------------------------------------------*/
/* USER CODE BEGIN EF */

/* USER CODE END EF */

void LoRaWAN_Init(void) {
  /* USER CODE BEGIN LoRaWAN_Init_LV */

  /* USER CODE END LoRaWAN_Init_LV */

  /* USER CODE BEGIN LoRaWAN_Init_1 */
  // load the upload interval
  // const UserConfiguration *cfg = UserConfigGet();
  // convert interval to ms
  // TxPeriodicity = (cfg->Upload_interval * 1000);
  // divide by number of sensors
  // TxPeriodicity /= cfg->enabled_sensors_multiple_count;
  // divide by 2 to keep upload buffer empty for failed uploads
  // TxPeriodicity /= 2;
  /* USER CODE END LoRaWAN_Init_1 */

  // initial period set to 10s to allow time sync first
  TxPeriodicity = 10000;

  UTIL_TIMER_Create(&StopJoinTimer, JOIN_TIME, UTIL_TIMER_ONESHOT,
                    OnStopJoinTimerEvent, NULL);

  UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LmHandlerProcess), UTIL_SEQ_RFU,
                   LmHandlerProcess);

  UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent),
                   UTIL_SEQ_RFU, SendTxData);
  UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LoRaStoreContextEvent), UTIL_SEQ_RFU,
                   StoreContext);
  UTIL_SEQ_RegTask((1 << CFG_SEQ_Task_LoRaStopJoinEvent), UTIL_SEQ_RFU,
                   StopJoin);

  /* Init Info table used by LmHandler*/
  LoraInfo_Init();

  /* Init the Lora Stack*/
  LmHandlerInit(&LmHandlerCallbacks, APP_VERSION);

  LmHandlerConfigure(&LmHandlerParams);

  /* USER CODE BEGIN LoRaWAN_Init_2 */
  /* USER CODE END LoRaWAN_Init_2 */

  LmHandlerJoin(ActivationType, ForceRejoin);

  // Create the tx timer; it will be started in OnJoinRequest once joined
  UTIL_TIMER_Create(&TxTimer, TxPeriodicity, UTIL_TIMER_ONESHOT, OnTxTimerEvent,
                    NULL);

  /* USER CODE BEGIN LoRaWAN_Init_Last */

  /* USER CODE END LoRaWAN_Init_Last */
}

/* USER CODE BEGIN PB_Callbacks */

#if 0  // User should remove the #if 0 statement and adapt the below code
// according with his needs
// Note: see stm32wlxx_it.c for all interrupt handlers
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  // Prevent unused argument(s) compilation warning
  // UNUSED(GPIO_Pin);

  switch (GPIO_Pin) {
    case GPIO_PIN_15:  // PCAP02_INTN_Pin, YF-S201C water flow
      // PCAP02
      // PCAP02_INTN_State = (HAL_GPIO_ReadPin(PCAP02_INTN_GPIO_Port, PCAP02_INTN_Pin) ==
      //               GPIO_PIN_SET); /* low active */
      // if (PCAP02_INTN_State == GPIO_PIN_RESET) {
      //   PCAP02_INTN_Counter += 1;
      // }
      // pulse count incrementer for YF-S201C water flow meter and D10 water meter
      pulse_count++;
      break;
    case USER_BUTTON_Pin:  // user button, TCA9535 IO expander interrupt
      APP_LOG(TS_OFF, VLEVEL_M, "PB13 int (TCA9535)\r\n");
      // if (TCA9535ReadInput(&TCA9535_Reg_map) != HAL_OK){
      //   APP_LOG(TS_OFF, VLEVEL_M, "Failed to read TCA9535 input reg.\r\n");
      // }
      break;
    // case  BUT1_Pin:
    //   /* Note: when "EventType == TX_ON_TIMER" this GPIO is not initialized
    //   */ if (EventType == TX_ON_EVENT)
    //   {
    //     UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent),
    //     CFG_SEQ_Prio_0);
    //   }
    //   break;
    // case  BUT2_Pin:
    //   UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaStopJoinEvent),
    //   CFG_SEQ_Prio_0); break;
    // case  BUT3_Pin:
    //   UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaStoreContextEvent),
    //   CFG_SEQ_Prio_0); break;
    default:
      break;
  }
}
#endif

/* USER CODE END PB_Callbacks */

/* Private functions ---------------------------------------------------------*/
/* USER CODE BEGIN PrFD */
/**
 * @brief Compute randomized exponential backoff delay for join retries
 * @param retry_count Number of consecutive failed join attempts
 * @return Delay in milliseconds, clamped to [JOIN_BACKOFF_MIN_MS, JOIN_BACKOFF_MAX_MS]
 */
static uint32_t GetJoinBackoffMs(uint32_t retry_count) {
  uint32_t shift = (retry_count < 9U) ? retry_count : 9U;
  uint32_t base = JOIN_BACKOFF_MIN_MS << shift;
  if (base > JOIN_BACKOFF_MAX_MS) {
    base = JOIN_BACKOFF_MAX_MS;
  }
  return (base / 2U) + (uint32_t)randr(0, (int32_t)(base / 2U));
}
/* USER CODE END PrFD */

static void OnRxData(LmHandlerAppData_t *appData, LmHandlerRxParams_t *params) {
  /* USER CODE BEGIN OnRxData_1 */
  if ((appData != NULL) && (params != NULL)) {
    static const char *slotStrings[] = {
        "1", "2", "C", "C Multicast", "B Ping-Slot", "B Multicast Ping-Slot"};

    APP_LOG(TS_OFF, VLEVEL_M,
            "\r\n###### ========== MCPS-Indication ==========\r\n");
    APP_LOG(TS_OFF, VLEVEL_H,
            "###### D/L FRAME:%04d | SLOT:%s | PORT:%d | DR:%d | RSSI:%d | "
            "SNR:%d\r\n",
            params->DownlinkCounter, slotStrings[params->RxSlot], appData->Port,
            params->Datarate, params->Rssi, params->Snr);
    APP_LOG(
        TS_OFF, VLEVEL_H,
        "###### D/L IsMcpsIndication:0x%02X | LoRaMacEventInfoStatus:0x%02X | "
        "LinkCheck:0x%02X | DemodMargin:0x%02X | "
        "NbGateways:0x%02X\r\n",
        params->IsMcpsIndication, params->Status, params->LinkCheck,
        params->DemodMargin, params->NbGateways);

    // saving downlink appData
    saveNewDownlinkData(appData);

    // CommissioningParams skipped.

    APP_LOG(TS_OFF, VLEVEL_H, "OnRxData Port: %u\r\n", appData->Port);
    APP_LOG(TS_OFF, VLEVEL_H, "OnRxData BufferSize: %u\r\n",
            appData->BufferSize);
    APP_LOG(TS_OFF, VLEVEL_H, "OnRxData Buffer (hex): ");
    for (int i = 0; i < appData->BufferSize; i++) {
      APP_LOG(TS_OFF, VLEVEL_H, "%02X", appData->Buffer[i]);
    }
    APP_LOG(TS_OFF, VLEVEL_H, "\r\n");

    switch (appData->Port) {
      case LORAWAN_DEBUG_MESSAGE_PORT:
        APP_LOG(TS_OFF, VLEVEL_H,
                "Received downlink debug message on port %u (size %u) : %.*s\r\n",
                appData->Port, appData->BufferSize, appData->BufferSize,
                (char *)(appData->Buffer));
        break;

      case LORAWAN_SWITCH_CLASS_PORT:
        /*this port switches the class*/
        if (appData->BufferSize == 1) {
          switch (appData->Buffer[0]) {
            case 0: {
              LmHandlerRequestClass(CLASS_A);
              break;
            }
            case 1: {
              LmHandlerRequestClass(CLASS_B);
              break;
            }
            case 2: {
              LmHandlerRequestClass(CLASS_C);
              break;
            }
            default:
              break;
          }
        } else {
          APP_LOG(TS_OFF, VLEVEL_H,
                  "Received downlink message to switch class with invalid "
                  "buffer size (%u).\r\n",
                  appData->BufferSize);
        }
        break;

      case LORAWAN_REQUEST_INFO_PORT:
        APP_LOG(TS_OFF, VLEVEL_H,
                "Received downlink message to request info from device (size "
                "%u).\r\n",
                appData->BufferSize);
        APP_LOG(TS_OFF, VLEVEL_H, "NOT YET IMPLEMENTED.\r\n");

        // fetch requested info
        // send immediate TX (or enqueue?) with appropriate outbound port
        break;

        // Add cases for additional applications below. The two most common ways
        // to make sure that the appData reaches your application are:

        // 1 (Instant): Based on the port, directly call the appropriate library
        // function to handle the appData.

        // 2 (Delayed): Based on the port, save appData and set a flag that will
        // be checked by the library code at some later time (e.g. upon the next
        // sensor reading or upon the next scheduled solenoid check).

      case LORAWAN_SOLENOID_PORT:
        // See stm32/lib/solenoid/include/solenoid.h for command format.
        APP_LOG(TS_OFF, VLEVEL_H, "SolenoidHandleCommand.\r\n");
        SolenoidHandleCommand(appData);
        break;

      default:
        break;
    }
  }
  /* USER CODE END OnRxData_1 */
}

static void SendTxData(void) {
  /* USER CODE BEGIN SendTxData_1 */

  // preconditions
  if (LmHandlerJoinStatus() != LORAMAC_HANDLER_SET) {
    LmHandlerJoin(ActivationType, ForceRejoin);
    return;
  }

  // Sync clock
  if (!clock_synced) {
    // send request and check return
    if (LmhpClockSyncAppTimeReq() == LORAMAC_HANDLER_SUCCESS) {
      APP_LOG(TS_OFF, VLEVEL_M,
              "Clock sync request sent, waiting for response\r\n");
    } else {
      APP_LOG(TS_OFF, VLEVEL_M,
              "Could not sync clock, retrying on next tx\r\n");
    }
    // wait for OnSysTimeUpdate() before starting measurements
    return;
  }

  // check if radio is busy
  if (LmHandlerIsBusy()) {
    APP_LOG(TS_ON, VLEVEL_M, "LmHandler is busy\r\n");
    return;
  }

  // check if buffer is empty
  if (FramBufferLen() <= 0) {
    APP_LOG(TS_ON, VLEVEL_M, "Nothing in buffer\r\n");
    return;
  }

  uint8_t battery_level = GetBatteryLevel();
  uint16_t temperature = SYS_GetTemperatureLevel();

  // Get max LoRaWAN application payload size (accounting for MAC commands)
  LoRaMacTxInfo_t txInfo = {0};
  uint8_t max_payload_size = 0;
  if (LoRaMacQueryTxPossible(0, &txInfo) == LORAMAC_STATUS_OK) {
    max_payload_size = txInfo.MaxPossibleApplicationDataSize;
  } else {
    LoRaMacRegion_t region = 0;
    LmHandlerGetActiveRegion(&region);
    int8_t dr = 0;
    LmHandlerGetTxDatarate(&dr);
    max_payload_size = lorawan_max_payload(region, dr);
  }

  if (max_payload_size == 0) {
    APP_LOG(TS_ON, VLEVEL_M,
            "No payload space available (flushing MAC commands)\r\n");
    AppData.BufferSize = 0;
    AppData.Port = LORAWAN_SPS_MEAS_GENERIC_PORT;
    LmHandlerSend(&AppData, LORAMAC_HANDLER_UNCONFIRMED_MSG, false);
    return;
  }

  size_t payload_length = 0;
  PayloadStatus payload_status =
      FormatPayload(AppData.Buffer, max_payload_size, &payload_length);
  AppData.BufferSize = (uint8_t)payload_length;
  if (payload_status == PAYLOAD_ERROR) {
    APP_LOG(TS_ON, VLEVEL_M, "Error formatting payload\r\n");
    return;
  } else if (payload_status == PAYLOAD_NO_DATA) {
    APP_LOG(TS_ON, VLEVEL_M, "No data to send\r\n");
    return;
  }

  // Old code for measurements
  // FramStatus status = FramGet(AppData.Buffer, &AppData.BufferSize);
  // if (status != FRAM_OK)
  //{
  //  APP_LOG(TS_OFF, VLEVEL_M,
  //          "Error getting data from fram buffer. FramStatus = %d", status);
  //  return;
  //}

  // NOTE: Old code from Steve packet compression
  // size_t size = 0;
  // FramStatus status = FramGet(AppData.Buffer, &size);
  // if (status != FRAM_OK)
  //{
  //  APP_LOG(TS_OFF, VLEVEL_M,
  //          "Error getting data from fram buffer. FramStatus = %d", status);
  //  return;
  //}
  // if (size > LORAWAN_APP_DATA_BUFFER_MAX_SIZE)
  //{
  //  APP_LOG(TS_OFF, VLEVEL_M, "Data size exceeds buffer size\r\n");
  //  return;
  //} else {
  //  AppData.BufferSize = (uint8_t) size;
  //}

  APP_LOG(TS_ON, VLEVEL_M, "Payload (%d): ", AppData.BufferSize);
  for (int i = 0; i < AppData.BufferSize; i++) {
    APP_LOG(TS_OFF, VLEVEL_M, "%02X ", AppData.Buffer[i]);
  }
  APP_LOG(TS_OFF, VLEVEL_M, "\r\n");
  APP_LOG(TS_ON, VLEVEL_M, "%d\r\n", AppData.BufferSize);

  AppData.Port = LORAWAN_SPS_MEAS_GENERIC_PORT;

  LmHandlerErrorStatus_t lmstatus;
  lmstatus =
      LmHandlerSend(&AppData, LORAWAN_DEFAULT_CONFIRMED_MSG_STATE, false);
  if (lmstatus == LORAMAC_HANDLER_SUCCESS) {
    APP_LOG(TS_ON, VLEVEL_L, "SEND REQUEST\r\n");
  } else {
    APP_LOG(TS_OFF, VLEVEL_M, "Could not send request\r\n");
    APP_LOG(TS_OFF, VLEVEL_M, "LmHandlerSend status = %d\r\n", lmstatus);
  }

  StatusLedOff();

  APP_LOG(TS_ON, VLEVEL_M, "Sleeping until next upload\r\n");
  /* USER CODE END SendTxData_1 */
}

static void OnTxTimerEvent(void *context) {
  /* USER CODE BEGIN OnTxTimerEvent_1 */

  /* USER CODE END OnTxTimerEvent_1 */
  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaSendOnTxTimerOrButtonEvent),
                   CFG_SEQ_Prio_0);

  /*Wait for next tx slot when joined*/
  if (LmHandlerJoinStatus() == LORAMAC_HANDLER_SET) {
    UTIL_TIMER_Start(&TxTimer);
  }
  /* USER CODE BEGIN OnTxTimerEvent_2 */

  /* USER CODE END OnTxTimerEvent_2 */
}

/* USER CODE BEGIN PrFD_LedEvents */

/* USER CODE END PrFD_LedEvents */

static void OnTxData(LmHandlerTxParams_t *params) {
  /* USER CODE BEGIN OnTxData_1 */
  if ((params != NULL)) {
    /* Process Tx event only if its a mcps response to prevent some internal
     * events (mlme) */
    if (params->IsMcpsConfirm != 0) {
      APP_LOG(TS_OFF, VLEVEL_M,
              "\r\n###### ========== MCPS-Confirm =============\r\n");
      APP_LOG(TS_OFF, VLEVEL_H,
              "###### U/L FRAME:%04d | PORT:%d | DR:%d | PWR:%d",
              params->UplinkCounter, params->AppData.Port, params->Datarate,
              params->TxPower);

      APP_LOG(TS_OFF, VLEVEL_H, " | MSG TYPE:");
      if (params->MsgType == LORAMAC_HANDLER_CONFIRMED_MSG) {
        APP_LOG(TS_OFF, VLEVEL_H, "CONFIRMED [%s]\r\n",
                (params->AckReceived != 0) ? "ACK" : "NACK");
      } else {
        APP_LOG(TS_OFF, VLEVEL_H, "UNCONFIRMED\r\n");
      }
    }
  }
  /* USER CODE END OnTxData_1 */
}

static void OnJoinRequest(LmHandlerJoinParams_t *joinParams) {
  /* USER CODE BEGIN OnJoinRequest_1 */
  if (joinParams != NULL) {
    if (joinParams->Status == LORAMAC_HANDLER_SUCCESS) {
      APP_LOG(TS_OFF, VLEVEL_M, "\r\n###### = JOINED = ");
      if (joinParams->Mode == ACTIVATION_TYPE_ABP) {
        APP_LOG(TS_OFF, VLEVEL_M, "ABP ======================\r\n");
      } else {
        APP_LOG(TS_OFF, VLEVEL_M, "OTAA =====================\r\n");
      }

      if (LmHandlerParams.AdrEnable == LORAMAC_HANDLER_ADR_OFF) {
        LmHandlerSetTxDatarate(LORAWAN_DEFAULT_DATA_RATE);
      }

      join_retry_count = 0;
      clock_synced = false;
      TxPeriodicity = 10000;
      UTIL_TIMER_SetPeriod(&TxTimer, TxPeriodicity);
      UTIL_TIMER_Start(&TxTimer);
    } else {
      APP_LOG(TS_OFF, VLEVEL_M, "\r\n###### = JOIN FAILED\r\n");
      uint32_t backoff_ms = GetJoinBackoffMs(join_retry_count);
      if (join_retry_count < 9U) {
        join_retry_count++;
      }
      APP_LOG(TS_OFF, VLEVEL_M, "Retrying join in %lu ms\r\n", backoff_ms);
      UTIL_TIMER_SetPeriod(&TxTimer, backoff_ms);
      UTIL_TIMER_Start(&TxTimer);
    }
  }
  /* USER CODE END OnJoinRequest_1 */
}

static void OnBeaconStatusChange(LmHandlerBeaconParams_t *params) {
  /* USER CODE BEGIN OnBeaconStatusChange_1 */
  /* USER CODE END OnBeaconStatusChange_1 */
}

static void OnSysTimeUpdate(void) {
  /* USER CODE BEGIN OnSysTimeUpdate_1 */
  if (!clock_synced) {
    clock_synced = true;

    // Stop webserver after 60 seconds
    UserConfigSetupStop(60);

    const UserConfiguration *cfg = UserConfigGet();
    // convert interval to ms
    TxPeriodicity = (cfg->Upload_interval * 1000);
    // divide by number of sensors
    // NOTE John I think this is zero indexed so we need to add 1
    TxPeriodicity /= cfg->enabled_sensors_multiple_count + 1;
    // divide by 2 to keep upload buffer empty for failed uploads
    TxPeriodicity /= 2;

    APP_LOG(TS_OFF, VLEVEL_M, "Upload interval set to %lums\r\n",
            TxPeriodicity);

    // clamp to 10s
    if (TxPeriodicity < 10000) {
      TxPeriodicity = 10000;
      APP_LOG(TS_OFF, VLEVEL_L,
              "Warning : upload interval too low, clamping to 10s\r\n");
    }

    UTIL_TIMER_Stop(&TxTimer);
    UTIL_TIMER_SetPeriod(&TxTimer, TxPeriodicity);
    UTIL_TIMER_Start(&TxTimer);

    // start taking measurements now that SysTime is valid
    SensorsStart();
  }
  /* USER CODE END OnSysTimeUpdate_1 */
}

static void OnClassChange(DeviceClass_t deviceClass) {
  /* USER CODE BEGIN OnClassChange_1 */
  /* USER CODE END OnClassChange_1 */
}

static void OnMacProcessNotify(void) {
  /* USER CODE BEGIN OnMacProcessNotify_1 */

  /* USER CODE END OnMacProcessNotify_1 */
  UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LmHandlerProcess), CFG_SEQ_Prio_0);

  /* USER CODE BEGIN OnMacProcessNotify_2 */

  /* USER CODE END OnMacProcessNotify_2 */
}

static void OnTxPeriodicityChanged(uint32_t periodicity) {
  /* USER CODE BEGIN OnTxPeriodicityChanged_1 */

  /* USER CODE END OnTxPeriodicityChanged_1 */
  TxPeriodicity = periodicity;

  if (TxPeriodicity == 0) {
    /* Revert to application default periodicity */
    TxPeriodicity = APP_TX_DUTYCYCLE;
  }

  /* Update timer periodicity */
  UTIL_TIMER_Stop(&TxTimer);
  UTIL_TIMER_SetPeriod(&TxTimer, TxPeriodicity);
  UTIL_TIMER_Start(&TxTimer);
  /* USER CODE BEGIN OnTxPeriodicityChanged_2 */

  /* USER CODE END OnTxPeriodicityChanged_2 */
}

static void OnTxFrameCtrlChanged(LmHandlerMsgTypes_t isTxConfirmed) {
  /* USER CODE BEGIN OnTxFrameCtrlChanged_1 */

  /* USER CODE END OnTxFrameCtrlChanged_1 */
  LmHandlerParams.IsTxConfirmed = isTxConfirmed;
  /* USER CODE BEGIN OnTxFrameCtrlChanged_2 */

  /* USER CODE END OnTxFrameCtrlChanged_2 */
}

static void OnPingSlotPeriodicityChanged(uint8_t pingSlotPeriodicity) {
  /* USER CODE BEGIN OnPingSlotPeriodicityChanged_1 */

  /* USER CODE END OnPingSlotPeriodicityChanged_1 */
  LmHandlerParams.PingSlotPeriodicity = pingSlotPeriodicity;
  /* USER CODE BEGIN OnPingSlotPeriodicityChanged_2 */

  /* USER CODE END OnPingSlotPeriodicityChanged_2 */
}

static void OnSystemReset(void) {
  /* USER CODE BEGIN OnSystemReset_1 */

  /* USER CODE END OnSystemReset_1 */
  if ((LORAMAC_HANDLER_SUCCESS == LmHandlerHalt()) &&
      (LmHandlerJoinStatus() == LORAMAC_HANDLER_SET)) {
    NVIC_SystemReset();
  }
  /* USER CODE BEGIN OnSystemReset_Last */

  /* USER CODE END OnSystemReset_Last */
}

static void StopJoin(void) {
  /* USER CODE BEGIN StopJoin_1 */

  /* USER CODE END StopJoin_1 */

  UTIL_TIMER_Stop(&TxTimer);

  if (LORAMAC_HANDLER_SUCCESS != LmHandlerStop()) {
    APP_LOG(TS_OFF, VLEVEL_M, "LmHandler Stop on going ...\r\n");
  } else {
    APP_LOG(TS_OFF, VLEVEL_M, "LmHandler Stopped\r\n");
    if (LORAWAN_DEFAULT_ACTIVATION_TYPE == ACTIVATION_TYPE_ABP) {
      ActivationType = ACTIVATION_TYPE_OTAA;
      APP_LOG(TS_OFF, VLEVEL_M, "LmHandler switch to OTAA mode\r\n");
    } else {
      ActivationType = ACTIVATION_TYPE_ABP;
      APP_LOG(TS_OFF, VLEVEL_M, "LmHandler switch to ABP mode\r\n");
    }
    join_retry_count = 0;
    clock_synced = false;
    LmHandlerConfigure(&LmHandlerParams);
    LmHandlerJoin(ActivationType, true);
  }
  UTIL_TIMER_Start(&StopJoinTimer);
  /* USER CODE BEGIN StopJoin_Last */

  /* USER CODE END StopJoin_Last */
}

static void OnStopJoinTimerEvent(void *context) {
  /* USER CODE BEGIN OnStopJoinTimerEvent_1 */

  /* USER CODE END OnStopJoinTimerEvent_1 */
  if (ActivationType == LORAWAN_DEFAULT_ACTIVATION_TYPE) {
    UTIL_SEQ_SetTask((1 << CFG_SEQ_Task_LoRaStopJoinEvent), CFG_SEQ_Prio_0);
  }
  /* USER CODE BEGIN OnStopJoinTimerEvent_Last */

  /* USER CODE END OnStopJoinTimerEvent_Last */
}

static void StoreContext(void) {
  LmHandlerErrorStatus_t status = LORAMAC_HANDLER_ERROR;

  /* USER CODE BEGIN StoreContext_1 */

  /* USER CODE END StoreContext_1 */
  status = LmHandlerNvmDataStore();

  if (status == LORAMAC_HANDLER_NVM_DATA_UP_TO_DATE) {
    APP_LOG(TS_OFF, VLEVEL_M, "NVM DATA UP TO DATE\r\n");
  } else if (status == LORAMAC_HANDLER_ERROR) {
    APP_LOG(TS_OFF, VLEVEL_M, "NVM DATA STORE FAILED\r\n");
  }
  /* USER CODE BEGIN StoreContext_Last */

  /* USER CODE END StoreContext_Last */
}

static void OnNvmDataChange(LmHandlerNvmContextStates_t state) {
  /* USER CODE BEGIN OnNvmDataChange_1 */

  /* USER CODE END OnNvmDataChange_1 */
  if (state == LORAMAC_HANDLER_NVM_STORE) {
    APP_LOG(TS_OFF, VLEVEL_M, "NVM DATA STORED\r\n");
  } else {
    APP_LOG(TS_OFF, VLEVEL_M, "NVM DATA RESTORED\r\n");
  }
  /* USER CODE BEGIN OnNvmDataChange_Last */

  /* USER CODE END OnNvmDataChange_Last */
}

static void OnStoreContextRequest(void *nvm, uint32_t nvm_size) {
  /* USER CODE BEGIN OnStoreContextRequest_1 */

  /* USER CODE END OnStoreContextRequest_1 */
  /* store nvm in flash */
  if (FLASH_IF_Erase(LORAWAN_NVM_BASE_ADDRESS, FLASH_PAGE_SIZE) ==
      FLASH_IF_OK) {
    FLASH_IF_Write(LORAWAN_NVM_BASE_ADDRESS, (const void *)nvm, nvm_size);
  }
  /* USER CODE BEGIN OnStoreContextRequest_Last */

  /* USER CODE END OnStoreContextRequest_Last */
}

static void OnRestoreContextRequest(void *nvm, uint32_t nvm_size) {
  /* USER CODE BEGIN OnRestoreContextRequest_1 */

  /* USER CODE END OnRestoreContextRequest_1 */
  FLASH_IF_Read(nvm, LORAWAN_NVM_BASE_ADDRESS, nvm_size);
  /* USER CODE BEGIN OnRestoreContextRequest_Last */

  /* USER CODE END OnRestoreContextRequest_Last */
}
