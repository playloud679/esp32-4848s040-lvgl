# Changelog

Formato basato su [Keep a Changelog](https://keepachangelog.com/it/1.0.0/), versioni [SemVer](https://semver.org/lang/it/).

## [Unreleased]

## [0.1.0] - 2026-12-05

### Added
- `board.h`: driver per ESP32-4848S040 (ST7701S RGB, GT911, LVGL 8.3.9), con il template, `Hello` e la vetrina `WowDemo`.
- `esp`: script per creare, compilare e caricare i progetti; il comando `setup` installa core 2.0.17 e le librerie nelle versioni fissate e applica le patch del produttore (`config/`).
- Adozione di `GOLDEN_STD.md` 1.9.0 con gli addenda Embedded Firmware e UI Visual Restraint; `docs/INDEX.md` e i documenti dei moduli.

### Safety
- `board_init()` mette i relè (IO1, IO2, IO40) a LOW come prima cosa.
- `esp` si ferma se trova più porte seriali invece di sceglierne una (`ESP_PORT` per indicarla).

### Validation
- `./esp build` di `Hello`, `WowDemo` e `_template`: compilano (16%, 22% e 16% della flash; RAM globale 46%).
- Ambiente pulito (librerie dall'indice + patch di `config/`): `Hello` e `WowDemo` danno binari della stessa dimensione al byte di quelli della toolchain locale.
- Smoke test sulla scheda con `Hello` (2026-12-05): avvio `POWERON` senza `Guru Meditation` né riavvii, nessun clic dei relè all'avvio e al reset, display e colori corretti, 12 tocchi registrati sulla seriale. `WowDemo` non ancora provato sulla scheda.
