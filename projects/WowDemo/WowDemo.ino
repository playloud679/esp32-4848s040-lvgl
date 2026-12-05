// WowDemo — vetrina LVGL per ESP32-4848S040
// Documentazione: docs/modules/projects.md
// Intro animata, poi 4 pagine da sfogliare col dito:
//   1. Gauge animato + dati reali del chip (temperatura, RAM, PSRAM)
//   2. Grafico live a scorrimento
//   3. Ruota colori: il colore scelto diventa l'accento di tutta la UI
//      (pressione lunga sulla ruota = cambia modo tinta/saturazione/luminosità)
//   4. Orologio analogico con lancetta dei secondi fluida
#include "board.h"
#include <math.h>

#define BG_COLOR   0x0B0E14
#define CARD_COLOR 0x1A1F2B

static lv_color_t accent;

// ---- riferimenti per aggiornare l'accento ----
static lv_obj_t *gauge, *gauge_lbl;
static lv_obj_t *mini_arc[3], *mini_lbl[3];
static lv_obj_t *chart;
static lv_chart_series_t *ser1, *ser2;
static lv_obj_t *meter;
static lv_meter_indicator_t *needle_h, *needle_m, *needle_s;
static lv_obj_t *dots[4];
static lv_obj_t *glow, *glow_lbl;
static int gauge_val = 0;

static void no_swipe(lv_obj_t *o) {
  // impedisce che trascinare il widget faccia scorrere la pagina
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLL_CHAIN);
}

static lv_obj_t *make_label(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *t) {
  lv_obj_t *l = lv_label_create(p);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, c, 0);
  lv_label_set_text(l, t);
  return l;
}

// =================================================================
// Accento globale
// =================================================================
static void update_gauge_color() {
  // da accento (0%) a rosso (100%)
  lv_color_t c = lv_color_mix(lv_palette_main(LV_PALETTE_RED), accent, gauge_val * 255 / 100);
  lv_obj_set_style_arc_color(gauge, c, LV_PART_INDICATOR);
}

static void apply_accent(lv_color_t c) {
  accent = c;
  update_gauge_color();
  for (int i = 0; i < 3; i++) lv_obj_set_style_arc_color(mini_arc[i], c, LV_PART_INDICATOR);
  lv_chart_set_series_color(chart, ser1, c);
  lv_chart_refresh(chart);
  needle_s->type_data.needle_line.color = c;
  lv_obj_invalidate(meter);
  for (int i = 0; i < 4; i++)
    if (lv_obj_has_state(dots[i], LV_STATE_CHECKED)) lv_obj_set_style_bg_color(dots[i], c, 0);
}

// =================================================================
// Pagina 1 — gauge
// =================================================================
static void gauge_anim_cb(void *, int32_t v) {
  gauge_val = v;
  lv_arc_set_value(gauge, v);
  lv_label_set_text_fmt(gauge_lbl, "%d", (int)v);
  update_gauge_color();
}

static void stats_timer_cb(lv_timer_t *) {
  int temp = (int)temperatureRead();
  size_t hf = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  size_t ht = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
  size_t pf = ESP.getFreePsram(), pt = ESP.getPsramSize();
  int heap_used = ht ? 100 - (int)(hf * 100 / ht) : 0;
  int psram_used = pt ? 100 - (int)(pf * 100 / pt) : 0;

  lv_arc_set_value(mini_arc[0], temp);
  lv_label_set_text_fmt(mini_lbl[0], "%d°C", temp);
  lv_arc_set_value(mini_arc[1], heap_used);
  lv_label_set_text_fmt(mini_lbl[1], "%d%%", heap_used);
  lv_arc_set_value(mini_arc[2], psram_used);
  lv_label_set_text_fmt(mini_lbl[2], "%d%%", psram_used);
}

