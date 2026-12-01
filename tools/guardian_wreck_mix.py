"""Score guardian breakups from the game's impact and machinery recordings."""

from array import array
from dataclasses import dataclass
from pathlib import Path
import subprocess
import sys
import wave


@dataclass(frozen=True)
class Stroke:
    cue: str
    at: float
    speed: float
    gain: float
    pan: float
    band: tuple[int, int]
    duration: float
    reverse: bool = False


# Times are relative to the hull rupture or core burst, not the killing shot.
# Give each mount a broad stereo position while keeping its low end centred.
WRECKS = {
    "rail": (
        [Stroke("hull-rupture", 0, .86, .88, -.12, (50, 3800), .69),
         Stroke("crossing-bell", .025, .74, .49, -.17, (390, 3500), .62),
         Stroke("armor-plate", .44, .85, .85, .49, (190, 5700), .16),
         Stroke("wire-tension", .57, .73, .64, .32, (490, 4600), .58),
         Stroke("armor-plate", 1.09, .63, .32, -.24, (320, 2400), .20)],
        [Stroke("overload", 0, .91, .97, 0, (36, 4100), 1.29),
         Stroke("armor-boss", .052, .76, .68, -.10, (180, 4300), .23),
         Stroke("crossing-bell", .26, .61, .44, .25, (430, 3400), .80)]),
    "wing": (
        [Stroke("hull-rupture", 0, 1.13, .77, -.18, (80, 4600), .62),
         Stroke("wire-tension", .013, 1.23, .84, -.48, (620, 6900), .38),
         Stroke("disengage", .42, .85, .96, .48, (165, 7400), .78),
         Stroke("raven-wingbanks", .74, .74, .70, .18, (330, 4900), .26),
         Stroke("wire-tension", .93, .91, .63, -.33, (690, 4900), .48, True)],
        [Stroke("overload", 0, 1.10, .86, 0, (45, 4700), 1.04),
         Stroke("disengage", .09, .81, .79, -.28, (270, 6800), .84),
         Stroke("wire-tension", .32, .69, .47, .51, (600, 5100), .63)]),
    "relay": (
        [Stroke("hull-rupture", 0, 1.06, .72, .04, (86, 3100), .65),
         Stroke("relay-cutoff", .018, .92, .82, -.35, (650, 6000), .31),
         Stroke("reverb-transmit", .29, 1.16, .89, .50, (430, 4850), .20),
         Stroke("reverb-transmit", .54, .96, .71, -.43, (400, 3890), .23),
         Stroke("reverb-transmit", .83, .77, .61, .32, (330, 3000), .29),
         Stroke("relay-cutoff", 1.22, 1.18, .40, -.10, (760, 3500), .23)],
        [Stroke("overload", 0, .97, .89, 0, (40, 3400), 1.18),
         Stroke("relay-cutoff", .055, .81, .72, -.35, (690, 6400), .34),
         Stroke("relay-triplet", .23, .85, .57, .39, (440, 4200), .63),
         Stroke("reverb-transmit", .76, .74, .33, -.26, (650, 2600), .29)]),
    "sluice": (
        [Stroke("hull-rupture", 0, .73, .88, -.10, (39, 1700), 1.00),
         Stroke("valve-unlock", .011, .82, .90, -.40, (330, 5100), .40),
         Stroke("spring-head", .42, .83, .91, .40, (150, 4000), .73),
         Stroke("pressure-reversal", .84, .98, .67, -.12, (125, 2600), .60, True)],
        [Stroke("overload", 0, .80, .89, 0, (35, 2860), 1.44),
         Stroke("valve-strike", .018, .69, .81, .09, (470, 6000), .16),
         Stroke("pressure-reversal", .12, .75, .72, -.23, (95, 3100), .81),
         Stroke("spring-head", .43, .79, .49, .34, (300, 2900), .76)]),
    "crown": (
        [Stroke("hull-rupture", 0, .82, .82, -.10, (45, 2950), .90),
         Stroke("rose-glass", .023, 1.17, .86, -.47, (700, 7600), .59),
         Stroke("type-register", .43, .87, .62, .34, (480, 4100), .57),
         Stroke("rose-glass", .68, .89, .48, .47, (1020, 5400), .74),
         Stroke("register-seal", .93, 1.06, .69, -.08, (155, 3600), .51, True)],
        [Stroke("overload", 0, .82, 1.0, 0, (34, 4100), 1.41),
         Stroke("rose-glass", .031, .94, .79, -.30, (700, 7300), .73),
         Stroke("register-seal", .26, .72, .58, .20, (100, 2600), .74),
         Stroke("rose-glass", .59, .67, .38, .43, (870, 4350), 1.02)]),
}


def render_wrecks(ffmpeg: str, sources: Path, output: Path) -> list[str]:
    names = []
    rate = 48000
    for district, score in WRECKS.items():
        for beat, strokes, peak in zip(("rupture", "core"), score, (.72, .79)):
            inputs = []
            graph = []
            for i, s in enumerate(strokes):
                inputs.extend(["-i", str(sources / (s.cue + ".wav"))])
                filters = (["areverse"] if s.reverse else []) + [
                    f"aresample={rate}", f"asetrate={round(rate*s.speed)}", f"aresample={rate}",
                    f"highpass=f={s.band[0]}", f"lowpass=f={s.band[1]}",
                    f"atrim=duration={s.duration}", "afade=t=in:d=0.002",
                    f"afade=t=out:st={s.duration*.85}:d={s.duration*.15}",
                    f"stereotools=balance_out={s.pan}", f"volume={s.gain}", f"adelay={round(s.at*1000)}:all=1",
                ]
                graph.append(f"[{i}:a]" + ",".join(filters) + f"[s{i}]")
            graph.append("".join(f"[s{i}]" for i in range(len(strokes))) +
                         f"amix=inputs={len(strokes)}:normalize=0:duration=longest[out]")
            pcm = subprocess.check_output([ffmpeg, "-v", "error", "-nostdin", "-filter_complex_threads", "1",
                                           *inputs, "-filter_complex", ";".join(graph), "-map", "[out]",
                                           "-ar", str(rate), "-ac", "2", "-f", "f32le", "pipe:1"])
            samples = array("f")
            samples.frombytes(pcm)
            if sys.byteorder != "little":
                samples.byteswap()
            gain = peak * 32767 / max(abs(s) for s in samples)
            encoded = array("h", (round(s * gain) for s in samples))
            if sys.byteorder != "little":
                encoded.byteswap()
            name = f"wreck-{district}-{beat}.wav"
            with wave.open(str(output / name), "wb") as wav:
                wav.setparams((2, 2, rate, 0, "NONE", ""))
                wav.writeframes(encoded.tobytes())
            names.append(name)
    return names
