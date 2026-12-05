// board.h — ESP32-4848S040 (Guition 4" 480x480, ST7701S RGB + GT911)
// Inizializza display, touch e LVGL. Nel tuo .ino chiama board_init() in setup()
// e board_loop() in loop(), poi crea la tua UI con le API LVGL 8.3.
// Documentazione: docs/modules/board.md
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include <TAMC_GT911.h>

// ---- Pin utili ----
#define PIN_BACKLIGHT 38
#define PIN_RELAY1 1    // relè/I2S condivisi: vedi nota resistenze R21-R27
#define PIN_RELAY2 2
#define PIN_RELAY3 40
#define PIN_I2C_SDA 19  // bus I2C del touch (GT911 @0x5D/0x14)
#define PIN_I2C_SCL 45

#define SCREEN_W 480
#define SCREEN_H 480
#define LV_BUF_LINES 100

static Arduino_ESP32RGBPanel *bus = new Arduino_ESP32RGBPanel(
  39 /*CS*/, 48 /*SCK*/, 47 /*SDA*/,
  18 /*DE*/, 17 /*VSYNC*/, 16 /*HSYNC*/, 21 /*PCLK*/,
  11, 12, 13, 14, 0,       /* R0-R4 */
  8, 20, 3, 46, 9, 10,     /* G0-G5 */
  4, 5, 6, 7, 15           /* B0-B4 */
);
static Arduino_ST7701_RGBPanel *gfx = new Arduino_ST7701_RGBPanel(
  bus, GFX_NOT_DEFINED, 0, true /*IPS*/, SCREEN_W, SCREEN_H,
  st7701_type1_init_operations, sizeof(st7701_type1_init_operations), true /*BGR*/,
  10, 8, 50, 10, 8, 20);

static TAMC_GT911 ts(PIN_I2C_SDA, PIN_I2C_SCL, -1, -1, SCREEN_W, SCREEN_H);

static lv_disp_draw_buf_t _draw_buf;
static lv_disp_drv_t _disp_drv;
static lv_indev_drv_t _indev_drv;

static void _flush_cb(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  gfx->draw16bitRGBBitmap(a->x1, a->y1, (uint16_t *)&c->full,
                          a->x2 - a->x1 + 1, a->y2 - a->y1 + 1);
  lv_disp_flush_ready(d);
}

static void _touch_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
  ts.read();
  if (ts.isTouched) {
    // il pannello è montato ruotato di 180°: inverto gli assi
    data->point.x = map(ts.points[0].x, SCREEN_W, 0, 0, SCREEN_W - 1);
    data->point.y = map(ts.points[0].y, SCREEN_H, 0, 0, SCREEN_H - 1);
    data->state = LV_INDEV_STATE_PR;
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

inline void board_set_backlight(bool on) { digitalWrite(PIN_BACKLIGHT, on); }

// Invariante di sicurezza: i relè restano diseccitati finché il progetto non
// li comanda esplicitamente. Va fatto per primo, prima di qualsiasi init lenta.
inline void board_relays_off() {
  const uint8_t relays[] = {PIN_RELAY1, PIN_RELAY2, PIN_RELAY3};
  for (uint8_t p : relays) { digitalWrite(p, LOW); pinMode(p, OUTPUT); }
}

inline bool board_init() {
  board_relays_off();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  ts.begin();
  ts.setRotation(ROTATION_NORMAL);

  gfx->begin(16000000);
  gfx->fillScreen(BLACK);
  pinMode(PIN_BACKLIGHT, OUTPUT);
  board_set_backlight(true);

  lv_init();
  lv_color_t *buf = (lv_color_t *)heap_caps_malloc(
      sizeof(lv_color_t) * SCREEN_W * LV_BUF_LINES, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf) {
    // errore visibile anche senza seriale, invece di uno schermo nero
    Serial.println("board: LVGL buffer alloc failed");
    gfx->setTextColor(RED);
    gfx->setTextSize(2);
    gfx->setCursor(20, SCREEN_H / 2);
    gfx->println("board_init: memoria esaurita");
    return false;
  }
  lv_disp_draw_buf_init(&_draw_buf, buf, NULL, SCREEN_W * LV_BUF_LINES);

  lv_disp_drv_init(&_disp_drv);
  _disp_drv.hor_res = SCREEN_W;
  _disp_drv.ver_res = SCREEN_H;
  _disp_drv.flush_cb = _flush_cb;
  _disp_drv.draw_buf = &_draw_buf;
  lv_disp_drv_register(&_disp_drv);

  lv_indev_drv_init(&_indev_drv);
  _indev_drv.type = LV_INDEV_TYPE_POINTER;
  _indev_drv.read_cb = _touch_cb;
  lv_indev_drv_register(&_indev_drv);
  return true;
}

inline void board_loop() {
  lv_timer_handler();
  delay(5);
}
