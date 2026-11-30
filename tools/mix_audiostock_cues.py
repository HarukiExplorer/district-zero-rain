"""Add locally licensed accents to the game's publicly shipped combat cues."""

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
class StockLayer:
    stock_id: int
    gain_db: float
    trim_start: float
    fade_start: float
    fade_end: float
    band: tuple[int, int]
    extension: str = "wav"

    def source(self, directory: Path) -> Path:
        return directory / f"audiostock_{self.stock_id}.{self.extension}"


@dataclass(frozen=True)
class Cue:
    name: str
    duration: float
    public_gain_db: float
    layers: tuple[StockLayer, ...]


# The game's public WAVs include the centred shell and coil resonances. These
# optional stereo accents come from locally licensed masters. For the pickup,
# leave some room beneath the bright accent by turning down the original chime.
CUES = (
    Cue("shatter", .270, 0,
        (StockLayer(1157322, -16.8, .024, .140, .255, (650, 7200)),)),
    Cue("overload", 1.18, -2.5,
        (StockLayer(1123626, -6.2, .009, .60, 1.17, (38, 3800)),
         StockLayer(884849, -11.0, .110, .42, 1.04, (95, 5300), "mp3"))),
    Cue("reactor-trip", .36, -2,
        (StockLayer(752901, -8.2, .102, .077, .155, (1700, 7400)),
         StockLayer(740593, -7.0, .127, .085, .210, (550, 5300)))),
    Cue("hull-rupture", .77, -2,
        (StockLayer(167276, -6.4, .006, .31, .74, (55, 1900)),
         StockLayer(1630695, -10.4, 0, .19, .51, (1100, 6600)))),
    Cue("disengage", .71, -1,
        (StockLayer(995620, -7.2, .095, .36, .70, (90, 3500)),
         StockLayer(740593, -11.3, .132, .07, .15, (650, 4500)))),
    Cue("power-coupler", .430, -3.0,
        (StockLayer(900674, -7.8, 0, .225, .430, (850, 6900)),)),
    Cue("curtain-coils", .550, 0,
        (StockLayer(423657, -12.9, .085, .335, .395, (630, 4200)),)),
    Cue("seeker-carrier", .093, 0,
        (StockLayer(1154351, -20.2, 0, .043, .080, (410, 4500)),)),
    Cue("seeker-focused", .079, -1.0,
        (StockLayer(1154351, -24.0, .075, .019, .052, (680, 3150)),)),
    Cue("boss-salvo", .191, -.6,
        (StockLayer(41969, -13.0, .104, .083, .172, (225, 3700), "mp3"),
         StockLayer(1123626, -12.5, .015, .064, .141, (75, 900)))),
    # Keep the original attack envelopes. Kohaku's next fan strike arrives
    # eight frames after the centre hit, and Shion's first link after three.
    Cue("bomb-rail", .680, -.8,
        (StockLayer(1619555, -8.4, .012, .220, .535, (40, 3200)),)),
    Cue("bomb-fan-rack", .190, -.5,
        (StockLayer(740593, -4.8, .126, .052, .101, (650, 5500)),)),
    Cue("bomb-fan-center", .360, -.7,
        (StockLayer(1272981, -9.0, .002, .085, .218, (50, 1150), "mp3"),)),
    Cue("bomb-echo-query", .170, -.4,
        (StockLayer(1703610, -3.6, .113, .035, .082, (1600, 7200)),)),
    Cue("reverb-transmit", .238, -.4,
        (StockLayer(752901, -2.5, .135, .080, .174, (1700, 7200)),)),
    Cue("tide-pressure", .230, -.5,
        (StockLayer(1531650, -13.2, .375, .084, .188, (65, 1120), "mp3"),)),
    Cue("enemy-needle", .109, -.4,
        (StockLayer(13285, -10.8, .015, .028, .068, (1750, 6900)),)),
    Cue("enemy-fan", .152, -.6,
        (StockLayer(1296247, -9.6, .104, .064, .120, (400, 3600)),)),
    Cue("enemy-ring", .197, -.5,
        (StockLayer(457926, -15.4, .128, .075, .150, (1150, 4400)),)),
    Cue("raven-wingbanks", .205, -.4,
        (StockLayer(326831, -7.4, .030, .082, .166, (720, 6250)),)),
    # A low resonant layer and a brighter return mark the two opposing spirals.
    Cue("boss-spiral", .217, -.5,
        (StockLayer(458033, -11.8, .140, .102, .195, (75, 2100)),
         StockLayer(457926, -13.2, .145, .112, .195, (1000, 5200)))),
    Cue("curtain-release", .233, -.5,
        (StockLayer(1049758, -12.1, .026, .091, .196, (95, 1350)),)),
)


