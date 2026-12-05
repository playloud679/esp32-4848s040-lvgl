# esp: script di sviluppo

**Sorgenti:** `esp` (zsh), `config/lv_conf.h`, `config/arduino_gfx_vendor.patch`.

## Responsabilità

È l'unico punto d'ingresso per installare la toolchain, creare, compilare e caricare i progetti. Isola arduino-cli in `toolchain/`, così non tocca un'eventuale installazione globale.

## Comandi

| Comando | Effetto |
|---|---|
| `./esp setup` | Installa `esp32:esp32@2.0.17`, `lvgl@8.3.9`, `GFX Library for Arduino@1.2.9` e `TAMC_GT911@1.0.2`; applica le due patch del produttore; collega `config/lv_conf.h`. Si può rilanciare. |
| `./esp new <nome>` | Copia `_template` in `projects/<nome>/`. |
| `./esp build <nome>` | Compila; gli artefatti finiscono in `projects/<nome>/build/`. |
| `./esp flash <nome>` | Compila e carica sulla porta trovata, che viene stampata prima del caricamento. |
| `./esp monitor`, `./esp run <nome>` | Monitor interattivo: non termina, non usarlo da agente. |
| `./esp lib <lib>` | Installa una libreria nell'ambiente isolato. |

## Invarianti

- **FQBN:** `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app,UploadSpeed=921600`. PSRAM `opi` è obbligatorio (modulo N16R8).
- **Config generata:** `toolchain/arduino-cli.yaml` viene scritto al primo avvio con percorsi assoluti, per questo non è versionato.
- **Porta:** cerca `wchusbserial`, `usbserial` e `usbmodem`. Con zero porte o con più di una si ferma; `ESP_PORT=/dev/... ./esp flash X` forza la scelta. Non indovina mai.
- **Glob zsh:** ogni pattern usa `(N)`, altrimenti un glob senza corrispondenze blocca lo script.
- **Patch:** il produttore distribuisce LVGL e Arduino_GFX modificati. `setup` li ricostruisce partendo dall'indice: una sola riga in `lv_fs_fatfs.c` (`DIR` diventa `FF_DIR`) e `config/arduino_gfx_vendor.patch` per GFX (driver ST7701, reset software, bus paralleli). Con queste patch i binari coincidono al byte, come dimensione, con quelli della toolchain del produttore.

## Verifica

```sh
zsh -n esp                 # sintassi
./esp                      # stampa l'aiuto
./esp build Hello
```
