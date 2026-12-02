# Weighted polyphony experiment

Branch only; not a release. The 28 primary voice slots and four fade slots remain; the one-core and ECO hard ceilings remain. Four estimated units equal one reference voice. Admission and dual-core partition use the same estimated instrument and processing costs. Pending hits and fade tails reserve full cost. The existing actual deadline governor adjusts the cost allowance, with emergency shedding kept independent.

Initial estimates are not hardware measurements. No decay-stage discount is assumed and no synthesis or serialization changes are made.

USB CDC diagnostic on the physical FM1: select one core, use `cost on`, play isolated instruments and representative parameter extremes, `cost off`, then `cost` to export engine, instrument index, stage (0 attack / 1 established), count and min/peak TIMER4 ticks. Repeat at 320 MHz. This measures voice rendering, not immediate hit setup or shared FX; capture existing ABOUT peak-half figures for those. Interrupts can increase peaks. Capture is off by default and does not write flash.

Verify integrated emulator, application compile/memory checks, exact arithmetic and storage tests before hardware installation. Calibrate weights on hardware and stress test dense layers, FX and Bluetooth. Compare voice steals, peak CPU and underruns with build 16. No merge or release without approval.
