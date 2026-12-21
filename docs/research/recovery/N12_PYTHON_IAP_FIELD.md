# Python field IAP verification

19200 stock RX `fc 0b 40 00 29 ff fe 00 47 01 22 db`; raw TX `d9 46 8c ee`; at 38400 RX `2e 69 15 86 49 41 50 2d 52 5a 2d 30 30 2d 30 30 30 32 2d 4e 31 32 00 00 ee` and `2e 69 04 87 4e 6f 00 4e`. Repeated valid replies establish actual selectors 86/87, matching Java. Earlier 06/07 capture had high-bit corruption. Python incorrectly expected 06; corrected to 86. No UPG transfer or application flash verification performed.
