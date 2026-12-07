# Stable-base candidate UI hotfix

This branch starts at upstream 0.17.4, not current master. It backports only
candidate UI lifecycle/reentrancy and redundant-visibility guards. The runtime is
pinned to librime 1.13.1, matching the affected machine before testing.

## Why a different branch

The earlier master-based experimental installer used librime 1.18.0 and a changed
UIStyle archive layout. Applications that were still running with 0.17.4 client
DLLs could not safely communicate with that newer server and raised Boost archive
input-stream exceptions. GP66 was restored to its original program and user data
without restarting Windows or terminating business applications; the user
confirmed input worked again.

There are two independent deployment concerns:

- Protocol compatibility: old frontend DLLs remain mapped in running apps. This
  branch leaves WeaselIPCData.h, WeaselIPC.h and WeaselIPC implementation unchanged
  from 0.17.4. CI checks that condition and reads/writes legacy and patched style
  and candidate archives in both directions.
- Loading the actual patched frontend: existing apps will continue running their
  old DLL until they exit. A freshly launched game can load the patched DLL while
  other applications keep using compatible old clients. Existing applications do
  not need to be forcibly closed just to obtain matching IPC data.

Changing DLLs on disk does not hot-patch already loaded application code. A game
must be exited normally before deploying its frontend and relaunched for a valid
patched-game test. A service-only restart must not terminate unrelated processes.

## Scope and limits

This is still an experimental fullscreen investigation, not a confirmed CS2 or
CONTROL Resonant fix. Do not reintroduce unrelated upstream UI/protocol changes
or upgrade librime while evaluating this small patch. The installer artifact is
for traceability; a controlled deployment must preserve original binaries, Rime
user data and the language list before changing anything.

The earlier cross-version artifact 0.17.4.108.8b386a3 should not be reinstalled on
the live machine with old applications still open.
