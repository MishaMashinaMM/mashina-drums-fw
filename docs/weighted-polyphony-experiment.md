# Weighted polyphony experiment

Branch only; not a release. The 28 primary voice slots and four fade slots remain; the one-core and ECO hard ceilings remain. Four estimated units equal one reference voice. Admission and dual-core partition use the same estimated instrument and processing costs. Pending hits and fade tails reserve full cost. The existing actual deadline governor adjusts the cost allowance, with emergency shedding kept independent.

Initial estimates are not hardware measurements. No decay-stage discount is assumed and no synthesis or serialization changes are made.

USB CDC diagnostic on the physical FM1: select one core, use `cost on`, play isolated instruments and representative parameter extremes, `cost off`, then `cost` to export engine, instrument index, stage (0 attack / 1 established), count and min/peak TIMER4 ticks. Repeat at 320 MHz. This measures voice rendering, not immediate hit setup or shared FX; capture existing ABOUT peak-half figures for those. Interrupts can increase peaks. Capture is off by default and does not write flash.

Verify integrated emulator, application compile/memory checks, exact arithmetic and storage tests before hardware installation. Calibrate weights on hardware and stress test dense layers, FX and Bluetooth. Compare voice steals, peak CPU and underruns with build 16. No merge or release without approval.

## Performance storage follow-up

Confirmed panel SAVE, LOAD and ERASE (USER, section, entire project) request the same audio-owner panic before storage. The existing reference and overwrite confirmation guards remain. RESTORE LAST checkpoints the current full performance after ten seconds of silence and stable settings, rate-limited to one automatic save per minute. No additional slots or flash sectors are allocated.

Project sections now capture global EQ enable and all three gains together with the existing global FX parameters. A legacy project with no EQ extension recalls flat EQ enabled. Project records remain 380 bytes, and kit records, layout marker, and Web Library protocol remain unchanged. The updated firmware and Web Library accept older records; nondefault EQ records use previously reserved bytes and cannot be read by older firmware/validators. Back up before updating and do not downgrade without a pre-extension project backup. Use the matching Web Library from this build.
