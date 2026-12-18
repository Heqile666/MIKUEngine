"""Read-only integrity check for a MIKUEngine Captures/.../manifest.json archive."""
import argparse
import hashlib
import json
import sys
from pathlib import Path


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


def inspect(manifest, root, scope):
    data = read_json(manifest)
    archive = manifest.parent
    primary = data["primaryCapture"]
    files = {item["path"]: item["sha256"].lower() for item in data["files"]}
    if primary not in files or not primary.lower().endswith(".rdc"):
        raise ValueError("primaryCapture is not an RDC listed in files")
    if len(files) != len(data["files"]):
        raise ValueError("Duplicate paths in files")
    issues = []
    report = {"manifest": str(manifest), "primaryCapture": primary,
              "declaredPrimarySha256": files[primary], "scope": scope, "issues": issues}
    for key, base in (("files", archive), ("projectAssets", root)):
        if scope != "all" and key != scope:
            continue
        rows = data[key]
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
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--root", type=Path, default=Path.cwd(), help="Repository root (default: cwd)")
    parser.add_argument("--scope", choices=("files", "projectAssets", "all"), default="all",
                        help="files checks captures, reference images and selection bindings")
    args = parser.parse_args()
    try:
        report = inspect(args.manifest.resolve(), args.root.resolve(), args.scope)
    except (OSError, KeyError, TypeError, ValueError, AttributeError) as exc:
        parser.error(str(exc))
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 1 if report["issues"] else 0


if __name__ == "__main__":
    sys.exit(main())
