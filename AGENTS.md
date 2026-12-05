# ESP32-4848S040: guida per gli agenti

Questa cartella serve a sviluppare firmware per la scheda **ESP32-4848S040** (Guition/Sunton "86 box", display touch da 4" a 480×480).
L'utente scrive i propri progetti, non carica i firmware precompilati del produttore. Rispondi in italiano.

## Avvio rapido

```sh
./esp setup                # una volta: core 2.0.17 + librerie fissate + patch del produttore
./esp new  MioProgetto     # crea projects/MioProgetto/ dal template
./esp build MioProgetto    # compila (artefatti in projects/MioProgetto/build/)
./esp flash MioProgetto    # compila e carica (con più porte: ESP_PORT=/dev/... )
./esp lib "NomeLibreria"   # installa una libreria nell'ambiente isolato
./esp monitor | run        # monitor interattivo: NON usarlo da agente (vedi sotto)
```

Lancia sempre i comandi dalla radice del repository.
Non usare `arduino-cli` senza `--config-file toolchain/arduino-cli.yaml`: finiresti sul core globale 3.3.12, con cui il codice non compila.

## Struttura

| Percorso | Contenuto |
|---|---|
| `esp` | Script zsh per installare, creare, compilare, caricare e aprire il monitor. Il FQBN è definito qui. |
| `config/lv_conf.h` | Configurazione LVGL **unica, condivisa da tutti i progetti**. `toolchain/user/libraries/lv_conf.h` è un link a questo file. |
| `config/lv_conf.vendor.h` | `lv_conf.h` originale del produttore, prima delle modifiche |
| `config/arduino_gfx_vendor.patch` | Differenza fra Arduino_GFX 1.2.9 dell'indice e la copia del produttore; la applica `./esp setup` |
| `docs/` | `INDEX.md` e documenti dei moduli: leggili prima del codice |
| `GOLDEN_STD.md`, `addenda/` | Standard di sviluppo adottato (vedi in fondo) |
| `toolchain/` | *(non versionato)* arduino-cli isolato: core **esp32 2.0.17**, librerie in `toolchain/user/libraries/` |
| `projects/_template/` | `board.h` (driver della scheda) e `_template.ino` (pulsante con contatore) |
| `projects/WowDemo/` | Vetrina: tileview a 4 pagine con gauge, grafico, ruota colori e orologio. Buon esempio di LVGL. |
| `projects/Hello/` | Il template compilato, usato come prima prova |
| `backup/factory_flash_16MB.bin` | *(non versionato)* Copia completa della flash originale |
| `4.0inch_ESP32-4848S040/` | *(non versionato)* Pacchetto del produttore, **solo lettura**: demo, datasheet, pinout, bin |

## Hardware

- **Modulo:** ESP32-S3-WROOM-1 N16R8, cioè flash da 16 MB (quad) e PSRAM da 8 MB (**OPI/octal**), con cristallo a 40 MHz.
- **USB:** passa dal convertitore seriale CH340, che sul Mac compare come `/dev/cu.wchusbserial*`. Il numero finale cambia a ogni ricollegamento. La USB nativa dell'S3 non si usa, perché IO19 e IO20 sono occupati.
- **Display:** ST7701S con interfaccia RGB a 16 bit, 480×480, IPS, ordine dei colori BGR. Viene inizializzato via SPI a 3 fili (CS=39, SCK=48, SDA=47).
- **Touch:** GT911 sul bus I2C (SDA=19, SCL=45), senza pin INT e RST. Il pannello è montato ruotato di 180°, quindi gli assi vanno invertiti; `board.h` lo fa già.
- **Retroilluminazione:** IO38.
- **Relè e audio:** IO1, IO2 e IO40 sono i relè L3, L2 e L1 (`board_init()` li mette a LOW come prima cosa), **oppure** l'I2S verso l'amplificatore NS4168 (BCLK, LRCLK, DIN). Di serie sono collegati ai relè; per usare l'audio vanno spostate le resistenze da 0 Ω da R25–R27 a R21–R23.
- **Scheda microSD (TF):** SCK=48, MOSI=47, MISO=41, CS=42. I pin 47 e 48 sono condivisi con la linea SPI di inizializzazione del display: si possono usare solo dopo `gfx->begin()`.
- **UART0:** IO43 (TX) e IO44 (RX), su cui passano log e caricamento.
- **GPIO liberi: praticamente nessuno.** IO35–37 risultano liberi nel pinout, ma con la PSRAM OPI sono occupati, quindi **non usarli**. Per collegare altro restano i pin dei relè (se non servono), la UART0 o il bus I2C del touch (indirizzi del GT911: 0x5D/0x14).

Pinout completo: `4.0inch_ESP32-4848S040/5-IO pin distribution/4.0 inches IO pin distribution.xlsx`.

## Impostazioni di build

Il FQBN sta in `esp`:
```
esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,UploadSpeed=921600
```
Con Huge APP l'applicazione ha 3 MB e lo SPIFFS 1 MB. Il caricamento scrive il bootloader a 0x0, la tabella partizioni a 0x8000, otadata a 0xe000 e l'applicazione a 0x10000.

## Scrivere un progetto

```cpp
#include "board.h"
void setup() {
  Serial.begin(115200);
  if (!board_init()) return;       // display + touch + LVGL pronti
  // ... crea la UI con le API LVGL 8.3 su lv_scr_act()
}
void loop() { board_loop(); }      // lv_timer_handler() + delay(5)
```

`board.h` mette a disposizione:
- `gfx`, di tipo `Arduino_ST7701_RGBPanel*`, per disegnare direttamente con Arduino_GFX
- `ts`, di tipo `TAMC_GT911`
- `board_set_backlight(bool)`
- le costanti `PIN_RELAY1..3`, `PIN_BACKLIGHT`, `PIN_I2C_SDA/SCL`, `SCREEN_W/H`

Ogni progetto ha la sua copia di `board.h`, presa dal template. Se correggi un bug nel driver, correggilo anche in `projects/_template/board.h`.

### Regole LVGL

- **La versione è LVGL 8.3.9, non la 9.** Usa le API della 8: `lv_scr_act()`, `lv_obj_clear_flag`, `lv_disp_drv_t`, `lv_meter`, `lv_colorwheel`, `lv_btn_create`. Le API della 9 (`lv_screen_active`, `lv_display_*`, `lv_button_create`, `lv_scale`) non compilano.
- **Font Montserrat attivi:** 12, 14, 16, 18, 20, 28 e 48. Per usare altre dimensioni attivale in `config/lv_conf.h`. Ogni font occupa flash, e la modifica vale per tutti i progetti.
- **Caratteri disponibili:** i font integrati contengono solo l'ASCII più `°` e `•`. Lettere accentate (à, è…) e simboli come `·` **non vengono disegnati**: scrivi `perche'` oppure genera un font apposta con lv_font_conv.
- **Memoria:** il pool di LVGL è di 128 KB (`LV_MEM_SIZE`), e il buffer di disegno occupa 480×100 pixel nella RAM interna. La RAM interna è il collo di bottiglia: le variabili globali ne usano già il 46% circa. Metti i buffer grandi in PSRAM con `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)` o con `ps_malloc`.
- **Widget trascinabili dentro una tileview** (ruote, slider): togli lo scroll chain con `lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN)`, altrimenti mentre li trascini scorre anche la pagina.
- **Thread:** LVGL non è thread-safe. Chiama le sue API solo dal loop o dai timer LVGL (`lv_timer_create`). Se usi task FreeRTOS, proteggi le chiamate con un mutex.

## Verifica senza monitor interattivo

`./esp monitor` non termina da solo e blocca l'agente. Per leggere il log di avvio usa questo script, che resetta la scheda e legge la seriale per alcuni secondi:

```sh
python3 - <<'EOF'
import serial,time,glob
s=serial.Serial(); s.port=glob.glob('/dev/cu.wchusbserial*')[0]; s.baudrate=115200; s.timeout=0.5
s.dtr=False; s.rts=False; s.open(); s.rts=True; time.sleep(0.2); s.rts=False   # reset
t=time.time(); out=b''
while time.time()-t<8: out+=s.read(4096)
print(out.decode(errors='replace')[-3000:])
EOF
```

Il log è a posto se c'è il banner `ESP-ROM` e poi non compaiono `Guru Meditation` o `rst:0xc` (riavvii in loop).
Le 5 righe `E (..) gpio: gpio_set_level(227): GPIO output gpio_num error` all'avvio sono **normali**: le genera la libreria del touch, che usa INT e RST = -1.
Il display non si vede dal log: chiedi all'utente di confermare cosa compare sullo schermo.

## Problemi noti

- **Scheda non trovata o più porte:** `esp` lo segnala e si ferma; con più porte usa `ESP_PORT=<porta>`. Controlla con `ls /dev | grep -i wch`; la porta cambia nome quando ricolleghi la scheda.
- **Glob in zsh:** un pattern che non trova file blocca lo script con un errore. In `esp` usa sempre il qualificatore `(N)`, per esempio `/dev/cu.wch*(N)`.
- **Demo del produttore:** sono state scritte per il core 2.0.x. Ognuna ha il suo `lv_conf.h` nella cartella "LVGL configuration replacement file", diverso da quello condiviso. Per compilarne una, copiala in `projects/` e confronta le configurazioni; non modificare il pacchetto originale.
- **Touch:** usa la libreria `TAMC_GT911` 1.0.2, installata dall'indice. La `Touch_GT911` del pacchetto è una copia rinominata e non compatibile.
- **Non aggiornare** il core a 3.x né Arduino_GFX (la 1.2.9 è quella del produttore): l'interfaccia del pannello RGB è cambiata. Prima andrebbe riscritto `board.h`.
- **Ripristino del firmware originale:**
  `~/Library/Python/3.9/bin/esptool.py -p <porta> -b 921600 write_flash 0x0 backup/factory_flash_16MB.bin`
- **Firmware precompilati del produttore** (`8-Burn operation/Burn files/*.bin`): sono immagini complete da scrivere a 0x0.

## Cosa può fare l'agente senza chiedere

**Autorizzazione permanente (GOLDEN_STD §18, deroga all'Upload Policy dell'addendum Embedded):** puoi caricare un firmware sulla scheda senza chiedere, perché il backup c'è e il caricamento si può sempre annullare. Prima di caricare indica progetto e porta; con più porte non scegliere tu.
Chiedi prima di:
- cancellare la flash per intero (`erase_flash`)
- modificare gli eFuse
- cambiare `config/lv_conf.h` o le librerie condivise in un modo che cambia il comportamento degli altri progetti
- aggiornare il core
- fare commit, push, tag o release

## Standard di sviluppo

Il progetto adotta [`GOLDEN_STD.md`](GOLDEN_STD.md) (canonico: `playloud679/dev_standards`). A inizio sessione confronta la `Specification Version` locale con il `VERSION` canonico e, se è più vecchia, sincronizza `GOLDEN_STD.md` e gli addenda.

- **Addenda dichiarati:** [`addenda/EMBEDDED_FIRMWARE.md`](addenda/EMBEDDED_FIRMWARE.md) e [`addenda/UI_VISUAL_RESTRAINT.md`](addenda/UI_VISUAL_RESTRAINT.md). WowDemo è una vetrina di effetti ed è esente dal secondo.
- **Branch:** trunk-based su `main`. Per lavori lunghi o sperimentali usa un task branch.
- **Ciclo di vita:** Alpha (`0.x.y`). Versione in `VERSION`, storia in `CHANGELOG.md`. Ogni patch al firmware, a `board.h`, a `esp` o a `config/` richiede un bump di versione; le patch solo di documentazione no. Per uscire da Alpha servono lo smoke test sulla scheda di tutti i progetti e un `./esp setup` riuscito su una macchina pulita.
- **Verifica:** non ci sono test host. Il controllo minimo è `./esp build <progetto>` per ogni progetto toccato; se cambiano `board.h`, `esp` o `config/`, compila tutti i progetti. Prima di una release fai lo smoke test sulla scheda (vedi "Verifica senza monitor interattivo").
- **Fonti di verità (§16):**
  - Si modificano a mano: `projects/*/*.ino`, `projects/_template/board.h` (le copie nei progetti devono restare identiche), `esp`, `config/lv_conf.h`, `docs/`, `AGENTS.md`.
  - Generati, mai modificati a mano: `toolchain/` (con `./esp setup`), `projects/*/build/` (con `./esp build`).
  - Non modificare (copie del produttore): `config/lv_conf.vendor.h`, `config/arduino_gfx_vendor.patch`, `4.0inch_ESP32-4848S040/`.
  - Locali e non versionati: `backup/`.
