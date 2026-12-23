#include <cmath>
#include <cstdio>
#include <cstring>

#include "velit_protocol.h"

using namespace esphome::velit;

static int failures = 0;
#define CHECK(x) \
  do { \
    if (!(x)) { \
      std::printf("FAIL line %d: %s\n", __LINE__, #x); \
      failures++; \
    } \
  } while (0)

static std::vector<uint8_t> heater_reply(size_t length, uint8_t command) {
  std::vector<uint8_t> f(length, 0);
  f[0] = 0xAA;
  f[9] = 0x2D;
  f[10] = 0x53;
  f[11] = 0x46;
  f[12] = command;
  return f;
}

int main() {
  // encoding
  CHECK((build_ac_command(0x01, 0x02) ==
         std::vector<uint8_t>{0x5A, 0x5A, 0x06, 0x01, 0x01, 0x02, 0xBE, 0x0D, 0x0A}));
  CHECK((build_heater_short_command(0x02, 0x00) ==
         std::vector<uint8_t>{0x55, 0x0C, 0, 0, 0, 0x01, 0, 0, 0, 0x2D, 0x02, 0x00, 0x00, 0x91}));
  {
    const auto f = build_heater_clock_sync_command(26, 12, 23, 18, 30, 5);
    CHECK(f.size() == 19);
    CHECK(f[11] == 18 && f[12] == 30 && f[13] == 5 && f[14] == 26 && f[15] == 12 && f[16] == 23);
    unsigned sum = 0;
    for (size_t i = 0; i < 17; i++)
      sum += f[i];
    CHECK(f[17] == (sum >> 8) && f[18] == (sum & 0xFF));
  }
  // decoding
  {
    VelitState s;
    auto f = heater_reply(22, 0x0A);
    f[14] = 0x01;
    f[15] = 3;
    f[16] = 68;  // Fahrenheit range
    f[17] = 1;
    CHECK(parse_heater_notification(f.data(), f.size(), s));
    CHECK(s.power_on && s.fan_speed == 3 && s.heater_operating_mode == HEATER_OPERATING_MODE_MANUAL);
    CHECK(std::fabs(s.target_temperature_c - 20.0f) < 0.01f);
  }
  {
    VelitState s;
    const auto f = heater_reply(22, 0x0A);
    for (uint16_t len = 0; len < 14; len++)
      CHECK(!parse_heater_notification(f.data(), len, s));
    const uint8_t short_ac[8] = {0x5A, 0x5A, 0x06, 0x01, 0x01, 0x02, 0x0D, 0x0A};
    CHECK(!parse_ac_notification(short_ac, sizeof(short_ac), s));
  }
  CHECK(std::strcmp(heater_fault_text(0), "") == 0);
  CHECK(std::strcmp(heater_fault_text(16), "Unknown fault") == 0);
  CHECK(std::strcmp(heater_fault_text(255), "Unknown fault") == 0);
  {
    VelitState s;
    auto f = heater_reply(22, 0x0A);
    f[15] = 9;
    CHECK(parse_heater_notification(f.data(), f.size(), s));
    CHECK(s.fan_speed == 0);
  }
  {
    VelitState s;
    auto f = heater_reply(22, 0x0A);
    f[14] = 0x01;
    f[16] = 20;
    CHECK(!s.power_known);
    CHECK(parse_heater_notification(f.data(), f.size(), s));
    CHECK(s.power_known && s.fault_known && s.operating_mode_known && s.data_frames == 1);
    const auto ack = heater_reply(16, 0x02);
    CHECK(parse_heater_notification(ack.data(), ack.size(), s));
    CHECK(s.data_frames == 1);  // acknowledgements carry no data
    s.invalidate();
    CHECK(!s.power_known && !s.fault_known && std::isnan(s.target_temperature_c));
    CHECK(s.heater_operating_mode == HEATER_OPERATING_MODE_MANUAL);
  }
  return failures == 0 ? 0 : 1;
}
