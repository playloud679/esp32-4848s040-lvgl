# Progetti di esempio

**Sorgenti:** `projects/_template/_template.ino`, `projects/Hello/Hello.ino`, `projects/WowDemo/WowDemo.ino`. Il driver è documentato in [board.md](board.md).

## _template e Hello

Un pulsante che conta i tocchi, con il conteggio anche sulla seriale. `Hello` è il template compilato così com'è e serve come prima prova della scheda. `./esp new` copia il template.

## WowDemo

È la vetrina di LVGL: un'intro animata e poi una tileview a 4 pagine.

1. Gauge animato con i dati reali del chip (temperatura, RAM, PSRAM).
2. Grafico live a scorrimento.
3. Ruota colori: il colore scelto diventa l'accento di tutta la UI. Con una pressione lunga cambi modo (tinta, saturazione, luminosità).
4. Orologio analogico. L'ora parte da quella di compilazione, perché non c'è Wi-Fi né RTC.

Invarianti:
- I widget trascinabili usano `no_swipe()`, che toglie `LV_OBJ_FLAG_SCROLL_CHAIN`: altrimenti, mentre li trascini, scorre anche la tileview.
- Usa i font Montserrat 28 e 48, abilitati in `config/lv_conf.h`.

**UI Visual Restraint:** WowDemo è volutamente una vetrina di effetti (glow, animazioni), quindi è esente dall'addendum. Il template e i progetti nuovi lo seguono.

## Verifica

```sh
./esp build Hello && ./esp build WowDemo
```

Sulla scheda: per `Hello`, il pulsante aggiorna il contatore; per `WowDemo`, si sfogliano le 4 pagine, la ruota colori cambia l'accento e il trascinamento non fa scorrere la pagina.
