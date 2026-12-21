"""Render the website's audio examples (see examples.json).

  python3 examples/make_examples.py --tinti build/render/tinti-render \
      --resonant ../resonant-synth/build/render/resonant-render --out docs/assets/audio

Needs ffmpeg for the MP3s. Standard library only.
"""
import argparse, json, pathlib, struct, subprocess, tempfile


def read_midi(path):
    """Note events of a type-0 SMF written by tinti-render: (seconds, note, velocity 0..1, duration)."""
    d = pathlib.Path(path).read_bytes()
    ppqn = struct.unpack(">H", d[12:14])[0]
    i = d.index(b"MTrk") + 8
    tick, tempo, now, last_tick, status = 0, 500000, 0.0, 0, 0
    on, notes = {}, []
    while i < len(d):
        delta = 0
        while True:
            b = d[i]; i += 1
            delta = (delta << 7) | (b & 0x7F)
            if b < 0x80: break
        tick += delta
        now += (tick - last_tick) * tempo / ppqn / 1e6
        last_tick = tick
        if d[i] == 0xFF:
            kind, length = d[i + 1], d[i + 2]
            if kind == 0x51: tempo = int.from_bytes(d[i + 3:i + 6], "big")
            i += 3 + length
            if kind == 0x2F: break
            continue
        status, a, b = d[i], d[i + 1], d[i + 2]
        i += 3
        key = (status & 0x0F, a)
        if status & 0xF0 == 0x90 and b > 0:
            on[key] = (now, b)
        elif status & 0xF0 in (0x80, 0x90) and key in on:
            t0, v = on.pop(key)
            notes.append([round(t0, 4), a, round(v / 127, 3), round(max(0.02, now - t0), 4)])
    return sorted(notes)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tinti", required=True)
    ap.add_argument("--resonant", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--only")
    args = ap.parse_args()
    spec = json.loads((pathlib.Path(__file__).parent / "examples.json").read_text())
    out = pathlib.Path(args.out); out.mkdir(parents=True, exist_ok=True)
    for ex in spec["examples"]:
        if args.only and ex["id"] != args.only: continue
        with tempfile.TemporaryDirectory() as tmp:
            mid, ev, wav = (pathlib.Path(tmp) / n for n in ("a.mid", "a.json", "a.wav"))
            cmd = [args.tinti, "--out", str(mid), "--bars", str(ex["bars"]), "--bpm", str(ex["bpm"])]
            for c in ex["chords"]: cmd += ["--chord", ",".join(map(str, c))]
            for k, v in ex["arp"].items(): cmd += ["--set", f"{k}={v}"]
            subprocess.run(cmd, check=True)
            ev.write_text(json.dumps({"tail": 6.0, "events": [
                {"t": t, "note": n, "vel": v, "dur": dur} for t, n, v, dur in read_midi(mid)]}))
            cmd = [args.resonant, "--events", str(ev), "--out", str(wav)]
            for k, v in ex["synth"].items(): cmd += ["--set", f"{k}={v}"]
            subprocess.run(cmd, check=True)
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(wav), "-af", "loudnorm=I=-18:TP=-1.5",
                            "-codec:a", "libmp3lame", "-q:a", "2", str(out / f"{ex['id']}.mp3")], check=True)
        print("wrote", out / f"{ex['id']}.mp3")


if __name__ == "__main__":
    main()
