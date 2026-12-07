#include <windows.h>
#include <WeaselUI.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

static weasel::UI* candidate = nullptr;
static HWND owner = nullptr;
static HWND other = nullptr;
static int iteration = 0;
static int failures = 0;
static bool fullscreen = false;
static std::atomic<bool> finished{false};
static DWORD start_time = 0;
static RECT fullscreen_bounds = {};

static void Check(bool ok, const char* message) {
  if (!ok) {
    ++failures;
    std::fprintf(stderr, "iteration=%d: %s\n", iteration, message);
  }
}

static void Exercise() {
  // Change the host's display geometry and foreground owner independently of
  // candidate updates. No display resolution or installed IME is modified.
  if (fullscreen && iteration % 30 == 0) {
    const bool use_fullscreen = (iteration / 30) % 2 == 0;
    const RECT bounds =
        use_fullscreen
            ? fullscreen_bounds
            : RECT{fullscreen_bounds.left + 30, fullscreen_bounds.top + 30,
                   fullscreen_bounds.left + 630, fullscreen_bounds.top + 430};
    SetWindowLongPtr(owner, GWL_STYLE,
                     use_fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW);
    SetWindowPos(owner, nullptr, bounds.left, bounds.top,
                 bounds.right - bounds.left, bounds.bottom - bounds.top,
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  if (iteration % 25 == 0) {
    SetForegroundWindow((iteration / 25) % 2 ? other : owner);
  }
  if (iteration % 20 == 0) {
    candidate->Destroy();
    Check(candidate->Create(owner), "Recreate failed");
  }
  const HWND foreground = GetForegroundWindow();
  const HWND old_candidate = candidate->hwnd();
  Check(candidate->Create(owner), "Repeated Create failed");
  Check(candidate->hwnd() == old_candidate, "Repeated Create replaced HWND");
  weasel::Context context;
  context.preedit.str = L"candidate lifecycle test";
  context.cinfo.candies = {weasel::Text(L"Candidate one"),
                           weasel::Text(L"Candidate two")};
  context.cinfo.labels = {weasel::Text(L"1"), weasel::Text(L"2")};
  context.cinfo.comments.resize(2);
  context.cinfo.highlighted = iteration % 2;
  weasel::Status status;
  status.composing = true;
  status.schema_id = L"candidate_test";
  candidate->Update(context, status);
  const RECT caret = {40 + iteration % 30, 100, 42 + iteration % 30, 120};
  candidate->UpdateInputPosition(caret);
  for (int i = 0; i < 20; ++i)
    candidate->Show();
  Check(GetForegroundWindow() == foreground, "Candidate changed foreground");
  candidate->Hide();
  candidate->Hide();
  Check(GetForegroundWindow() == foreground, "Hide changed foreground");
}

static LRESULT CALLBACK HostProc(HWND window,
                                 UINT message,
                                 WPARAM wparam,
                                 LPARAM lparam) {
  if (message == WM_KEYDOWN && wparam == VK_ESCAPE) {
    PostQuitMessage(0);
    return 0;
  }
  if (message == WM_TIMER) {
    const DWORD before = GetTickCount();
    Exercise();
    const DWORD elapsed = GetTickCount() - before;
    if (elapsed > 250)
      std::printf("slow update: iteration=%d elapsed_ms=%lu\n", iteration,
                  elapsed);
    if (++iteration >= 150 || GetTickCount() - start_time > 10000)
      PostQuitMessage(0);
    return 0;
  }
  if (message == WM_CLOSE) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(window, message, wparam, lparam);
}

int main(int argc, char** argv) {
  fullscreen = argc > 1 && std::strcmp(argv[1], "--fullscreen") == 0;
  // Escape and a hard watchdog only affect this disposable test process.
  std::thread watchdog([] {
    for (int i = 0; i < 200 && !finished; ++i)
      Sleep(100);
    if (!finished)
      TerminateProcess(GetCurrentProcess(), 124);
  });
  const HWND original_foreground = GetForegroundWindow();
  const auto instance = GetModuleHandle(nullptr);
  WNDCLASS wc = {};
  wc.lpfnWndProc = HostProc;
  wc.hInstance = instance;
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
  wc.lpszClassName = L"WeaselAdversarialCandidateHost";
  if (!RegisterClass(&wc))
    std::exit(2);
  RECT bounds = {50, 50, 650, 450};
  if (fullscreen) {
    MONITORINFO monitor = {sizeof(monitor)};
    GetMonitorInfo(
        MonitorFromWindow(original_foreground, MONITOR_DEFAULTTOPRIMARY),
        &monitor);
    bounds = monitor.rcMonitor;
    fullscreen_bounds = bounds;
  }
  owner = CreateWindow(
      wc.lpszClassName, L"Weasel candidate stress test - Esc exits",
      fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW, bounds.left, bounds.top,
      bounds.right - bounds.left, bounds.bottom - bounds.top, nullptr, nullptr,
      instance, nullptr);
  other = CreateWindow(wc.lpszClassName, L"Alternate test focus", WS_POPUP,
                       bounds.left + 20, bounds.top + 20, 180, 80, nullptr,
                       nullptr, instance, nullptr);
  if (!owner || !other)
    std::exit(2);
  ShowWindow(owner, SW_SHOW);
  ShowWindow(other, SW_SHOWNA);
  {
    weasel::UI ui;
    candidate = &ui;
    ui.style().font_face = L"Segoe UI";
    ui.style().label_font_face = L"Segoe UI";
    ui.style().font_point = ui.style().label_font_point = 14;
    ui.style().margin_x = ui.style().margin_y = 8;
    ui.style().min_width = 160;
    ui.style().candidate_spacing = 4;
    ui.style().back_color = 0xffeeeeee;
    ui.style().candidate_text_color = 0xff000000;
    Check(ui.Create(owner), "Initial Create failed");
    start_time = GetTickCount();
    SetTimer(owner, 1, 35, nullptr);
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
    KillTimer(owner, 1);
    ui.Destroy(true);
    candidate = nullptr;
  }
  DestroyWindow(other);
  DestroyWindow(owner);
  if (IsWindow(original_foreground))
    SetForegroundWindow(original_foreground);
  finished = true;
  watchdog.join();
  std::printf("mode=%s iterations=%d failures=%d\n",
              fullscreen ? "borderless-fullscreen" : "windowed", iteration,
              failures);
  return failures ? 1 : 0;
}
