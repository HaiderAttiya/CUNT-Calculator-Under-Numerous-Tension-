# Development Progress

## Status: Build & runtime verification complete (2026-12-21)

### Build
- `Build.cmd Release clean` succeeds (MSVC 19.52, VS 18 BuildTools, Windows SDK 10.0.28000.0).
- Only warnings: `vswhere.exe` not on PATH (cosmetic) and unused `CMAKE_BUILD_TYPE` (expected for VS generator).
- No compiler or linker warnings/errors.

### Tests
- `build\Release\CalculatorTests.exe` run directly: **104 passed, 0 failed** (exit 0).
- CTest: 1/1 test executable passed.

### GUI
- `C:\Projects\Calculator\build\Release\Calculator.exe` (225,792 bytes) launches and stays running (Responding: True).

### Fixes applied during verification
1. `src/CalculatorWindow.cpp:340` — `reinterpret_cast<INT_PTR>(dis.CtlID)` → `static_cast<INT_PTR>(dis.CtlID)` (C2440).
2. `src/CalculatorWindow.cpp` `windowProc` — set `self->hwnd_ = hwnd` before dispatching to `handleMessage`, so `WM_NCCREATE`/`WM_CREATE` handlers don't call `DefWindowProcW(nullptr, ...)` (CreateWindowExW failed with error 1400).

## Outstanding (optional)
- Clean up debug artifacts: `build_log.txt`, `test_output.txt`, `debug.txt` (if present).
- Manual GUI interaction test (typing, Sci toggle, history, theme).
