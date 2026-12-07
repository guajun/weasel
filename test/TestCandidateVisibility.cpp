#include <CandidateWindowVisibility.h>
#include <cstdio>
#include <cstdlib>

static int show_events = 0;

static LRESULT CALLBACK TestWindowProc(HWND window,
                                       UINT message,
                                       WPARAM wparam,
                                       LPARAM lparam) {
  if (message == WM_SHOWWINDOW)
    ++show_events;
  return DefWindowProc(window, message, wparam, lparam);
}

static void Check(bool condition, const char* message) {
  if (!condition) {
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
  }
}

int main() {
  const auto instance = GetModuleHandle(nullptr);
  WNDCLASS wc = {};
  wc.lpfnWndProc = TestWindowProc;
  wc.hInstance = instance;
  wc.lpszClassName = L"WeaselCandidateVisibilityTest";
  Check(RegisterClass(&wc) != 0, "Cannot register test window class");
  HWND owner = CreateWindow(wc.lpszClassName, L"Host", WS_OVERLAPPEDWINDOW, 0,
                            0, 300, 200, nullptr, nullptr, instance, nullptr);
  Check(owner != nullptr, "Cannot create host window");
  ShowWindow(owner, SW_SHOW);
  // CI may not grant foreground activation. Compare the actual foreground
  // window before/after rather than assuming SetForegroundWindow succeeds.
  SetForegroundWindow(owner);
  HWND candidate = CreateWindowEx(
      WS_EX_NOACTIVATE | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName,
      L"Candidate", WS_POPUP, 0, 0, 100, 50, owner, nullptr, instance, nullptr);
  Check(candidate != nullptr, "Cannot create candidate window");
  HWND foreground = GetForegroundWindow();
  show_events = 0;
  Check(weasel::UpdateCandidateWindowVisibility(candidate, true),
        "First show did not perform a transition");
  const int first_show_events = show_events;
  Check(first_show_events > 0, "First show did not reach Win32");
  for (int i = 0; i < 100; ++i) {
    Check(!weasel::UpdateCandidateWindowVisibility(candidate, true),
          "Already shown candidate issued another show operation");
  }
  Check(show_events == first_show_events, "Repeated shows reached Win32");
  Check(GetForegroundWindow() == foreground, "Candidate changed foreground");
  Check(weasel::UpdateCandidateWindowVisibility(candidate, false),
        "First hide did not perform a transition");
  const int first_hide_events = show_events;
  Check(!weasel::UpdateCandidateWindowVisibility(candidate, false),
        "Already hidden candidate issued another hide operation");
  Check(show_events == first_hide_events, "Repeated hide reached Win32");
  Check(GetForegroundWindow() == foreground, "Hide changed foreground");
  DestroyWindow(candidate);
  Check(!weasel::UpdateCandidateWindowVisibility(candidate, true),
        "Destroyed window was shown");
  DestroyWindow(owner);
  UnregisterClass(wc.lpszClassName, instance);
  std::puts("Candidate visibility and foreground regression checks passed.");
}
