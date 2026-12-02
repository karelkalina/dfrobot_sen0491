#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"
#include <cstdint>
#include <string>

namespace esphome {
namespace dfrobot_sen0491 {

class DFRobotSEN0491Component : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_distance_sensor(sensor::Sensor *sensor) { distance_sensor_ = sensor; }
  void set_signal_status_sensor(sensor::Sensor *sensor) { signal_status_sensor_ = sensor; }

 protected:
  void process_frame_(size_t frame_len);
  void reset_buffer_();

  sensor::Sensor *distance_sensor_{nullptr};
  sensor::Sensor *signal_status_sensor_{nullptr};

  static const size_t MAX_FRAME_LENGTH = 128;
  char buffer_[MAX_FRAME_LENGTH]{};
  size_t buffer_index_{0};
  int parse_state_{0};
  uint32_t last_publish_ms_{0};
  int last_signal_status_{-1};
};

}  // namespace dfrobot_sen0491
}  // namespace esphome
