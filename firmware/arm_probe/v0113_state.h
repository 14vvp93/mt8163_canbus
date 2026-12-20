#ifndef N12_V0113_STATE_H
#define N12_V0113_STATE_H
#include "v0113_bridge.h"
#include "bk_uart_candidate.h"

/* Candidate TIM4 update count: single IRQ writer, aligned 32-bit read.
 * Linker/startup must allocate and initialize all sidecar BSS before hooks.
 * Only the foreground owns the rest of this module. No direct MMIO. */
extern volatile uint32_t n12_v0113_ticks;
void n12_v0113_timer_bridge(void);
void n12_v0113_start(void); /* only after qualified clock/session startup */
void n12_v0113_stop(void);  /* owner must call on clock/link loss */
int n12_v0113_service(void); /* run even if no CAN packets arrive */

typedef int (*N12V0113Enqueue)(void *user,const uint8_t *data,size_t n);
/* Prepare one BK v1 candidate packet and commit only on enqueue success.
 * Negotiation/command/queue ownership remain integration inputs. Enqueue
 * must be synchronous, copy the packet, and never block or re-enter. */
int n12_v0113_report(const uint32_t limits[9],unsigned used,int negotiated,
                     uint8_t cmd,N12V0113Enqueue enqueue,void *user);
/* Snapshot of the stock UART TX descriptor, copied by its foreground owner.
 * No live pointer dereference. The same owner must enqueue synchronously
 * before any other TX producer can change the snapshot. */
typedef struct {
 uint32_t backing;
 uint16_t read,write,capacity;
} N12V0113TxView;
/* Explicit start remains required after startup or link/clock loss.
 * Invalid descriptor/qualification fails closed, never starts a session. */
int n12_v0113_foreground(int qualified,const N12V0113TxView *view,
                        const uint32_t limits[9],int negotiated,uint8_t cmd,
                        N12V0113Enqueue enqueue,void *user);
#endif
