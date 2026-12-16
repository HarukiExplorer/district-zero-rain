"""Check the arm64 app's portable assets and its embedded effect bank before signing."""

import os
import plistlib
import re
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
    # Check each name, not just a bag of hashes. Swapping two perfectly
    # valid recordings would otherwise play the wrong cue at both events.
    if not sections or len(sections) != len(bank) or {key for key, _, _ in sections} != bank.keys():
        raise ValueError(f"Effect bank mismatch: {len(sections)} sections for {len(bank)} files")
    with executable.open("rb") as stream:
        for key, size, offset in sections:
            wave = bank[key]
            length = int(size, 16)
            stream.seek(int(offset))
            if not length or wave.stat().st_size != length or stream.read(length) != wave.read_bytes():
                raise ValueError(f"Embedded sound mismatch: {key} ({wave.name})")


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
        r"sectname (__dzr_s\w+)\s+segname __TEXT\s+addr \S+\s+size (0x\w+)\s+offset (\d+)",
        sections,
    )
    verify_effects(executable, sections, bank)
    print(f"Verified {len(expected)} assets and {len(bank)} embedded effects in {app.name}")


if __name__ == "__main__":
    verify_bundle(Path(sys.argv[1]), Path(os.environ["DISTRICT_ZERO_PRIVATE_EFFECTS_DIR"]))
