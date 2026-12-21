#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$root/firmware/arm_probe"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_hal.c -o $work/n12_test
$work/n12_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_runtime.c -o $work/n12_runtime_test
$work/n12_runtime_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_init.c -o $work/n12_init_test
$work/n12_init_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_registers.c -o $work/n12_reg_test
$work/n12_reg_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_core.c -o $work/n12_core_test
$work/n12_core_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_info.c -o $work/n12_info_test
$work/n12_info_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_display.c -o $work/n12_display_test
$work/n12_display_test
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_lcd_input.c -o "$work/n12_lcd_input_test"
"$work/n12_lcd_input_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_spi.c -o "$work/n12_spi_test"
"$work/n12_spi_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_keys.c -o "$work/n12_stock_keys_test"
"$work/n12_stock_keys_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_adc_keys.c -o "$work/n12_adc_keys_test"
"$work/n12_adc_keys_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_key_mux.c -o "$work/n12_key_mux_test"
"$work/n12_key_mux_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_key_policy.c -o "$work/n12_key_policy_test"
"$work/n12_key_policy_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_qualified_keys.c -o "$work/n12_qualified_keys_test"
"$work/n12_qualified_keys_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_transport.c -o "$work/n12_stock_transport_test"
"$work/n12_stock_transport_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_recovery.c -o "$work/n12_recovery_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_lifecycle.c -o "$work/n12_lifecycle_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_scheduler.c -o "$work/n12_scheduler_test"
"$work/n12_scheduler_test"
printf '#include "n12_scheduler.h"\nvoid step(N12Scheduler *s,N12Lifecycle *l,N12Runtime *r,const N12Bus *b,const N12SchedulerInput *i,N12SchedulerOutput *o){n12_sched_step_locked(s,l,r,b,i,o);}\n' > "$work/n12_scheduler_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_scheduler_arm.c" -o "$work/n12_scheduler_arm.o"
"$work/n12_lifecycle_test"
printf '#include "n12_lifecycle.h"\nint start(N12Lifecycle *s,N12Runtime *r,N12CoreOps *o,const N12IrqOps *i){return n12_life_start_locked(s,r,o,i,100,7,20,1);}\nint finish(N12Lifecycle *s,N12Runtime *r,const N12Bus *b,const N12IrqOps *i){return n12_life_finish_locked(s,r,b,i);}\n' > "$work/n12_lifecycle_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_lifecycle_arm.c" -o "$work/n12_lifecycle_arm.o"
"$work/n12_recovery_test"
printf '#include "n12_recovery.h"\nint pump(N12Recovery *s,N12Runtime *r,const N12Bus *b,uint32_t t){return n12_rec_can_locked(s,r,b,t);}\nint recover(N12Recovery *s,N12Runtime *r,const N12Bus *b){return n12_rec_rearm_locked(s,r,b,1,0);}\n' > "$work/n12_recovery_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_recovery_arm.c" -o "$work/n12_recovery_arm.o"
printf '#include "n12_stock_transport.h"\nint poll(N12StockTransport *s,N12Runtime *r,unsigned n,N12StockRequest *o){return n12_stock_transport_poll_locked(s,r,n,o);}\nint send_batch(N12Runtime *r,const N12Bus *b,const N12StockBatch *m){return n12_stock_batch_enqueue_locked(r,b,2,0,m);}\n' > "$work/n12_stock_transport_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_transport_arm.c" -o "$work/n12_stock_transport_arm.o"
printf '#include "n12_qualified_keys.h"\nvoid sample(N12QualifiedKeys *s,unsigned c,uint16_t v,N12StockBatch *b){n12_qkeys_sample(s,c,v,b);}\nunsigned rx(N12QualifiedKeys *s,uint16_t id,const uint8_t *d,unsigned n,N12StockBatch *b){return n12_qkeys_rx(s,id,d,n,0,0,b);}\nunsigned tick(N12QualifiedKeys *s,const N12LcdFrames *f,const uint8_t *a,N12StockBatch *b,N12LcdOutput *o){return n12_qkeys_event(s,f,a,0,1,1,7,b,o);}\n' > "$work/n12_qualified_keys_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_qualified_keys_arm.c" -o "$work/n12_qualified_keys_arm.o"
printf '#include "n12_key_policy.h"\nN12KeyChanges set(N12KeyPolicy *s,unsigned c,uint8_t v){return n12_key_policy_set(s,c,v);}\nN12KeyChanges loss(N12KeyPolicy *s){return n12_key_policy_loss(s);}\n' > "$work/n12_key_policy_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_key_policy_arm.c" -o "$work/n12_key_policy_arm.o"
printf '#include "n12_key_mux.h"\nN12KeyMessage step(N12KeyMux *s,unsigned c,uint16_t v){return n12_key_mux_sample(s,c,v,1,0);}\nN12KeyMessage timer(N12KeyMux *s,uint16_t t){return n12_key_mux_timer(s,t);}\n' > "$work/n12_key_mux_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_key_mux_arm.c" -o "$work/n12_key_mux_arm.o"
printf '#include "n12_adc_keys.h"\nN12AdcEvent sample(N12AdcKeys *s,unsigned c,uint16_t v){return n12_adc_keys_step(s,c,v);}\n' > "$work/n12_adc_keys_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_adc_keys_arm.c" -o "$work/n12_adc_keys_arm.o"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_lcd_service.c -o "$work/n12_lcd_service_test"
"$work/n12_lcd_service_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_ambient_signed.c -o "$work/n12_ambient_signed_test"
"$work/n12_ambient_signed_test"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_uart.c -o "$work/n12_stock_uart_test"
"$work/n12_stock_uart_test"
printf '#include "n12_stock_uart.h"\nunsigned encode(uint8_t m,uint8_t f,uint8_t t,const uint8_t *d,unsigned n,uint8_t *o,unsigned c){return n12_stock_uart_encode(m,f,t,d,n,o,c);}\n' > "$work/n12_stock_uart_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_uart_arm.c" -o "$work/n12_stock_uart_arm.o"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_can.c -o "$work/n12_stock_can_test"
"$work/n12_stock_can_test"
printf '#include "n12_stock_can.h"\nunsigned transform(N12Stock445 *s,const uint8_t *d,unsigned n){return n12_stock_445(s,d,n);}\nint fields(uint8_t *p,const uint8_t *d,unsigned n){return n12_stock_48b(p,d,n);}\nint other(uint8_t *p,const uint8_t *d,unsigned n){return n12_stock_482(p,d,n)+n12_stock_3f3(p+2,d,n);}\n' > "$work/n12_stock_can_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_can_arm.c" -o "$work/n12_stock_can_arm.o"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_state.c -o "$work/n12_stock_state_test"
"$work/n12_stock_state_test"
printf '#include "n12_stock_state.h"\nunsigned observe(N12StockState *s,uint16_t id,const uint8_t *d,unsigned n){return n12_stock_observe(s,id,d,n);}\n' > "$work/n12_stock_state_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_state_arm.c" -o "$work/n12_stock_state_arm.o"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_stock_service.c -o "$work/n12_stock_service_test"
"$work/n12_stock_service_test"
printf '#include "n12_stock_service.h"\nvoid service(N12StockService *s,unsigned e,N12StockBatch *b){n12_stock_service_event(s,e,b);}\nunsigned rx(N12StockService *s,uint16_t i,const uint8_t *d,unsigned n,N12StockBatch *b){return n12_stock_service_rx(s,i,d,n,b);}\n' > "$work/n12_stock_service_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_service_arm.c" -o "$work/n12_stock_service_arm.o"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined test_n12_adapter_model.c -o "$work/n12_adapter_model_test"
"$work/n12_adapter_model_test"
printf '#include "n12_adapter_model.h"\nunsigned event(N12AdapterModel *s,const N12LcdFrames *f,const uint8_t *a,uint32_t t,N12StockBatch *b,N12LcdOutput *o){return n12_adapter_event(s,f,a,t,1,1,7,b,o);}\n' > "$work/n12_adapter_model_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_adapter_model_arm.c" -o "$work/n12_adapter_model_arm.o"
printf '#include "n12_app.h"\nN12InitResult prepare(N12Runtime *s,N12CoreOps *o){return n12_core_prepare(s,o,100);}\nvoid step(N12Runtime *s,const N12Bus *b){n12_can_step(s,b);n12_uart_step(s,b);n12_timer_step(s,b);}\nunsigned app_step(N12App *a,N12Runtime *s,const N12Bus *b,const N12Critical *c){return n12_app_step(a,s,b,c);}\n' > $work/n12_arm.c
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c $work/n12_arm.c -o $work/n12_arm.o
printf '#include "n12_info.h"\nint info(N12Info *p,uint32_t t,int g){return n12_info_step(p,t,g);}\n' > $work/n12_info_arm.c
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c $work/n12_info_arm.c -o $work/n12_info_arm.o
printf '#include "n12_display.h"\nint display(uint8_t *a,uint8_t *b,uint8_t *s,const uint8_t *t,unsigned n){return n12_display_text(a,b,s,t,n);}\nuint8_t status(uint8_t p,uint8_t b,uint8_t c){return n12_status43e(p,b,c);}\n' > $work/n12_display_arm.c
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c $work/n12_display_arm.c -o $work/n12_display_arm.o
printf '#include "n12_lcd.h"\nint digit(N12LcdFrames *f,N12Digit d,uint8_t v){return n12_display_digit(f->segments,f->indicators,d,v);}\nint hvac(N12LcdFrames *f,const uint8_t *a,unsigned n,uint8_t *p){return n12_lcd_climate_status(f,a,n,p);}\nint climate(N12LcdFrames *f,const uint8_t *a,unsigned n,const uint8_t *b,unsigned m){return n12_lcd_climate(f,a,n,b,m);}\nint temperature(N12LcdFrames *f,uint8_t raw){return n12_temperature_render(f->segments,f->indicators,raw);}\nN12LcdFrames snapshot(N12Lcd *s,const N12LcdFrames *f,uint32_t t,int g){return n12_lcd_snapshot(s,f,t,g);}\nuint16_t schedule(N12LcdSchedule *s,const N12LcdFrames *f,int g,uint8_t *data){return n12_lcd_schedule(s,f,g,data);}\n' > $work/n12_lcd_arm.c
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c $work/n12_lcd_arm.c -o $work/n12_lcd_arm.o
printf '#include "n12_lcd_input.h"\nint compose(N12Lcd *l,N12LcdInput *s,const N12LcdFrames *b,N12LcdFrames *o,uint32_t t,int q,int g,unsigned *m){return n12_lcd_compose(l,s,b,o,t,q,g,m);}\nint observe(N12LcdInput *s,uint16_t id,const uint8_t *d,unsigned n,uint32_t t,uint32_t now){return n12_lcd_input_observe(s,id,d,n,t,now);}\n' > "$work/n12_lcd_input_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_lcd_input_arm.c" -o "$work/n12_lcd_input_arm.o"
printf '#include "n12_spi_trace.h"\nunsigned trace(const N12SpiPacket *p,N12TraceEvent *o){return n12_spi_trace(p,o);}\nint scheduler(N12SpiSchedule *s,const N12LcdFrames *f,const uint8_t *a,int q,N12SpiPacket *p){return n12_spi_schedule(s,f,a,q,p);}\nint packet(const N12LcdFrames *f,unsigned n,int q,N12SpiPacket *p){return n12_spi_packet(f,n,q,p);}\nN12SpiResult transfer(N12SpiState *s,const N12SpiBus *b,const N12SpiPhases *h,const N12SpiPacket *p,unsigned n,int q){return n12_spi_transfer(s,b,h,p,n,q);}\n' > "$work/n12_spi_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_spi_arm.c" -o "$work/n12_spi_arm.o"
printf '#include "n12_stock_keys.h"\nN12KeyRoute route(N12StockKey *p,uint8_t k,uint8_t m,uint8_t g,uint8_t i,uint8_t *c){return n12_stock_key_route(p,k,m,g,i,c);}\nint key470(const uint8_t *d,unsigned n,uint8_t *r){return n12_key470(d,n,r);}\n' > "$work/n12_stock_keys_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_stock_keys_arm.c" -o "$work/n12_stock_keys_arm.o"
printf '#include "n12_lcd_service.h"\nunsigned service(N12LcdService *s,const N12LcdFrames *b,const uint8_t *a,uint32_t t,int q,int g,uint8_t m,int e,int f,N12LcdOutput *o){return n12_lcd_service_event(s,b,a,t,q,g,m,e,f,o);}\nint input(N12LcdService *s,const uint8_t *d,unsigned n,uint32_t t,uint32_t now,int q){return n12_lcd_service_observe(s,d,n,t,now,q);}\n' > "$work/n12_lcd_service_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_lcd_service_arm.c" -o "$work/n12_lcd_service_arm.o"
printf '#include "n12_ambient_signed.h"\nint ambient(uint8_t *s,uint8_t *i,int c,N12AmbientLayout l,int q){return n12_ambient_signed_candidate(s,i,c,l,q);}\n' > "$work/n12_ambient_signed_arm.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I. -c "$work/n12_ambient_signed_arm.c" -o "$work/n12_ambient_signed_arm.o"
size "$work/n12_ambient_signed_arm.o" "$work/n12_lcd_service_arm.o" "$work/n12_stock_keys_arm.o" "$work/n12_spi_arm.o" "$work/n12_lcd_input_arm.o" $work/n12_lcd_arm.o $work/n12_arm.o $work/n12_info_arm.o $work/n12_display_arm.o
cd "$root"
node host/test_native_session.mjs
cd "$root/host"
cc -std=c11 -Wall -Wextra -Werror ../firmware/arm_probe/native_vectors.c -o $work/native_vectors
$work/native_vectors > $work/native_vectors.txt
N12_VECTORS="$work/native_vectors.txt" node --input-type=module <<'JS'
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {encode} from './native_uart.mjs';
import {NativeSession} from './native_session.mjs';
const lines=readFileSync(process.env.N12_VECTORS,'utf8').trim().split('\n');
const s=new NativeSession();
for(const line of lines.slice(0,3))s.feed(Buffer.from(line,'hex'),100);
assert.equal(s.ready,true);
assert.equal(s.read(0x201,100).data[4],0x13);
assert.equal(s.read(0x201,100).data[5],0x88);
assert.equal(s.diagnostics.coalesced,3);
assert.equal(s.gaps,0);
let n=3;
for(let len=0;len<=48;len++)for(let k=0;k<256;k++){
  const p=Uint8Array.from({length:len},(_,i)=>(k+i)&255);
  assert.equal(lines[n++],Buffer.from(encode(k,k*257,p)).toString('hex'));
}
assert.equal(n,lines.length);
console.log('C/JS interoperability: 12544 identical frames and 3 session frames');
JS
cd "$root"
node host/test_display_model.mjs
node host/native_info_model.mjs
node host/native_buttons_model.mjs
node host/native_bc_model.mjs
node host/native_status43e.mjs
node host/native_key_edges.mjs
node host/native_key_pipeline.mjs
node host/native_info_bridge.mjs

