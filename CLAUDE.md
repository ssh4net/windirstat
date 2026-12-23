# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

WinDirStat is a native Win32 disk usage analyzer in C++23 (Windows 7+, x86/x64/ARM64). This checkout is a fork (`origin`) of `windirstat/windirstat` (`upstream`). The fork adds the CMake build, the live Blocks View, bare folder-name filters and uncompressed text resources; keep that in mind when merging upstream.

## Building

Only Windows toolchains work; CMake stops with an error on any other target. From WSL, call `cmake.exe`, not the Linux `cmake`.

```cmd
:: Visual Studio generator: works from any shell, including WSL via cmake.exe
cmake --preset windows-vs-x64 -DCMAKE_PREFIX_PATH=E:/DVS
cmake --build --preset windows-vs-x64-release

:: Ninja: needs an x64 Visual Studio developer prompt
cmake --preset windows-ninja-x64-release -DCMAKE_PREFIX_PATH=E:/DVS
cmake --build --preset windows-ninja-x64-release
```

- Presets build in `out/build/<preset>/`. Both `out/` and `build/` are git-ignored.
- The executable is `<build dir>/windirstat/[Release/]WinDirStat.exe`.
- `CMAKE_PREFIX_PATH` must lead to an xxHash CMake package unless `contrib/xxhash/xxhash.{h,c}` exist. CMake does not download xxHash; the `.vcxproj` build does.
- `-DWINDIRSTAT_BUILD_WSL_RUNNERS=OFF` skips the embedded Linux helpers, which otherwise need clang and `ld.lld` and download Alpine headers on first use.
- Warnings are errors (`/W4 /WX`), and RTTI is off (`/GR-`).

`windirstat.sln` is the upstream build. It needs the v145 toolset and writes `build\WinDirStat_<arch>.exe`. Its pre-build step runs `Build/Format Sources.ps1` and `Build/Compress Strings.ps1`, which rewrite source and language files in place. `build.cmd` is the full release script (all architectures, signing, MSI, MSIX) and deletes `build/` first.

The two builds list sources separately. When adding or removing a file, update `windirstat/CMakeLists.txt`, `windirstat.vcxproj` and `windirstat.vcxproj.filters`. The version is also duplicated: `PRD_*` in `windirstat/Version.h` and `project(VERSION)` in `CMakeLists.txt`.

## Testing

There are no unit tests for the application. The suite is PowerShell scenarios that drive the real executable, and it requires PowerShell 7.6+ (`pwsh`) on Windows.

```cmd
tests\Run-Tests.cmd -List
tests\Run-Tests.cmd -ExePath out\build\windows-vs-x64\windirstat\Release\WinDirStat.exe
tests\Run-Tests.cmd -ExePath <exe> -Profile Smoke
tests\Run-Tests.cmd -ExePath <exe> -Scenario fs.filters.matching
tests\Run-Tests.cmd -ExePath <exe> -Scenario render.* -KeepArtifacts
tests\Run-Tests.cmd -ExePath <exe> -Only Filesystem
```

- Without `-ExePath` the suite looks only for `build\WinDirStat_x64.exe` and `publish\x64\WinDirStat.exe`, so CMake builds always need it.
- Most scenarios take over an unlocked interactive desktop. Profiles are Smoke (unattended), Standard (default), Extended, Integration (WSL, Docker, storage services) and Hardware.
- Scenarios live in `tests/Scenarios/*.ps1` and are declared with `Register-Scenario`. They send commands by symbol name parsed from `windirstat/resource.h` and preload settings by INI key, so renaming either breaks tests.
- `ctest` covers only `RecoveryTests`, which creates and deletes files on a disposable volume. It is disabled unless you configure with `-DWINDIRSTAT_RECOVERY_TEST_VOLUME=<volume root>`, and then needs an elevated prompt and a volume without a leftover `RecoveryAudit` folder. `tests\Test-Recovery.ps1 -DisposableVolumeRoot <root>` does the same for the `.vcxproj` build.

## Architecture

### Application layers

`CDirStatApp` (`WinDirStat.*`) owns `CWinDirStatModel` and `CMainFrame`; each is reachable through a static `Get()`. The model owns the scan tree, zoom, extension statistics, scan threads and deletion queue. `WinDirStatModel.Actions.cpp` holds the command handlers and the scan engine. Views do not talk to each other: they call `NotifyPanes(MODEL_CHANGE_*, item)`, and each pane reacts in `OnUpdate`.

### UI framework

