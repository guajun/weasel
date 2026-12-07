#include <windows.h>
#include <msctf.h>
#include <KeyboardBypass.h>
#include <cstdio>
#include <cstdlib>

static void Check(bool ok, const char* message) {
  if (!ok) {
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
  }
}

class CountingThreadMgr : public ITfThreadMgr {
 public:
  int calls = 0;
  ULONG refs = 1;
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** value) override {
    ++calls;
    *value = nullptr;
    if (id != __uuidof(IUnknown) && id != __uuidof(ITfThreadMgr))
      return E_NOINTERFACE;
    *value = this;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
  ULONG STDMETHODCALLTYPE Release() override { return --refs; }
#define STUB(name, args)                         \
  HRESULT STDMETHODCALLTYPE name args override { \
    ++calls;                                     \
    return E_UNEXPECTED;                         \
  }
  STUB(Activate, (TfClientId*))
  STUB(Deactivate, ())
  STUB(CreateDocumentMgr, (ITfDocumentMgr**))
  STUB(EnumDocumentMgrs, (IEnumTfDocumentMgrs**))
  STUB(GetFocus, (ITfDocumentMgr**))
  STUB(SetFocus, (ITfDocumentMgr*))
  STUB(AssociateFocus, (HWND, ITfDocumentMgr*, ITfDocumentMgr**))
  STUB(IsThreadFocus, (BOOL*))
  STUB(GetFunctionProvider, (REFCLSID, ITfFunctionProvider**))
  STUB(EnumFunctionProviders, (IEnumTfFunctionProviders**))
  STUB(GetGlobalCompartment, (ITfCompartmentMgr**))
#undef STUB
};

int wmain(int argc, wchar_t** argv) {
  Check(argc == 2, "Supply the built frontend DLL path");
  Check(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)),
        "COM initialization failed");
  const wchar_t* key_path = L"Software\\Rime\\Weasel\\KeyboardBypass";
  const wchar_t* executable = L"TestKeyboardBypass.exe";
  Check(!weasel::KeyboardBypassEnabled(executable),
        "Test executable already configured; do not overwrite user settings");
  HKEY key = nullptr;
  Check(RegCreateKeyEx(HKEY_CURRENT_USER, key_path, 0, nullptr, 0,
                       KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS,
        "Cannot create test-only bypass value");
  DWORD enabled = 1;
  Check(RegSetValueEx(key, executable, 0, REG_DWORD,
                      reinterpret_cast<const BYTE*>(&enabled),
                      sizeof(enabled)) == ERROR_SUCCESS,
        "Cannot enable test executable");
  Check(weasel::CurrentProcessKeyboardBypassEnabled(),
        "Current process policy did not match its executable basename");
  Check(!weasel::KeyboardBypassEnabled(L"unconfigured-game.exe"),
        "Unconfigured process unexpectedly bypassed");
  HMODULE module = LoadLibrary(argv[1]);
  Check(module != nullptr, "Cannot load built frontend DLL");
  using GetFactory = HRESULT(STDAPICALLTYPE*)(REFCLSID, REFIID, void**);
  const auto get_factory =
      reinterpret_cast<GetFactory>(GetProcAddress(module, "DllGetClassObject"));
  Check(get_factory != nullptr, "No class factory export");
  CLSID clsid;
  Check(SUCCEEDED(
            CLSIDFromString(L"{A3F4CDED-B1E9-41EE-9CA6-7B4D0DE6CB0A}", &clsid)),
        "Invalid service CLSID");
  IClassFactory* factory = nullptr;
  Check(SUCCEEDED(get_factory(clsid, __uuidof(IClassFactory),
                              reinterpret_cast<void**>(&factory))),
        "Cannot get frontend class factory");
  ITfTextInputProcessorEx* tip = nullptr;
  Check(SUCCEEDED(factory->CreateInstance(nullptr,
                                          __uuidof(ITfTextInputProcessorEx),
                                          reinterpret_cast<void**>(&tip))),
        "Cannot instantiate actual text service");
  factory->Release();
  CountingThreadMgr manager;
  Check(SUCCEEDED(tip->ActivateEx(&manager, 1, 0)),
        "Passive activation failed");
  Check(manager.calls == 0,
        "Passive activation registered TSF sinks or requested input contexts");
  ITfKeyEventSink* sink = nullptr;
  Check(SUCCEEDED(tip->QueryInterface(__uuidof(ITfKeyEventSink),
                                      reinterpret_cast<void**>(&sink))),
        "No key-event interface");
  const auto started = GetTickCount64();
  for (int i = 0; i < 10000; ++i) {
    BOOL eaten = TRUE;
    Check(SUCCEEDED(sink->OnTestKeyDown(nullptr, 'W', 1, &eaten)) && !eaten,
          "Repeat W was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnKeyDown(nullptr, 'W', 1, &eaten)) && !eaten,
          "W keydown was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnTestKeyDown(nullptr, 'D', 1, &eaten)) && !eaten,
          "D press test was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnKeyDown(nullptr, 'D', 1, &eaten)) && !eaten,
          "D press was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnTestKeyUp(nullptr, 'D', 1, &eaten)) && !eaten,
          "D release test was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnKeyUp(nullptr, 'D', 1, &eaten)) && !eaten,
          "D release was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnTestKeyUp(nullptr, 'W', 1, &eaten)) && !eaten,
          "W release test was intercepted");
    eaten = TRUE;
    Check(SUCCEEDED(sink->OnKeyUp(nullptr, 'W', 1, &eaten)) && !eaten,
          "W release was intercepted");
  }
  std::printf("80000 actual frontend callbacks: %llu ms\n",
              GetTickCount64() - started);
  Check(manager.calls == 0, "Key callbacks entered TSF edit/update machinery");
  sink->Release();
  Check(SUCCEEDED(tip->Deactivate()), "Passive deactivation failed");
  Check(manager.calls == 0,
        "Passive deactivation unregistered nonexistent sinks");
  tip->Release();
  RegDeleteValue(key, executable);
  RegCloseKey(key);
  // COM objects in this legacy DLL have module lifetime; process exit owns DLL
  // unload. Do not unload it while any callback/object could still reference
  // it.
  CoUninitialize();
  std::puts("Actual frontend passive-mode activation and key bypass passed.");
}
