#include "dfrobot_sen0491.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>

namespace esphome {
namespace dfrobot_sen0491 {

static const char *const TAG = "dfrobot_sen0491";

void DFRobotSEN0491Component::setup() {
  ESP_LOGCONFIG(TAG, "Setting up DFRobot SEN0491...");
}

void DFRobotSEN0491Component::dump_config() {
  ESP_LOGCONFIG(TAG, "DFRobot SEN0491:");
  LOG_SENSOR("  ", "Distance", this->distance_sensor_);
  LOG_SENSOR("  ", "Signal Status", this->signal_status_sensor_);
}

void DFRobotSEN0491Component::loop() {
  while (this->available()) {
    uint8_t byte;
    this->read_byte(&byte);
    char ch = static_cast<char>(byte);

    switch (this->parse_state_) {
      case 0:
        if (ch == 'S') {
          this->buffer_[this->buffer_index_++] = ch;
          this->parse_state_ = 1;
        }
        break;
      case 1:
        if (ch == 't') {
          this->buffer_[this->buffer_index_++] = ch;
          this->parse_state_ = 2;
        } else if (ch == 'S') {
          this->buffer_index_ = 1;
          this->buffer_[0] = 'S';
        } else {
          this->reset_buffer_();
        }
        break;
      case 2:
        if (ch == 'a') {
          this->buffer_[this->buffer_index_++] = ch;
          this->parse_state_ = 3;
        } else if (ch == 'S') {
          this->buffer_index_ = 1;
          this->buffer_[0] = 'S';
          this->parse_state_ = 1;
        } else {
          this->reset_buffer_();
        }
        break;
      case 3:
        if (this->buffer_index_ >= MAX_FRAME_LENGTH - 1) {
          ESP_LOGW(TAG, "UART frame exceeded %u bytes, resetting buffer", static_cast<unsigned>(MAX_FRAME_LENGTH));
          this->reset_buffer_();
          if (ch == 'S') {
            this->buffer_[0] = 'S';
            this->buffer_index_ = 1;
            this->parse_state_ = 1;
          }
          break;
        }
        // SEN0491 frames may contain internal CR/LF between status and "<dist> mm".
        this->buffer_[this->buffer_index_++] = (byte >= 32 && byte <= 126) ? ch : ' ';

        // Re-sync if a new "Sta" header starts before "mm" was seen.
        if (this->buffer_index_ >= 6 &&
            this->buffer_[this->buffer_index_ - 3] == 'S' &&
            this->buffer_[this->buffer_index_ - 2] == 't' &&
            this->buffer_[this->buffer_index_ - 1] == 'a') {
          this->process_frame_(this->buffer_index_ - 3);
          this->reset_buffer_();
          this->buffer_[0] = 'S';
          this->buffer_[1] = 't';
          this->buffer_[2] = 'a';
          this->buffer_index_ = 3;
          this->parse_state_ = 3;
          break;
        }

        if (this->buffer_index_ >= 5 &&
            this->buffer_[this->buffer_index_ - 2] == 'm' &&
            this->buffer_[this->buffer_index_ - 1] == 'm') {
          this->process_frame_(this->buffer_index_);
          this->reset_buffer_();
        }
        break;
      default:
        this->reset_buffer_();
        break;
    }
  }
}

void DFRobotSEN0491Component::process_frame_(size_t frame_len) {
  std::string frame(this->buffer_, frame_len);
  ESP_LOGV(TAG, "%s", frame.c_str());

  const bool range_valid = (frame.find("Range Valid") != std::string::npos);
  const int signal_status = range_valid ? 0 : 1;

  int dist = 0;
  bool has_dist = false;
  const size_t mm_pos = frame.rfind("mm");
  if (mm_pos != std::string::npos && mm_pos > 0) {
    size_t end_digits = mm_pos;
    while (end_digits > 0 && frame[end_digits - 1] == ' ') {
      --end_digits;
    }
    size_t start_digits = end_digits;
    while (start_digits > 0 && std::isdigit(static_cast<unsigned char>(frame[start_digits - 1]))) {
      --start_digits;
    }
    if (start_digits < end_digits) {
      std::string num_str = frame.substr(start_digits, end_digits - start_digits);
      errno = 0;
      char *endptr = nullptr;
      long val = std::strtol(num_str.c_str(), &endptr, 10);
      if (errno == 0 && endptr != num_str.c_str() && val >= 0 && val <= 100000) {
        dist = static_cast<int>(val);
        has_dist = true;
      }
    }
  }

  const uint32_t now = millis();
  const bool status_changed = (signal_status != this->last_signal_status_);
  if (!status_changed && (now - this->last_publish_ms_ < 100)) {
    return;
  }
  this->last_publish_ms_ = now;
  this->last_signal_status_ = signal_status;

  if (this->signal_status_sensor_ != nullptr) {
    this->signal_status_sensor_->publish_state(signal_status);
  }
  if (this->distance_sensor_ != nullptr) {
    if (range_valid && has_dist) {
      this->distance_sensor_->publish_state(dist);
    } else {
      this->distance_sensor_->publish_state(NAN);
    }
  }
}

void DFRobotSEN0491Component::reset_buffer_() {
  this->parse_state_ = 0;
  this->buffer_index_ = 0;
  std::fill(this->buffer_, this->buffer_ + MAX_FRAME_LENGTH, '\0');
}

}  // namespace dfrobot_sen0491
}  // namespace esphome
