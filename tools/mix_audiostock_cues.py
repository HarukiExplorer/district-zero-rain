"""Edit licensed Audiostock recordings into the game's timed effects."""

import argparse
from array import array
from dataclasses import dataclass
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

from guardian_wreck_mix import render_wrecks


RATE = 48000
MP3_MASTERS = {41969, 1141775, 1272981, 1531650, 884849}


@dataclass(frozen=True)
class Take:
    stock_id: int
    start: float
    duration: float
    gain_db: float = 0
    at: float = 0
    speed: float = 1
    pan: float = 0
    band: tuple[int, int] = (40, 12500)
    attack: float = .002
    release: float = .020

    def source(self, directory: Path) -> Path:
        extension = "mp3" if self.stock_id in MP3_MASTERS else "wav"
        return directory / f"audiostock_{self.stock_id}.{extension}"


@dataclass(frozen=True)
class Cue:
    name: str
    duration: float
    rms_db: float
    peak_db: float
    layers: tuple[Take, ...]


def cue(name, duration, rms_db, peak_db, *layers):
    return Cue(name, duration, rms_db, peak_db, layers)


# `start` reads seconds on the master; `at` places the cut after the game event.
# RMS follows the production mix so a rapid-fire cue stays below a warning.
CUES = (
    # Hull materials. Rivet and seam alternate in normal play; a third sound
    # shouldn't suddenly appear when the last shot and a shield hit coincide.
    cue("armor-rivet", .085, -23, -8,
        Take(543198, .045, .059, band=(550, 7300), release=.017),
        Take(740593, .152, .071, -3, at=.007, band=(580, 4700))),
    cue("armor-seam", .096, -23, -8,
        Take(740593, .601, .086, band=(300, 5400)),
        Take(543198, .067, .053, -5, at=.006, speed=.91, band=(430, 3300))),
    cue("armor-plate", .142, -22, -7,
        Take(1235973, .025, .14, band=(170, 5400), release=.052),
        Take(543198, .054, .072, -6, at=.013, band=(630, 4900))),
    cue("armor-boss", .183, -19, -5,
        Take(1091526, .052, .18, band=(65, 490), release=.053),
        Take(1235973, .016, .137, -2, band=(310, 4600)),
        Take(458033, .113, .108, -4, at=.028, speed=.83, band=(330, 2000), release=.046)),
    cue("shield-deflect", .117, -22, -9,
        Take(68471, .108, .111, speed=1.16, band=(950, 7200), release=.042)),
    # Nagi's two close-set barrels, Kohaku's left/right rack, and Shion's
    # sustained needle each have a different body. Focus changes the spacing.
    cue("pulse", .092, -25, -12,
        Take(326830, .115, .081, band=(390, 4900), pan=-.15, release=.032),
        Take(326830, .137, .067, -3, at=.012, speed=.94, pan=.23, band=(680, 5300)),
        Take(1141091, .009, .042, -7, band=(1600, 6800))),
    cue("pulse-focused", .072, -25, -13,
        Take(326830, .152, .069, speed=1.16, band=(610, 5600), release=.024),
        Take(1141091, .020, .044, -5, at=.005, band=(1300, 5800))),
    cue("fan-discharge", .104, -25, -11,
        Take(1296247, .121, .096, pan=-.30, band=(240, 5600), release=.028),
        Take(372202, .056, .090, -3, at=.012, pan=.34, band=(110, 1900))),
    cue("fan-focused", .087, -25, -12,
        Take(1296247, .158, .084, speed=1.12, pan=-.09, band=(470, 4700)),
        Take(372202, .053, .057, -5, at=.006, pan=.09, band=(160, 1400))),
    cue("seeker-carrier", .093, -26, -13,
        Take(1154351, .018, .091, band=(420, 6500), release=.025),
        Take(1703610, .119, .042, -9, band=(1400, 6100))),
    cue("seeker-focused", .079, -28, -15,
        Take(1154351, .064, .077, speed=1.23, band=(630, 7100), release=.023)),
    # Threats share neither the player weapon's body nor its stereo placement.
    cue("enemy-needle", .109, -29, -15,
        Take(13285, .045, .105, speed=1.07, band=(1450, 7800), release=.041)),
    cue("enemy-fan", .152, -28, -15,
        Take(1296247, .139, .14, speed=.83, pan=-.15, band=(420, 3100), release=.042),
        Take(372202, .061, .10, -8, at=.027, pan=.26, band=(190, 1600))),
    cue("enemy-ring", .197, -28, -14,
        Take(457926, .131, .194, band=(840, 6800), release=.044)),
    cue("boss-salvo", .191, -25, -11,
        Take(41969, .104, .185, band=(180, 4900), release=.065),
        Take(1123626, .016, .146, -5, band=(62, 950), release=.055)),
    cue("boss-spiral", .217, -24, -10,
        Take(458033, .129, .199, pan=-.32, band=(110, 2300), release=.053),
        Take(457926, .139, .177, -4, at=.028, pan=.36, band=(1050, 5900), release=.045)),
    cue("curtain-release", .233, -27, -12,
        Take(1049758, .051, .23, band=(70, 3300), release=.079),
        Take(423657, .120, .105, -9, band=(720, 4600))),
    cue("raven-wingbanks", .205, -27, -11,
        Take(326831, .112, .146, pan=-.36, band=(450, 5900), release=.044),
        Take(326831, .232, .15, -2, at=.052, pan=.42, speed=1.15, band=(610, 6500), release=.059)),
    cue("reverb-transmit", .238, -27, -9,
        Take(752901, .231, .136, band=(980, 6800), release=.038),
        Take(1703610, .122, .093, -3, at=.082, pan=.30, band=(1750, 6000)),
        Take(752901, .321, .068, -6, at=.155, pan=-.28, band=(1500, 4300))),
    cue("tide-pressure", .230, -26, -12,
        Take(1531650, .371, .22, band=(63, 1500), release=.071),
        Take(1460597, .025, .151, -4, at=.014, band=(740, 5200), release=.063)),
    # Bomb timings follow the game's different strike schedules.
    cue("bomb-rail", .680, -20, -3,
        Take(1619555, .012, .65, band=(38, 6900), release=.18),
        Take(1630695, .002, .22, -8, at=.007, band=(1380, 7200), release=.085)),
    cue("bomb-fan-rack", .190, -21, -5,
        Take(740593, .143, .153, band=(410, 6700)),
        Take(740593, .606, .102, -3, at=.049, pan=.27, band=(510, 5100))),
    cue("bomb-fan-center", .360, -20, -6,
        Take(1272981, .018, .354, band=(48, 4000), release=.113),
        Take(543198, .055, .075, -6, band=(750, 5700))),
    cue("bomb-fan-wings", .360, -18, -4,
        Take(1496937, .001, .321, pan=-.31, band=(80, 3900), release=.108),
        Take(1272981, .031, .304, -4, at=.036, pan=.38, band=(160, 3100), release=.103)),
    cue("bomb-echo-query", .170, -20, -5,
        Take(1703610, .120, .16, speed=.93, band=(900, 7100), release=.060)),
    cue("bomb-echo-link-1", .240, -22, -8,
        Take(1703610, .118, .209, speed=.91, pan=-.27, band=(690, 5900), release=.068)),
    cue("bomb-echo-link-2", .240, -21, -7,
        Take(1703610, .123, .195, speed=1.12, pan=.25, band=(840, 6900), release=.065)),
    cue("bomb-echo-link-3", .240, -21, -7,
        Take(1703610, .116, .186, speed=1.38, band=(980, 7600), release=.065),
        Take(1141091, .009, .061, -8, at=.026, band=(2000, 7100))),
    # A new observatory mark can arrive only 0.7 s before the next shot.
    # Keep both movements of each instrument inside that shorter warning.
    cue("extra-focus", .452, -19.5, -5,
        Take(199904, .097, .145, band=(420, 6200), release=.022),
        Take(199904, .639, .170, at=.254, band=(420, 6200), release=.032)),
    cue("extra-gear", .602, -18, -4.5,
        Take(1697389, .410, .364, band=(105, 4100), release=.048),
        Take(1697389, 1.013, .274, at=.321, band=(95, 4600), attack=.012, release=.044)),
    # The first falling ring has its own metal impact before the reactor bursts.
    cue("extra-ring-fall", .829, -16, -3,
        Take(814089, .008, .803, speed=.91, band=(90, 6600), release=.124)),
    cue("extend", .738, -20, -5,
        Take(1071583, .016, .724, band=(280, 5300), release=.112)),
    cue("bomb-reload", .353, -20, -5.5,
        Take(823743, .037, .310, band=(210, 5900), release=.046)),
    cue("dawn-siren", 2.650, -24, -10,
        Take(108078, .26, 2.650, band=(180, 2100), attack=.21, release=.68)),
    # Small dry menu controls can repeat without obscuring the page-turn sound.
    cue("menu-step", .062, -34, -15,
        Take(400840, .106, .056, band=(600, 6300), release=.018),
        Take(740593, .158, .039, -10, at=.003, speed=1.22, band=(510, 3100), release=.014)),
    cue("menu-confirm", .185, -20, -6,
        Take(1235973, .036, .171, band=(230, 5700), release=.050),
        Take(400840, .104, .075, -5, at=.017, band=(1100, 5200))),
    cue("menu-back", .144, -23, -8,
        Take(740593, .147, .141, speed=.86, band=(290, 4200), release=.045)),
    cue("hold", .220, -27, -15,
        Take(400840, .104, .086, band=(480, 4400)),
        Take(740593, .603, .121, -6, at=.045, speed=.77, band=(330, 2500), release=.036)),
    cue("resume", .220, -27, -13,
        Take(400840, .105, .081, speed=1.16, band=(850, 6800)),
        Take(1703610, .120, .131, -7, at=.048, speed=1.12, band=(1400, 5800), release=.052)),
    # A radio transmission opens a squelch, delivers the signal and closes it.
    cue("signal", .750, -27, -10,
        Take(752901, .179, .126, band=(850, 5100)),
        Take(1703610, .109, .18, -1, at=.092, speed=.88, band=(720, 5300)),
        Take(1703610, .117, .23, -1, at=.302, speed=1.12, band=(810, 5600), release=.074),
        Take(752901, .321, .111, -7, at=.518, band=(850, 3000), release=.056)),
    cue("carriage-receiver", .640, -24, -8,
        Take(400840, .105, .064, -5, band=(820, 5000)),
        Take(752901, .123, .369, at=.041, band=(550, 6600), release=.093),
        Take(1703610, .112, .181, at=.125, speed=.84, band=(790, 5400)),
        Take(1703610, .125, .147, -1, at=.342, speed=1.1, band=(920, 5200))),
    cue("transmission", 1.190, -22, -7,
        Take(752901, .181, .188, -2, band=(780, 5900), release=.045),
        Take(900675, .018, .743, at=.086, band=(310, 6600), release=.212),
        Take(1703610, .104, .301, -4, at=.491, speed=1.18, band=(870, 6100), release=.106),
        Take(752901, .291, .127, -7, at=.899, band=(910, 4100), release=.065)),
    cue("blackout", 1.070, -25, -11,
        Take(1496937, .014, .925, speed=.79, band=(50, 2300), release=.295),
        Take(752901, .273, .169, -3, at=.338, band=(950, 3600), release=.062)),
    cue("practice-lock", .420, -24, -9,
        Take(400840, .104, .076, -4, band=(540, 5100)),
        Take(1141775, .084, .334, at=.050, band=(640, 6400), release=.090)),
    cue("phase-decoded", .615, -22, -8,
        Take(400840, .106, .069, -2, band=(720, 5900)),
        Take(900676, .015, .485, at=.046, band=(390, 6500), release=.139)),
    # The two contacts close inside the passing car. Keep them off the wing wreck's low end.
    cue("carriage-contactor", .275, -22, -7,
        Take(740593, .144, .112, speed=.92, pan=-.23, band=(660, 5200), release=.030),
        Take(740593, .603, .088, -3, at=.154, speed=1.15, pan=-.20, band=(1150, 6700), release=.028)),
    cue("power-coupler", .430, -19, -6,
        Take(900674, .001, .424, band=(320, 8300), release=.098),
        Take(400840, .106, .053, -7, band=(820, 6800))),
    cue("power-overflow", .230, -22, -8,
        Take(900675, .057, .216, speed=1.19, band=(880, 7300), release=.063)),
    # A graze is air across the canopy. The ascending chain layers grow out
    # of that same pass; the confirmation only sounds once its tier changes.
    cue("near-miss", .236, -29, -15,
        Take(995620, .139, .232, speed=1.22, band=(850, 7200), attack=.005, release=.081)),
    cue("slipstream-2", .300, -27, -11,
        Take(995620, .115, .295, band=(510, 6500), attack=.006, release=.103),
        Take(1703610, .133, .124, -7, at=.057, speed=.87, band=(790, 4000))),
    cue("slipstream-3", .322, -25, -10,
        Take(995620, .129, .315, band=(440, 6800), attack=.005, release=.106),
        Take(1703610, .126, .137, -5, at=.068, speed=1.09, band=(960, 4700))),
    cue("slipstream-4", .344, -24, -10,
        Take(995620, .135, .333, band=(370, 7200), attack=.005, release=.115),
        Take(1703610, .122, .148, -4, at=.083, speed=1.34, band=(1130, 5700))),
    cue("canopy-strike", .148, -20, -5,
        Take(543198, .039, .106, band=(790, 7200)),
        Take(1235973, .019, .131, -3, speed=1.08, band=(240, 4700), release=.039)),
    cue("pressure-reversal", .620, -22, -6,
        Take(1531650, .302, .566, band=(55, 3400), release=.180),
        Take(1460614, .027, .370, -4, at=.067, band=(610, 6300), release=.140)),
    cue("breach", .590, -23, -6,
        Take(1091526, .021, .577, band=(55, 2450), release=.178),
        Take(1630695, .002, .309, -2, band=(1030, 7100), release=.089)),
    cue("shatter", .270, -26, -11,
        Take(1157322, .024, .242, band=(660, 7400), release=.071),
        Take(1272981, .024, .208, -3, speed=1.15, band=(85, 2200), release=.071),
        Take(543198, .047, .088, -8, at=.013, band=(620, 5900)),
        Take(518465, .734, .065, -5, at=.075, pan=.14, band=(1100, 6600), release=.023)),
    cue("overload", 1.180, -19, -4,
        Take(1123626, .009, 1.17, band=(38, 4900), release=.226),
        Take(884849, .070, 1.05, -3, at=.048, band=(100, 6300), release=.201)),
    cue("reactor-trip", .360, -24, -7,
        Take(740593, .146, .167, band=(410, 6200)),
        Take(752901, .188, .226, -2, at=.043, band=(1350, 7200), release=.066)),
    cue("hull-rupture", .770, -19, -4,
        Take(167276, .001, .76, band=(49, 3350), release=.175),
        Take(1630695, .001, .522, -2, at=.026, band=(780, 7400), release=.146),
        Take(518465, .920, .323, -2, at=.305, pan=.27, band=(690, 6900), release=.104)),
    cue("disengage", .710, -21, -6,
        Take(995620, .106, .687, speed=.87, band=(120, 6000), release=.201),
        Take(740593, .145, .137, -2, at=.012, band=(510, 5000))),
    # Signature warnings keep their individual rhythms as well as their timbres.
    cue("redline", .620, -25, -12,
        Take(1235973, .022, .146, band=(110, 2700)),
        Take(423657, .102, .176, -3, at=.075, speed=.85, band=(750, 4200)),
        Take(423657, .111, .216, -2, at=.273, speed=.98, band=(850, 4900), release=.080)),
    cue("curtain-coils", .550, -21, -8,
        Take(423657, .103, .530, band=(490, 6400), release=.094),
        Take(326831, .094, .281, -7, at=.138, band=(340, 2800), attack=.031, release=.093)),
    cue("crossing-bell", .505, -21, -8,
        Take(1110405, .001, .274, band=(310, 6000), release=.089),
        Take(1110405, .008, .273, -1, at=.197, speed=.95, band=(290, 5700), release=.090)),
    cue("wire-tension", .492, -24, -7,
        Take(740593, .143, .246, band=(430, 6200), release=.063),
        Take(423657, .165, .350, -4, at=.102, band=(920, 6700), attack=.026, release=.112)),
    cue("relay-triplet", .563, -26, -11,
        Take(752901, .212, .097, pan=-.19, band=(920, 5100)),
        Take(752901, .244, .103, -1, at=.154, speed=1.08, pan=.20, band=(1100, 5800)),
        Take(752901, .263, .131, at=.313, speed=.91, band=(780, 5200)),
        Take(1703610, .115, .085, at=.009, speed=.88, band=(700, 3600)),
        Take(1703610, .118, .098, at=.163, speed=1.03, band=(820, 4100)),
        Take(1703610, .121, .135, at=.321, speed=1.21, band=(900, 4700))),
    cue("relay-cutoff", .295, -23, -7,
        Take(752901, .249, .175, band=(770, 6300), release=.034),
        Take(740593, .144, .111, -1, at=.116, band=(380, 3900))),
    cue("carrier-beat", .574, -24, -10,
        Take(752901, .211, .196, pan=-.16, band=(650, 5700), release=.061),
        Take(1703610, .122, .121, -2, at=.148, speed=.89, band=(750, 5200)),
        Take(752901, .260, .175, -1, at=.309, pan=.20, band=(980, 5200), release=.065)),
    cue("return-scan", .631, -23, -10,
        Take(1703610, .108, .188, pan=-.25, band=(850, 6200), release=.065),
        Take(1703610, .115, .255, at=.244, speed=.79, pan=.29, band=(630, 4800), release=.083)),
    cue("valve-intake", .584, -23, -10,
        Take(740593, .590, .128, -1, band=(510, 5100)),
        Take(1460614, .020, .528, at=.026, speed=.88, band=(190, 4200), release=.135),
        Take(1531650, .334, .409, -4, at=.065, band=(85, 1300), release=.129)),
    cue("valve-unlock", .365, -23, -7,
        Take(740593, .146, .135, band=(400, 5600)),
        Take(1460595, .008, .309, -2, at=.020, band=(280, 5300), release=.106)),
    cue("valve-strike", .122, -19, -5,
        Take(1235973, .037, .119, band=(370, 5700)),
        Take(1460597, .026, .092, -2, at=.012, band=(940, 6700))),
    cue("spring-head", .629, -22, -10,
        Take(1460597, .039, .312, band=(280, 6200), release=.089),
        Take(1460614, .007, .406, -2, at=.153, speed=.86, band=(130, 4600), release=.141)),
    cue("vortex-intake", .681, -22, -10,
        Take(1531650, .262, .634, band=(60, 2900), release=.153),
        Take(1460596, .082, .460, -4, at=.099, band=(380, 5200), release=.136)),
    cue("register-seal", .571, -21, -6,
        Take(1235973, .027, .146, band=(220, 4900)),
        Take(126603, .002, .507, -3, at=.035, speed=.86, band=(360, 6600), release=.151)),
    cue("rose-glass", .719, -20, -7,
        Take(126603, .005, .679, speed=1.12, pan=-.19, band=(480, 8200), release=.163),
        Take(126603, .015, .419, -5, at=.181, speed=.91, pan=.29, band=(690, 5900), release=.129)),
    cue("type-register", .521, -23, -8,
        Take(400840, .106, .059, band=(860, 6400)),
        Take(400840, .108, .067, -3, at=.087, speed=.88, band=(660, 4800)),
        Take(740593, .143, .182, at=.269, band=(370, 4900), release=.055)),
)


