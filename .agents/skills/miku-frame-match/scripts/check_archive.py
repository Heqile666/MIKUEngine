"""Read-only integrity check for a MIKUEngine Captures/.../manifest.json archive."""
import argparse
import hashlib
import json
import sys
from pathlib import Path


LAEVATEIN_GROUPS = {"Laevatein", "CharacterLayers", "CharacterLighting", "StudioDepthGeometry",
                    "StudioLighting", "StudioBackdrop", "StudioFloor", "StudioEffects"}
# Additional references required alongside sourceSpace in the 6532 profiles.
LAEVATEIN_PORTS = {
    "BackdropPort.json": "transform", "CharacterLayersPort.json": "transform",
    "CharacterPort.json": None, "DepthNormalsPort.json": "surfaceRecipe",
    "DisplayPort.json": None, "ShadingMaskPort.json": "transform",
    "StudioEffectsPort.json": "transform", "StudioFloorPort.json": "transform",
    "StudioLightingPort.json": None,
}


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def check_file(base, item):
    path = (base / item["path"]).resolve()
    path.relative_to(base)
    if not path.is_file():
        return "missing"
    size = path.stat().st_size
    with path.open("rb") as stream:
        if size < 1024 and stream.readline().startswith(b"version https://git-lfs.github.com/spec/v1"):
            return "LFS pointer"
        if size != item["bytes"]:
            return "size mismatch ({} vs {})".format(size, item["bytes"])
        stream.seek(0)
        h = hashlib.sha256()
        for block in iter(lambda: stream.read(2 ** 20), b""):
            h.update(block)
    if h.hexdigest() != item["sha256"].lower():
        return "SHA-256 mismatch"


def check_conversion(archive, primary_hash, report, laevatein):
    folder = archive / "Conversion"
    if not folder.exists() and not laevatein:
        return  # Older archives have selections only.
    profiles = {path.name for path in folder.glob("*Port.json")}
    if laevatein:
        profiles.update(LAEVATEIN_PORTS)
    issues = report["issues"]
    rules = report["conversion"] = {}
    for name in sorted(profiles):
        path = folder / name
        try:
            recipe = read_json(path)
            required = LAEVATEIN_PORTS.get(name)
            if laevatein and required and required not in recipe:
                raise ValueError("missing reference: " + required)
            # Same directory-relative lookup as Tools/GraphicsCapture/ConversionFiles.py.
            references = {}
            for key in ("sourceSpace", "transform", "surfaceRecipe"):
                if key not in recipe:
                    continue
                target = (folder / recipe[key]).resolve()
                target.relative_to(folder.resolve())
                references[key] = read_json(target)
            digest = references["sourceSpace"]["sourceCaptureSha256"].lower()
            if digest != primary_hash:
                raise ValueError("sourceSpace is not bound to primaryCapture")
            if "surfaceRecipe" in references and references["surfaceRecipe"]["sourceSpace"] != recipe["sourceSpace"]:
                raise ValueError("surfaceRecipe and prepass use different source spaces")
            rules[name] = {key: recipe[key] for key in references}
        except (OSError, KeyError, TypeError, ValueError, AttributeError) as exc:
            issues.append({"path": str(path), "problem": str(exc)})


def inspect(manifest, root, scope, laevatein=False):
    data = read_json(manifest)
    archive = manifest.parent
    primary = data["primaryCapture"]
    files = {item["path"]: item["sha256"].lower() for item in data["files"]}
    if primary not in files or not primary.lower().endswith(".rdc"):
        raise ValueError("primaryCapture is not an RDC listed in files")
    issues = []
    report = {"manifest": str(manifest), "primaryCapture": primary,
              "declaredPrimarySha256": files[primary], "scope": scope, "issues": issues}
    for key, base in (("files", archive), ("projectAssets", root)):
        if scope != "all" and key != scope:
            continue
        rows = data[key]
        paths = files if key == "files" else {row["path"] for row in rows}
        if len(paths) != len(rows):
            raise ValueError("Duplicate paths in " + key)
        passed = 0
        for row in rows:
            try:
                reason = check_file(base, row)
            except (OSError, ValueError) as exc:
                reason = str(exc)
            if reason:
                issues.append({"path": row["path"], "problem": reason})
            else:
                passed += 1
        report[key] = {"verified": passed, "listed": len(rows)}

    if scope != "projectAssets":
        groups = report["selections"] = {}
        for path in sorted((archive / "Selections").glob("*/selection.json")):
            group = path.parent.name
            try:
                selection = read_json(path)
                matches = str(selection.get("captureSha256", "")).lower() == files[primary]
                groups[group] = {"draws": len(selection["draws"]),
                                 "supportEvents": len(selection.get("supportEvents", [])),
                                 "boundToPrimary": matches}
                if not matches:
                    issues.append({"path": str(path), "problem": "not bound to primaryCapture"})
            except (OSError, KeyError, TypeError, ValueError, AttributeError) as exc:
                issues.append({"path": str(path), "problem": str(exc)})
        if laevatein:
            for group in sorted(LAEVATEIN_GROUPS - groups.keys()):
                path = archive / "Selections" / group / "selection.json"
                issues.append({"path": str(path), "problem": "missing or invalid selection"})
        check_conversion(archive, files[primary], report, laevatein)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="Repository root (default: cwd)")
    parser.add_argument("--scope", choices=("files", "projectAssets", "all"), default="all",
                        help="files checks captures, reference images, selections and conversion references")
    parser.add_argument("--laevatein", action="store_true",
                        help="Require the 8 selection groups and 9 conversion profiles of the current 6532 archive")
    args = parser.parse_args()
    if args.laevatein and args.scope == "projectAssets":
        parser.error("--laevatein requires --scope files or all")
    try:
        report = inspect(args.manifest.resolve(), args.root.resolve(), args.scope, args.laevatein)
    except (OSError, KeyError, TypeError, ValueError, AttributeError) as exc:
        parser.error(str(exc))
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 1 if report["issues"] else 0


if __name__ == "__main__":
    sys.exit(main())
