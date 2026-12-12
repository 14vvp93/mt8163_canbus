# Startup activation fault audit and bench record

Baseline bf8dcc2, offline #107 (49009175019) passed. Reviewed startup handshake, candidate readbacks, lifecycle fault/reset and IRQ ordering. Gap: source-enable writes could fail silently after configuration readback and still unmask IRQs. Add stable source-enable readback before unmask, distinct N12_INIT_ACTIVATE error, best-effort disabling only owned sources on mismatch, leaving IRQs masked. No guarantee disable writes succeed. Lifecycle remains FAULT/unprepared and refuses restart/stop until external reset confirmation; not an automatic reset or electrical isolation proof. Existing init enter/exit timeout tests retained. New mocks reject each of four enable writes and exercise lifecycle fault/reset boundary. No physical writes or deployment.

## Future bench evidence record (blank; no measurements performed)

Record each observation with UTC timestamp, operator, PCB revision/photo hash, exact MCU ID and source, instrument model/settings, raw capture filename/SHA256, measured value/unit, uncertainty, expected range and source, verdict PASS/FAIL/NOT_TESTED. Do not fill unknown values with nominal numbers.

Required entries: power/reference voltage and pin continuity; independent transmitter isolation; full repeated readback and recovery status; oscillator/HCLK/APB and measured tick; CAN bitrate and passive RX loss; UART electrical levels, direction, baud and framing; SPI/ADC routing and timing; IRQ mapping and maximum masked interval; stack high-water. Separate actual measurements from candidate defaults. Any unknown or failed prerequisite blocks deployment. No authorization for connecting, programming, or transmitting implied by this template.

New CI pending. Next: offline fault-injection coverage of stuck source enables and diagnostic evidence schema; exact MCU, loader, restoration and timing remain open.
