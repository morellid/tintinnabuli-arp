---
layout: doc
lang: it
ref: guide
title: Guida
lead: Come configurare Tintinnabuli Arp, cosa fa ogni controllo, e qualche modo per cominciare a comporre.
---

## L'idea in un minuto

Il tintinnabuli è la tecnica di Arvo Pärt: due voci che sono una. La **voce M** (melodia) cammina per grado in una scala. La **voce T** (da *tintinnabulum*, campanello) risponde a ogni nota M con un suono della triade. Le due voci vengono spesso riassunte come 1 + 1 = 1.

Tintinnabuli Arp suona quella regola dal vivo. L'accordo che tieni è l'insieme dei suoni della voce T; la scala che scegli è dove cammina la voce M. A ogni passo della griglia del DAW suona una nota M e la sua nota T.

## Ableton Live {#ableton-live}

VST3 non ha un tipo per gli effetti MIDI, quindi l'arpeggiatore si carica come strumento che produce silenzio e MIDI. Servono due tracce:

1. **Traccia A** (MIDI): inserisci **Tintinnabuli Arp** (Plug-in › VST3 › Controtempo). Suona o disegna qui l'accordo.
2. **Traccia B** (MIDI): inserisci lo strumento. Nei menu *MIDI From* scegli **Traccia A**, poi **Tintinnabuli Arp**. Metti *Monitor* su **In**.
3. Premi play, o tieni semplicemente un accordo: a trasporto fermo l'arpeggiatore va al tempo del set.

Per dare suoni diversi a M e T, metti *M channel* e *T channel* su valori diversi e usa due tracce strumento che ascoltano la Traccia A ciascuna su un canale. Quest'ultima configurazione non è ancora stata provata in Live.

## La finestra {#window}

La finestra disegna quello che ogni scelta produce, con le stesse regole che lo suonano.

- **Il loop** in alto è tutto quello che sentirai prima che si ripeta: le note M in nero, le note T in bronzo, sull'accordo che tieni. Una linea segue la nota che sta suonando.
- **Shape of the melody** imposta insieme *Process* e *M modes*: dieci forme da cui partire, oppure **All 36 shapes** per tutte le combinazioni.
- **Where the bell answers** imposta *T side* e *T position*: sopra, sotto o entrambi, vicino o lontano.
- **Voices** accende e spegne ciascuna voce e ne imposta volume, ottava e canale MIDI.
- **Scale**: clicca un tasto per la tonica, usa le frecce per la scala. I punti neri sono la scala, quelli in bronzo l'accordo che tieni.
- **One step**, **Note length** (*Gate*), **Long last note** (*Long final*), **Longest phrase** (*Length*) e **Breath** impostano il ritmo.

Trascina l'angolo in basso a destra per ridimensionarla; la misura si salva con il set.

## Controlli {#controls}

Questi sono i nomi dei parametri che la DAW mostra per l'automazione.

| Controllo | Cosa fa |
| --- | --- |
| **Scale root**, **Scale** | Dove cammina la voce M: maggiore, minore naturale, dorico, frigio, lidio, misolidio, locrio, minore armonica, minore melodica. |
| **Step** | Una nota M per passo: da 1/2 a 1/32, con le terzine. |
| **Gate** | Quanto dura ogni nota, come frazione del passo. |
| **Process**, **Length** | Le lunghezze delle frasi. Additivo 1, 2, … n; sottrattivo n … 1; arco 1 … n … 1; fisso n frasi di n note. |
| **M modes** | I quattro movimenti di Hillier, a rotazione frase per frase: 1 sale dal centro, 2 scende al centro dall'alto, 3 scende dal centro, 4 sale al centro dal basso. |
| **Long final** | L'ultima nota di ogni frase dura due passi. |
| **Breath** | Passi di pausa dopo ogni frase. |
| **T side**, **T position** | Superiore, inferiore o alternata; il 1° o il 2° suono dell'accordo di distanza. Mai la nota M stessa. |
| **T octave**, **M octave** | Spostano ciascuna voce di ottave. |
| **M voice**, **T voice** | Spegni una voce per sentire l'altra da sola. |
| **M velocity**, **T velocity** | Il volume di ciascuna voce. |
| **M channel**, **T channel** | Mandano le voci a strumenti diversi. |
| **Latch** | Tiene l'accordo dopo che hai lasciato i tasti; il prossimo accordo suonato dal silenzio lo sostituisce. |
| **Pass chord** | Manda allo strumento anche l'accordo tenuto. |

I controller come il pedale e il pitch bend passano sempre.

## Come si muovono le voci {#voices}

- Il **centro** della voce M è la nota più bassa che tieni, portata sulla scala e spostata di *M octave*. Segue un nuovo accordo solo all'inizio di una frase, così una frase non si piega mai a metà.
- La **voce T** segue subito il nuovo accordo.
- Un accordo suonato dal silenzio riparte dalla prima frase. Con *Latch* attivo, il processo continua.
- Il processo si ripete finché l'accordo è tenuto.

## Per cominciare {#start}

- **Un accordo, a lungo.** Tieni una triade minore, processo additivo, lunghezza 5, modi 1-3. Lascialo andare per qualche minuto e ascolta le frasi crescere.
- **Campane sotto.** T side inferiore, T octave −1, T velocity più bassa di M: le campane diventano un fondo morbido.
- **Cambi d'accordo.** Cambia accordo ogni battuta o due. Le campane si spostano subito, la melodia alla frase dopo: ascolta il momento in cui si ritrovano.
- **Due strumenti.** M su un pianoforte morbido, T su un campanello, con *M channel* e *T channel*.

## Riga di comando {#cli}

`tinti-render` suona l'arpeggiatore offline in un file MIDI, con lo stesso nucleo del plugin:

```bash
tinti-render --chord 57,60,64 --bars 8 --bpm 72 \
  --set scale_root=9 --set scale_type=1 --set t_channel=2 --out a.mid
```

Ripeti `--chord` per una progressione (`--bars-per-chord` dice quanto dura ciascuno). `--set` accetta qualsiasi id di parametro da [`params.h`]({{ site.repo }}/blob/main/core/include/tinti/params.h). Gli esempi della home sono fatti così; lo script è in [`examples/`]({{ site.repo }}/tree/main/examples).

## Crediti {#credits}

{{ site.data.t.it.rule }}
