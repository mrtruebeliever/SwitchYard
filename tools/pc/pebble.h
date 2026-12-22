// Just enough of the Pebble SDK to run the whole game on a computer, with a clock that only
// moves when asked. See pc.c. For quick looks and for the sanitizers; the emulator decides.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PBL_ROUND
#define PBL_DISPLAY_WIDTH 260
#define PBL_DISPLAY_HEIGHT 260
#define PBL_IF_ROUND_ELSE(a, b) (a)
#else
#define PBL_DISPLAY_WIDTH 200
#define PBL_DISPLAY_HEIGHT 228
#define PBL_IF_ROUND_ELSE(a, b) (b)
#endif
#define ARRAY_LENGTH(a) (sizeof(a) / sizeof((a)[0]))
typedef struct { int16_t x, y; } GPoint;
typedef struct { int16_t w, h; } GSize;
typedef struct { GPoint origin; GSize size; } GRect;
#define GPoint(x, y) ((GPoint){(x), (y)})
typedef union { uint8_t argb; } GColor;
#define GColorBlack ((GColor){.argb = 0xC0})
typedef struct GBitmap GBitmap;
typedef struct { uint8_t *data; int16_t min_x, max_x; } GBitmapDataRowInfo;
typedef enum { GBitmapFormat8Bit, GBitmapFormat1BitPalette, GBitmapFormat2BitPalette, GBitmapFormat4BitPalette } GBitmapFormat;
GBitmap *gbitmap_create_with_resource(uint32_t id);
uint8_t *gbitmap_get_data(const GBitmap *b);
uint16_t gbitmap_get_bytes_per_row(const GBitmap *b);
GRect gbitmap_get_bounds(const GBitmap *b);
GBitmapFormat gbitmap_get_format(const GBitmap *b);
GColor *gbitmap_get_palette(const GBitmap *b);
void gbitmap_destroy(GBitmap *b);
GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap *b, uint16_t y);
typedef struct GContext GContext;
GBitmap *graphics_capture_frame_buffer(GContext *ctx);
bool graphics_release_frame_buffer(GContext *ctx, GBitmap *b);
#define TRIG_MAX_RATIO 0xffff
#define TRIG_MAX_ANGLE 0x10000
int32_t sin_lookup(int32_t a);
int32_t cos_lookup(int32_t a);
typedef struct Window Window;
typedef struct Layer Layer;
typedef struct AppTimer AppTimer;
typedef void (*AppTimerCallback)(void *);
typedef void (*LayerUpdateProc)(Layer *, GContext *);
Window *window_create(void);
void window_destroy(Window *w);
void window_set_background_color(Window *w, GColor c);
Layer *window_get_root_layer(const Window *w);
void window_stack_push(Window *w, bool a);
Window *window_stack_pop(bool a);
void window_stack_pop_all(bool a);
Layer *layer_create(GRect r);
void layer_destroy(Layer *l);
GRect layer_get_bounds(const Layer *l);
void layer_set_update_proc(Layer *l, LayerUpdateProc p);
void layer_add_child(Layer *a, Layer *b);
void layer_mark_dirty(Layer *l);
AppTimer *app_timer_register(uint32_t ms, AppTimerCallback cb, void *ctx);
void app_timer_cancel(AppTimer *t);
void app_event_loop(void);
typedef enum { BUTTON_ID_BACK, BUTTON_ID_UP, BUTTON_ID_SELECT, BUTTON_ID_DOWN, NUM_BUTTONS } ButtonId;
typedef void *ClickRecognizerRef;
typedef void (*ClickHandler)(ClickRecognizerRef, void *);
typedef void (*ClickConfigProvider)(void *);
ButtonId click_recognizer_get_button_id(ClickRecognizerRef r);
void window_set_click_config_provider(Window *w, ClickConfigProvider p);
void window_raw_click_subscribe(ButtonId b, ClickHandler down, ClickHandler up, void *ctx);
void window_single_click_subscribe(ButtonId b, ClickHandler h);
typedef enum { TouchEvent_Touchdown, TouchEvent_Liftoff, TouchEvent_PositionUpdate } TouchEventType;
typedef struct { TouchEventType type; int16_t x, y; } TouchEvent;
typedef void (*TouchServiceHandler)(const TouchEvent *, void *);
void touch_service_subscribe(TouchServiceHandler h, void *ctx);
void touch_service_unsubscribe(void);
void app_focus_service_subscribe(void (*h)(bool));
void app_focus_service_unsubscribe(void);
uint16_t time_ms(time_t *s, uint16_t *ms);
int persist_read_data(uint32_t k, void *b, size_t n);
int persist_write_data(uint32_t k, const void *b, size_t n);
size_t heap_bytes_free(void);
bool quiet_time_is_active(void);
typedef struct { const uint32_t *durations; uint32_t num_segments; } VibePattern;
void vibes_enqueue_custom_pattern(VibePattern p);
void light_enable_interaction(void);
typedef struct { uint8_t midi_note, waveform; uint16_t duration_ms; uint8_t velocity, reserved; } SpeakerNote;
enum { SpeakerWaveformSine, SpeakerWaveformSquare, SpeakerWaveformTriangle, SpeakerWaveformSawtooth };
bool speaker_play_notes(const SpeakerNote *n, uint32_t c, uint8_t v);
enum { APP_LOG_LEVEL_INFO };
#define APP_LOG(l, ...) (printf(__VA_ARGS__), printf("\n"))
#include "res_ids.h"
