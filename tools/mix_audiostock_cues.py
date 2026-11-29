"""Build game-specific cue mixes from locally licensed masters and the game's original effects."""

from __future__ import annotations

import argparse
from array import array
from dataclasses import dataclass
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import wave


RATE = 48000
CHANNELS = 2
SAMPLE_BYTES = 2


@dataclass(frozen=True)
class StockLayer:
    stock_id: int
    gain_db: float
    trim_start: float
    fade_start: float
    fade_end: float
    band: tuple[int, int]


@dataclass(frozen=True)
class Mode:
    start_hz: float
    end_hz: float
    decay: float
    amplitude: float
    delay: float = 0


@dataclass(frozen=True)
class Resonance:
    attack: float
    glide: float
    release_start: float
    release_end: float
    modes: tuple[Mode, ...]


@dataclass(frozen=True)
class Cue:
    name: str
    duration: float
    original_db: float
    layers: tuple[StockLayer, ...]
    resonance: Resonance | None = None
    level_trim_db: float = 0


# Keep the fragments in stereo and the impact in the centre. The two higher
# shell modes also carry the impact on speakers that cannot reproduce the sub.
CUES = (
    Cue("shatter", .270, -4.0,
        (StockLayer(1157322, -14.0, .024, .140, .255, (650, 7200)),),
        Resonance(.002, .025, .142, .225, (
            Mode(148, 94, .072, .140), Mode(288, 182, .077, .126),
            Mode(413, 308, .059, .068, .004), Mode(831, 752, .046, .028, .009),
        )), level_trim_db=-2.8),
    # The rock supports the bottom octave. Impact 47 adds the metal crack and
    # its falling resonance; the long cinematic tail is trimmed for repeated bombs.
    Cue("overload", 1.18, -5.3,
        (StockLayer(1091526, -14.5, 0, .790, 1.18, (32, 1550)),
         StockLayer(1496937, -10.5, .006, .295, .730, (105, 2150))),
        Resonance(.005, .052, .670, .980, (
            Mode(91, 63, .242, .300), Mode(217, 161, .208, .193),
            Mode(313, 241, .155, .132, .006), Mode(611, 519, .125, .058, .022),
            Mode(861, 793, .092, .039, .035),
        )), level_trim_db=-2.2),
    Cue("power-coupler", .430, -3.0,
        (StockLayer(900674, -7.8, 0, .225, .430, (850, 6900)),)),
    # Both the digital warning and the coil release finish before the gate fires at 0.4 s.
    Cue("curtain-coils", .550, -1.8,
        (StockLayer(423657, -12.6, .085, .335, .395, (630, 4200)),),
        Resonance(.049, .137, .305, .393, (
            Mode(81, 128, .720, .074), Mode(157, 238, .650, .067),
            Mode(280, 360, .465, .039),
        )), level_trim_db=-.3),
    # Shion can fire again after 95 ms. The magnetic recoil is over in the first 66 ms.
    Cue("seeker-carrier", .093, -3.0,
        (StockLayer(1154351, -20.0, 0, .043, .080, (410, 4500)),),
        Resonance(.0014, .013, .048, .066, (
            Mode(228, 99, .026, .093), Mode(430, 220, .025, .071),
            Mode(934, 733, .014, .033, .002),
        )), level_trim_db=-.2),
)


def resonator_samples(body: Resonance) -> bytes:
    """Generate a damped, pitch-bending impulse; phase is the integral of frequency."""
    samples = array("f", [0.0]) * round(body.release_end * RATE)
    for mode in body.modes:
        start = round(mode.delay * RATE)
        for i in range(start, len(samples)):
            t = (i - start) / RATE
            swept_cycles = (mode.start_hz - mode.end_hz) * body.glide * -math.expm1(-t / body.glide)
            phase = math.tau * (mode.end_hz * t + swept_cycles)
            attack = -math.expm1(-t / body.attack)
            envelope = mode.amplitude * attack * math.exp(-t / mode.decay)
            samples[i] += envelope * math.sin(phase)
    fade = round(body.release_start * RATE)
    for i in range(fade, len(samples)):
        t = (i - fade) / (len(samples) - fade)
        samples[i] *= .5 * (1 + math.cos(math.pi * t))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples.tobytes()


