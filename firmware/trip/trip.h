#ifndef MAZDA_TRIP_H
#define MAZDA_TRIP_H
#include <stdint.h>
#include <stdbool.h>
enum { MTF_PERIOD=212, MTF_LONG_GROUPS=(2000+MTF_PERIOD-1)/MTF_PERIOD };
typedef enum { MODE_LONG, MODE_SHORT, NEXT, NEXT_LONG, PREV_SHORT, PREV_LONG } key;
typedef struct {
 uint8_t remaining;
 bool active, release, clock;
 uint32_t last;
} trip_state;
enum { MTF_HOLD_MS=700, MTF_MODE_HOLD_MS=1500 };
typedef struct {
 trip_state trip;
 uint32_t since;
 uint8_t held;
 bool fired;
} mtf_app;
typedef bool (*mtf_tx)(void *,uint16_t,const uint8_t *,uint8_t);
typedef struct {
 mtf_app app;
 uint32_t due, group_since;
 uint8_t index, count;
 uint16_t ids[3];
 uint8_t data[3][8];
 bool started;
 uint8_t dis_phase;
 bool dis_attempted;
 uint8_t info_stage;
 uint32_t dis_since;
} mtf_service;
void mtf_key(trip_state *,key,uint32_t);
void mtf_timeout(trip_state *,uint32_t);
void mtf_label(const trip_state *,char [13]);
void mtf_payload(const trip_state *,uint8_t [8]);
void mtf_sent(trip_state *);
void mtf_input(mtf_app *,uint8_t,uint8_t,uint32_t);
void mtf_app_tick(mtf_app *,uint32_t);
void mtf_lcd(const mtf_app *,uint8_t [8],uint8_t [8]);
bool mtf_service_input(mtf_service *,uint8_t,uint8_t,uint32_t);
void mtf_service_step(mtf_service *,uint32_t,mtf_tx,void *);
#endif
