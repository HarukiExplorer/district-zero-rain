"""Prepare cockpit airflow, the sluice signal and the cable release from local stock masters."""

from array import array
from math import cos, pi, sin, sqrt
from pathlib import Path
import subprocess
import wave


RATE = 48000
FOLEY_NAMES = ("gate-knocks", "flyby-draft", "canopy-wake", "slackline-snap")


def excerpt(ffmpeg: str, stock_dir: Path, stock_id: int, start: float, duration: float, filters: str) -> array:
    source = stock_dir / f"audiostock_{stock_id}.wav"
    data = subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-threads", "1", "-ss", str(start), "-i", str(source),
        "-t", str(duration), "-filter_threads", "1", "-af", filters, "-threads", "1",
        "-ac", "2", "-ar", str(RATE), "-f", "f32le", "pipe:1",
    ])
    samples = array("f")
    samples.frombytes(data)
    if len(samples) < round(RATE * duration) * 2 - 2:
        raise ValueError(f"{source.name}: the selected excerpt ends beyond the recording")
    return samples


def wrap_bed(samples: array, overlap: float) -> array:
    # Lay the end over the head and rotate the join inside the recording. Sample
    # -1 and sample 0 of the finished loop are consecutive in the original take.
    cross = round(overlap * RATE)
    end = len(samples) // 2 - cross
    if end <= cross:
        raise ValueError("A flight bed needs more than two overlap windows")
    result = samples[:end * 2]
    for frame in range(cross):
        phase = .5 * pi * frame / (cross - 1)
        tail_gain, head_gain = cos(phase), sin(phase)
        for channel in (0, 1):
            i = 2 * frame + channel
            result[i] = tail_gain * samples[2 * end + i] + head_gain * samples[i]
    return result


def write_cue(path: Path, samples: array, rms_db: float, peak_db: float) -> None:
    amount = sqrt(sum(sample * sample for sample in samples) / len(samples))
    if amount < .00001:
        raise ValueError(f"{path.name}: silent recording")
    peak = max(abs(sample) for sample in samples)
    scale = 32767 * min(10 ** (rms_db / 20) / amount, 10 ** (peak_db / 20) / peak)
    encoded = array("h", (round(sample * scale) for sample in samples))
    with wave.open(str(path), "wb") as output:
        output.setparams((2, 2, RATE, len(encoded) // 2, "NONE", ""))
        output.writeframes(encoded.tobytes())


def lay(target: array, samples: array, at: float, gain: float) -> None:
    start = 2 * round(at * RATE)
    for i in range(min(len(samples), len(target) - start)):
        target[start + i] += samples[i] * gain


def bed_pair(low: array, air: array, duration: float, upper_db: float) -> array:
    # The two physical recordings have different periods. Align the final loop
    # independently so no mechanical hit marks the game voice's rollover.
    def rms(samples: array) -> float:
        return sqrt(sum(x * x for x in samples) / len(samples))

    balance = 10 ** (upper_db / 20) * rms(low) / rms(air)
    length = 2 * round((duration + .42) * RATE)
    pair = array("f", (low[i % len(low)] + balance * air[i % len(air)] for i in range(length)))
    return wrap_bed(pair, .42)


def render_flight_foley(ffmpeg: str, stock_dir: Path, output: Path, names: set[str]) -> list[str]:
    def cut(stock: int, start: float, length: float, filter_spec: str) -> array:
        return excerpt(ffmpeg, stock_dir, stock, start, length, filter_spec)

    if "gate-knocks" in names:
        # Two separate taps on the same piece of metal, with a little body
        # from a duller impact. Leave time to hear the answering second knock.
        signal = array("f", [0.0]) * (2 * round(.80 * RATE))
        knock = "aresample=48000,asetrate=34080,aresample=48000,highpass=f=150,lowpass=f=3200"
        for start, delay, level in ((.142, .008, 1.0), (.600, .316, .72)):
            tap = cut(740593, start, .19, knock + ",afade=t=in:d=0.002,afade=t=out:st=0.105:d=0.085")
            body = cut(372202, .043, .15,
                       "highpass=f=115,lowpass=f=730,afade=t=in:d=0.004,afade=t=out:st=0.040:d=0.110")
            lay(signal, tap, delay, level)
            lay(signal, body, delay + .008, level * .31)
        write_cue(output / "gate-knocks.wav", signal, -24.0, -5.5)

    if "flyby-draft" in names:
        # A stable stretch of the exterior jet recording, heard through the canopy.
        motor = cut(397981, 2.12, 5.52, "highpass=f=70,lowpass=f=1700")
        write_cue(output / "flyby-draft.wav", wrap_bed(motor, .58), -19.5, -6.8)

    if "canopy-wake" in names:
        air = cut(397981, 3.74, 3.61, "highpass=f=1180,lowpass=f=5900")
        spray = cut(1460614, .127, .82,
                    "aresample=48000,asetrate=35040,aresample=48000,highpass=f=800,lowpass=f=3500")
        signal = bed_pair(wrap_bed(air, .38), wrap_bed(spray, .19), 4.36, -8.0)
        write_cue(output / "canopy-wake.wav", signal, -23.5, -9.2)

    if "slackline-snap" in names:
        # A release is heard once under the shot. The air loop is reserved for the cockpit.
        signal = array("f", [0.0]) * (2 * round(.226 * RATE))
        snap = cut(543198, .058, .156,
                   "highpass=f=370,lowpass=f=5700,afade=t=in:d=0.002,afade=t=out:st=0.056:d=0.10")
        wire = cut(740593, .149, .174,
                   "aresample=48000,asetrate=54720,aresample=48000,highpass=f=750,lowpass=f=5400,"
                   "afade=t=in:d=0.003,afade=t=out:st=0.050:d=0.124")
        lay(signal, snap, 0, 1.0)
        lay(signal, wire, .012, .82)
        write_cue(output / "slackline-snap.wav", signal, -19.4, -6.7)

    return [name + ".wav" for name in FOLEY_NAMES if name in names]
