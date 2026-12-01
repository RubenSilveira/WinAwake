# WinAwake

A Windows system tray utility looking like a play symbol that auto-starts with your Windows session and, when active:
- Prevents sleep and hibernation;
- Prevents display blanking and screensaver activation;
- Prevents other applications from detecting user inactivity.

## Usage

Left-click the tray icon to toggle the state:
- Red icon: active;
- Grey icon: idle;

Icon will be automatically greyed (paused) while running on battery power or when the workstation is locked.

Right-click to:
- Toggle the startup state;
- Check for updates.

## Requirements

| Operating System         | x64    | arm64  |
| ------------------------ | ------ | ------ |
| Windows 7-8.1            | Yes, requires [KB2999226](https://support.microsoft.com/en-us/topic/update-for-universal-c-runtime-in-windows-c0514201-7fe6-95a3-b0a5-287930f3560c) | No |
| Windows 10+              | Native | Native |
| Windows Server 2016-2019 | Native | No     |
| Windows Server 2022+     | Native | Native |

## Installation

Installation packages are provided for x64 and ARM64 architectures. They are hosted on [GitHub, here](https://github.com/RubenSilveira/WinAwake/releases/latest).

### Notes:
- No administrative/elevated rights are needed, either for installation or execution;
- Neither the installer nor the application are signed;
- To uninstall, use **Apps - Installed apps** in Windows Settings.

## Privacy

No telemetry collected or reported.

## Development / Build

Developed using VS Code; tested on Windows 11 x64 only.

### Setup your build environment:
```cmd
REM Install PowerShell
winget install Microsoft.PowerShell

REM Install the (cross-)compiler toolchain
winget install MartinStorsjo.LLVM-MinGW.UCRT

REM Install VS Code
winget install Microsoft.VisualStudioCode
code --install-extension ms-vscode.cpptools

REM Install the installer tools
winget install WiXToolset.WiXCLI

REM Install source control
winget install Git.Git

REM Get the sources
git clone https://github.com/RubenSilveira/WinAwake.git

REM Start VS Code
code .\WinAwake\
```

To build both MSI installers, run the VS Code task **Package MSIs**. The packages are written to `build\WinAwake-v<VERSION>-x64.msi` and `build\WinAwake-v<VERSION>-arm64.msi`.

The MSI installs per-user under `%LOCALAPPDATA%\WinAwake`, adds a Start menu shortcut and an auto-start shortcut.

### Configuration:

The startup state is stored under `HKCU\Software\WinAwake\Enabled` and can be changed from the tray icon context menu.

## Changelog

### v5 (2026-12-01)
- Features:
	- Added ARM64 build.
- Changes:
    - Complete rewrite from .NET Framework 4 to C.

### v4 (2023-07-22)
- Features:
	- Battery power detection;
	- Link to about page.
- Changes:
    - Update checker is now manual only.

### v3 (2023-07-21)
- Features:
	- Locked session detection;
	- Update checker.

### v2 (2023-07-16)
- Features:
	- Configurable startup state.
- Bugs:
	- Registry reading on startup was causing a crash.

### v1 (2023-07-16)
- Features:
	- Initial version.

## License

Published under [The MIT License](https://github.com/RubenSilveira/WinAwake/blob/main/LICENSE).
