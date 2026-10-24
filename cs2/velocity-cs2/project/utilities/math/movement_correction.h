#pragma once

#include <algorithm>
#include <cmath>

namespace features::combat::movement_correction {

struct Input {
  float forward;
  float left;
};

inline float CompatibleYaw(float view_yaw, float target_yaw, bool quantized) {
  const auto delta = std::remainder(target_yaw - view_yaw, 360.0f);
  // Arbitrary rotations turn digital inputs into fractions. Quantizing those
  // fractions changes their world direction; quarter turns only swap axes.
  const auto offset = quantized ? std::round(delta / 90.0f) * 90.0f : delta;
  return std::remainder(view_yaw + offset, 360.0f);
}

inline Input Rotate(Input input, float yaw_delta) {
  const auto delta = std::remainder(yaw_delta, 360.0f);
  const auto turns = static_cast<int>(std::round(delta / 90.0f));
  Input result{};

  // Exact swaps keep zeros zero. A tiny sin(180) residue can otherwise become
  // a full sideways input when the server quantizes the command.
  if (std::fabs(delta - static_cast<float>(turns) * 90.0f) < 0.0001f) {
    switch ((turns % 4 + 4) % 4) {
      case 0: result = input; break;
      case 1: result = {input.left, -input.forward}; break;
      case 2: result = {-input.forward, -input.left}; break;
      case 3: result = {-input.left, input.forward}; break;
    }
  } else {
    constexpr auto kRadiansPerDegree = 0.017453292519943295f;
    const auto sine = std::sin(delta * kRadiansPerDegree);
    const auto cosine = std::cos(delta * kRadiansPerDegree);
    result = {cosine * input.forward + sine * input.left,
              -sine * input.forward + cosine * input.left};
  }

  // Scale both axes together so diagonals retain their intended direction.
  const auto scale = std::max({1.0f, std::fabs(result.forward),
                              std::fabs(result.left)});
  return {result.forward / scale, result.left / scale};
}

inline float ViewYawForDirection(Input movement, float world_yaw) {
  constexpr auto kDegreesPerRadian = 57.29577951308232f;
  const auto movement_yaw =
      std::atan2(movement.left, movement.forward) * kDegreesPerRadian;
  return std::remainder(world_yaw - movement_yaw, 360.0f);
}

}  // namespace features::combat::movement_correction