def render(ffmpeg: str, cue: Cue, stock_dir: Path, target: Path) -> None:
    inputs, filters, tracks = [], [], []
    frames = round(cue.duration * RATE)
    for i, layer in enumerate(cue.layers):
        if layer.start < 0 or layer.duration <= 0 or layer.at < 0 or layer.at + layer.duration > cue.duration + .001:
            raise ValueError(f"Invalid edit in {cue.name}: {layer}")
        # Apply the attack and release after changing speed; event timing is
        # always expressed in seconds of game time, including delayed replies.
        inputs.extend(["-threads", "1", "-i", str(layer.source(stock_dir))])
        highpass, lowpass = layer.band
        label = f"[take{i}]"
        release = min(layer.duration / 2, layer.release)
        filters.append(
            f"[{i}:a]atrim=start={layer.start}:duration={layer.duration * layer.speed:.6f},asetpts=PTS-STARTPTS,"
            f"aresample={RATE},aformat=sample_fmts=fltp:channel_layouts=stereo,"
            f"asetrate={round(RATE * layer.speed)},aresample={RATE},"
            f"highpass=f={highpass},lowpass=f={lowpass},stereotools=balance_out={layer.pan},"
            f"volume={layer.gain_db}dB,afade=t=in:d={layer.attack},"
            f"afade=t=out:st={layer.duration - release:.6f}:d={release},adelay={round(1000 * layer.at)}:all=1{label}"
        )
        tracks.append(label)
    filters.append("".join(tracks) + f"amix=inputs={len(tracks)}:duration=longest:normalize=0,"
                   f"apad=whole_len={frames},atrim=end_sample={frames}[mix]")
    pcm = subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-filter_complex_threads", "1", *inputs,
        "-filter_complex", ";".join(filters), "-map", "[mix]", "-threads", "1",
        "-ac", "2", "-ar", str(RATE), "-f", "f32le", "pipe:1",
    ])
    samples = array("f")
    samples.frombytes(pcm)
    if sys.byteorder != "little":
        samples.byteswap()
    if len(samples) != frames * 2 or not any(samples):
        raise ValueError(f"Empty or truncated recording for {cue.name}")
    # A switch or radio contact can contain a very short spike. Leave the
    # body audible under music without clipping that spike or changing stereo.
    rms = math.sqrt(sum(s * s for s in samples) / len(samples))
    peak = max(abs(s) for s in samples)
    peak_limit = 10 ** (cue.peak_db / 20)
    gain = min(10 ** (cue.rms_db / 20) / rms, (peak_limit / peak) * 2.82)
    if peak * gain > peak_limit:
        # Stereo-linked 1ms blocks; anticipate peaks and recover over their tails.
        block = 2 * (RATE // 1000)
        levels = []
        for offset in range(0, len(samples), block):
            maximum = max(abs(s) for s in samples[offset:offset + block])
            levels.append(min(gain, peak_limit / maximum) if maximum else gain)
        for i in range(len(levels) - 2, -1, -1):
            levels[i] = min(levels[i], levels[i + 1] * 1.18)
        for i in range(1, len(levels)):
            levels[i] = min(levels[i], levels[i - 1] * 1.045)
        for i, level in enumerate(levels):
            offset = i * block
            start = min(level, levels[max(0, i - 1)])
            end = min(level, levels[min(len(levels) - 1, i + 1)])
            for j in range(0, min(block, len(samples) - offset), 2):
                scale = start + (end - start) * j / block
                samples[offset + j] *= scale
                samples[offset + j + 1] *= scale
        gain = 1.
    converted = array("h", (round(s * gain * 32767) for s in samples))
    if sys.byteorder != "little":
        converted.byteswap()
    with wave.open(str(target), "wb") as wav:
        wav.setparams((2, 2, RATE, frames, "NONE", ""))
        wav.writeframes(converted.tobytes())


def main() -> None:
    from flight_foley import FOLEY_NAMES, render_flight_foley

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stock-dir", required=True, type=Path, help="Directory of licensed Audiostock masters")
    parser.add_argument("--output-dir", required=True, type=Path, help="Local cue folder outside the game repository")
    # Kept for existing local build commands. Effects now use stock masters exclusively.
    parser.add_argument("--original-dir", type=Path, help=argparse.SUPPRESS)
    parser.add_argument("--ffmpeg", default="ffmpeg", help="Path to FFmpeg")
    parser.add_argument("--cue", action="append", choices=[*(c.name for c in CUES), *FOLEY_NAMES],
                        help="Render a single named effect (repeatable); the full set includes boss defeats")
    args = parser.parse_args()
    stock_dir = args.stock_dir.resolve()
    output_dir = args.output_dir.resolve()
    repository = Path(__file__).resolve().parents[1]
    if output_dir == stock_dir or output_dir.is_relative_to(repository):
        parser.error("Choose a local output directory separate from the masters and the repository.")
    cues = [c for c in CUES if not args.cue or c.name in args.cue]
    foley = set(FOLEY_NAMES) if not args.cue else set(args.cue).intersection(FOLEY_NAMES)
    for source in {take.source(stock_dir) for c in cues for take in c.layers}:
        if not source.is_file():
            parser.error(f"Missing licensed recording: {source}")
    output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output_dir, prefix=".cue-mix-") as temp:
        staging = Path(temp)
        for c in cues:
            render(args.ffmpeg, c, stock_dir, staging / f"{c.name}.wav")
        names = [f"{c.name}.wav" for c in cues]
        if not args.cue:
            names.extend(render_wrecks(args.ffmpeg, staging, staging))
        if foley:
            names.extend(render_flight_foley(args.ffmpeg, stock_dir, staging, foley))
        for name in names:
            (staging / name).replace(output_dir / name)
            print(output_dir / name)


if __name__ == "__main__":
    main()
