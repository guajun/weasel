#pragma once
#include <windows.h>
#include <string>

namespace weasel {

inline bool KeyboardBypassEnabled(
    const std::wstring& executable,
    const wchar_t* key = L"Software\\Rime\\Weasel\\KeyboardBypass") {
  // Registry values are executable basenames, never paths or wildcard rules.
  if (executable.empty() ||
      executable.find_first_of(L"\\/") != std::wstring::npos)
    return false;
  DWORD enabled = 0;
  DWORD bytes = sizeof(enabled);
  return RegGetValueW(HKEY_CURRENT_USER, key, executable.c_str(),
                      RRF_RT_REG_DWORD, nullptr, &enabled,
                      &bytes) == ERROR_SUCCESS &&
         enabled == 1;
}

inline bool CurrentProcessKeyboardBypassEnabled() {
  std::wstring path(32768, L'\0');
  const DWORD size =
      GetModuleFileNameW(nullptr, &path[0], static_cast<DWORD>(path.size()));
  if (size == 0 || size >= path.size())
    return false;
  path.resize(size);
  const auto slash = path.find_last_of(L"\\/");
  return KeyboardBypassEnabled(
      path.substr(slash == std::wstring::npos ? 0 : slash + 1));
}

}  // namespace weasel
