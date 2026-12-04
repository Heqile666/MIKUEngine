"""Regenerate the editor's vector paths from the upstream lucide-static npm archive.

Usage: python generate_paths.py lucide-static-0.468.0.tgz
Requires fonttools only when updating the vendored paths.
"""

import json
from pathlib import Path
import sys
import tarfile

from fontTools.pens.recordingPen import RecordingPen
from fontTools.svgLib import SVGPath


ICONS = {
    "Scene": "network", "Mesh": "box", "Camera": "video", "Light": "sun",
    "Folder": "folder", "Texture": "image", "File": "file-text", "Search": "search",
    "Save": "save", "Add": "plus", "Focus": "focus", "Frame": "fullscreen",
    "Grid": "grid-3x3", "ChevronRight": "chevron-right", "Transform": "move-3d",
    "Eye": "eye", "Settings": "sliders-horizontal", "Cube": "boxes", "Layers": "layers",
    "Refresh": "refresh-cw", "Up": "arrow-up", "List": "list", "Tiles": "layout-grid",
    "Back": "arrow-left", "Forward": "arrow-right",
    "EyeOff": "eye-off", "Move": "move", "Rotate": "rotate-3d", "Scale": "scaling",
    "World": "globe", "Local": "axis-3d", "Snap": "magnet", "View": "scan-eye",
    "Browse": "folder-search", "Undo": "undo-2", "Redo": "redo-2",
    "PanelBottom": "panel-bottom", "PanelBottomOpen": "panel-bottom-open", "Terminal": "terminal",
    "Filter": "list-filter", "Import": "import", "Lock": "lock", "Unlock": "lock-open",
}
OPERATIONS = {"moveTo": "Move", "lineTo": "Line", "curveTo": "Cubic",
              "closePath": "Close", "endPath": "End"}


def generate(archive_path):
    directory = Path(__file__).resolve().parent
    source = ["// Generated from Lucide 0.468.0. See LICENSE and generate_paths.py.", ""]
    with tarfile.open(archive_path, "r:gz") as archive:
        package = json.load(archive.extractfile("package/package.json"))
        if (package["name"], package["version"]) != ("lucide-static", "0.468.0"):
            raise ValueError("Expected the lucide-static 0.468.0 archive")
        for name, filename in ICONS.items():
            pen = RecordingPen()
            svg = archive.extractfile(f"package/icons/{filename}.svg").read()
            SVGPath.fromstring(svg).draw(pen)
            source.append(f"constexpr Command {name}[] = {{")
            for operation, points in pen.value:
                values = [f"{n:.3f}f" for point in points for n in point]
                members = ", ".join(["Op::" + OPERATIONS[operation], *values])
                source.append("    {" + members + "},")
            source.extend(["};", ""])
        (directory / "LICENSE").write_bytes(archive.extractfile("package/LICENSE").read())
    source.append("constexpr Glyph Glyphs[] = {")
    for name in ICONS:
        source.append(f"    MakeGlyph(Icon::{name}, {name}),")
    source.append("};")
    (directory / "EditorPaths.inl").write_text("\n".join(source) + "\n", encoding="utf-8")


if __name__ == "__main__":
    generate(sys.argv[1])
