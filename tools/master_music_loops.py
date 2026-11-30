"""Crossfade a game's 16-bit FLAC at native sample-frame loop points.

Requires NumPy, FFmpeg and ffprobe. The original introduction, duration, outro
and compressed packets outside the blend are preserved. The loop end is
exclusive. Start again from the original master when changing loop points.
"""

import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile

import numpy as np


def decode(ffmpeg, source):
    return subprocess.check_output([
        ffmpeg, "-nostdin", "-v", "error", "-xerror", "-threads", "1",
        "-i", str(source), "-map", "0:a:0", "-f", "s16le", "pipe:1",
    ])


def packet_table(ffprobe, path):
    data = subprocess.check_output([
        ffprobe, "-v", "error", "-select_streams", "a:0", "-show_entries",
        "stream=codec_name,sample_rate,channels,bits_per_raw_sample,time_base:"
        "packet=pts,duration,pos,size", "-of", "json", str(path),
    ])
    result = json.loads(data)
    stream, = result["streams"]
    rate = int(stream["sample_rate"])
    if (stream["codec_name"] != "flac" or int(stream["bits_per_raw_sample"]) != 16
            or stream["time_base"] != f"1/{rate}"):
        raise ValueError("Expected a native 16-bit FLAC stream")
    packets = [{key: int(value) for key, value in packet.items()} for packet in result["packets"]]
    return rate, int(stream["channels"]), packets


def read_metadata(data):
    if data[:4] != b"fLaC":
        raise ValueError("Expected a native FLAC file")
    blocks = []
    pos = 4
    while pos + 4 <= len(data):
        flag = data[pos]
        size = int.from_bytes(data[pos + 1:pos + 4], "big")
        block = data[pos + 4:pos + 4 + size]
        if len(block) != size:
            break
        blocks.append((flag & 127, bytearray(block)))
        pos += 4 + size
        if flag & 128:
            return blocks, pos
    raise ValueError("Incomplete FLAC metadata")


def mark_mix(blocks, start, end, fade):
    """Return False for an already mastered file and reject double processing."""
    recipe = struct.pack(">4sIII", b"DZRL", start, end, fade)
    for kind, data in blocks:
        if kind == 2 and data[:4] == b"DZRL":
            if data == recipe:
                return False
            raise ValueError("Different loop mix already applied; use the original master")
    # The game can read the loop descriptor along with the first 62 bytes.
    blocks.insert(1, (2, recipe))
    return True


def update_index(blocks, sizes, replacements, digest):
    kind, info = blocks[0]
    if kind != 0 or len(info) != 34:
        raise ValueError("Missing FLAC STREAMINFO")
    info[4:7] = min(sizes).to_bytes(3, "big")
    info[7:10] = max(sizes).to_bytes(3, "big")
    info[18:34] = digest
    for kind, data in blocks:
        if kind != 3:
            continue
        for pos in range(0, len(data), 18):
            if data[pos:pos + 8] != b"\xff" * 8:
                offset = int.from_bytes(data[pos + 8:pos + 16], "big")
                shift = sum(delta for frame, delta in replacements if frame < offset)
                data[pos + 8:pos + 16] = (offset + shift).to_bytes(8, "big")


def master(args):
    path = args.file.resolve(strict=True)
    start, end, fade = args.start, args.end, args.fade
    original = path.read_bytes()
    blocks, first_audio = read_metadata(original)
    if not mark_mix(blocks, start, end, fade):
        print(f"{path.name}: already mastered for this region")
        return
    rate, channels, packets = packet_table(args.ffprobe, path)
    pcm = np.frombuffer(decode(args.ffmpeg, path), dtype="<i2").reshape(-1, channels).copy()
    if blocks[0][1][18:34] != hashlib.md5(pcm).digest():
        raise ValueError("Source PCM differs from its STREAMINFO digest")
    if not 2 <= fade <= start < end <= len(pcm) or end - start < fade:
        raise ValueError("Invalid loop start, end or crossfade in native sample frames")
    head = pcm[start - fade:start]
    tail = pcm[end - fade:end]
    target = np.sin(np.linspace(0, np.pi / 2, fade, dtype=np.float64))[:, None] ** 2
    # Complementary weights keep identical overlapping passages at unity.
    tail[:] = np.rint((1 - target) * tail + target * head).astype("<i2")

    with tempfile.TemporaryDirectory(prefix=".loop-master-", dir=path.parent) as tmp:
        encoded = Path(tmp) / "encoded.flac"
        candidate = Path(tmp) / "candidate.flac"
        subprocess.run([
            args.ffmpeg, "-nostdin", "-v", "error", "-threads", "1", "-f", "s16le",
            "-ar", str(rate), "-ac", str(channels), "-i", "pipe:0", "-c:a", "flac",
            "-compression_level", "4", "-frame_size", str(packets[0]["duration"]),
            "-threads", "1", str(encoded),
        ], check=True, input=memoryview(pcm).cast("B"))
        _, _, new_packets = packet_table(args.ffprobe, encoded)
        offsets = []
        sizes = []
        pieces = []
        with encoded.open("rb") as replacement:
            for old, new in zip(packets, new_packets, strict=True):
                at, length, pos, size = (old[k] for k in ("pts", "duration", "pos", "size"))
                if (at, length) != (new["pts"], new["duration"]):
                    raise ValueError("Input and encoder frame boundaries differ")
                if at < end and at + length > end - fade:
                    replacement.seek(new["pos"])
                    part = replacement.read(new["size"])
                    offsets.append((pos - first_audio, len(part) - size))
                else:
                    part = memoryview(original)[pos:pos + size]
                sizes.append(len(part))
                pieces.append(part)
        update_index(blocks, sizes, offsets, hashlib.md5(pcm).digest())
        with candidate.open("wb") as output:
            output.write(b"fLaC")
            for i, (kind, data) in enumerate(blocks):
                output.write(bytes([kind | (128 if i == len(blocks) - 1 else 0)]))
                output.write(len(data).to_bytes(3, "big") + data)
            for part in pieces:
                output.write(part)
        actual = np.frombuffer(decode(args.ffmpeg, candidate), dtype="<i2").reshape(-1, channels)
        if not np.array_equal(pcm, actual):
            raise RuntimeError("Edited FLAC did not decode losslessly")
        candidate.replace(path)
        print(f"{path.name}: {len(offsets)}/{len(packets)} packets replaced; "
              f"{fade} frames blended; verified {len(pcm)} frames at {rate} Hz")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path)
    parser.add_argument("--start", type=int, required=True, help="Loop return frame")
    parser.add_argument("--end", type=int, required=True, help="Exclusive end frame")
    parser.add_argument("--fade", type=int, required=True, help="Crossfade length in frames")
    parser.add_argument("--ffmpeg", default="ffmpeg")
    parser.add_argument("--ffprobe", default="ffprobe")
    master(parser.parse_args())
