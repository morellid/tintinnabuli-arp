---
layout: doc
lang: it
ref: install
title: Installa
lead: Tintinnabuli Arp è gratuito e i suoi pacchetti non sono firmati da Apple o Microsoft. L'installazione richiede pochi minuti, più un passaggio perché il sistema lo lasci girare.
---

## Scarica

Apri l'[ultima release]({{ site.releases }}) e scarica lo zip per il tuo sistema:

| Sistema | File | Contenuto |
| --- | --- | --- |
| macOS 11 o successivo, Apple Silicon e Intel | `tintinnabuli-arp-macos-<versione>.zip` | `Tintinnabuli Arp.vst3`, `tinti-render` |
| Windows 10 e 11, 64 bit | `tintinnabuli-arp-windows-<versione>.zip` | `Tintinnabuli Arp.vst3` |
| Linux x86-64 | `tintinnabuli-arp-linux-<versione>.zip` | `Tintinnabuli Arp.vst3`, `tinti-render` |

Ogni zip contiene anche un `INSTALL.txt` con gli stessi passaggi di questa pagina. `SHA256SUMS.txt` nella release serve a verificare il download: `shasum -a 256 -c SHA256SUMS.txt --ignore-missing`.

Tintinnabuli Arp non produce suono: manda note a uno strumento. Va bene qualsiasi strumento. Negli esempi si usa [Resonant Synth](https://morellid.github.io/resonant-synth/it/), il suo fratello gratuito.

## macOS

1. Fai doppio clic sullo zip per estrarlo.
2. Copia `Tintinnabuli Arp.vst3` in `~/Library/Audio/Plug-Ins/VST3/`. Nel Finder usa **Vai › Vai alla cartella…** (<kbd>⇧</kbd><kbd>⌘</kbd><kbd>G</kbd>) e incolla il percorso; se la cartella non esiste, creala.
3. Togli la quarantena. Apri il **Terminale** (in *Applicazioni › Utility*) e incolla:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Tintinnabuli Arp.vst3"
   ```

   Se funziona non stampa niente. **Non saltare questo passaggio:** macOS mette in quarantena ogni file scaricato, e i DAW ignorano i plugin in quarantena non notarizzati, spesso senza dirlo. La notarizzazione richiede un account sviluppatore Apple a pagamento; i pacchetti sono costruiti dalla CI pubblica del progetto a partire dal codice pubblico.
4. Riavvia il DAW e rifai la scansione dei plugin.

Se tieni `tinti-render`, sbloccalo anche lui: `xattr -d com.apple.quarantine /percorso/di/tinti-render`.

## Windows

1. **Prima di estrarlo**, clic destro sullo zip, **Proprietà**, spunta **Annulla blocco** e clicca **OK**. Poi estrailo.
2. Copia l'intera cartella `Tintinnabuli Arp.vst3` in `C:\Program Files\Common Files\VST3\` e accetta la richiesta di amministratore.
3. Riavvia il DAW e rifai la scansione dei plugin.

## Linux

1. Copia `Tintinnabuli Arp.vst3` in `~/.vst3/`.
2. Se ti serve, metti `tinti-render` in una cartella del path, per esempio `~/.local/bin/`.
3. Riavvia il DAW e rifai la scansione dei plugin.

## Trovalo nel DAW

Il produttore del plugin è **Controtempo**. VST3 non ha una categoria per gli effetti MIDI, quindi compare come **strumento** che produce silenzio e MIDI. I DAW che instradano il MIDI tra tracce (Ableton Live, Bitwig, Reaper) possono usarlo; la [guida]({{ '/it/guide.html' | relative_url }}#ableton-live) spiega la configurazione in Live.

> Finora provato in Ableton Live su macOS, e con pluginval su Linux. Logic Pro richiede un effetto MIDI Audio Unit, che non è ancora costruito.
