"""Capture reproducible cloth comparisons using the project's own scenes and camera settings."""
import argparse
from datetime import datetime
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from BuildMikuMotion import CONTENT, build as miku_motion


ROOT = CONTENT.parents[2]
PROJECT = CONTENT.parent / "HatsuneMiku.project"
SCENES = CONTENT / "Scenes"


def variant(scene, quality=None, action=None):
    doc = json.loads((SCENES / (scene + ".map")).read_text(encoding="utf-8-sig"))
    is_skirt = scene == "MotionStudy"
    for e in doc["persistentLevel"]["entities"]:
        components = e["components"]
        if is_skirt and "directionalLight" in components:
            components["directionalLight"]["castsShadow"] = True
        if not is_skirt and e["name"] == "Capture view":
            components["transform"].update(position=[0, .9, 3.84], rotationDegrees=[0, 0, 0])
            components["camera"]["verticalFovDegrees"] = 34
        if "skeletalMesh" not in components or not (is_skirt or e["name"] == "Body"):
            continue
        mesh = components["skeletalMesh"]
        if action:
            mesh["animation"]["clip"] = f"Characters/Cinderella/Animations/{action}.anim"
        # Isolate the garment by disabling the other secondary effects.
        if quality:
            mesh["secondaryMotion"] = dict(
                asset=Path(mesh["asset"]).with_suffix(".secondarymotion").as_posix(),
                enabled=True, quality=quality, hair=dict(enabled=False), thigh=dict(enabled=False),
                chest=dict(enabled=False), skirt=dict(enabled=is_skirt), train=dict(enabled=not is_skirt))
        else:
            mesh.pop("secondaryMotion", None)
    return doc


def capture(editor, out, name, doc):
    image = out / (name + ".png")
    with tempfile.NamedTemporaryFile(prefix="__Cloth_", suffix=".map", dir=SCENES, delete=False) as temp:
        path = Path(temp.name)
    try:
        path.write_text(json.dumps(doc, ensure_ascii=False, indent=2), encoding="utf-8")
        with (out / (name + ".log")).open("wb") as log:
            subprocess.run([editor, "--project", PROJECT, "--map", "Scenes/" + path.name,
                            "--frames", "22", "--fixed-fps", "60", "--width", "1280", "--height", "720",
                            "--profile", "--capture", image], cwd=ROOT, check=True, stdout=log, stderr=subprocess.STDOUT,
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        result = (out / (name + ".log")).read_bytes()
        if b"Secondary motion '" in result:
            raise RuntimeError(f"Unexpected preset warning in {name}.log")
        return hashlib.sha256(image.read_bytes()).hexdigest()
    finally:
        path.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--editor", type=Path, default=ROOT / "Build/Bin/Dist/MikuEditorLauncher.exe")
    parser.add_argument("--output", type=Path, default=ROOT / "Build/Evidence" / datetime.now().strftime("Cloth-%Y%m%d-%H%M%S"))
    args = parser.parse_args()
    directory = args.output.resolve()
    directory.mkdir(parents=True, exist_ok=False)
    cases = {"Skirt" + (q or "Off"): variant("MotionStudy", q) for q in (None, "Near", "Medium", "Far")}
    for q in (None, "Near"):
        for action in ("Showcase", "Attack"):
            cases[action + (q or "Off")] = variant("Cinderella", q, action)
    for active in (False, True):
        cases["Miku" + ("On" if active else "Off")] = miku_motion("Animations/WeightShift.anim", "Three-quarter", active)
    hashes = {}
    for name, doc in cases.items():
        print("Capturing", name, flush=True)
        hashes[name] = capture(args.editor.resolve(), directory, name, doc)
    (directory / "hashes.json").write_text(json.dumps(hashes, indent=2), encoding="utf-8")
    html = directory / "Compare.html"
    html.write_bytes(Path(__file__).with_name("ClothComparison.html").read_bytes())
    if hashes["SkirtOff"] != hashes["SkirtFar"]:
        raise RuntimeError("Far quality did not match the original MotionStudy frame")
    for key in ("SkirtNear", "SkirtMedium", "ShowcaseNear", "AttackNear", "MikuOn"):
        other = key.removesuffix("Near").removesuffix("Medium").removesuffix("On") + "Off"
        if hashes[key] == hashes[other]:
            raise RuntimeError(f"No change in {key}")
    print(html)


if __name__ == "__main__":
    main()
