# board.h: driver della scheda

**Sorgenti:** `projects/_template/board.h` (originale), copiato identico in ogni progetto (`projects/*/board.h`).

## Responsabilità

Mette in funzione display, touch e LVGL e porta i relè in uno stato sicuro. Header-only: un progetto lo include e chiama due funzioni.

## Interfaccia

| Simbolo | Cosa fa |
|---|---|
| `bool board_init()` | Relè a LOW, I2C + GT911, pannello ST7701S a 16 MHz, retroilluminazione, LVGL. Restituisce `false` se non riesce ad allocare il buffer di disegno; in quel caso scrive l'errore sullo schermo e sulla seriale. |
| `void board_loop()` | `lv_timer_handler()` + `delay(5)`. Da chiamare in `loop()`. |
| `void board_relays_off()` | Mette IO1, IO2 e IO40 a LOW come uscite. È già chiamata da `board_init()`. |
| `void board_set_backlight(bool)` | Accende o spegne IO38. |
| `gfx`, `ts` | `Arduino_ST7701_RGBPanel*` e `TAMC_GT911`, per l'accesso diretto. |
| `PIN_*`, `SCREEN_W/H` | Costanti dei pin e della risoluzione. |

## Invarianti

- **Relè:** `board_relays_off()` è la prima istruzione di `board_init()`. Il livello viene scritto prima di `pinMode(OUTPUT)`, così il pin non passa mai per HIGH. Se l'hardware è stato modificato per l'I2S (resistenze R21–R23), quei pin vanno riconfigurati dopo `board_init()`.
- **Touch ruotato di 180°:** `_touch_cb` inverte X e Y con `map()`. Non cambiare `setRotation` del GT911 senza togliere l'inversione.
- **Buffer LVGL:** 480×100 pixel nella RAM interna (DMA-capable), circa 94 KB. Se lo sposti in PSRAM il rendering rallenta.
- **Pin 47/48** sono condivisi con la microSD: usali solo dopo `gfx->begin()`.
- **Versioni:** richiede core esp32 2.0.17 e l'Arduino_GFX 1.2.9 del produttore (indice + `config/arduino_gfx_vendor.patch`). La sequenza `st7701_type1_init_operations` dipende da quella patch.

## Verifica

```sh
./esp build Hello          # deve compilare
./esp flash Hello          # poi leggi il log come indicato in AGENTS.md
```

Smoke test sulla scheda: banner `ESP-ROM`, nessun `Guru Meditation`, relè fermi all'avvio (niente clic), pulsante del template che risponde al tocco.

Dopo una modifica a `board.h`, ricopialo in tutti i progetti e verifica che siano identici: `for f in projects/*/board.h; do cmp projects/_template/board.h $f; done`.
