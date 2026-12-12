<div align="center">
  <h1>MineSleuth</h1>
  <p>A fast, lightweight Minecraft log analyzer (currently in early development) designed to detect errors and identify crash causes.</p>

  <p>
    <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat&amp;logo=c%2B%2B&amp;logoColor=white" alt="C++20">
    <img src="https://img.shields.io/badge/CMake-3.15%2B-064F8C?style=flat&amp;logo=cmake&amp;logoColor=white" alt="CMake">
    <img src="https://img.shields.io/badge/Qt-6-41CD52?style=flat&amp;logo=qt&amp;logoColor=white" alt="Qt 6">
    <img src="https://img.shields.io/badge/License-MIT-green?style=flat" alt="License">
    <img src="https://img.shields.io/badge/Status-Early_Development-orange?style=flat" alt="Status">
    <img src="https://img.shields.io/badge/Platform-Win%20%7C%20Mac%20%7C%20Linux-lightgrey?style=flat" alt="Platforms">
  </p>
</div>

<p align="center">
  <a href="#current-features">Current Features</a> ·
  <a href="#roadmap">Roadmap</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#preview">Preview</a> ·
  <a href="#get-started">Get Started</a> ·
  <a href="#installation">Installation</a> ·
  <a href="#tech-stack">Tech Stack</a>
</p>

## Current Features

### CLI Log Parser
- Parses `latest.log` and standard Minecraft server logs.
- Extracts timestamps, log levels (INFO, WARN, ERROR, FATAL, DEBUG, TRACE), threads, and message bodies.
- Utilizes `std::regex` to process standard formats like `[HH:MM:SS] [Thread/Level]: Message`.
- Prints a fast ASCII summary dashboard in the terminal detailing total entries and categorized error counts.

