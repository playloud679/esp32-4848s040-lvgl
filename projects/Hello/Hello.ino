// Progetto di partenza: un pulsante che conta i tocchi.
// Documentazione: docs/modules/projects.md
#include "board.h"

static lv_obj_t *label;
static int count = 0;

static void on_click(lv_event_t *e) {
  lv_label_set_text_fmt(label, "Tocchi: %d", ++count);
  Serial.printf("click %d\n", count);
}

void setup() {
  Serial.begin(115200);
  if (!board_init()) return;

  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x101820), 0);

  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "ESP32-4848S040");
  lv_obj_set_style_text_color(title, lv_color_white(), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

  lv_obj_t *btn = lv_btn_create(scr);
  lv_obj_set_size(btn, 220, 90);
  lv_obj_center(btn);
  lv_obj_add_event_cb(btn, on_click, LV_EVENT_CLICKED, NULL);
  lv_obj_t *bl = lv_label_create(btn);
  lv_label_set_text(bl, "Premi");
  lv_obj_center(bl);

  label = lv_label_create(scr);
  lv_label_set_text(label, "Tocchi: 0");
  lv_obj_set_style_text_color(label, lv_color_white(), 0);
  lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -60);
}

void loop() {
  board_loop();
}
