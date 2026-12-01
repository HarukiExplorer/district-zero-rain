"""Mix locally licensed Audiostock layers with the game's original effects."""

import argparse
from array import array
from dataclasses import dataclass
from pathlib import Path
import subprocess
import tempfile
import wave
from guardian_wreck_mix import render_wrecks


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
    # Rapid hits end before the next impact cooldown. The lower resonances grow
    # with hull mass; the compact upper-band shield tick stays distinct from damage.
    Cue("armor-rivet", .085, -2.6,
        (StockLayer(740593, -6.8, .146, .031, .082, (700, 5400)),
         StockLayer(543198, -12.5, .066, .022, .056, (210, 2250)))),
    Cue("armor-seam", .096, -2.6,
        (StockLayer(740593, -7.4, .604, .033, .088, (550, 5100)),
         StockLayer(543198, -12.0, .055, .024, .065, (240, 2800)))),
    Cue("armor-plate", .142, -2.0,
        (StockLayer(1235973, -8.3, .027, .047, .139, (170, 3800)),
         StockLayer(543198, -8.0, .063, .031, .084, (570, 4300)))),
    Cue("armor-boss", .183, -2.8,
        (StockLayer(1091526, -9.8, .050, .072, .181, (65, 510)),
         StockLayer(1235973, -7.2, .032, .056, .139, (430, 3800)))),
    Cue("shield-deflect", .117, -3.0,
        (StockLayer(68471, -10.5, .096, .045, .116, (1150, 4900)),)),
    # Nagi's paired guns retain a short electric snap. Kohaku's wider spread
    # has a roomier mechanical report; both focused shots end earlier.
    Cue("pulse", .092, -2.5,
        (StockLayer(326830, -10.0, .101, .034, .089, (700, 4600)),)),
    Cue("pulse-focused", .072, -2.6,
        (StockLayer(326830, -11.2, .139, .021, .069, (950, 4100)),)),
    Cue("fan-discharge", .104, -1.9,
        (StockLayer(1296247, -8.0, .120, .041, .103, (350, 4900)),
         StockLayer(372202, -12.0, .055, .026, .082, (150, 1000)))),
    Cue("fan-focused", .087, -2.0,
        (StockLayer(1296247, -9.0, .157, .025, .086, (590, 4200)),)),
    Cue("bomb-fan-wings", .360, -1.4,
        (StockLayer(1496937, -11.6, .005, .087, .297, (80, 2600)),)),
    # Each relay answers the previous one at a different pitch in the original.
    # Use progressively later slices of a single pulse beneath those three notes.
    Cue("bomb-echo-link-1", .240, -1.8,
        (StockLayer(1703610, -7.3, .110, .053, .163, (900, 5500)),)),
    Cue("bomb-echo-link-2", .240, -1.8,
        (StockLayer(1703610, -7.2, .145, .064, .179, (1120, 5900)),)),
    Cue("bomb-echo-link-3", .240, -1.8,
        (StockLayer(1703610, -6.2, .180, .078, .205, (1350, 6300)),)),
    # Keep the game's timing for radio calls, the graze ladder, and emergency alerts.
    Cue("signal", .750, -.4,
        (StockLayer(752901, -4.2, .130, .078, .190, (1350, 5800)),)),
    Cue("redline", .620, -.6,
        (StockLayer(1235973, -12.5, .012, .075, .232, (120, 1100)),)),
    Cue("transmission", 1.190, -.2,
        (StockLayer(752901, -5.4, .214, .100, .260, (1050, 6200)),)),
    Cue("blackout", 1.070, -.5,
        (StockLayer(1496937, -11.5, .113, .210, .675, (55, 385)),)),
    Cue("hold", .220, -.3,
        (StockLayer(400840, -1.0, .110, .032, .084, (500, 3950)),)),
    Cue("resume", .220, -.3,
        (StockLayer(400840, -.5, .110, .036, .090, (950, 6200)),)),
    # A dry detent can repeat without a tail; the deeper switch seats on confirm.
    # The return uses a separate sliding contact, leaving the pitch fall audible.
    Cue("menu-step", .062, -6.0,
        (StockLayer(400840, -3.0, .109, .019, .054, (730, 4850)),)),
    Cue("menu-confirm", .185, -3.0,
        (StockLayer(1235973, -4.0, .026, .060, .161, (230, 4200)),)),
    Cue("menu-back", .144, -3.5,
        (StockLayer(740593, -4.0, .147, .046, .119, (420, 3500)),)),
    Cue("carriage-receiver", .640, -.4,
        (StockLayer(752901, -2.0, .144, .100, .236, (1850, 6100)),)),
    Cue("practice-lock", .420, -.5,
        (StockLayer(1141775, -4.5, .082, .057, .136, (550, 5400), "mp3"),)),
    Cue("power-overflow", .230, -.4,
        (StockLayer(740593, -6.0, .146, .043, .089, (1250, 7000)),)),
    Cue("near-miss", .236, -.1,
        (StockLayer(995620, -9.4, .115, .043, .130, (930, 5600)),)),
    Cue("slipstream-2", .300, -.3,
        (StockLayer(995620, -9.0, .112, .058, .163, (750, 4900)),)),
    Cue("slipstream-3", .322, -.3,
        (StockLayer(995620, -8.0, .135, .070, .182, (620, 5300)),)),
    Cue("slipstream-4", .344, -.3,
        (StockLayer(995620, -7.2, .147, .088, .204, (500, 5900)),)),
    Cue("canopy-strike", .148, -.7,
        (StockLayer(543198, -4.2, .043, .031, .081, (1150, 6700)),)),
    Cue("pressure-reversal", .620, -1.4,
        (StockLayer(1531650, -7.0, .292, .161, .405, (85, 1500), "mp3"),)),
    Cue("breach", .590, -1.0,
        (StockLayer(1091526, -11.5, .018, .115, .300, (100, 1180)),
         StockLayer(1630695, -11.0, .025, .055, .168, (1650, 6250)))),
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
    # One family per guardian: crossing bell, tensioned wire, relay, sluice and seal.
    Cue("crossing-bell", .505, -1.6,
        (StockLayer(1110405, -11.0, .010, .131, .307, (320, 4650)),)),
    Cue("wire-tension", .492, -1.6,
        (StockLayer(740593, -8.5, .144, .069, .185, (650, 5500)),
         StockLayer(423657, -13.0, .107, .211, .431, (1050, 6100)))),
    Cue("relay-triplet", .563, -1.3,
        (StockLayer(752901, -9.5, .130, .030, .112, (1000, 5750)),)),
    Cue("relay-cutoff", .295, -1.8,
        (StockLayer(740593, -7.4, .144, .040, .116, (440, 4200)),
         StockLayer(752901, -10.2, .191, .066, .138, (1160, 5600)))),
    Cue("phase-decoded", .615, -.9,
        (StockLayer(400840, -9.0, .112, .036, .081, (600, 4800)),)),
    Cue("valve-intake", .584, -1.3,
        (StockLayer(1460564, -8.0, .122, .200, .435, (200, 3450)),
         StockLayer(740593, -10.5, .607, .032, .110, (620, 4130)))),
    Cue("valve-unlock", .365, -2.0,
        (StockLayer(1460564, -9.2, .132, .155, .320, (320, 2750)),
         StockLayer(740593, -6.8, .144, .040, .107, (520, 4900)))),
    Cue("valve-strike", .122, -2.0,
        (StockLayer(1235973, -7.5, .031, .053, .119, (400, 4600)),
         StockLayer(543198, -12.0, .064, .033, .080, (850, 5200)))),
    Cue("register-seal", .571, -1.8,
        (StockLayer(126603, -13.0, .007, .240, .475, (310, 3950)),
         StockLayer(1235973, -11.0, .028, .040, .102, (290, 5000)))),
    Cue("carrier-beat", .574, -1.2,
        (StockLayer(752901, -12.0, .130, .055, .141, (1150, 5600)),)),
    Cue("return-scan", .631, -1.2,
        (StockLayer(1703610, -10.8, .113, .038, .105, (1400, 6200)),)),
    Cue("spring-head", .629, -1.1,
        (StockLayer(1460564, -8.3, .122, .180, .394, (240, 3400)),)),
    Cue("vortex-intake", .681, -1.5,
        (StockLayer(1531650, -8.8, .375, .165, .400, (80, 1600), "mp3"),)),
    Cue("rose-glass", .719, -1.4,
        (StockLayer(126603, -12.2, .007, .231, .438, (550, 4800)),)),
    Cue("type-register", .521, -1.2,
        (StockLayer(740593, -8.0, .144, .078, .157, (400, 4600)),
         StockLayer(400840, -10.1, .109, .051, .117, (1050, 5800)))),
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
    samples = array("h")
    samples.frombytes(pcm)
    if not any(samples) or min(samples) == -32768 or max(samples) == 32767:
        raise RuntimeError(f"Silent or clipped mix for {cue.name}")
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
        names = [f"{cue.name}.wav" for cue in cues]
        if not args.cue:
            names.extend(render_wrecks(args.ffmpeg, Path(staging), Path(staging)))
        for name in names:
            (Path(staging) / name).replace(output_dir / name)
            print(output_dir / name)


if __name__ == "__main__":
    main()
