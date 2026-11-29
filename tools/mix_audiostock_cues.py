"""Build game-specific cue mixes from locally licensed masters and the game's original effects."""

import argparse
from dataclasses import dataclass
from pathlib import Path
import subprocess
import tempfile
import wave


RATE = 48000
CHANNELS = 2
SAMPLE_BYTES = 2


@dataclass(frozen=True)
class Cue:
    name: str
    stock_id: int
    duration: float
    original_db: float
    stock_db: float
    trim_start: float
    fade_start: float
    fade_end: float
    band: tuple[int, int]


# The original effect carries the game's pitch/motif. The added layer supplies
# a short material or movement accent. All times after trim_start are in game time.
CUES = (
    Cue("shatter", 1157322, 0.270, -2.0, -10.5, 0.024, 0.140, 0.255, (650, 7200)),
    Cue("overload", 1091526, 1.180, -1.5, -9.6, 0.000, 0.790, 1.180, (32, 1550)),
    Cue("power-coupler", 900674, 0.430, -3.0, -7.8, 0.000, 0.225, 0.430, (850, 6900)),
    Cue("curtain-coils", 423657, 0.550, -1.4, -11.8, 0.085, 0.335, 0.395, (630, 4200)),
    Cue("seeker-carrier", 1154351, 0.093, -1.5, -18.5, 0.000, 0.045, 0.085, (410, 4500)),
)


def render(ffmpeg: str, cue: Cue, original_dir: Path, stock_dir: Path, target: Path) -> None:
    frames = round(cue.duration * RATE)
    original = original_dir / f"{cue.name}.wav"
    stock = stock_dir / f"audiostock_{cue.stock_id}.wav"
    highpass, lowpass = cue.band
    stereo = f"aresample={RATE},aformat=sample_fmts=fltp:channel_layouts=stereo"
    filters = (
        f"[0:a]{stereo},volume={cue.original_db}dB[original];"
        f"[1:a]atrim=start={cue.trim_start}:duration={cue.fade_end},asetpts=PTS-STARTPTS,"
        f"{stereo},highpass=f={highpass},lowpass=f={lowpass},volume={cue.stock_db}dB,"
        f"afade=t=in:d=0.002,afade=t=out:st={cue.fade_start}:d={cue.fade_end-cue.fade_start:.3f}[stock];"
        f"[original][stock]amix=inputs=2:duration=longest:normalize=0,"
        f"apad=whole_len={frames},atrim=end_sample={frames}[cue]"
    )
    pcm = subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-filter_complex_threads", "1",
        "-threads", "1", "-i", str(original), "-threads", "1", "-i", str(stock),
        "-filter_complex", filters, "-map", "[cue]", "-threads", "1",
        "-ac", str(CHANNELS), "-ar", str(RATE), "-f", "s16le", "pipe:1",
    ])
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
        for source in (stock_dir / f"audiostock_{cue.stock_id}.wav", original_dir / f"{cue.name}.wav"):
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
