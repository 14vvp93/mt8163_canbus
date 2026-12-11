# CAN/UART semantic review, run 7

Source: SHA-gated original, Capstone workflow 48877264232, regression 48877264203 (both success). Exact local candidate listings archived in N12_PROTOCOL_LISTING_RUN7.txt. Artifact 16569249070. File offsets throughout. d[n] is zero-based input byte, p[n] destination relative to literal base. Physical labels deliberately withheld where unverified.

## CAN 445 (28F0)
Two six-byte records, first two bytes zero. Define F(x)=x?x-1:255. First record bytes 2..5: F((d1>>5)&3), F((d0>>3)&7), duplicate of byte3, F(d0&3). Compare to prior six bytes, copy and send UART33 len6 on change (294E/295C/2966).
Second record bytes 2..5: F((d2>>4)&3), F((d1>>2)&7), duplicate of byte3, F(((d1&1)<<1)|(d2>>7)). Compare/copy and send UART32 len6 on change (29C8/29D8/29E8). No inferred physical climate-zone meaning.

## CAN 482 (2A20)
p0 masks 18,04,03: (d1>>4)&3 maps 2->08,3->10, else0. p0 bit2 iff (d1&0C)==08. p0 low2 = x-1 when x=((d1&3)<<1)|(d2>>7) in 1..4, else0. p1 bit7 iff (d1&C0)==80. Preserve unrelated bits. 

## CAN 48B (2AA8)
Read-modify-write destination fields:
| Input | Destination | Mapping |
|---|---|---|
| (d1>>4)&7 | p0 mask E0 | 0->A0, 2..5->(x-1)<<5, otherwise0 |
| d1&0E | p3 mask30 | 2->10,6->20,8->30, else0 |
| ((d1&1)<<1)+(d2>>7) | p3 mask C0 | 1->40,2->80,else0 |
| (d2>>4)&7 | p4 mask E0 | 2..5->(x-1)<<5,else0 |
| d2&0C | p2 bit7 | 08 sets, otherwise clears |
| d2&3 | p5 bit7 | 2 sets, otherwise clears |
| d3>>5 | p4 mask1C | 1..5->(x-1)<<2 after byte truncation,else0 |
| (d3>>3)&3 | p7 bit0 | 1 clears,2 sets,else retains |
| (d4>>4)&7 | p7 mask70 | 1..5->(x-1)<<4 after byte truncation,else0 |
| d4&0C | p7 bit7 | 08 sets, otherwise clears |
| (d5>>3)&7 | p8 mask C0 | 1..4->(x-1)<<6 after byte truncation,else0 |
Evidence 2AAC..2C50. Numeric field mapping only, no physical semantics asserted.

## CAN 43E (2860)
p0 bits7,6,5,4 from d4 bits4,5,2,3 respectively. p0 bit3 = (d4&1)||(d5&80). p0 bit2 from d4 bit1. Preserve low two bits. Copy result to separate status staging byte at 28E6.

## UART and other CAN
85 (3564): hour d0&7F accepted <24, minute d1 accepted <60 independently; rejected fields retain prior state. E2 (3624): writes d0 and sets event byte +2 to1. E0 and CAN7FF exact BX LR at 1878/1876. CAN285 d0 high nibble >=40 sets bit7 in status, else clears; separate presence flag. 39E d2 bit7 mapped to bit2 when gate zero. 401 d3 bit1 mapped to bit6 and presence flag set. 3F3 writes six bytes [d4,d3,8+(d6>>4),8+(d6&15),d2,d0&1] and sets presence flag if not already set. 79D maps d0 bits0,1,2,6 to status bits3,1,2,0 and GPIO mask2000 for bit2, conditional on mode bit7 clear. UART84 subcommands1/2 accept 8..24; 4/5 accept10..22,7 accepts0..63; 3 calls helper,11 modifies bit0, then sends record via 245C. UART90 selectors31 and D9 reply with identity/version paths. UART97 gated three-byte match changes mode flags. D9 selector1 validated sequence enters application-side reset path; selectors6/7 query response paths. Loader itself absent. Do not infer upgrade acceptance.

## Open
CAN086 signed/scaled numerical interpretation and physical units, full UART83 subcommand matrix, UART packet length guards, actual destinations of 482/48B/445 records. Next audit should map literal bases and all UART TX call sites. No implementation changes. Local CFGs are candidate listings, not proof of complete semantic closure.
