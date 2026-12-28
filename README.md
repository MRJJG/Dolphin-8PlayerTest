# Dolphin Windows input lab

Open **8-Pad Lab** from the menu bar while emulation is stopped. In Settings → Controllers select Standard Controller and Configure on any of Ports 1–8. Ports 5–8 are optional host mappings. Verify a distinct key on each after restarting. Keep the lab focused. Keys 1–8 select the destination for Port 1, and 0 reads all configured ports, falling back to bridge inputs on unconfigured rows. Check Simulate unused slots to fill disconnected slots with independent stick sweeps and A/B presses. The selected slot takes priority over bridge data. Verify that moving Port 1 to another row releases the old row with simulation off.

This is a host-side monitor. It does not change console ports or gameplay. You do not need the external tools for single-controller testing.

Change build-request.txt on main for a serialized full build, or use Actions → Windows x64 input lab → Run workflow. Artifacts expire in three days. Extract each build into its own directory to keep portable settings separate.

From the extracted input tools folder, run PadBridge.exe --list. Run PadBridge.exe 0 1 2 3 to map four example WinMM device IDs to slots 5–8, or pass eight distinct IDs for slots 1–8. While it runs, launch PadCheck.exe in a second terminal for a single snapshot. Ctrl+C stops the bridge. Both tools accept --test.

The sample mapping assumes buttons 1–8 are A/B/X/Y/L/R/Z/Start, X/Y and R/U are sticks, and POV is the D-pad. Triggers are digital. Drivers vary. Check neutral readings and device IDs after reconnecting.

Dolphin source and license for this build are available at https://github.com/dolphin-emu/dolphin/tree/daf8c466d4e0828fb5047ee55c6835d02113e7de. This is an independent experiment.

## Rumble check

With emulation stopped, select Standard Controller in Settings → Controllers. Configure Rumble → Motor for each device. In 8-Pad Lab, Test P1 through Test P8 each send a 350 ms pulse to that row's saved output. No motor means no resolved output binding. A button indicates a binding, not proof that the hardware vibrates. Stop all, closing the lab, losing focus or losing the binding ends pending pulses. Simulation and switching the input source do not reroute output.

With one controller, bind only P8, verify P8, then move its Motor binding to P1 and repeat. With two controllers, bind P1 and P8 to different devices, test individually, then overlap them. Check that each motor stops separately. Shared device bindings cannot provide independent physical vibration. There is no new game-side rumble protocol in this build.
