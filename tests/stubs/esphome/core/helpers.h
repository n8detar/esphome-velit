#pragma once
// Host-test stand-in for the one ESPHome helper the protocol code uses.
inline float fahrenheit_to_celsius(float value) { return (value - 32.0f) / 1.8f; }
