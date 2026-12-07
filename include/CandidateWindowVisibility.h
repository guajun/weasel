#pragma once
#include <windows.h>

namespace weasel {

// Only issue show/hide transitions. Repeated SW_SHOWNA calls can unnecessarily
// disturb the ordering of owned windows even though they do not activate them.
inline bool UpdateCandidateWindowVisibility(HWND window, bool show) {
  if (!::IsWindow(window))
    return false;
  const bool visible =
      (::GetWindowLongPtr(window, GWL_STYLE) & WS_VISIBLE) != 0;
  if (visible == show)
    return false;
  ::ShowWindow(window, show ? SW_SHOWNA : SW_HIDE);
  return true;
}

}  // namespace weasel