### Error Intelligence
- Reconstructs multiline Java exceptions: root header, `Caused by:`, `Suppressed:`, stack frames, and omitted-frame markers.
- Reads Minecraft `.txt` crash reports (description, system details, mod list) and auto-detects the input format.
- Groups duplicate errors so one issue appears once with its occurrence count and top frame.
- Matches 56 known-issue rules and reports each finding with severity, confidence, evidence, and fix steps.
- Names the specific mod behind each error (crash report mod list, mod ids in messages, stack frame packages) and gives a mod-specific fix step instead of generic advice.
- Cross-checks mod-loader message formats against the MIT-licensed [Aternos codex-minecraft](https://github.com/aternosorg/codex-minecraft) analyser, the engine behind mclo.gs insights.
- Falls back to an explicit `unrecognized-error` diagnosis instead of guessing.
- Ships a GoogleTest suite (87 tests) with log and crash report fixtures.

### Desktop Interface
- A Qt 6 dashboard with a monotone, Prism Launcher-inspired dark theme.
- Drag-and-drop log imports, searchable raw-log views, and per-diagnostic inspection panels.
- Tabs for Summary, Full Stack Trace, Raw Log, and Installed Mods; counts appear in the status bar.
- Summary cards translate technical exception titles into plain-language explanations, a severity badge, and a concrete next step.

## Roadmap

### Phase 4: Advanced Features
- Live log monitoring, file watching, and session comparison.
- Interactive statistics charts.
- Advanced mod dependency graphs and conflict visualization.
- Export detailed diagnostic HTML/JSON reports.

## Architecture

MineSleuth is a pipeline: `LogAnalyzer` detects the input format, parses the log or crash report, extracts and groups errors, runs the rule engine, and attaches mod attribution. The resulting `AnalysisResult` is rendered by either the CLI or the Qt 6 GUI. The core library (`minesleuth_core`) is Qt-free; only `src/gui/` depends on Qt.

The CLI and tests build without Qt. The GUI target is built only when Qt 6 Widgets is found; on Windows, `run-gui.bat` launches it from `build\src\gui`.

## Preview

Screenshots use the fixtures in `tests/fixtures/`. Click any image for full size.

### Log analysis

| Log summary cards | Raw log table |
|---|---|
| <a href="docs/screenshots/minesleuth-06-log-summary.png"><img src="docs/screenshots/minesleuth-06-log-summary.png" height="260" alt="Summary tab for fabric_modpack.log: hero diagnosis and six plain-language diagnostic cards with severity badges"></a> | <a href="docs/screenshots/minesleuth-05-log-rawlog.png"><img src="docs/screenshots/minesleuth-05-log-rawlog.png" height="260" alt="Raw Log tab for fabric_modpack.log: line, time, level, thread and message columns color-coded by level"></a> |

| Search filtering | Full stack trace |
|---|---|
| <a href="docs/screenshots/minesleuth-07-log-search.png"><img src="docs/screenshots/minesleuth-07-log-search.png" height="260" alt="Raw Log filtered by the search text 'texture', showing only matching resource-load errors"></a> | <a href="docs/screenshots/minesleuth-08-log-stacktrace.png"><img src="docs/screenshots/minesleuth-08-log-stacktrace.png" height="260" alt="Full Stack Trace tab for a log exception with a Caused by chain, plus status bar counts"></a> |

### Crash reports

| Crash report summary | Installed mods |
|---|---|
| <a href="docs/screenshots/minesleuth-01-crashreport-summary.png"><img src="docs/screenshots/minesleuth-01-crashreport-summary.png" height="260" alt="Summary tab for crash_report_fabric.txt: identified culprit mod Cool Util and per-diagnostic cards"></a> | <a href="docs/screenshots/minesleuth-04-crashreport-mods.png"><img src="docs/screenshots/minesleuth-04-crashreport-mods.png" height="260" alt="Installed Mods tab listing examplemod, coolutil and fabricloader from the crash report"></a> |

| Crash stack trace | Out-of-memory crash |
|---|---|
| <a href="docs/screenshots/minesleuth-12-crashreport-stacktrace.png"><img src="docs/screenshots/minesleuth-12-crashreport-stacktrace.png" height="260" alt="Full Stack Trace tab for the Fabric crash report"></a> | <a href="docs/screenshots/minesleuth-11-crashreport-oom-summary.png"><img src="docs/screenshots/minesleuth-11-crashreport-oom-summary.png" height="260" alt="Summary tab for crash_report_oom.txt: CRITICAL entity-crash and out-of-memory cards, no mod blamed"></a> |

### Start and export

| Empty state | Export dialog |
|---|---|
| <a href="docs/screenshots/minesleuth-00-empty.png"><img src="docs/screenshots/minesleuth-00-empty.png" height="260" alt="Empty start state prompting to drop a log file"></a> | <a href="docs/screenshots/minesleuth-09-export-dialog.png"><img src="docs/screenshots/minesleuth-09-export-dialog.png" height="260" alt="Export save dialog defaulting to minesleuth-report.txt Text Report"></a> |


## Get Started

### Clone and Build

<details>
<summary>Windows (PowerShell)</summary>

```powershell
git clone https://github.com/Horrid-12/MineSleuth.git
cd MineSleuth
cmake -B build -S .
cmake --build build
./build/src/minesleuth.exe path/to/latest.log
```
</details>

<details>
<summary>Linux / macOS</summary>

```sh
git clone https://github.com/Horrid-12/MineSleuth.git
cd MineSleuth
cmake -B build -S .
cmake --build build
./build/src/minesleuth path/to/latest.log
```
</details>

### Run the Tests

<details>
<summary>All platforms</summary>

```sh
cmake -B build -S .
cmake --build build
ctest --test-dir build --output-on-failure
```
</details>

## Installation

| Platform | Status |
|---|---|
| Windows | Supported (Build from source) |
| macOS | Supported (Build from source) |
| Linux | Supported (Build from source) |

## Tech Stack

| Layer | Stack |
|---|---|
| Language | ![](https://img.shields.io/badge/C%2B%2B20-00599C?style=flat&amp;logo=c%2B%2B&amp;logoColor=white) |
| Build System | ![](https://img.shields.io/badge/CMake-064F8C?style=flat&amp;logo=cmake&amp;logoColor=white) |
| GUI Framework | ![](https://img.shields.io/badge/Qt_6-41CD52?style=flat&amp;logo=qt&amp;logoColor=white) |
