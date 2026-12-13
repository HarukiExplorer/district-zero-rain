"""Check the arm64 app's portable assets and its embedded effect bank before signing."""

import hashlib
import os
import plistlib
import re
import subprocess
import sys
from collections import Counter
from pathlib import Path


def verify_icon(app, root):
    with (app / "Contents/Info.plist").open("rb") as stream:
        badge = plistlib.load(stream).get("CFBundleIconFile")
    if badge != "DistrictZeroRain.icns":
        raise ValueError("Missing game icon in Info.plist")
    if (app / "Contents/Resources" / badge).read_bytes() != (root / "branding" / badge).read_bytes():
        raise ValueError("The app icon differs from the game artwork")


def verify_bundle(app, effects):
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

    # Validate the actual linked Mach-O against the private source waveforms.
    sections = subprocess.check_output(["otool", "-l", executable], text=True)
    sections = re.findall(
        r"sectname (__dzr_s\w+)\s+segname __TEXT\s+addr \S+\s+size (0x\w+)\s+offset (\d+)",
        sections,
    )
    waveforms = list(effects.glob("*.wav"))
    expected_hashes = Counter(hashlib.sha256(wav.read_bytes()).digest() for wav in waveforms)
    actual_hashes = Counter()
    with executable.open("rb") as stream:
        for _, size, offset in sections:
            stream.seek(int(offset))
            actual_hashes[hashlib.sha256(stream.read(int(size, 16))).digest()] += 1
    if not expected_hashes or expected_hashes != actual_hashes:
        raise ValueError(f"Effect bank mismatch: {len(sections)} sections for {len(waveforms)} files")
    print(f"Verified {len(expected)} assets and {len(waveforms)} embedded effects in {app.name}")


if __name__ == "__main__":
    verify_bundle(Path(sys.argv[1]), Path(os.environ["DISTRICT_ZERO_PRIVATE_EFFECTS_DIR"]))
