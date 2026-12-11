# Offline status observer extension

Separate prototype preserves all eight bytes of standard data frame 0x433, DLC 8, alongside 201/420/265. State grows from 27 to 36 bytes. Existing prototype unchanged. No lighting masks asserted, no cabin decoding, no UART or CAN transmission, no firmware patch. RAM placement unverified.

Host test result:
~~~text
checks=262275 accepted=4 state_bytes=36
~~~
