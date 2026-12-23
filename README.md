<p align="center">
  <img src="assets/logo.png" width="88" height="88" alt="Agent Watchdog" />
</p>

<h1 align="center">Agent Watchdog</h1>

<p align="center">
  A small Windows 11 system tray tool written in pure C without a C runtime library. It tracks memory, processor usage, and disk space for Antigravity, Claude Code, standalone terminals, and the Windows Subsystem for Linux, and provides a one-click kill switch when processes run out of control.
</p>

<p align="center">
  <a href="https://ygong2501.github.io/agent-watchdog/">Development Story</a> ·
  <a href="https://github.com/ygong2501/agent-watchdog/releases/latest">Download v1.3.0</a>
</p>

---

## Measured Footprint

| Item | Result |
| --- | --- |
| Single executable | `58,368` bytes (`57.0 KB`) |
| Zip archive | `31,677` bytes (`30.9 KB`) |
| Imported libraries | `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `SHELL32.dll`, `ADVAPI32.dll` |
| Live memory | `~3.34 MB` private commit, `~2.68 MB` active private working set |

## What It Does

- **Exclusive process grouping**: Calls `NtQuerySystemInformation` from `ntdll.dll` once per refresh and walks parent process IDs with creation-time checks. Every process is placed into at most one group (`Antigravity`, `Claude`, standalone `Terminals`, or `WSL`) so memory is never counted twice.
- **Visible outer tray icon**: Sets `IsPromoted = 1` on the exact executable entry in `HKCU\Control Panel\NotifyIconSettings` (including KnownFolder prefix paths) so running from any folder keeps the icon on the main taskbar instead of hiding inside the overflow menu.
- **Live numbers and surge alerts**: Draws Antigravity and Claude memory in gigabytes directly on the tray badge. Instead of a fixed per-family size cap, the badge turns red when system processor usage, total system memory, or any group's memory **growth rate** spikes sharply above its rolling baseline (sustaining over 2 ticks or an extreme 1-tick burst, configurable under `Preferences` -> `Red Alert Thresholds`). It turns orange when any non-virtual physical disk drops to `20%` free space or below.
- **First-class kill switch**: Left-click the tray icon or press `Ctrl + Alt + End` to open the kill switch menu, then press `1` through `4` to stop a group or shut down Windows Subsystem for Linux. Stopping Antigravity child tools keeps the main editor window open.
- **Built not to crash**: Runs at high process priority using static arrays and 64-bit integer math with zero dynamic heap allocations during each 2-second refresh. Disk polling runs on a separate low-priority thread with a `64 KB` stack behind a non-blocking `SRWLOCK` so sleeping external USB drives never freeze the menu.
- **Active USB disk keep-awake**: Detects USB-attached drives via `IOCTL_STORAGE_QUERY_PROPERTY` (`BusTypeUsb`) and sends a 60-second wake pulse (`IOCTL_STORAGE_CHECK_VERIFY2` plus a hidden write-through auto-deleted probe with `FlushFileBuffers`) on the isolated disk thread so external drives stay awake with zero leftover files. Stored under `HKCU\Software\AgentWatchdog\KeepUsbAwake`, with a manual `Wake USB Disks Now` action in `Preferences`.
- **Claude model-downgrade guard**: Watches `%USERPROFILE%\.claude\projects` recursively with `ReadDirectoryChangesW` (zero idle CPU) for new `model_refusal_fallback` events after launch. When a safety flag switches a session to an older model, it stops only that session's worker tree (sparing the Claude Desktop window and unrelated sessions), chimes, raises a tray notification banner, and records the details in the right-click menu. Controlled by `Auto-Stop Claude on Model Downgrade` in `Preferences`.
- **Family CPU priority and E-core steering**: Adds a `Process Priority` submenu to switch `Antigravity` or `Claude` between `High (Above Normal / P-Cores)`, `Normal (Default)`, and `Low (Below Normal / E-Cores)` using `GetSystemCpuSetInformation`, `SetPriorityClass`, `SetProcessInformation`, and `SetProcessDefaultCpuSets`. Low mode spares main interactive GUI windows, and Watchdog itself stays at `High` priority.
- **Registry preferences**: Alert thresholds, keep-awake, downgrade guard, and priority settings persist under `HKCU\Software\AgentWatchdog` and startup registration writes `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, leaving zero config files on disk.

## Building from Source

Install the Windows SDK and the Visual Studio x64 C toolchain, then run:

```bat
build.bat
```

Outputs are written to `dist\AgentWatchdog.exe` and `dist\AgentWatchdog_v1.3.0.zip`. You can verify imports and take a single snapshot with:

```bat
dist\AgentWatchdog.exe --snapshot --out snapshot.tsv
dumpbin /imports dist\AgentWatchdog.exe
```
