# Agent Workflow (Test_tuto)

## Goal
Reduce recurring Unreal/IntelliSense include errors without waiting for explicit user reports.

## Mandatory checks for coding changes
After any C++ file add/move/rename or module/build config change, run:

`powershell -NoProfile -ExecutionPolicy Bypass -File tools/refresh-intellisense.ps1`

Then verify project compile rules with a lightweight UBT invocation when relevant.

## VS Code
- Use workspace `compile_commands.json` as source of truth for IntelliSense.
- If include squiggles remain, reload window and reset IntelliSense database.

## Unreal C++ layout
- Public headers in `Source/Test_tuto/Public/...`
- Source files in `Source/Test_tuto/Private/...`

## Documentation contract
- Always read `Docs/CAHIER_DES_CHARGES_GroundSplineActor.md` before editing `GroundSplineActor` code.
- After each modification to `GroundSplineActor` code or behavior, update `Docs/CAHIER_DES_CHARGES_GroundSplineActor.md` accordingly in the same change set.
