# Candidate UI reentrancy investigation

This branch is an experimental hardening patch, not a confirmed fix for CS2
or CONTROL Resonant. No binary has been installed on the affected machine.

Reported on Windows 10 22H2 with Weasel 0.17.4 / librime 1.13.1: opening an IME
candidate/menu window can interrupt fullscreen, with a severe hang reported in
CS2. Other input methods reportedly do not cause the same behavior. Recent
application logs did not contain a matching crash stack. This does not identify
the cause of the hang. The branch starts from current upstream master, whose
rendering implementation differs from 0.17.4; this also limits comparisons.

## Changes

- Mark TSF begin/end transitions before external COM calls. Reentrant begin/end
  callbacks cannot register/end the same UI element twice. Cancellation from
  inside BeginUIElement balances the returned registration without opening a
  candidate window. Failed EndUIElement manager queries still clean up local UI.
- Reuse an existing live panel without changing its preview mode, and propagate
  the real window-creation result when recreating a destroyed panel.
- Skip redundant show/hide calls on the candidate HWND. This removes unnecessary
  window ordering operations while preserving non-activating first show and
  render-resource recovery.

This does not add fullscreen detection, inject graphics into a game, hide all
candidate windows, or claim that TSF compliance proves compatibility.

## Verification

The Candidate UI regression workflow builds/runs a synchronous callback lifecycle
test and a real Win32 popup visibility test. The Win32 test checks that repeated
updates do not issue additional show/hide operations or change foreground HWND.
The upstream CI builds the full application separately.

`test/TestCandidateHost.cpp` links the actual WeaselUI static library. It tests
recreation, repeated visibility, alternating foreground owners and changing caret
positions. `--fullscreen` additionally alternates monitor-sized borderless and
windowed host geometry. Escape exits; a worker watchdog terminates only this test
process after 20 seconds. It does not switch display resolution or install an IME.
The component workflow builds both upstream-baseline and patched UI libraries
with the same host, allowing a comparison without replacing desktop input.

These checks do not reproduce exclusive fullscreen or a game hang. Before any
game test, preserve the installed version and Rime user data. Initial tests should
use a desktop owner window and a disposable test installation. A game comparison
must use the same display mode and input sequence with old/new builds; compare
ordinary typing, standalone Shift, and candidate creation separately. F4 must
remain unbound so it is not a confounder. Do not deliberately reproduce a hard
hang during an unsaved match. If a hang recurs, retain process/thread stacks and
the foreground/owner HWNDs; absence of an application error event is not success.

Useful trace points for a diagnostic debugger session are StartUI, BeginUIElement
return, EndUI, CreateWindowEx, ShowWindow and SetWindowPos. No text, candidate
contents, or user dictionary needs to be logged to diagnose window lifecycle.

## Upstream context

- https://github.com/rime/weasel/issues/1732 (fullscreen game report)
- https://github.com/rime/weasel/pull/1839 (panel recreation, older implementation)
- https://github.com/rime/weasel/pull/1869 (redundant UI operations)

The upstream proposals are context, not evidence that these bugs caused the
reported game hang. This branch retains the upstream GPL license.
