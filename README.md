# Dolphin Windows input experiments

Run **Actions → Windows x64 baseline → Run workflow** on main. Leave full_build checked for a portable upstream Dolphin build, or clear it to test only the Windows input tools. Artifacts expire after three days. No automatic builds.

This baseline does not route extra pads into emulation. The two tools are separate from Dolphin. No games, saves or keys are needed.

From the extracted input tools folder, run PadBridge.exe --list. Run PadBridge.exe 0 1 2 3 to map four example WinMM device IDs to slots 5–8, or pass eight distinct IDs for slots 1–8. While it runs, launch PadCheck.exe in a second terminal for a single snapshot. Ctrl+C stops the bridge. Both tools accept --test.

The sample mapping assumes buttons 1–8 are A/B/X/Y/L/R/Z/Start, X/Y and R/U are sticks, and POV is the D-pad. Triggers are digital. Drivers vary. Check neutral readings and device IDs after reconnecting.

Dolphin source and license for this build are available at https://github.com/dolphin-emu/dolphin/tree/daf8c466d4e0828fb5047ee55c6835d02113e7de. This is an independent experiment.
