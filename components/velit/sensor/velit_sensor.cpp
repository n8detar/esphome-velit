#include "velit_sensor.h"

#ifdef USE_ESP32

#include <cmath>

#include "esphome/core/log.h"

namespace esphome::velit {

static const char *const TAG = "velit.sensor";

void VelitSensor::dump_config() {
  LOG_SENSOR("", "Velit Sensor", this);
}

void VelitSensor::on_velit_state(const VelitState &state) {
  switch (this->kind_) {
    case SENSOR_KIND_AMBIENT_TEMPERATURE:
      if (!std::isnan(state.current_temperature_c) || this->has_state()) {
        this->publish_state(state.current_temperature_c);
      }
      break;
    case SENSOR_KIND_FAULT_CODE:
      if (state.fault_known) {
        this->publish_state(state.fault_code);
      } else if (this->has_state() && this->get_raw_state() == 0) {
        // "No fault" is no longer known. A non-zero fault is kept visible.
        this->publish_state(NAN);
      }
      break;
    case SENSOR_KIND_ALTITUDE:
      if (state.altitude_valid) {
        this->publish_state(state.altitude_ft);
      } else if (this->has_state()) {
        this->publish_state(NAN);
      }
      break;
  }
}

}  // namespace esphome::velit

#endif
