#include "../cs2/velocity-cs2/project/utilities/math/movement_correction.h"

#include <array>
#include <cstdlib>
#include <iostream>

namespace correction = features::combat::movement_correction;

void Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::exit(1);
  }
}

correction::Input World(correction::Input move, float yaw) {
  const auto radians = yaw * 0.017453292519943295f;
  const auto cosine = std::cos(radians);
  const auto sine = std::sin(radians);
  return {move.forward * cosine - move.left * sine,
          move.forward * sine + move.left * cosine};
}

float Quantize(float value) {
  return value == 0.0f ? 0.0f : std::copysign(1.0f, value);
}

int main() {
  constexpr std::array<correction::Input, 9> digital{{
      {0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1},
      {1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};
  std::size_t cases = 0;

  // The engine's sign quantization must leave the corrected world movement
  // unchanged for every WASD combination, including yaw wraparound.
  for (auto view = -179; view <= 180; view += 7) {
    for (auto target = -720; target <= 720; target += 13) {
      const auto yaw = correction::CompatibleYaw(view, target, true);
      Check(yaw >= -180.0f && yaw <= 180.0f, "yaw outside legal range");
      Check(std::fabs(std::remainder(yaw - target, 360.0f)) <= 45.001f,
            "quantized yaw no longer follows the target");
      for (const auto move : digital) {
        const auto rotated = correction::Rotate(move, yaw - view);
        const auto quantized = correction::Input{
            Quantize(rotated.forward), Quantize(rotated.left)};
        Check(rotated.forward == quantized.forward &&
                  rotated.left == quantized.left,
              "quarter turn produced fractional or stray movement");
        const auto before = World(move, view);
        const auto after = World(quantized, yaw);
        Check(std::fabs(before.forward - after.forward) < 0.0001f &&
                  std::fabs(before.left - after.left) < 0.0001f,
              "quantization changed the player's world movement");
        if (move.forward != 0.0f || move.left != 0.0f) {
          // A quantized strafer must steer the corrected axes toward the
          // desired world direction, rather than treating AA yaw as camera yaw.
          const auto wish_yaw = 37.0f;
          const auto strafe_yaw =
              correction::ViewYawForDirection(rotated, wish_yaw);
          const auto strafe = World(quantized, strafe_yaw);
          const auto expected = World({1.0f, 0.0f}, wish_yaw);
          const auto cross = strafe.forward * expected.left -
                             strafe.left * expected.forward;
          const auto dot = strafe.forward * expected.forward +
                           strafe.left * expected.left;
          Check(std::fabs(cross) < 0.0001f && dot > 0.0f,
                "anti-aim reversed quantized air-strafe steering");
        }
        ++cases;
      }
    }
  }

  // On analog servers, retain arbitrary target yaw and the direction of
  // partial-speed and diagonal input even when one rotated axis exceeds 1.
  constexpr std::array<correction::Input, 6> analog{{
      {1.0f, 1.0f}, {1.0f, 0.7f}, {-0.8f, 1.0f},
      {0.15f, -0.33f}, {-0.2f, -0.4f}, {0.0f, 0.5f}}};
  for (auto view = -180; view <= 180; view += 11) {
    for (auto target = -540; target <= 540; target += 17) {
      const auto yaw = correction::CompatibleYaw(view, target, false);
      Check(std::fabs(std::remainder(yaw - target, 360.0f)) < 0.0001f,
            "analog server unexpectedly snapped the target yaw");
      for (const auto move : analog) {
        const auto rotated = correction::Rotate(move, yaw - view);
        Check(std::fabs(rotated.forward) <= 1.0f &&
                  std::fabs(rotated.left) <= 1.0f,
              "movement axis exceeds the command limit");
        const auto before = World(move, view);
        const auto after = World(rotated, yaw);
        const auto cross = before.forward * after.left -
                           before.left * after.forward;
        const auto dot = before.forward * after.forward +
                         before.left * after.left;
        Check(std::fabs(cross) < 0.0001f && dot > 0.0f,
              "analog correction skewed or reversed the movement direction");
        ++cases;
      }
    }
  }

  const auto half_turn = correction::Rotate({1.0f, 0.0f}, 180.0f);
  Check(half_turn.forward == -1.0f && half_turn.left == 0.0f,
        "180-degree turn added unwanted strafe input");
  const auto zero = correction::Rotate({0.0f, 0.0f}, 33.0f);
  Check(zero.forward == 0.0f && zero.left == 0.0f,
        "stationary anti-aim created movement");
  std::cout << "PASS: " << cases
            << " quantized/analog movement cases and stationary regressions\n";
}