node host/test_configurable_keys.mjs

mkdir -p "$work/java"
javac --release 17 -Xlint:all -Werror -d "$work/java" android/core/src/n12/host/*.java android/core/test/n12/host/*.java
java -ea -cp "$work/java" n12.host.KeyControllerTest

node tools/reverse/test_inventory.mjs

node tools/reverse/test_verify_backup.mjs
node tools/reverse/inspect_backup_pair.test.mjs

node tools/reverse/test_iap_boundary.mjs

node tools/reverse/test_upg_metadata.mjs
node tools/reverse/test_compare_upg.mjs
node tools/reverse/test_audit_observer_site.mjs
node tools/reverse/test_audit_n12_layout.mjs
python3 tools/reverse/audit_updater_limits.py --self-test

node tools/reverse/test_iap_version.mjs
node tools/reverse/test_inspect_stock_iap.mjs
node tools/reverse/test_audit_iap_control.mjs
python3 tools/reverse/audit_iap_tx.py
python3 tools/reverse/test_audit_v0112_backup.py
node tools/reverse/test_audit_vehicle_outputs.mjs
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_first_update.c firmware/arm_probe/first_update.c -o "$work/first_update"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_v0113_bridge.c firmware/arm_probe/v0113_bridge.c firmware/arm_probe/first_update.c -o "$work/v0113_bridge"
"$work/v0113_bridge"
"$work/first_update"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_v0113_state.c firmware/arm_probe/v0113_state.c firmware/arm_probe/v0113_bridge.c firmware/arm_probe/first_update.c -o "$work/v0113_state"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_v0113_memclr.c firmware/arm_probe/v0113_memclr.c -o "$work/v0113_memclr"
"$work/v0113_memclr"
"$work/v0113_state"

# Report target ABI object storage without linking or generating a firmware image.
printf '#include "n12_scheduler.h"\nN12Runtime budget_runtime;\nN12Lifecycle budget_lifecycle;\nN12Scheduler budget_scheduler;\nN12SchedulerInput budget_input;\nN12SchedulerOutput budget_output;\n' > "$work/n12_budget.c"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -I"$root/firmware/arm_probe" -c "$work/n12_budget.c" -o "$work/n12_budget.o"
size "$work/n12_budget.o" "$work/n12_scheduler_arm.o"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -fstack-usage -I"$root/firmware/arm_probe" -c "$work/n12_scheduler_arm.c" -o "$work/n12_scheduler_stack.o"
cat "$work/n12_scheduler_stack.su"

node tools/reverse/test_audit_bench.mjs

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_mixed_replay.c -o "$work/n12_mixed_replay"
"$work/n12_mixed_replay" "$work/n12_full.trace"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_gesture.c -o "$work/n12_gesture"
"$work/n12_gesture"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_gesture_shadow.c -o "$work/n12_gesture_shadow"
"$work/n12_gesture_shadow"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_gesture_exclusive.c -o "$work/n12_gesture_exclusive"
"$work/n12_gesture_exclusive"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_info_pulse.c -o "$work/n12_info_pulse"
"$work/n12_info_pulse"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_info_integration.c -o "$work/n12_info_integration"
"$work/n12_info_integration"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_info_deadline.c -o "$work/n12_info_deadline"
"$work/n12_info_deadline"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_scheduler_info.c -o "$work/n12_scheduler_info"
"$work/n12_scheduler_info"

node tools/reverse/test_info_stock_evidence.mjs

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_trip_page.c -o "$work/n12_trip_page"
"$work/n12_trip_page"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_local_page.c -o "$work/n12_local_page"
"$work/n12_local_page"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_numeric_render.c -o "$work/n12_numeric_render"
"$work/n12_numeric_render"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_local_lcd.c -o "$work/n12_local_lcd"
"$work/n12_local_lcd"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_local_clock.c -o "$work/n12_local_clock"
"$work/n12_local_clock"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_scheduler_local.c -o "$work/n12_scheduler_local"
"$work/n12_scheduler_local"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_bk_raw_signals.c -o "$work/bk_raw_signals"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_bk_transport.c -o "$work/bk_transport"
"$work/bk_transport"
"$work/bk_raw_signals"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_bk_body_sources.c -o "$work/bk_body_sources"
"$work/bk_body_sources"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_bk_dispatch.c -o "$work/bk_dispatch"
"$work/bk_dispatch"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_numeric_shared.c -o "$work/n12_numeric_shared"
"$work/n12_numeric_shared"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_gesture_edges.c -o "$work/n12_gesture_edges"
"$work/n12_gesture_edges"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_single_snapshot.c -o "$work/n12_single_snapshot"
"$work/n12_single_snapshot"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_n12_endurance.c -o "$work/n12_endurance"
"$work/n12_endurance"

# Compare the explicit core-only profile with unconfigured full research.
# Same scheduler/lifecycle source, no deployment artifact.
for test in test_n12_qualified_keys test_n12_recovery test_n12_lifecycle test_n12_scheduler test_n12_endurance; do
  cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined -DN12_CORE_ONLY=1 "firmware/arm_probe/$test.c" -o "$work/core_$test"
  "$work/core_$test"
done
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined -DN12_CORE_ONLY=1 firmware/arm_probe/test_n12_mixed_replay.c -o "$work/n12_core_replay"
"$work/n12_core_replay" "$work/n12_core.trace"
cmp "$work/n12_full.trace" "$work/n12_core.trace"
printf 'Core/full identical synthetic trace bytes: '
wc -c < "$work/n12_core.trace"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -DN12_CORE_ONLY=1 -I"$root/firmware/arm_probe" -c "$work/n12_budget.c" -o "$work/n12_core_budget.o"
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding -std=c11 -Os -Wall -Wextra -Werror -DN12_CORE_ONLY=1 -fstack-usage -I"$root/firmware/arm_probe" -c "$work/n12_scheduler_arm.c" -o "$work/n12_core_scheduler_arm.o"
size "$work/n12_budget.o" "$work/n12_scheduler_arm.o" "$work/n12_core_budget.o" "$work/n12_core_scheduler_arm.o"
cat "$work/n12_core_scheduler_arm.su"

cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_v0113_info_change.c -o "$work/v0113_info_change"
"$work/v0113_info_change"
cc -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined firmware/arm_probe/test_bk_pjcan_fields.c -o "$work/bk_pjcan_fields"
"$work/bk_pjcan_fields"