The `Ui*.h/.cpp` files are an in-house replacement for MFC. Class names match MFC (`CWnd`, `CDialog`, `CListCtrl`), but there are no message maps and MFC documentation does not apply. A class derives from `MessageTarget<Self, Base>` and defines a static `Routes()` returning `Route::Window<&OnX>(WM_X)`, `Route::Command<&OnX>(ID_X)`, `Route::Update<&OnUpdateX>(ID_X)` and similar entries. Handler signatures are adapted at compile time. Commands go from the focused window up to the frame, then the model, then the app.

### Scan tree and engine

- Every file, folder, drive and pseudo item (`<Files>`, free space, hardlinks) is a `CItem`. Type, flags, hash state and reparse kind are packed into one `ITEMTYPE` bitmask; test it with `IsTypeOrFlag`.
- `CItem` objects have variable size: container data (`CHILDINFO`) and the name follow the object in the same allocation. Always use `CItem::Create`. An item cannot change between file and folder; it must be replaced.
- `StartScan` builds the roots, and `StartScanningEngine` handles both full scans and refreshes. It creates one `BlockingQueue<CItem*>` per volume or remote root (plain folder roots share one), each with its own worker pool running `CItem::ScanItems`. A coordinator thread (`m_thread`) joins the workers, then handles hardlinks, sorting and the final UI update.
- `ScanItems` picks a `Finder` backend per item: `FinderNtfs` (reads the MFT for whole drives), `FinderBasic`, `FinderWsl`, `FinderMtp` or `FinderRemote` (S3, Azure, WebDAV). MTP and remote items have no filesystem path, so check `SupportsFilesystemApis()` before calling Win32 file functions on an item.
- `FinderWslRunner.cpp` is a separate freestanding Linux program embedded as a resource. It shares only `FinderWslProtocol.h` with the application.
- The Largest, Duplicates and Search lists hold wrapper nodes (`CItemWrapperNode`) pointing at `CItem`s, so they must be updated before items are deleted.

### Threading rules

- Worker threads reach the UI through `CMainFrame::InvokeInMessageThread`, a blocking `SendMessage`. The UI thread must therefore never join a scan thread directly; use `CWinApp::RunTaskWithUiUpdates`, as `StopScanningEngine` does.
- Changes to `m_children` take the folder's `m_childrenLock`. If the folder's rows are shown in a list, the change must also run on the UI thread; `MutateHiddenChildren` returns false when that is required.
- Blocks View renders during scans on `CTreeMapView::m_liveThread`, which holds raw `CItem*` pointers and reads children through `SnapshotChildrenSizes`. Call `SuspendRecalculationDrawing(true)` before deleting or restructuring items; this stops and joins the render thread. That thread must not call `InvokeInMessageThread`, because the UI thread joins it directly.

### Visualizations

`CVisualizationPane` is the Blocks View tab (`FileTab::Blocks`) and hosts three `CGraphView` subclasses: treemap, flame graph and sunburst. `CGraphView` owns bitmap caching, hover and zoom; subclasses supply layout and drawing. The folder-block style has two render paths in `Controls/TreeMap.cpp`, one for the finished tree and `RenderLiveScanBuffer` for live scans. Visual changes usually need both.

### Settings

Each setting is a static `Setting<T>` in `Options.h` that registers itself and persists to the registry, or to an INI file in portable mode. An optional binding such as `CheckboxBind(IDC_X)` ties it to a dialog control. Settings pages (`Pages/`) read and validate all values, commit them together, then apply side effects.

### Localization

- Strings are `KEY=value` lines in `windirstat/res/langs/lang_*.txt`. The build generates `LangStrings.h` with one `IDS_*` constant per key; do not edit it by hand.
- Add new keys to all 25 language files, which currently have identical key sets. English is the runtime fallback. `MSI_*` keys are used only by the installer.
- In `windirstat.rc`, menu and dialog captions are the literal key name (`"IDS_MENU_..."`) and are translated at runtime.

## File conventions

- `.cpp` and `.h` files are UTF-8 with BOM and CRLF, per `.editorconfig` and `Format Sources.ps1`. `CMakeLists.txt`, `.cmake` and `.md` files use LF. Some sources in the working tree currently have LF; keep each file's existing endings to avoid whole-file diffs.
- Source files start with the SPDX license header, and `.cpp` files include `pch.h` first. The exceptions are `FinderWslRunner.cpp` and `LegacyOsCompat.cpp`, which build without the precompiled header. New standard or Windows headers go in `pch.h`.
