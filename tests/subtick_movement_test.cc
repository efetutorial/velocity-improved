#include "velocity_test_proto.h"

#include <cstdlib>
#include <iostream>

void Check(bool condition, const char* message) {
  if (!condition) {
    std::cerr << message << '\n';
    std::exit(1);
  }
}

int main() {
  proto::BaseUsercmdPb base{};
  Check(!base.HasAnalogMovementSubticks(), "empty command has movement subticks");

  struct StepStorage {
    char header[proto::kMessageImplOffset]{};
    proto::SubtickMoveStep step{};
  } storage;
  proto::RepeatedPtrField<proto::SubtickMoveStep>::RepT rep{};
  rep.allocated_size = 1;
  rep.elements[0] = &storage;
  base.m_subtick_moves.m_rep = &rep;
  base.m_subtick_moves.m_current_size = 1;
  base.m_subtick_moves.m_total_size = 1;
  base.SetForwardmove(-1.0f);
  base.SetLeftmove(0.0f);

  // Jump, duck and yaw-only entries must still allow Input::Apply to emit
  // the corrected WASD impulse, rather than zeroing/dropping that movement.
  for (const auto button : {std::uint64_t{1} << 1, std::uint64_t{1} << 2}) {
    storage.step = {};
    storage.step.SetButton(button);
    storage.step.SetPressed(true);
    storage.step.SetWhen(0.0f);
    Check(!base.HasAnalogMovementSubticks(),
          "jump/duck step suppressed the movement impulse");
  }
  storage.step = {};
  storage.step.SetYawDelta(90.0f);
  Check(!base.HasAnalogMovementSubticks(),
        "yaw-only step suppressed the movement impulse");
  Check(base.Forwardmove() == -1.0f && base.Leftmove() == 0.0f,
        "button subticks changed the corrected movement");

  storage.step = {};
  storage.step.SetAnalogForwardDelta(0.25f);
  Check(base.HasAnalogMovementSubticks(), "forward subtick was ignored");
  storage.step = {};
  storage.step.SetAnalogLeftDelta(-0.5f);
  Check(base.HasAnalogMovementSubticks(), "sideways subtick was ignored");
  storage.step = {};
  storage.step.SetAnalogForwardDelta(0.0f);
  Check(base.HasAnalogMovementSubticks(),
        "an explicitly supplied zero movement delta was ignored");

  rep.elements[0] = nullptr;
  Check(!base.HasAnalogMovementSubticks(), "null subtick entry was not skipped");
  base.m_subtick_moves.Clear();
  Check(!base.HasAnalogMovementSubticks(), "cleared subticks are still active");
  std::cout << "PASS: real command/subtick serialization regressions\n";
}
