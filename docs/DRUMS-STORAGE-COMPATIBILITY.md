# MASHINA DRUMS storage compatibility

**Compatibility determines preservation, not the presence of existing data.**

- First installation from stock, Jiant, MASHINA or any other incompatible firmware: clean initialization. No migration.
- MASHINA DRUMS updates with the same persistent-data ABI: retain USER/LIBRARY kits, project sections, current kit and compatible global settings, including Bluetooth pairings.
- Incompatible MASHINA DRUMS updates: initialize the new layout from scratch. Web Library backups are the independent way to retain portable content.

A CRC-valid matching UDM1 marker in either D6000/D7000 sector is the authoritative compatibility check. The compatibility version must be changed when persistent semantics/ABI become incompatible, even if sizes remain unchanged. Without a matching marker the firmware resets only its exact owned sectors, including current-kit and settings A/B. Recognizable legacy or prototype records do not override the compatibility check. Loss of both markers also triggers clean initialization; one valid matching marker protects existing data.

The commit markers are written only after all resets have verified. Read errors abort before erase; interrupted initialization can restart. This does not erase firmware, OTA staging, loader, calibration or unowned reserved areas. Ordinary writes retain A/B transactional protection and fail closed on corrupt records.

Factory content remains a separate development task. No physical installer is published until emulator and hardware verification are complete.
