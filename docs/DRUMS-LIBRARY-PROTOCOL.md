# MASHINA DRUMS library wire protocol v1

Development only. Shared by hardware editor and emulator. No physical installer yet.

Frame: `F0 7D 46 4C 6E <payload> F7`. All payload bytes 7-bit. Every reply begins `op, status`. One active session, token 14-bit, expires after 15 seconds without activity or USB reset. New READ/PREPARE cancels old session. All u14 values little-endian 7-bit groups; CRC32 values in five 7-bit groups (high group <=15). Binary chunks use MSB-mask plus seven low bytes. Maximum 112 raw bytes per chunk.

Object kinds: 0 current runtime UDK2 (id 0, 1164 bytes), 1 kit (id 0–63, 1184 bytes), 2 project section (id 0–31, 32 bytes; project = id/4, section = id%4, A–D). Empty records are entirely zero bytes. Corruption is an error, never an empty record.

| Operation | Request after op | Successful reply after op/status |
|---|---|---|
| 0 CAP | — | DR, version, USER count, LIBRARY count, project count, sections, chunk limit, storage ready, kit size u14, current size u14, project size u14 |
| 1 READ | kind,id | token u14,size u14,CRC32 |
| 2 GET | token u14,offset u14,count | token u14,offset u14,count,packed bytes |
| 3 PREPARE | kind,id,allow referenced replacement,expected CRC32,new CRC32 | token u14,size u14 |
| 4 PUT | token u14,offset u14,count,packed bytes | token u14,next offset u14 |
| 5 COMMIT | token u14,0x59 | verified CRC32 |
| 6 ABORT | token u14 | — |

Statuses: 0 OK, 1 invalid, 2 I/O, 3 empty target, 4 referenced, 5 foreign, 6 locked/busy, 7 stale, 8 session invalid, 9 checksum/incomplete.

Writes require a verified original record, explicit prepare and commit; upload in strictly consecutive chunks. Commit rechecks target CRC before changing it, validates record and project references, then reads back exact bytes. A failed commit consumes the session. Never blindly retry. Device-side flash writes require silence and initialized layout. Current runtime restore is RAM only; SAVE persists current kit separately. Global settings and Bluetooth pairing data are intentionally not exposed. The browser must independently read back and verify every write.

No whole-backup atomicity: a sequence of verified record operations is not one flash transaction. A future restore UI must preflight all records/references and report precisely what committed if interrupted.
