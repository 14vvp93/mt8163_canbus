# Offline status observer extension

Nine-ID compact prototype: 201/420/265/433/285/400/460/2A0/295, DLC 8/8/2/8/3/8/8/4/7, 58 bytes. Candidate mappings from RAISE_BK_TRIP_COMPUTER_CROSSCHECK.md and RAISE_MS_CAN_TELEMETRY_CROSSCHECK.md. High beam candidate only; low beam, parking lights, wipers, restraint masks and fuel units unresolved. Climate and compressor raw only. Validity means received, not fresh. No cabin decoding or device I/O.

Host test result:
~~~text
checks=262275 accepted=4 state_bytes=36
checks=262356 accepted=7 state_bytes=63
checks=262162 accepted=9 state_bytes=58
checks=65551 integrated_state_bytes=100
   text	   data	    bss	    dec	    hex	filename
    914	      0	      0	    914	    392	/tmp/bk.o
./telemetry_probe_bk.c:12:compact_reset	0	static
./telemetry_probe_bk.c:17:compact_observe	8	static
./telemetry_probe_bk.c:48:compact_decode	0	static
bk_integrated.c:4:bk_reset	8	static
bk_integrated.c:8:bk_observe	16	static
bk_integrated.c:21:bk_read_trip	40	static
bk_integrated.c:25:bk_read_climate	20	static
~~~
