"""Run with Python 3.9+ to audit the local MMD collection, without network access."""
import csv
import hashlib
import json
import struct
import sys
import wave
from pathlib import Path

BASE = Path(__file__).resolve().parent
READY = BASE / "LocalUse/Performances"
REQUIRED = ("model", "skin", "skeleton", "physics", "motion", "camera",
            "stage", "audio", "unaligned_audio", "sync", "credits", "tracks", "keyframes")


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1048576), b""):
            h.update(block)
    return h.hexdigest()


def require(condition, note):
    if not condition:
        raise ValueError(note)


def pmd_morphs(path):
    """Read PMD morph table sizes independently of the exporter and pymeshio."""
    data = path.read_bytes()
    require(data[:3] == b"Pmd", f"invalid PMD header in {path.name}")
    offset = 3 + 4 + 20 + 256  # magic, version, name, comment
    for fmt, stride in (("<I", 38), ("<I", 2), ("<I", 70), ("<H", 39)):
        count, = struct.unpack_from(fmt, data, offset)
        offset += struct.calcsize(fmt) + count * stride
    chains, = struct.unpack_from("<H", data, offset)
    offset += 2
    for _ in range(chains):
        links, = struct.unpack_from("<B", data, offset + 4)
        offset += 11 + 2 * links
    count, = struct.unpack_from("<H", data, offset)
    offset += 2
    morphs = []
    for _ in range(count):
        name, vertices, kind = struct.unpack_from("<20sIB", data, offset)
        offset += 25 + 16 * vertices
        require(offset <= len(data), f"truncated PMD morph in {path.name}")
        if kind:
            label = name.split(b"\0", 1)[0].decode("cp932", "replace")
            morphs.append(dict(name=label, kind=kind, vertex_count=vertices))
    return morphs


def verify_skeletons(catalog):
    count = 0
    for path in (BASE / "LocalUse").glob("**/Skeleton/Bones.json"):
        info = read_json(path)
        model = (path.parent / info["source"]).resolve()
        if model.suffix.lower() != ".pmd":
            continue
        rel = path.relative_to(BASE).as_posix()
        require(path.parent.parent in model.parents, "unexpected model path " + rel)
        require(info["morphs"] == pmd_morphs(model), "PMD morph table mismatch " + rel)
        require(catalog.get(rel) == digest(path), "skeleton checksum " + rel)
        count += 1
    print(f"OK {count} PMD morph tables")


def vmd_counts(path):
    data = path.read_bytes()
    require(data.startswith(b"Vocaloid Motion Data 0002"), path.name)
    counts = []
    offset = 50
    for stride in (111, 23, 61):
        if offset == len(data):
            counts.append(0)
            continue
        count, = struct.unpack_from("<I", data, offset)
        counts.append(count)
        offset += 4 + count * stride
        require(offset <= len(data), path.name)
    return counts


