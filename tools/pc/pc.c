// The other half of pebble.h. What to do comes from the command line, see tools/pc/run.sh:
//   wait:ms  press:up|select|down  hold:up|select|down  release:..  back  tap:x,y  focus  shot:name
#include "pebble.h"
#include <math.h>
struct GBitmap { int w, h, stride, fmt; uint8_t *data; GColor pal[16]; };
struct GContext { int x; };
struct Layer { LayerUpdateProc p; };
struct Window { Layer root; };
struct AppTimer { AppTimerCallback cb; void *ctx; uint32_t at; bool on; };
static uint32_t now = 1000000;
static AppTimer timers[8];
static uint8_t fb[PBL_DISPLAY_WIDTH * PBL_DISPLAY_HEIGHT];
static GBitmap screen = {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT, PBL_DISPLAY_WIDTH, GBitmapFormat8Bit, fb, {{0}}};
static Layer *top; static bool dirty, quit; static int argc_; static char **argv_;
static ClickHandler dn[4], up[4], single; static TouchServiceHandler touch; static void (*focus)(bool);
long pc_bitmaps, pc_bytes, pc_peak;
GBitmap *gbitmap_create_with_resource(uint32_t id) {
  char n[300]; sprintf(n, "%s/%d_%s.raw", getenv("RES"), (int)id, PBL_IF_ROUND_ELSE("gabbro", "emery"));
  FILE *f = fopen(n, "rb"); if (!f) { printf("no %s\n", n); exit(1); }
  uint8_t hd[4]; GBitmap *b = calloc(1, sizeof *b);
  if (fread(hd, 1, 4, f) != 4 || fread(b->pal, 1, 16, f) != 16) exit(1);
  b->w = hd[0] | hd[1] << 8; b->h = hd[2] | hd[3] << 8; b->stride = (b->w + 1) / 2; b->fmt = GBitmapFormat4BitPalette; b->data = malloc(b->stride * b->h);
  if (fread(b->data, 1, b->stride * b->h, f) != (size_t)(b->stride * b->h)) exit(1);
  fclose(f); pc_bitmaps++; pc_bytes += b->stride * b->h; if (pc_bytes > pc_peak) pc_peak = pc_bytes; return b;
}
uint8_t *gbitmap_get_data(const GBitmap *b) { return b->data; }
uint16_t gbitmap_get_bytes_per_row(const GBitmap *b) { return b->stride; }
GRect gbitmap_get_bounds(const GBitmap *b) { return (GRect){{0, 0}, {b->w, b->h}}; }
GBitmapFormat gbitmap_get_format(const GBitmap *b) { return b->fmt; }
GColor *gbitmap_get_palette(const GBitmap *b) { return (GColor *)b->pal; }
void gbitmap_destroy(GBitmap *b) { pc_bitmaps--; pc_bytes -= b->stride * b->h; free(b->data); free(b); }
GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap *b, uint16_t y) {
  int m = 0;
#ifdef PBL_ROUND
  double d = y + .5 - 130; m = (int)(130 - sqrt(130 * 130 - d * d) + .5);
#endif
  return (GBitmapDataRowInfo){b->data + y * b->stride, m, b->w - 1 - m};
}
GBitmap *graphics_capture_frame_buffer(GContext *c) { return &screen; }
bool graphics_release_frame_buffer(GContext *c, GBitmap *b) { return true; }
int32_t sin_lookup(int32_t a) { return lround(sin(a * M_PI / 32768) * 65535); }
int32_t cos_lookup(int32_t a) { return lround(cos(a * M_PI / 32768) * 65535); }
Window *window_create(void) { return calloc(1, sizeof(Window)); }
void window_destroy(Window *w) { free(w); }
void window_set_background_color(Window *w, GColor c) {}
Layer *window_get_root_layer(const Window *w) { return (Layer *)&w->root; }
void window_stack_push(Window *w, bool a) {}
Window *window_stack_pop(bool a) { quit = true; return NULL; }
void window_stack_pop_all(bool a) { quit = true; }
Layer *layer_create(GRect r) { return calloc(1, sizeof(Layer)); }
void layer_destroy(Layer *l) { free(l); }
GRect layer_get_bounds(const Layer *l) { return (GRect){{0, 0}, {PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT}}; }
void layer_set_update_proc(Layer *l, LayerUpdateProc p) { l->p = p; top = l; dirty = true; }
void layer_add_child(Layer *a, Layer *b) {}
void layer_mark_dirty(Layer *l) { dirty = true; }
AppTimer *app_timer_register(uint32_t ms, AppTimerCallback cb, void *ctx) {
  for (int i = 0; i < 8; i++) if (!timers[i].on) { timers[i] = (AppTimer){cb, ctx, now + ms, true}; return &timers[i]; }
  abort();
}
void app_timer_cancel(AppTimer *t) { t->on = false; }
ButtonId click_recognizer_get_button_id(ClickRecognizerRef r) { return (ButtonId)(intptr_t)r; }
void window_set_click_config_provider(Window *w, ClickConfigProvider p) { p(NULL); }
void window_raw_click_subscribe(ButtonId b, ClickHandler d, ClickHandler u, void *ctx) { dn[b] = d; up[b] = u; }
void window_single_click_subscribe(ButtonId b, ClickHandler h) { single = h; }
void touch_service_subscribe(TouchServiceHandler h, void *ctx) { touch = h; }
void touch_service_unsubscribe(void) {}
void app_focus_service_subscribe(void (*h)(bool)) { focus = h; }
void app_focus_service_unsubscribe(void) {}
uint16_t time_ms(time_t *s, uint16_t *ms) { *s = now / 1000; *ms = now % 1000; return *ms; }
static char *pname(uint32_t k) { static char n[300]; sprintf(n, "%s/persist%d", getenv("RES"), (int)k); return n; }
int persist_read_data(uint32_t k, void *b, size_t n) { FILE *f = fopen(pname(k), "rb"); if (!f) return -1; int r = fread(b, 1, n, f); fclose(f); return r; }
int persist_write_data(uint32_t k, const void *b, size_t n) { FILE *f = fopen(pname(k), "wb"); fwrite(b, 1, n, f); fclose(f); return n; }
bool speaker_play_notes(const SpeakerNote *n, uint32_t c, uint8_t v) { return true; }
size_t heap_bytes_free(void) { return 100000 - pc_bytes; }
bool quiet_time_is_active(void) { return false; }
void vibes_enqueue_custom_pattern(VibePattern p) {}
void light_enable_interaction(void) {}
static void draw(void) { if (dirty && top) { dirty = false; GContext c; memset(fb, 0xC0, sizeof fb); top->p(top, &c); } }
static void run(uint32_t ms) {
  uint32_t end = now + ms;
  while (!quit) {
    AppTimer *n = NULL;
    for (int i = 0; i < 8; i++) if (timers[i].on && (!n || (int32_t)(timers[i].at - n->at) < 0)) n = &timers[i];
    if (!n || (int32_t)(n->at - end) > 0) break;
    if ((int32_t)(n->at - now) > 0) now = n->at;
    n->on = false; n->cb(n->ctx); draw(); now += 5;   // drawing takes a little while
  }
  if ((int32_t)(end - now) > 0) now = end;
}
static int btn(const char *s) { return *s == 'u' ? 1 : *s == 's' ? 2 : 3; }
void app_event_loop(void) {
  for (int i = 1; i < argc_ && !quit; i++) {
    char *a = strchr(argv_[i], ':'); a = a ? a + 1 : ""; char *c = argv_[i]; int x, y;
    if (!strncmp(c, "wait", 4)) run(atoi(a));
    else if (!strncmp(c, "press", 5)) { dn[btn(a)]((void *)(intptr_t)btn(a), NULL); run(80); up[btn(a)]((void *)(intptr_t)btn(a), NULL); run(40); }
    else if (!strncmp(c, "hold", 4)) dn[btn(a)]((void *)(intptr_t)btn(a), NULL);
    else if (!strncmp(c, "release", 7)) up[btn(a)]((void *)(intptr_t)btn(a), NULL);
    else if (!strcmp(c, "back")) { single((void *)0, NULL); run(40); }
    else if (!strcmp(c, "focus")) { focus(false); run(40); focus(true); }
    else if (sscanf(c, "tap:%d,%d", &x, &y) == 2) { TouchEvent e = {TouchEvent_Touchdown, x, y}; touch(&e, NULL); run(60); e.type = TouchEvent_Liftoff; touch(&e, NULL); run(40); }
    else if (!strncmp(c, "shot", 4)) {
      dirty = true; draw(); char n[300]; sprintf(n, "%s/%s.ppm", getenv("OUT"), a); FILE *f = fopen(n, "wb"); fprintf(f, "P6 %d %d 255\n", screen.w, screen.h);
      for (int p = 0; p < screen.w * screen.h; p++) { uint8_t v = fb[p], o[3] = {(v >> 4 & 3) * 85, (v >> 2 & 3) * 85, (v & 3) * 85}; fwrite(o, 1, 3, f); }
      fclose(f);
    } else printf("? %s\n", c);
  }
}
#undef main
int game_main(void);
int main(int c, char **v) { argc_ = c; argv_ = v; game_main(); printf("%s, bitmaps left %ld, most bitmap bytes at once %ld\n", quit ? "left the app" : "end of the list", pc_bitmaps, pc_peak); return 0; }