def render(ffmpeg: str, cue: Cue, original_dir: Path, stock_dir: Path, target: Path) -> None:
    frames = round(cue.duration * RATE)
    stereo = f"aresample={RATE},aformat=sample_fmts=fltp:channel_layouts=stereo"
    inputs = ["-threads", "1", "-i", str(original_dir / f"{cue.name}.wav")]
    filters = [f"[0:a]{stereo},volume={cue.public_gain_db}dB[game]"]
    tracks = ["[game]"]
    for index, layer in enumerate(cue.layers, start=1):
        inputs += ["-threads", "1", "-i", str(layer.source(stock_dir))]
        highpass, lowpass = layer.band
        label = f"[stock{index}]"
        filters.append(
            f"[{index}:a]atrim=start={layer.trim_start}:duration={layer.fade_end},asetpts=PTS-STARTPTS,"
            f"{stereo},highpass=f={highpass},lowpass=f={lowpass},volume={layer.gain_db}dB,"
            f"afade=t=in:d=0.002,afade=t=out:st={layer.fade_start}:d={layer.fade_end-layer.fade_start:.3f}{label}"
        )
        tracks.append(label)
    filters.append(
        "".join(tracks) + f"amix=inputs={len(tracks)}:duration=longest:normalize=0,"
        f"apad=whole_len={frames},atrim=end_sample={frames}[cue]"
    )
    pcm = subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-filter_complex_threads", "1", *inputs,
        "-filter_complex", ";".join(filters), "-map", "[cue]", "-threads", "1",
        "-ac", str(CHANNELS), "-ar", str(RATE), "-f", "s16le", "pipe:1",
    ])
    if len(pcm) != frames * CHANNELS * SAMPLE_BYTES:
        raise RuntimeError(f"Unexpected decoded length for {cue.name}")
    with wave.open(str(target), "wb") as wav:
        wav.setparams((CHANNELS, SAMPLE_BYTES, RATE, frames, "NONE", ""))
        wav.writeframes(pcm)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock-dir", required=True, type=Path, help="Folder containing licensed Audiostock downloads")
    parser.add_argument("--original-dir", required=True, type=Path, help="Folder containing the public game cues (Assets/Audio)")
    parser.add_argument("--output-dir", required=True, type=Path, help="Local cue folder outside the game repository")
    parser.add_argument("--ffmpeg", default="ffmpeg", help="Path to the FFmpeg executable")
    parser.add_argument("--cue", action="append", choices=[cue.name for cue in CUES],
                        help="Build only this cue (repeatable). By default, build all cues.")
    args = parser.parse_args()
    stock_dir = args.stock_dir.resolve()
    original_dir = args.original_dir.resolve()
    output_dir = args.output_dir.resolve()
    repository = Path(__file__).resolve().parents[1]
    if output_dir == stock_dir or output_dir == original_dir or output_dir.is_relative_to(repository):
        parser.error("Use a local output directory outside the source directories and the game repository.")
    cues = [cue for cue in CUES if not args.cue or cue.name in args.cue]
    for cue in cues:
        sources = [original_dir / f"{cue.name}.wav"]
        sources.extend(layer.source(stock_dir) for layer in cue.layers)
        for source in sources:
            if not source.is_file():
                parser.error(f"Missing audio source: {source}")

    output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output_dir, prefix=".cue-mix-") as staging:
        for cue in cues:
            render(args.ffmpeg, cue, original_dir, stock_dir, Path(staging) / f"{cue.name}.wav")
        for cue in cues:
            name = f"{cue.name}.wav"
            (Path(staging) / name).replace(output_dir / name)
            print(output_dir / name)


if __name__ == "__main__":
    main()
