"""Capture dense 60 Hz MMD dances in parallel at camera cuts on Windows.

The project supplies the character, realtime simulation and animation. Use
RetargetCamera.py for camera JSON. Each part has a standalone clip, a physics
preroll, an engine log and an MP4. Only complete, verified parts are joined.
"""
import argparse
from contextlib import ExitStack
from hashlib import sha256
import json
from pathlib import Path
import shutil
import struct
from tempfile import mkdtemp
from uuid import uuid4

from BatchResources import configure_batch, encode_h264, run_captures


def tracks(path):
    """Read MP4 track times and sample tables without decoding a full movie."""
    with path.open("rb") as f:
        def boxes(region, kind):
            pos, end = region
            while pos + 8 <= end:
                f.seek(pos)
                size, name = struct.unpack(">I4s", f.read(8))
                if size == 1:
                    size = struct.unpack(">Q", f.read(8))[0]
                size = size or end - pos
                if not f.tell() <= pos + size <= end:
                    raise ValueError(f"{path.name} has an invalid {name!r} box")
                if name == kind:
                    yield f.tell(), pos + size
                pos += size

        def box(region, *names):
            for name in names:
                region = next(boxes(region, name), None)
                if region is None:
                    raise ValueError(f"{path.name} has no {name!r} box")
            return region

        def data(region, *names, limit=None):
            start, end = box(region, *names)
            f.seek(start)
            return f.read(min(limit or end-start, end-start))

        def timescale(head):
            return struct.unpack_from(">I", head, 20 if head[0] else 12)[0]

        moov = box((0, path.stat().st_size), b"moov")
        movie_rate = timescale(data(moov, b"mvhd"))
        result = {}
        for tr in boxes(moov, b"trak"):
            kind = data(tr, b"mdia", b"hdlr")[8:12]
            if kind not in (b"vide", b"soun"):
                continue
            if kind in result:
                raise ValueError(f"{path.name} has multiple {kind!r} tracks")
            header = data(tr, b"tkhd")
            duration = (struct.unpack_from(">Q", header, 28) if header[0] else
                        struct.unpack_from(">I", header, 20))[0]
            rate = timescale(data(tr, b"mdia", b"mdhd"))
            table = box(tr, b"mdia", b"minf", b"stbl")
            codec = data(table, b"stsd", limit=16)[12:16]
            times = list(struct.iter_unpack(">II", data(table, b"stts")[8:]))
            count = struct.unpack_from(">I", data(table, b"stsz", limit=12), 8)[0]
            if not times or count != sum(n for n, _ in times):
                raise ValueError(f"{path.name} sample tables disagree")
            result[kind] = (codec, rate, count, times, duration, movie_rate,
                            tuple(v >> 16 for v in struct.unpack(">II", header[-8:])))
        return result