static void build_gauge_page(lv_obj_t *t) {
  gauge = lv_arc_create(t);
  lv_obj_set_size(gauge, 300, 300);
  lv_obj_align(gauge, LV_ALIGN_TOP_MID, 0, 28);
  lv_arc_set_rotation(gauge, 135);
  lv_arc_set_bg_angles(gauge, 0, 270);
  lv_arc_set_range(gauge, 0, 100);
  lv_obj_remove_style(gauge, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(gauge, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(gauge, 26, LV_PART_MAIN);
  lv_obj_set_style_arc_width(gauge, 26, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(gauge, lv_color_hex(0x232937), LV_PART_MAIN);

  gauge_lbl = make_label(t, &lv_font_montserrat_48, lv_color_white(), "0");
  lv_obj_align_to(gauge_lbl, gauge, LV_ALIGN_CENTER, 0, -10);
  lv_obj_t *unit = make_label(t, &lv_font_montserrat_16, lv_color_hex(0x8A93A6), "POWER %");
  lv_obj_align_to(unit, gauge, LV_ALIGN_CENTER, 0, 36);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, gauge);
  lv_anim_set_exec_cb(&a, gauge_anim_cb);
  lv_anim_set_values(&a, 0, 100);
  lv_anim_set_time(&a, 2600);
  lv_anim_set_playback_time(&a, 2600);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);

  // tre mini indicatori con dati veri del chip
  const char *names[3] = {"TEMP", "RAM", "PSRAM"};
  const int maxv[3] = {80, 100, 100};
  for (int i = 0; i < 3; i++) {
    lv_obj_t *card = lv_obj_create(t);
    lv_obj_set_size(card, 132, 120);
    lv_obj_align(card, LV_ALIGN_BOTTOM_LEFT, 18 + i * 150, -34);
    lv_obj_set_style_bg_color(card, lv_color_hex(CARD_COLOR), 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    mini_arc[i] = lv_arc_create(card);
    lv_obj_set_size(mini_arc[i], 78, 78);
    lv_obj_align(mini_arc[i], LV_ALIGN_TOP_MID, 0, 8);
    lv_arc_set_rotation(mini_arc[i], 135);
    lv_arc_set_bg_angles(mini_arc[i], 0, 270);
    lv_arc_set_range(mini_arc[i], 0, maxv[i]);
    lv_obj_remove_style(mini_arc[i], NULL, LV_PART_KNOB);
    lv_obj_clear_flag(mini_arc[i], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(mini_arc[i], 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(mini_arc[i], 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(mini_arc[i], lv_color_hex(0x2C3343), LV_PART_MAIN);

    mini_lbl[i] = make_label(card, &lv_font_montserrat_16, lv_color_white(), "--");
    lv_obj_align_to(mini_lbl[i], mini_arc[i], LV_ALIGN_CENTER, 0, 0);
    lv_obj_t *n = make_label(card, &lv_font_montserrat_12, lv_color_hex(0x8A93A6), names[i]);
    lv_obj_align(n, LV_ALIGN_BOTTOM_MID, 0, -8);
  }
  lv_timer_create(stats_timer_cb, 1000, NULL);
}

// =================================================================
// Pagina 2 — grafico live
// =================================================================
static void chart_timer_cb(lv_timer_t *) {
  static float ph = 0;
  ph += 0.09f;
  int v1 = 50 + (int)(32 * sinf(ph) + 6 * sinf(ph * 3.7f)) + (int)random(-3, 4);
  int v2 = 50 + (int)(22 * sinf(ph * 0.55f + 1.0f) * cosf(ph * 1.3f));
  lv_chart_set_next_value(chart, ser1, v1);
  lv_chart_set_next_value(chart, ser2, v2);
}

static void build_chart_page(lv_obj_t *t) {
  lv_obj_t *title = make_label(t, &lv_font_montserrat_28, lv_color_white(), "Segnali live");
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 24, 28);
  lv_obj_t *sub = make_label(t, &lv_font_montserrat_14, lv_color_hex(0x8A93A6),
                             "120 campioni - aggiornamento 30 ms");
  lv_obj_align(sub, LV_ALIGN_TOP_LEFT, 24, 66);

  chart = lv_chart_create(t);
  lv_obj_set_size(chart, 440, 320);
  lv_obj_align(chart, LV_ALIGN_BOTTOM_MID, 0, -40);
  lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
  lv_chart_set_point_count(chart, 120);
  lv_chart_set_update_mode(chart, LV_CHART_UPDATE_MODE_SHIFT);
  lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
  lv_chart_set_div_line_count(chart, 5, 7);
  lv_obj_set_style_bg_color(chart, lv_color_hex(0x161B26), 0);
  lv_obj_set_style_bg_grad_color(chart, lv_color_hex(0x0B0E14), 0);
  lv_obj_set_style_bg_grad_dir(chart, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_border_width(chart, 0, 0);
  lv_obj_set_style_radius(chart, 18, 0);
  lv_obj_set_style_line_color(chart, lv_color_hex(0x232937), LV_PART_MAIN);
  lv_obj_set_style_line_width(chart, 4, LV_PART_ITEMS);
  lv_obj_set_style_size(chart, 0, LV_PART_INDICATOR);  // niente pallini sui punti

  ser1 = lv_chart_add_series(chart, accent, LV_CHART_AXIS_PRIMARY_Y);
  ser2 = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_PINK), LV_CHART_AXIS_PRIMARY_Y);
  for (int i = 0; i < 120; i++) chart_timer_cb(NULL);
  lv_timer_create(chart_timer_cb, 30, NULL);
}

// =================================================================
// Pagina 3 — ruota colori
// =================================================================
static void wheel_cb(lv_event_t *e) {
  lv_obj_t *cw = lv_event_get_target(e);
  lv_color_t c = lv_colorwheel_get_rgb(cw);
  lv_obj_set_style_bg_color(glow, c, 0);
  lv_obj_set_style_shadow_color(glow, c, 0);
  uint32_t rgb = lv_color_to32(c) & 0xFFFFFF;
  lv_label_set_text_fmt(glow_lbl, "#%06X", (unsigned)rgb);
  apply_accent(c);
}

static void build_color_page(lv_obj_t *t) {
  lv_obj_t *title = make_label(t, &lv_font_montserrat_20, lv_color_white(), "Scegli l'accento");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 22);

  lv_obj_t *cw = lv_colorwheel_create(t, true);
  lv_obj_set_size(cw, 340, 340);
  lv_obj_align(cw, LV_ALIGN_CENTER, 0, 10);
  lv_obj_set_style_arc_width(cw, 34, 0);
  lv_colorwheel_set_rgb(cw, accent);
  no_swipe(cw);
  lv_obj_add_event_cb(cw, wheel_cb, LV_EVENT_VALUE_CHANGED, NULL);

  glow = lv_obj_create(t);
  lv_obj_set_size(glow, 150, 150);
  lv_obj_align_to(glow, cw, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_style_radius(glow, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(glow, 0, 0);
  lv_obj_set_style_bg_color(glow, accent, 0);
  lv_obj_set_style_shadow_color(glow, accent, 0);
  lv_obj_set_style_shadow_width(glow, 50, 0);
  lv_obj_set_style_shadow_spread(glow, 6, 0);
  lv_obj_clear_flag(glow, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

  glow_lbl = make_label(glow, &lv_font_montserrat_20, lv_color_white(), "");
  lv_obj_center(glow_lbl);
  uint32_t rgb = lv_color_to32(accent) & 0xFFFFFF;
  lv_label_set_text_fmt(glow_lbl, "#%06X", (unsigned)rgb);

  lv_obj_t *hint = make_label(t, &lv_font_montserrat_14, lv_color_hex(0x8A93A6),
                              "tieni premuto: tinta / saturazione / luminosita'");
  lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -36);
}

// =================================================================
// Pagina 4 — orologio
// =================================================================
static int clk_base_s;     // secondi del giorno al momento della compilazione
static lv_obj_t *clk_lbl;

static void clock_timer_cb(lv_timer_t *) {
  uint32_t ms = millis();
  uint32_t total = clk_base_s + ms / 1000;
  int h = (total / 3600) % 24, m = (total / 60) % 60, s = total % 60;
  // la scala va da 0 a 3600 = un giro completo
  lv_meter_set_indicator_value(meter, needle_s, (s * 1000 + ms % 1000) * 6 / 100);
  lv_meter_set_indicator_value(meter, needle_m, m * 60 + s);
  lv_meter_set_indicator_value(meter, needle_h, ((h % 12) * 3600 + m * 60 + s) / 12);
  static int last_s = -1;
  if (s != last_s) {
    last_s = s;
    lv_label_set_text_fmt(clk_lbl, "%02d:%02d:%02d", h, m, s);
  }
}

static void build_clock_page(lv_obj_t *t) {
  clk_base_s = ((__TIME__[0] - '0') * 10 + (__TIME__[1] - '0')) * 3600 +
               ((__TIME__[3] - '0') * 10 + (__TIME__[4] - '0')) * 60 +
               ((__TIME__[6] - '0') * 10 + (__TIME__[7] - '0'));

  meter = lv_meter_create(t);
  lv_obj_set_size(meter, 380, 380);
  lv_obj_align(meter, LV_ALIGN_TOP_MID, 0, 16);
  lv_obj_set_style_bg_color(meter, lv_color_hex(0x121722), 0);
  lv_obj_set_style_border_color(meter, lv_color_hex(0x2C3343), 0);
  lv_obj_set_style_border_width(meter, 4, 0);
  lv_obj_set_style_text_color(meter, lv_color_white(), 0);
  lv_obj_set_style_text_font(meter, &lv_font_montserrat_20, 0);

  lv_meter_scale_t *sc = lv_meter_add_scale(meter);
  lv_meter_set_scale_ticks(meter, sc, 61, 2, 10, lv_color_hex(0x4A5366));
  lv_meter_set_scale_range(meter, sc, 0, 3600, 360, 270);

  lv_meter_scale_t *sh = lv_meter_add_scale(meter);
  lv_meter_set_scale_ticks(meter, sh, 12, 0, 0, lv_color_hex(0x4A5366));
  lv_meter_set_scale_major_ticks(meter, sh, 1, 4, 22, lv_color_white(), 14);
  lv_meter_set_scale_range(meter, sh, 1, 12, 330, 300);

  needle_h = lv_meter_add_needle_line(meter, sc, 9, lv_color_white(), -80);
  needle_m = lv_meter_add_needle_line(meter, sc, 6, lv_color_hex(0xC8CEDA), -40);
  needle_s = lv_meter_add_needle_line(meter, sc, 3, accent, -20);

  clk_lbl = make_label(t, &lv_font_montserrat_28, lv_color_white(), "--:--:--");
  lv_obj_align(clk_lbl, LV_ALIGN_BOTTOM_MID, 0, -40);

  lv_timer_create(clock_timer_cb, 40, NULL);
}

// =================================================================
// Struttura: tileview + indicatore pagine + intro
// =================================================================
static void tile_changed_cb(lv_event_t *e) {
  lv_obj_t *tv = lv_event_get_target(e);
  uint32_t idx = lv_obj_get_index(lv_tileview_get_tile_act(tv));
  for (int i = 0; i < 4; i++) {
    bool on = (i == (int)idx);
    if (on) lv_obj_add_state(dots[i], LV_STATE_CHECKED);
    else lv_obj_clear_state(dots[i], LV_STATE_CHECKED);
    lv_obj_set_width(dots[i], on ? 28 : 10);
    lv_obj_set_style_bg_color(dots[i], on ? accent : lv_color_hex(0x3A4254), 0);
  }
}

static lv_obj_t *build_main_screen() {
  lv_obj_t *scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr, lv_color_hex(BG_COLOR), 0);

  lv_obj_t *tv = lv_tileview_create(scr);
  lv_obj_set_style_bg_color(tv, lv_color_hex(BG_COLOR), 0);
  lv_obj_set_scrollbar_mode(tv, LV_SCROLLBAR_MODE_OFF);
  lv_obj_t *t1 = lv_tileview_add_tile(tv, 0, 0, LV_DIR_RIGHT);
  lv_obj_t *t2 = lv_tileview_add_tile(tv, 1, 0, LV_DIR_HOR);
  lv_obj_t *t3 = lv_tileview_add_tile(tv, 2, 0, LV_DIR_HOR);
  lv_obj_t *t4 = lv_tileview_add_tile(tv, 3, 0, LV_DIR_LEFT);

  build_gauge_page(t1);
  build_chart_page(t2);
  build_color_page(t3);
  build_clock_page(t4);

  lv_obj_t *bar = lv_obj_create(scr);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 120, 12);
  lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -10);
  lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(bar, 8, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);
  for (int i = 0; i < 4; i++) {
    dots[i] = lv_obj_create(bar);
    lv_obj_remove_style_all(dots[i]);
    lv_obj_set_size(dots[i], 10, 10);
    lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
  }
  lv_obj_add_event_cb(tv, tile_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);
  lv_event_send(tv, LV_EVENT_VALUE_CHANGED, NULL);
  return scr;
}

static void anim_y_cb(void *o, int32_t v) { lv_obj_set_style_translate_y((lv_obj_t *)o, v, 0); }
static void anim_opa_cb(void *o, int32_t v) { lv_obj_set_style_opa((lv_obj_t *)o, v, 0); }

static void fly_in(lv_obj_t *o, uint32_t delay) {
  lv_obj_set_style_opa(o, LV_OPA_TRANSP, 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_delay(&a, delay);
  lv_anim_set_time(&a, 700);
  lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
  lv_anim_set_exec_cb(&a, anim_y_cb);
  lv_anim_set_values(&a, 60, 0);
  lv_anim_start(&a);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&a, anim_opa_cb);
  lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
  lv_anim_start(&a);
}

static void show_intro(lv_obj_t *next) {
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_black(), 0);

  lv_obj_t *ring = lv_spinner_create(scr, 1200, 70);
  lv_obj_set_size(ring, 200, 200);
  lv_obj_align(ring, LV_ALIGN_CENTER, 0, -30);
  lv_obj_set_style_arc_width(ring, 6, LV_PART_MAIN);
  lv_obj_set_style_arc_width(ring, 6, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(ring, lv_color_hex(0x1A1F2B), LV_PART_MAIN);
  lv_obj_set_style_arc_color(ring, accent, LV_PART_INDICATOR);

  lv_obj_t *t1 = make_label(scr, &lv_font_montserrat_48, lv_color_white(), "S3");
  lv_obj_align_to(t1, ring, LV_ALIGN_CENTER, 0, 0);
  lv_obj_t *t2 = make_label(scr, &lv_font_montserrat_28, lv_color_white(), "ESP32-4848S040");
  lv_obj_align(t2, LV_ALIGN_CENTER, 0, 110);
  lv_obj_t *t3 = make_label(scr, &lv_font_montserrat_16, lv_color_hex(0x8A93A6),
                            "480 x 480  -  LVGL 8.3");
  lv_obj_align(t3, LV_ALIGN_CENTER, 0, 150);

  fly_in(ring, 0);
  fly_in(t1, 150);
  fly_in(t2, 350);
  fly_in(t3, 550);

  lv_scr_load_anim(next, LV_SCR_LOAD_ANIM_FADE_ON, 600, 2600, true);
}

void setup() {
  Serial.begin(115200);
  if (!board_init()) return;
  accent = lv_palette_main(LV_PALETTE_CYAN);
  lv_theme_default_init(lv_disp_get_default(), accent, lv_palette_main(LV_PALETTE_PINK),
                        true, &lv_font_montserrat_14);
  lv_obj_t *main_scr = build_main_screen();
  show_intro(main_scr);
}

void loop() {
  board_loop();
}