def verify_edit(sync, raw, aligned, paths, audio, rate, pad):
    """Compare unchanged PCM, retimed spans, and a separately licensed effect stem."""
    require(raw.getparams()[:3] == (2, 2, rate), "expected stereo PCM16")
    for key, entry in (("clean_audio", "clean"), ("applause", "effect")):
        rel = paths[key].relative_to(BASE).as_posix()
        record = audio[rel]
        require(sync[entry]["path"] == rel and record["sha256"] == digest(paths[key]), key)
        require(record["terms"].startswith("https://") and record["conditions"], key + " terms")
    require(audio[sync["clean"]["path"]]["terms"] == audio[sync["path"]]["terms"], "edit terms")
    overlay = sync["overlay"]
    require(audio[sync["effect"]["path"]]["terms"] == overlay["source"], "effect terms")
    require(overlay["license"] and not overlay["loop"], "effect license or loop")
    with wave.open(str(paths["clean_audio"])) as clean, wave.open(str(paths["applause"])) as effect:
        require(raw.getparams()[:3] == clean.getparams()[:3] == effect.getparams()[:3], "stem format")
        for stream, info in [(clean, sync["clean"]), (effect, sync["effect"]),
                             (aligned, sync), (raw, sync["original"])]:
            require(stream.getnframes() == info["sample_frames"] > 0, "PCM duration")
        require(0 <= pad < clean.getnframes() and not any(clean.readframes(pad)), "edit lead-in")
        retimed = 0
        for part in sync["segments"]:
            start, stop = part["source"]
            left, right = part["target"]
            require(start == raw.tell() and left == clean.tell(), "timeline gap")
            require(start < stop <= raw.getnframes() and left < right <= clean.getnframes(), "span")
            if part["action"] == "copy":
                require(stop - start == right - left, "copy span")
                while raw.tell() < stop:
                    count = min(65536, stop - raw.tell())
                    block = raw.readframes(count)
                    require(len(block) == count * 4 and clean.readframes(count) == block, "copy PCM")
            else:
                require(part["action"] == "stretch" and right - left != stop - start, "edit type")
                require(any(clean.readframes(right - left)), "empty edit")
                raw.setpos(stop)
                retimed += 1
        require(retimed and raw.tell() == raw.getnframes() and clean.tell() == clean.getnframes(),
                "incomplete edit")
        start = overlay["start_sample"]
        gain = overlay["gain"]
        require(0 < gain <= 1 and 0 <= start < clean.getnframes(), "effect position or gain")
        require(aligned.getnframes() == max(clean.getnframes(), start + effect.getnframes()), "mix length")
        clean.rewind()
        while aligned.tell() < start:
            count = min(65536, start - aligned.tell())
            block = aligned.readframes(count)
            require(len(block) == count * 4 and block == clean.readframes(count), "intro PCM")
        while aligned.tell() < aligned.getnframes():
            count = min(65536, aligned.getnframes() - aligned.tell())
            def samples(stream):
                return struct.iter_unpack("<h", stream.readframes(count).ljust(count * 4, b"\0"))
            mixed = aligned.readframes(count)
            require(len(mixed) == count * 4, "short mix")
            result = zip(samples(clean), samples(effect), struct.iter_unpack("<h", mixed))
            require(all(round(a + b * gain) == c for (a,), (b,), (c,) in result), "mix PCM")




def platform_scope(record):
    """Accept documented general video rights or an explicit list of multiple platforms."""
    scope = record.get("platform_scope")
    names = {s.strip().casefold() for s in (record.get("named_platforms") or "").split("|") if s.strip()}
    require((scope == "general" and not names) or (scope == "named" and len(names) >= 2),
            "multi-platform permission required")
    require(record["terms"].startswith("https://") and record["conditions"].strip(), "missing terms")
    require(record["platform_basis"].strip(), "missing scope rationale")
    evidence = record["evidence"].strip()
    if not evidence.startswith("https://"):
        path = (BASE / evidence).resolve()
        require(BASE in path.parents and path.is_file(), "missing permission evidence")
    return scope, names


def verify_audio(rows, catalog):
    suffixes = {".mp3", ".wav", ".m4a", ".ogg", ".opus", ".flac", ".aac", ".aiff", ".wma"}
    actual = {p.relative_to(BASE).as_posix() for p in BASE.rglob("*")
              if p.is_file() and p.suffix.lower() in suffixes}
    require(len(rows) == len(actual) and {r["relative_path"] for r in rows} == actual,
            "unregistered, missing or duplicate recording")
    for item in rows:
        rel = item["relative_path"]
        path = BASE / rel
        require(BASE / "LocalUse/Pending" not in path.parents, "audio in pending set " + rel)
        try:
            platform_scope(item)
        except (ValueError, KeyError, AttributeError) as exc:
            raise ValueError(f"{rel}  {exc}") from exc
        require(item["sha256"] == catalog.get(rel) == digest(path), "audio checksum " + rel)