def render(ffmpeg: str, cue: Cue, original_dir: Path, stock_dir: Path, target: Path) -> None:
    frames = round(cue.duration * RATE)
    stereo = f"aresample={RATE},aformat=sample_fmts=fltp:channel_layouts=stereo"
    inputs = ["-threads", "1", "-i", str(original_dir / f"{cue.name}.wav")]
    filters = [f"[0:a]{stereo},volume={cue.original_db}dB[original]"]
    tracks = ["[original]"]
    for index, layer in enumerate(cue.layers, start=1):
        inputs += ["-threads", "1", "-i", str(stock_dir / f"audiostock_{layer.stock_id}.wav")]
        highpass, lowpass = layer.band
        label = f"[stock{index}]"
        filters.append(
            f"[{index}:a]atrim=start={layer.trim_start}:duration={layer.fade_end},asetpts=PTS-STARTPTS,"
            f"{stereo},highpass=f={highpass},lowpass=f={lowpass},volume={layer.gain_db}dB,"
            f"afade=t=in:d=0.002,afade=t=out:st={layer.fade_start}:d={layer.fade_end-layer.fade_start:.3f}{label}"
        )
        tracks.append(label)
    body = None
    if cue.resonance is not None:
        body = resonator_samples(cue.resonance)
        inputs += ["-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "pipe:0"]
        filters.append(f"[{len(tracks)}:a]pan=stereo|c0=c0|c1=c0[resonance]")
        tracks.append("[resonance]")
    filters.append(
        "".join(tracks) + f"amix=inputs={len(tracks)}:duration=longest:normalize=0,"
        f"volume={cue.level_trim_db}dB,apad=whole_len={frames},atrim=end_sample={frames}[cue]"
    )
    pcm = subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-filter_complex_threads", "1", *inputs,
        "-filter_complex", ";".join(filters), "-map", "[cue]", "-threads", "1",
        "-ac", str(CHANNELS), "-ar", str(RATE), "-f", "s16le", "pipe:1",
    ], input=body)
    if len(pcm) != frames * CHANNELS * SAMPLE_BYTES:
        raise RuntimeError(f"Unexpected decoded length for {cue.name}")
    with wave.open(str(target), "wb") as wav:
        wav.setparams((CHANNELS, SAMPLE_BYTES, RATE, frames, "NONE", ""))
        wav.writeframes(pcm)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock-dir", required=True, type=Path, help="Folder containing licensed audiostock_<id>.wav files")
    parser.add_argument("--original-dir", required=True, type=Path, help="Folder containing the original game cues (Assets/Audio)")
    parser.add_argument("--output-dir", required=True, type=Path, help="Local cue folder outside the game repository")
    parser.add_argument("--ffmpeg", default="ffmpeg", help="Path to the FFmpeg executable")
    args = parser.parse_args()
    stock_dir = args.stock_dir.resolve()
    original_dir = args.original_dir.resolve()
    output_dir = args.output_dir.resolve()
    repository = Path(__file__).resolve().parents[1]
    if output_dir == stock_dir or output_dir == original_dir or output_dir.is_relative_to(repository):
        parser.error("Use a local output directory outside the source directories and the game repository.")
    for cue in CUES:
        sources = [original_dir / f"{cue.name}.wav"]
        sources.extend(stock_dir / f"audiostock_{layer.stock_id}.wav" for layer in cue.layers)
        for source in sources:
            if not source.is_file():
                parser.error(f"Missing audio source: {source}")

    output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output_dir, prefix=".cue-mix-") as staging:
        for cue in CUES:
            render(args.ffmpeg, cue, original_dir, stock_dir, Path(staging) / f"{cue.name}.wav")
        for cue in CUES:
            name = f"{cue.name}.wav"
            (Path(staging) / name).replace(output_dir / name)
            print(output_dir / name)


if __name__ == "__main__":
    main()
