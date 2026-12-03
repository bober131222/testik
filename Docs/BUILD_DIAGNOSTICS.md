# Build diagnostics — 2026-12-03

## Current status — 2026-12-04 (Moscow)

- Development Editor compilation, DLL linking and metadata generation succeeded through `Scripts/Build-Development.ps1`.
- The fresh module was loaded in Unreal. `BP_Vehicle`, its two map instances, and the event-driven `WBP_EngineDashboard` now exist and were saved.
- The nine executable C++/Blueprint scenarios and additional frame-duration checks pass. See `VERIFICATION.md` for actual results; a separate PIE smoke check confirmed the visible panel and controls.
- Ordinary UBT trace-file access remains unresolved; the tested export/execute fallback does not claim to fix that entry point.
- The following baseline and experiments describe earlier checkpoints, not the current completion state.

## Verified baseline

- Branch: `feature/engine`; baseline commit: `18518b1`.
- Remote: `https://github.com/bober131222/testik.git`.
- Working tree was clean before diagnostics. No AGENTS.md file was found in the project.
- Read all four pages of the original assignment PDF.
- Current project uses UE 5.8. Only UE_5.8 was found under D:/Program Files.
- User initially selected a separate UE 5.7 project, then explicitly chose to continue with the existing UE 5.8 project. Keep EngineAssociation at 5.8; disclose the deviation from the assignment.
- Content contains only NewMap.umap; no UMG or Blueprint assets exist there.
- EngineComponent and FuelTankComponent implement the simulation and multicast events. FuelComponent is an empty legacy component and has not been removed.
- Saved the editor through Save All and closed it normally before build attempts.

## Reproduced compiler failure

Compiler: MSVC 14.52.37032, installed toolchain directory 14.52.37025 under D:/Новая папка/VC/Tools/MSVC.

A minimal translation unit containing `#include <type_traits>` was compiled with `/Zs /TP /external:W0`, the toolchain include path, and the Windows SDK UCRT include path. The same compiler and response contents were used:

| Response encoding / environment | Result |
| --- | --- |
| UTF-8 without BOM | C1083: type_traits not found; exit 2 |
| UTF-8 with BOM | Success; exit 0 |
| UTF-8 without BOM, correct process-local INCLUDE | Success; exit 0 |

The previous Unreal DebugGame response file has no UTF-8 BOM and contains the Cyrillic toolchain include path. This establishes an encoding-related include lookup failure in this installation. It does not establish that the full Unreal build is fixed.

Probe files and logs are ignored under Intermediate/ToolchainProbe. No global toolchain, security, or environment settings were changed.

## Full build attempts and limits

- Normal Development UBT invocation fails before compilation with UnauthorizedAccessException while rotating the existing per-user Trace-backup file.
- Explicit project-local log path does not relocate that trace file.
- Diagnostic `-Session=TestikDiagnostics` invocation allowed UHT to finish: 2 generated files, no header errors. It then failed because UE 5.8 UBA does not permit execution from a recursive/session invocation.
- `-NoUBA` does not remove this limitation in 5.8: ExecutorFactory.cs always uses UBA locally, disabling detouring only.
- A successful full Development build, fresh module load, and PIE acceptance tests are NOT confirmed.
- No simulation behavior or UI scenario is marked passed.

## Next stage

1. Continue with the existing UE 5.8 project, per the updated user decision.
2. Build the current Development Editor module and confirm that the editor loads its fresh components.
3. Resolve the compiler include path through a supported durable toolchain setup, then build Development Editor normally.
4. Review simulation event order and simultaneous fuel/overheat thresholds with executable tests before committing behavior changes.
5. Create the two independent Blueprint actors and event-driven UMG as separate explained stages.
## UE 5.8 module build completed

- Compiled all six module translation units without PCH, using the current UBT-generated Development response files with UTF-8 BOM.
- DLL and import-library link commands succeeded. UBT WriteMetadata succeeded.
- Added Scripts/Build-Development.ps1 as a repeatable fallback: export the current graph, encode generated response files with BOM, execute dependencies in order, and stop on any failed action. It changes no engine files or system settings.
- Ran the script successfully: the fresh graph required the resource, DLL link, and metadata actions; all completed with exit code 0. Earlier in this session all six compile commands also completed with exit code 0.
- The ordinary UBT entry point remains affected by the protected trace-file problem. Export mode still emits an UBA error after writing the graph; that message is not interpreted as build success. Success is based on actually executing every exported build action.
- The editor was launched with the absolute testik.uproject path and /Game/NewMap. Editor UI/component availability is still pending verification at this checkpoint.
- User selected Blueprint UMG with event subscriptions for the next UI stage.
- Git add/commit remains blocked by permission to create .git/index.lock. No commit or push is claimed.