def verify_set(folder, audio, catalog):
    manifest = read_json(folder / "Set.json")
    require(manifest["status"] == "complete", "status")
    paths = {}
    edited = manifest.get("timeline_mode") == "edited_accompaniment"
    required = set(REQUIRED)
    if edited:
        required.update(("clean_audio", "applause"))
    for key in sorted(required | set(manifest["paths"])):
        value = manifest["paths"].get(key)
        require(value, "missing " + key)
        path = (folder / value).resolve()
        require(folder in path.parents and path.is_file(), value)
        require(manifest["sha256"][value] == digest(path), "checksum " + value)
        paths[key] = path
    for path in folder.rglob("*"):
        if path.is_file():
            rel = path.relative_to(BASE).as_posix()
            require(catalog.get(rel) == digest(path), "catalog " + rel)
    for rel in catalog:
        if rel.startswith(folder.relative_to(BASE).as_posix() + "/"):
            require((BASE / rel).is_file(), "missing " + rel)
    bones, faces, _ = vmd_counts(paths["motion"])
    require(bones > 0 and faces > 0 and vmd_counts(paths["camera"])[2] > 0, "VMD tracks")
    for key in ("audio", "unaligned_audio"):
        item = audio[paths[key].relative_to(BASE).as_posix()]
        expected = {name.casefold() for name in manifest["audio_usage_documented_for"]}
        require(platform_scope(item) == (manifest["audio_platform_scope"], expected), "platform mismatch")
        require(item["title"] == manifest["title"] and item["conditions"], "recording")
        require(item["terms"] == manifest["audio_permission"] and item["terms"].startswith("https://"), "terms")
        require(item["sha256"] == digest(paths[key]), "recording hash")
    sync = read_json(paths["sync"])
    require(edited == (sync.get("mode") == "edited_accompaniment"), "edit mode")
    require(manifest["audio_offset_frames"] == sync["offset_frames"], "timeline")
    require(manifest["fps"] == sync["fps"] == 30, "fps")
    require(sync["path"] == paths["audio"].relative_to(BASE).as_posix(), "paired audio")
    require(sync["original"]["path"] == paths["unaligned_audio"].relative_to(BASE).as_posix(), "original audio")
    if manifest.get("audio_kind") == "instrumental":
        require(manifest.get("has_lead_vocal") is False, "recording version")
        for key in ("original_mp3", "audio_terms", "audio_provenance"):
            require((folder / manifest["paths"][key]).is_file(), key)
    with wave.open(str(paths["audio"])) as aligned, wave.open(str(paths["unaligned_audio"])) as raw:
        require(raw.getparams()[:3] == aligned.getparams()[:3], "format")
        pad = sync["offset_samples"]
        require(pad * manifest["fps"] == raw.getframerate() * sync["offset_frames"], "offset")
        if edited:
            verify_edit(sync, raw, aligned, paths, audio, raw.getframerate(), pad)
            return
        require(aligned.getnframes() == raw.getnframes() + pad, "length")
        require(aligned.getnframes() > 0 and raw.getnframes() > 0, "empty recording")
        if pad < 0:
            raw.setpos(-pad)
        else:
            require(not any(aligned.readframes(pad)), "lead-in")
        while True:
            block = raw.readframes(65536)
            require(aligned.readframes(65536) == block, "PCM changed")
            if not block:
                break


def main():
    rows = read_csv(BASE / "LocalUse/Music/VideoAudio.csv")
    audio = {r["relative_path"]: r for r in rows}
    catalog = {r["relative_path"]: r["sha256"] for r in read_csv(BASE / "Catalog.csv")}
    index = read_json(BASE / "Sets.json")
    listed = {r["id"] for r in index["complete"]}
    actual = {p.name for p in READY.iterdir() if p.is_dir()}
    failures = []
    try:
        verify_skeletons(catalog)
    except (OSError, ValueError, KeyError, TypeError, struct.error) as exc:
        failures.append(str(exc))
    try:
        verify_audio(rows, catalog)
        print(f"OK {len(rows)} audio files with documented multi-platform scope")
    except (OSError, ValueError, TypeError, KeyError) as exc:
        failures.append(str(exc))
    if listed != actual or not actual:
        failures.append("Index and complete folders differ, or no complete sets found.")
    for key in sorted(actual):
        try:
            verify_set(READY / key, audio, catalog)
            print("OK", key)
        except (OSError, ValueError, KeyError, TypeError, EOFError, wave.Error, struct.error) as e:
            failures.append(f"{key}  {e}")
    for item in index["pending"]:
        m = read_json(BASE / item["entry"])
        if m["status"] != "pending_audio" or m["paths"]["audio"] or item["id"] in actual:
            failures.append("Pending status mismatch  " + item["id"])
    for error in failures:
        print("FAIL", error, file=sys.stderr)
    print(f"{len(actual)} complete folders, {len(index['pending'])} pending, {len(failures)} errors")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
