# ESP32-4848S040 — Arduino + LVGL 8.3 template

![version](https://img.shields.io/badge/version-0.1.0-blue) ![stage](https://img.shields.io/badge/stage-alpha-orange) ![license](https://img.shields.io/badge/license-MIT-green)

Template e driver minimale per la scheda **Guition ESP32-4848S040**, venduta anche come **Sunton 4848S040** o "ESP32-S3 86 box 4 inch smart panel":

- ESP32-S3-WROOM-1 **N16R8** (16 MB di flash, 8 MB di PSRAM OPI)
- display IPS da 4" **480x480 ST7701S** con interfaccia RGB a 16 bit
- touch capacitivo **GT911**
- 3 relè (oppure I2S verso l'amplificatore NS4168), slot microSD

Un solo header (`board.h`) avvia display, touch e LVGL. Lo script `esp` compila e carica con una toolchain isolata, nelle versioni che funzionano con questa scheda.

## Avvio rapido (macOS / Linux, zsh)

Ti serve [arduino-cli](https://arduino.github.io/arduino-cli/) nel PATH.

```sh
./esp setup            # una volta: core esp32 2.0.17, LVGL 8.3.9, Arduino_GFX 1.2.9 (+ patch del produttore), TAMC_GT911
./esp flash Hello      # compila e carica: un pulsante che conta i tocchi
./esp flash WowDemo    # vetrina: gauge, grafico live, ruota colori, orologio
./esp new MioProgetto  # nuovo progetto dal template
```

Se trova più porte seriali, `esp` si ferma: indica tu la porta con `ESP_PORT=/dev/cu.wchusbserial110 ./esp flash Hello`.

```cpp
#include "board.h"
void setup() {
  Serial.begin(115200);
  if (!board_init()) return;   // display + touch + LVGL pronti, relè a LOW
  lv_obj_t *l = lv_label_create(lv_scr_act());
  lv_label_set_text(l, "Ciao");
  lv_obj_center(l);
}
void loop() { board_loop(); }
```

## Perché queste versioni

- **Core esp32 2.0.17, non 3.x:** con il 3.x l'API del pannello RGB è cambiata.
- **Arduino_GFX 1.2.9 con patch:** il produttore usa una copia modificata (init dello ST7701, reset software). `config/arduino_gfx_vendor.patch` la ricostruisce partendo dalla release dell'indice.
- **LVGL 8.3.9, non 9:** gli esempi usano l'API della 8 (`lv_scr_act`, `lv_meter`, `lv_colorwheel`).

## Note sull'hardware

- Il touch è montato ruotato di 180°: `board.h` inverte già gli assi.
- IO35–37 non sono liberi, li occupa la PSRAM OPI. In pratica non ci sono GPIO liberi: restano i pin dei relè, la UART0 o il bus I2C (SDA 19, SCL 45).
- I pin 47 e 48 della microSD sono condivisi con l'SPI di init del display: usali dopo `gfx->begin()`.

Dettagli completi in [`AGENTS.md`](AGENTS.md) e [`docs/INDEX.md`](docs/INDEX.md).

## Sviluppo

- Ciclo di vita **Alpha** (`0.x.y`), branch `main` (trunk-based). Vedi [`CHANGELOG.md`](CHANGELOG.md).
- Segue [`GOLDEN_STD.md`](GOLDEN_STD.md) con gli addenda in [`addenda/`](addenda/).

## Licenza

[MIT](LICENSE) per il codice di questo repository. LVGL (MIT), Arduino_GFX (BSD) e TAMC_GT911 si scaricano a parte; la patch in `config/` deriva da Arduino_GFX e dalla copia del produttore.
