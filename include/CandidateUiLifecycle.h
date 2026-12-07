#pragma once

namespace weasel {

// TSF callbacks may synchronously call back into the text service. Keep the
// transition itself visible before calling BeginUIElement/EndUIElement.
class CandidateUiLifecycle {
 public:
  enum class StartResult { Failed, Active, Cancelled };

  bool Start() {
    if (state_ != State::Idle)
      return false;
    state_ = State::Starting;
    cancel_start_ = false;
    return true;
  }

  StartResult CompleteStart(bool success) {
    if (!success) {
      state_ = State::Idle;
      cancel_start_ = false;
      return StartResult::Failed;
    }
    state_ = State::Active;
    return cancel_start_ ? StartResult::Cancelled : StartResult::Active;
  }

  bool End() {
    if (state_ == State::Starting) {
      cancel_start_ = true;
      return false;
    }
    if (state_ != State::Active)
      return false;
    state_ = State::Ending;
    return true;
  }

  void CompleteEnd() {
    state_ = State::Idle;
    cancel_start_ = false;
  }

  bool active() const { return state_ == State::Active; }

 private:
  enum class State { Idle, Starting, Active, Ending };
  State state_ = State::Idle;
  bool cancel_start_ = false;
};

}  // namespace weasel
