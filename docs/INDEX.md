# Indice della documentazione

Leggi prima questi documenti, poi il codice.

| Modulo | Sorgenti | Documento |
|---|---|---|
| Driver della scheda | `projects/_template/board.h` (+ copie in `projects/*/board.h`) | [modules/board.md](modules/board.md) |
| Script di sviluppo | `esp`, `config/lv_conf.h`, `config/arduino_gfx_vendor.patch` | [modules/esp.md](modules/esp.md) |
| Progetti di esempio | `projects/_template/`, `projects/Hello/`, `projects/WowDemo/` | [modules/projects.md](modules/projects.md) |

## Hardware, build e regole

Secondo la convenzione locale ammessa dall'addendum Embedded §4, hardware, pinout, build, timing e regole LVGL stanno in un solo documento: [`AGENTS.md`](../AGENTS.md).

| Argomento (addendum Embedded §4) | Dove |
|---|---|
| Scheda, MCU, flash, RAM | `AGENTS.md` → Hardware |
| Pinout e stato all'avvio | `AGENTS.md` → Hardware; relè in [modules/board.md](modules/board.md) |
| Build, caricamento, monitor | `AGENTS.md` → Impostazioni di build; [modules/esp.md](modules/esp.md) |
| Timing e loop | `board_loop()`: `lv_timer_handler()` ogni ~5 ms, senza ISR e senza watchdog applicativo (nessun attuatore pilotato) |
| Storage (NVS/flash) | Non usato |
| Protocolli | Non usati |
