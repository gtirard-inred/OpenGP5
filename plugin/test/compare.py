#!/usr/bin/env python3
"""Compare le plugin et le firmware sur un WAV à 44,1 kHz :  python3 plugin/test/compare.py basse.wav [fenetre.png]
À lancer après la compilation du plugin (plugin/README.md)."""
import array, concurrent.futures, math, pathlib, subprocess, sys, tempfile, wave

ROOT = pathlib.Path(__file__).resolve().parents[2]
CHECK = next((ROOT / "plugin/build").glob("plugin_check_artefacts/**/plugin_check"))
CASES = {"défaut": [], "coupé": ["ON=0"], "fuzz": ["SEEKER=0"], "seeker": ["FUZZ=0"],
         "extrême": ["FLEVEL=60", "FTONE=10000", "STEPS=8", "BPM=240", "SUBDIV=3", "RESO=100", "MINHZ=2000", "MAXHZ=8000", "LEVEL=120"],
         "doux": ["FGAIN=10", "FTONE=800", "FMIX=50", "FLEVEL=0", "STEPS=2", "BPM=50", "SUBDIV=0", "RESO=0", "MINHZ=40",
                  "MAXHZ=500", "MIX=50", "LEVEL=-60"]}
SKIP = 22050         # le firmware reçoit ses réglages juste après le démarrage : 0,5 s pour que la résonance s'éteigne


def run(case, wav, png, tmp):
    name, sets = case
    a, b, img = tmp / f"{name}.wav", tmp / f"{name}.raw", png if png and not sets else tmp / f"{name}.png"
    subprocess.run([sys.executable, ROOT / "tools/run_effect.py", "seeker", wav, a, *[x for s in sets for x in ("--set", s)]],
                   check=True, capture_output=True)
    subprocess.run([CHECK, wav, b, img, *sets], check=True)
    with wave.open(str(a)) as w: d = w.readframes(w.getnframes())
    fw = [int.from_bytes(d[i:i + 3], "little", signed=True) / 2**23 for i in range(0, len(d), 6)]
    pl = array.array("f"); pl.frombytes(b.read_bytes())
    n = min(len(fw), len(pl)); e = max(abs(fw[i] - pl[i]) for i in range(SKIP, n))
    return name, 20 * math.log10(e + 1e-12), max(abs(x) for x in pl)


def main():
    wav = pathlib.Path(sys.argv[1]).resolve(); png = pathlib.Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
    with wave.open(str(wav)) as w:
        if w.getframerate() != 44100: sys.exit("il faut un WAV à 44,1 kHz")
    ok = True
    with tempfile.TemporaryDirectory() as t, concurrent.futures.ThreadPoolExecutor(4) as ex:
        for name, e, peak in ex.map(lambda c: run(c, wav, png, pathlib.Path(t)), CASES.items()):
            good = e < -80; ok &= good
            print(f"{'ok  ' if good else 'FAUX'} {name:8s} écart maximal {e:7.1f} dB, pic {peak:.3f}")
    sys.exit(0 if ok else 1)


main()