def verify(path, count, audio=False, *, height=1080):
    info = tracks(path)
    codec, rate, samples, times, duration, scale, size = info[b'vide']
    # Media Foundation capture may round timestamps to the nearest tick.
    if (codec != b'avc1' or samples != count or size != (height*16//9,height) or rate <= 0
            or any(abs(dt*60-rate)>60 for _,dt in times)):
        raise ValueError(f'Unexpected video timing or resolution in {path}')
    if audio:
        if duration*60 != count*scale or any(dt*60 != rate for _,dt in times):
            raise ValueError(f'Unexpected final frame cadence in {path}')
        codec, rate, _, times, duration, scale, _ = info[b'soun']
        if (codec != b'mp4a' or rate != 44100 or duration*60 != count*scale
                or not 0 <= sum(n*dt for n,dt in times)-count*735 <= 2048):
            raise ValueError(f'Unexpected soundtrack timing in {path}')


def split(cuts, count, target):
    """Return half-open spans. A continuous camera move is never interrupted."""
    available = sorted(set(cuts) | {0, count})
    if target < 1 or count < 1 or available[0] < 0 or available[-1] > count:
        raise ValueError('Invalid cut boundaries')
    start = 0
    while start < count:
        if count-start <= 1.25*target:
            end = count
        else:
            end = min((k for k in available if k > start), key=lambda k: abs(k-start-target))
        yield start, end
        start = end


def part_indices(start, end, count):
    warmup = 48 if not start else 80
    samples = [max(0, k) for k in range(start-warmup, end)]
    # Autoplay advances by one tick before the first capture. One extra
    # key at each end avoids both an off-by-one and a stop on the last tick.
    keys = [max(0, samples[0]-1), *samples, min(count-1, samples[-1])]
    return samples, keys, warmup


def pack(obj):
    return json.dumps(obj, ensure_ascii=False, allow_nan=False, separators=(',', ':')).encode()


def native_targets(obj):
    """Disable temporal upscaling only in the export copies of scene settings."""
    if isinstance(obj, dict):
        if isinstance(obj.get('temporalAA'), dict):
            obj['temporalAA']['renderScale'] = 1.0
        for value in obj.values():
            native_targets(value)
    elif isinstance(obj, list):
        for value in obj:
            native_targets(value)


def check_targets(log, height):
    # Older launchers don't report the scene grid separately. Newer ones
    # can also catch a lower-resolution input from an overriding volume.
    target = f'{height*16//9}x{height}'
    for line in log.splitlines():
        if 'Video capture: scene RT ' in line and not line.strip().endswith(
                f'scene RT {target}, display {target}'):
            raise ValueError(f'Unexpected capture target: {line}')


def temporary(stack, path, data):
    # All cuts are queued together. Retain only a checksum until cleanup.
    digest = sha256(data).digest()
    def cleanup():
        if path.is_file() and sha256(path.read_bytes()).digest() == digest:
            path.unlink()
    with path.open('xb') as dst:
        dst.write(data)
    stack.callback(cleanup)


def render(args, folder):
    content = args.project.parent/'Content'
    scene = json.loads((content/args.map).read_bytes())
    native_targets(scene)
    entities = scene['persistentLevel']['entities']
    body, = [e['components']['skeletalMesh'] for e in entities if e['name'] == 'Body']
    clip = json.loads((content/body['animation']['clip']).read_bytes())
    camera = json.loads(args.camera.read_bytes())
    frames = camera['frames']
    n = len(frames)
    if (clip['sampleRate'] != 60 or clip['version'] != 2 or
            any(len(t['keys']) != n for t in clip['tracks'])
            or not body['animation']['autoPlay'] or not body['secondaryMotion']['enabled']):
        raise ValueError('Expected a matching dense, autoplaying 60 Hz clip with simulation enabled')
    spans = list(split(camera['cuts'], n, args.segment_frames))
    parts = {}
    # Run long takes together, minimizing time spent waiting for a single job.
    order = sorted(spans, key=lambda span: span[0]-span[1])
    commands = []
    with ExitStack() as files:
        for start, end in order:
            tag = '__MmdCapture'+uuid4().hex
            prefix = folder/f'{start:07d}'
            animation = content/'Characters/Cinderella/Animations'/(tag+'.anim')
            scene_file = content/'Scenes'/(tag+'.map')
            samples, keys, warmup = part_indices(start, end, n)
            tracks = [dict(bone=t['bone'], keys=[dict(t['keys'][k], time=i/60)
                      for i,k in enumerate(keys)]) for t in clip['tracks']]
            temporary(files, animation, pack(dict(clip, duration=(len(keys)-1)/60, tracks=tracks)))
            body['animation']['clip'] = animation.relative_to(content).as_posix()
            temporary(files, scene_file, pack(scene))
            cam = prefix.with_suffix('.json')
            cuts = set(camera['cuts'])
            cam.write_bytes(pack(dict(version=1, frames=[frames[i] for i in samples],
                                cuts=[i for i,k in enumerate(samples) if not i or k in cuts])))
            log, movie = prefix.with_suffix('.log'), prefix.with_suffix('.mp4')
            cmd = [args.editor, '--project', args.project, '--map', scene_file.relative_to(content).as_posix(),
                   '--frames', len(samples), '--fixed-fps', 60, '--width', args.height*16//9, '--height', args.height,
                   '--camera-track', cam, '--garment-mode', 'Realtime', '--capture-video', movie]
            commands.append((cmd, log, movie))
            parts[start] = (movie, warmup, len(samples))
        usage = run_captures(commands, ceiling=70, jobs=args.jobs)
        print('Peak sampled host CPU', max(usage), flush=True)
        for _,log,movie in commands:
            frames_written = parts[int(movie.stem)][2]
            text = log.read_text(errors='replace')
            if f'Rendered {frames_written} frames' not in text or 'Garment Realtime:' not in text:
                raise RuntimeError(f'Incomplete simulation or capture. See {log}')
            check_targets(text, args.height)
            verify(movie, frames_written, height=args.height)
    return [parts[start] for start,_ in spans]


def join(ffmpeg, parts, output, audio=None, skip_samples=0, *, saugu_source=None,
         height=1080, last_cut=None, decode_threads=None):
    inputs, graph = [], []
    count = sum(n-w for _,w,n in parts)
    credits, titles = None, ''
    if saugu_source is not None:
        import SauguTitles
        credits = SauguTitles.notes(saugu_source)
        # Fade in over the natural settling motion after the final camera cut.
        # Do not trim, freeze or extend either track for the credits.
        scale = height//1080
        if last_cut is None or not 0 <= last_cut < count - 75:
            raise ValueError('Expected the final SAUGU camera cut and a moving closing shot')
        titles = f',{SauguTitles.opening(scale)},{SauguTitles.closing((last_cut+12)/60,scale)}'
    if decode_threads is not None and not 1 <= decode_threads <= 8:
        raise ValueError('Expected one to eight video decode threads per input')
    for i,(movie,w,n) in enumerate(parts):
        # The concat filter consumes clips in sequence. Keep the low-memory
        # default for large batches, but allow parallel decoding of 4K frames.
        if decode_threads is not None or i:
            inputs.extend(['-threads:v', decode_threads or 1])
        inputs.extend(['-i', movie])
        graph.append(f'[{i}:v]trim=start_frame={w}:end_frame={n},settb=1/60000,setpts=N*1000[v{i}]')
    labels = ''.join(f'[v{i}]' for i in range(len(parts)))
    graph.append(f'{labels}concat=n={len(parts)}:v=1:a=0,settb=1/60000,setpts=N*1000{titles}[out]')
    options = ['-map','[out]','-r',60,'-video_track_timescale',60000,'-movie_timescale',44100,
               '-movflags','+faststart']
    sidecar = output.with_name(output.stem+'-Credits.txt')
    if credits:
        if sidecar.exists():
            raise FileExistsError(sidecar)
        options.extend(['-metadata',f'title={SauguTitles.SONG} | Cinderella',
                        '-metadata',f'artist={SauguTitles.ARTIST}', '-metadata','comment='+credits])
    if audio:
        inputs.extend(['-i',audio])
        graph.append(f'[{len(parts)}:a]aresample=44100,atrim=start_sample={skip_samples},'
                     f'asetpts=PTS-STARTPTS,apad,atrim=end_sample={count*735}[song]')
        options.extend(['-map','[song]','-c:a','aac','-b:a','256k'])
    from tempfile import TemporaryDirectory
    if output.exists():
        raise FileExistsError(output)
    with TemporaryDirectory(dir=output.parent) as directory:
        staged = Path(directory)/output.name
        codec = encode_h264(ffmpeg, [*inputs, '-filter_complex',';'.join(graph), *options], staged)
        verify(staged, count, audio=bool(audio), height=height)
        if credits:
            notes = Path(directory)/sidecar.name
            notes.write_text(credits, encoding='utf-8-sig')
            notes.rename(sidecar)
        try:
            staged.rename(output)
        except OSError:
            if credits:
                sidecar.unlink()
            raise
    return codec


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('camera', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--map', default='Scenes/CinderellaMmdFull.map')
    parser.add_argument('--project', type=Path, default=Path('Projects/HatsuneMiku/HatsuneMiku.project'))
    parser.add_argument('--editor', type=Path, default=Path('Build/Bin/Dist/MikuEditorLauncher.exe'))
    parser.add_argument('--ffmpeg', default=shutil.which('ffmpeg'))
    parser.add_argument('--jobs', type=int, default=2, choices=range(1,7))
    parser.add_argument('--decode-threads', type=int, choices=range(1,9),
                        help='Video decoder threads per segment for the final join')
    parser.add_argument('--height', type=int, default=1080, choices=(1080,2160),
                        help='Native 16:9 scene target and video height, no upscaling')
    parser.add_argument('--segment-frames', type=int, default=1500)
    parser.add_argument('--audio', type=Path)
    parser.add_argument('--skip-samples', type=int, default=0)
    parser.add_argument('--saugu-titles', type=Path, metavar='FREELY_TOMORROW_DIR',
                        help='Overlay the Cinderella/SAUGU title and credits on the first and last shots')
    args = parser.parse_args()
    if args.output.exists() or args.output.suffix.lower() != '.mp4':
        parser.error('Supply an unused .mp4 output path')
    if not args.ffmpeg or not args.editor.is_file() or args.skip_samples < 0:
        parser.error('Check --ffmpeg, --editor and --skip-samples')
    if args.audio and not args.audio.is_file():
        parser.error('Missing audio file')
    if args.saugu_titles:
        if not (args.saugu_titles/'VideoCredits_SAUGU_LiYuMoXi.txt').is_file():
            parser.error('Missing SAUGU / 黎雨沫曦 credits')
        if args.output.with_name(args.output.stem+'-Credits.txt').exists():
            parser.error('Choose a new output name to preserve existing credits')
    configure_batch()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    folder = Path(mkdtemp(prefix='capture-', dir=args.output.parent))
    print('Saving segments in', folder, flush=True)
    parts = render(args, folder)
    (folder/'parts.json').write_bytes(pack([(p.name,w,n) for p,w,n in parts]))
    codec = join(args.ffmpeg, parts, args.output, args.audio, args.skip_samples,
                 saugu_source=args.saugu_titles, height=args.height,
                 decode_threads=args.decode_threads,
                 last_cut=max(json.loads(args.camera.read_bytes())['cuts'], default=0))
    print(codec, args.output, tracks(args.output)[b'vide'][2], 'frames')


if __name__ == '__main__':
    main()
