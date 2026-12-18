#include "payload.h"

#include "fifo.h"
#include "sensor.h"

PayloadStatus FormatPayload(uint8_t* buffer, size_t size, size_t* length) {
  // array of measurements that will get uploaded
  SensorMeasurement meas[16] = {};
  size_t meas_count = 0;

  // storing current payload size
  size_t current_payload_size = 0;

  FramStatus fram_status = FRAM_OK;
  SensorStatus sensor_status = SENSOR_OK;


  // NOTE: This is a temp fix for the function input. Ideally the metadata
  // would be automatically handled and optimized for packet size.
  Metadata meta = Metadata_init_default;

  // Loop until the payload size is exceeded or meas array is full
  while (current_payload_size <= size && meas_count < 16) {
    // get next serialized measurement
    uint8_t fram_len = 0;
    fram_status = FramPeek(meas_count, buffer, &fram_len);
    if (fram_status == FRAM_BUFFER_EMPTY || fram_status == FRAM_OUT_OF_RANGE) {
      // no more data to read
      if (meas_count == 0) {
        return PAYLOAD_NO_DATA;
      } else {
        break;
      }
    } else if (fram_status != FRAM_OK) {
      APP_LOG(TS_ON, VLEVEL_M,
              "Error peeking data from fram buffer. FramStatus = %d\r\n", fram_status);
      return PAYLOAD_ERROR;
    }

    APP_LOG(TS_ON, VLEVEL_H, "FramPeek(idx=%d, data=0x%p, length=%d): 0x",
            meas_count, buffer, fram_len);
    for (uint8_t i = 0; i < fram_len; i++) {
      APP_LOG(TS_OFF, VLEVEL_H, " %02X", buffer[i]);
    }
    APP_LOG(TS_OFF, VLEVEL_H, "\r\n");

    // decode measurement
    sensor_status =
        DecodeSensorMeasurement(buffer, fram_len, &meas[meas_count]);
    if (sensor_status != SENSOR_OK) {
      APP_LOG(TS_ON, VLEVEL_M,
              "Error decoding sensor measurement from buffer. SensorStatus = %d\r\n", sensor_status);
      return PAYLOAD_ERROR;
    }

    size_t next_payload_size = 0;
    sensor_status = RepeatedSensorMeasurementsSize(meta, meas,
        meas_count + 1, &next_payload_size);
    if (sensor_status != SENSOR_OK) {
      APP_LOG(TS_ON, VLEVEL_M,
              "Error calculating repeated sensor measurements size. SensorStatus = %d\r\n", sensor_status);
      return PAYLOAD_ERROR;
    }

    if (next_payload_size > size) {
      if (meas_count == 0) {
        APP_LOG(TS_ON, VLEVEL_M,
                "Single measurement (%u B) exceeds max payload (%u B)\r\n",
                (unsigned int)next_payload_size, (unsigned int)size);
        return PAYLOAD_ERROR;
      }
      break;
    }

    meas_count++;
    current_payload_size = next_payload_size;
  }

  if (meas_count == 0) {
    return PAYLOAD_NO_DATA;
  }

  // encode measurements into AppData buffer
  sensor_status = EncodeRepeatedSensorMeasurements(meta, meas,
      meas_count, buffer, size, length);
  if (sensor_status != SENSOR_OK) {
    APP_LOG(TS_ON, VLEVEL_M,
            "Error encoding repeated sensor measurements. SensorStatus = %d\r\n",
            sensor_status);
    return PAYLOAD_ERROR;
  }

  // drop uploaded measurements
  for (int i = 0; i < meas_count; i++) {
    FramDrop();
  }

  return PAYLOAD_OK;
}
