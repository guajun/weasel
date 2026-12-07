#include <CandidateUiLifecycle.h>
#include <cstdio>
#include <cstdlib>

using weasel::CandidateUiLifecycle;

static void Check(bool condition, const char* message) {
  if (!condition) {
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
  }
}

int main() {
  using Result = CandidateUiLifecycle::StartResult;
  CandidateUiLifecycle ui;
  Check(!ui.End(), "Idle UI must not notify EndUIElement");
  Check(ui.Start(), "Initial begin failed");
  Check(!ui.Start(), "A synchronous BeginUIElement callback re-entered begin");
  Check(ui.CompleteStart(true) == Result::Active, "Successful begin failed");
  Check(ui.active(), "Active element is not visible to update callbacks");
  Check(!ui.Start(), "Active element began twice");
  Check(ui.End(), "Active element must notify end");
  Check(!ui.active(), "End callback can still update an ending element");
  Check(!ui.End(), "A synchronous EndUIElement callback re-entered end");
  Check(!ui.Start(), "End callback started an element during cleanup");
  ui.CompleteEnd();

  // A host can cancel composition from inside BeginUIElement. Finish that
  // successful registration with one EndUIElement, without creating a window.
  Check(ui.Start(), "Begin after end failed");
  Check(!ui.End(), "End was sent before BeginUIElement returned its id");
  Check(ui.CompleteStart(true) == Result::Cancelled,
        "Cancellation inside BeginUIElement was forgotten");
  Check(ui.End(), "Cancelled registration must be balanced by end");
  Check(!ui.End(), "Cancelled registration was ended twice");
  ui.CompleteEnd();

  // A failed registration has no id to end; the next input must still work.
  Check(ui.Start(), "Begin before failure failed");
  Check(!ui.End(), "Unexpected registration while starting");
  Check(ui.CompleteStart(false) == Result::Failed, "Begin failure lost");
  Check(!ui.End(), "Failed begin was incorrectly ended");
  Check(ui.Start(), "Failed begin left lifecycle stuck");
  Check(ui.CompleteStart(true) == Result::Active,
        "Stale cancellation leaked into next composition");
  Check(ui.End(), "Final end failed");
  ui.CompleteEnd();
  std::puts("Candidate UI lifecycle regression checks passed.");
}
