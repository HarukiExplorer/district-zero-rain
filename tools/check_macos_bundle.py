"""Check the arm64 app's portable assets and its embedded effect bank before signing."""

import os
import plistlib
import re
import struct
import subprocess
import sys
from pathlib import Path


def verify_icon(app, root):
    with (app / "Contents/Info.plist").open("rb") as stream:
        badge = plistlib.load(stream).get("CFBundleIconFile")
    if badge != "DistrictZeroRain.icns":
        raise ValueError("Missing game icon in Info.plist")
    if (app / "Contents/Resources" / badge).read_bytes() != (root / "branding" / badge).read_bytes():
        raise ValueError("The app icon differs from the game artwork")


def effect_bank(effects, masters):
    """Resolve only the files selected for this build, including new, derived cues."""
    bank = {}
    names = set()
    sources = {"source": effects, "master": masters}
    for row in (masters / "index.tsv").read_text(encoding="utf-8").splitlines():
        key, name, origin = row.split("\t")
        if key in bank or name in names or not re.fullmatch(r"[a-z0-9-]+\.wav", name) or origin not in sources:
            raise ValueError(f"Invalid or duplicate effect entry: {row}")
        names.add(name)
        bank[key] = sources[origin] / name
    if not bank or any(wave.name not in names for wave in effects.glob("*.wav")):
        raise ValueError("The game effect index does not cover the private bank")
    return bank


def verify_effects(executable, sections, bank):
    if len(sections) != 1 or sections[0][0] != "__dzr_audio":
        raise ValueError("Expected one embedded sound bank")
    if not bank or list(bank) != [str(i) for i in range(len(bank))]:
        raise ValueError("Invalid order in the sound index")
    _, size, offset = sections[0]
    length = int(size, 16)
    header = 4 * (len(bank) + 1)
    with executable.open("rb") as stream:
        stream.seek(int(offset))
        raw = stream.read(header)
        if len(raw) != header or length <= header:
            raise ValueError("Truncated sound bank")
        offsets = struct.unpack(f"<{len(bank) + 1}I", raw)
        if offsets[0] != header or offsets[-1] != length:
            raise ValueError("Invalid sound bank bounds")
        # Check the actual slot, name and bytes. Transposing two valid
        # recordings must fail even when they have the same size.
        for i, wave in enumerate(bank.values()):
            count = offsets[i + 1] - offsets[i]
            if count <= 0 or count != wave.stat().st_size or stream.read(count) != wave.read_bytes():
                raise ValueError(f"Embedded sound mismatch: {i} ({wave.name})")


def verify_bundle(app, effects, masters=None):
    root = Path(__file__).resolve().parents[1]
    verify_icon(app, root)
    resources = app / "Contents/Resources"
    executable = app / "Contents/MacOS/DistrictZeroRain"
    dependencies = subprocess.check_output(["otool", "-L", executable], text=True)
    for line in dependencies.splitlines()[1:]:
        library = line.strip().split(" (compatibility version")[0]
        if not library.startswith(("/System/Library/", "/usr/lib/")):
            raise ValueError(f"The app depends on a library outside macOS: {library}")

    expected = []
    for image in (root / "Assets/Art").glob("*.png"):
        expected.append(Path("Assets/Art") / image.with_suffix(".ktx").name)
    for track in (root / "Assets/Audio").glob("*.flac"):
        expected.append(Path("Assets/Audio") / track.name)
    for shader_root, prefix in (
        (root, Path("Assets/Shaders")),
        (root / "External/TsukinoEngine", Path("Tsukino.BuiltIn/Assets/Shaders/bgfx")),
    ):
        for shader in (shader_root / prefix).rglob("*.sc"):
            if shader.name.endswith((".vs.sc", ".ps.sc")):
                relative = shader.parent.relative_to(shader_root)
                expected.append(relative / "metal" / (shader.name + ".bin"))
    expected.append(Path("Cache/Tsukino.BuiltIn/Assets/Fonts/Default.dfont"))
    for model in ("Cube", "Plane", "Sphere"):
        expected.append(Path("Cache/Tsukino.BuiltIn/Assets/Models") / (model + ".tsm"))
    for path in expected:
        if not (resources / path).is_file() or (resources / path).stat().st_size == 0:
            raise ValueError(f"Missing or empty game asset: {path}")
    if any(app.rglob("*.wav")):
        raise ValueError("The bundle contains loose sound-effect files")

    # The default matches the macos-arm64-release preset.
    bank = effect_bank(effects, masters or root / "out/macos-arm64-release/district-effects")
    sections = subprocess.check_output(["otool", "-l", executable], text=True)
    sections = re.findall(
        r"sectname (__dzr_audio)\s+segname __TEXT\s+addr \S+\s+size (0x\w+)\s+offset (\d+)",
        sections,
    )
    verify_effects(executable, sections, bank)
    print(f"Verified {len(expected)} assets and {len(bank)} embedded effects in {app.name}")


if __name__ == "__main__":
    verify_bundle(Path(sys.argv[1]), Path(os.environ["DISTRICT_ZERO_PRIVATE_EFFECTS_DIR"]))
