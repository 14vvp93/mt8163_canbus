# Raise UPG comparison corpus

Sources located by public web search. Only the original MZD-RZ-05-0113-N12.upg has verified bytes in our corpus.

| Candidate | Source | Acquisition status |
|---|---|---|
| MZD-RZ-05-0113-N12.upg | https://forum.dudu-auto.com/d/2967-incorrect-fuel-consumption-values-and-ac-issue/8 | Existing FW_DUMP job 145308428072; 21916 bytes; SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074 |
| RZC_IAP_B1_G_FT_RZ_64_0004.upg | https://disk.yandex.ru/d/BJh7NSbmDfHbWw (linked by Wide Media FAQ) | File name confirmed on public landing page; binary not acquired |
| B1-D-VW-RZ-01-0002.01-B1.upg | https://drive.google.com/file/d/1Aly-Ywua68b-pl_AxXTUBPcAbegTJPru/view?usp=sharing (linked from https://vk5zbr.com/?page_id=1099) | Author reports successful update of VW adapter; binary not acquired |
| Geely Boyue RZC archive | https://yadi.sk/d/8Jq5K2nZ4BG_vg (linked from https://geely-clubs.ru/forums/topic/1083-magnitola-teyes-cc2-i-drugie-dlya-geely-atlas/?page=9) | Archive link inaccessible; contents not verified |

Direct HTTP retrieval attempts from working container failed DNS resolution. Browser access to direct Google Drive download and Yandex public API also failed. No cross-image comparisons performed. File names are not proof that all candidates share the same codec or loader generation.

Once binaries are available, record size and SHA256, test 64-byte permutations on vector-table candidates, compare common code and header layouts, and distinguish checksum hypotheses from verified metadata. These are analysis samples only; never install other vehicle images on Mazda adapter.

Additional limitation: DUDUAUTO thread reports two MZD05 units whose update did not start, and support says upgrade not supported for the pictured unit. Hardware revision and installed bootloader must be confirmed before any proposed firmware installation. No firmware changes or device operations performed.
