"""Validate character shader archives and index unique programs per material and platform.

Each map hashes its ordered UE shader IDs. BytecodeSHA256 fingerprints every
exported file on the given platform, including parts outside the DXIL bitcode.
Both platforms use the material's SM6 pixel signature for the Miku profile.
"""
import argparse
from collections import Counter, defaultdict
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import struct


STAGES = ('Vertex', 'Pixel', 'Compute', 'RayHitGroup')
FORMATS = {'PCD3D_SM5': 'dxbc', 'PCD3D_SM6': 'dxil'}
FIELDS = ('Role', 'Material', 'Platform', 'ShaderOwner', 'Profile', 'MapHashes', *STAGES,
          'Programs', 'Passes', 'SM6PixelSignature', 'BytecodeSHA256')
TABLE = Path(__file__).with_name('ShaderBindings.csv')


def require(condition, problem):
    if not condition:
        raise ValueError(problem)


def load_profiles():
    mapping = json.loads(TABLE.with_name('ShaderProfiles.json').read_text(encoding='utf-8-sig'))
    profiles = {}
    for profile, signatures in mapping.items():
        for signature in signatures:
            require(re.fullmatch('[a-f0-9]{64}', signature) and signature not in profiles,
                    f'invalid or duplicate profile signature: {signature}')
            profiles[signature] = profile
    return profiles


def chunks(blob, header, count):
    """Read a DXContainer or RDAT directory. Both use absolute offsets and sized parts."""
    end = header + 4 * count
    require(0 < count and end <= len(blob), 'invalid part count')
    result = {}
    for offset, in struct.iter_unpack('<I', blob[header:end]):
        require(offset == end and offset + 8 <= len(blob), 'invalid part offset')
        tag, size = struct.unpack_from('<4sI', blob, offset)
        end = offset + 8 + size
        require(tag not in result and end <= len(blob), f'duplicate or truncated part {tag!r}')
        result[tag] = blob[offset + 8:end]
    require(end == len(blob), 'unaccounted bytes after last part')
    return result


def check_hit_group(rdat):
    # A DXIL library is not necessarily a hit group. Check the exported function
    # kinds in DXC's RDAT FunctionTable (part 4) rather than guessing from its name.
    version, count = struct.unpack_from('<II', rdat)
    table = chunks(rdat, 8, count)[struct.pack('<I', 4)]
    records, stride = struct.unpack_from('<II', table)
    require(version == 0x10 and stride >= 20 and 8 + stride * records == len(table), 'bad RDAT function table')
    kinds = {struct.unpack_from('<I', table, 8 + i * stride + 16)[0] for i in range(records)}
    require(kinds and kinds <= {8, 9, 10}, 'expected intersection, any-hit or closest-hit exports')


def check_container(blob, fmt, stage):
    magic, signature, version, size, count = struct.unpack_from('<4s16sIII', blob)
    require(magic == b'DXBC' and any(signature) and version == 1 and size == len(blob), 'invalid DXContainer header')
    parts = chunks(blob, 32, count)
    code = parts.keys() & {b'SHEX', b'SHDR', b'DXIL'}
    require(len(code) == 1 and (b'DXIL' in code) == (fmt == 'dxil'), 'wrong shader format')
    program = parts[code.pop()]
    profile, words = struct.unpack_from('<II', program)
    kind = {'Pixel': 0, 'Vertex': 1, 'Compute': 5, 'RayHitGroup': 6}[stage]
    require(words * 4 == len(program) and profile >> 16 == kind, 'wrong program size or stage')
    require((profile & 0xffff) >> 4 == (6 if fmt == 'dxil' else 5), 'wrong shader model')
    if fmt == 'dxil':
        magic, _, offset, length = struct.unpack_from('<4sIII', program, 8)
        payload = program[8 + offset:]
        require(magic == b'DXIL' and offset >= 16 and len(payload) == length and payload.startswith(b'BC\xc0\xde'),
                'invalid DXIL bitcode')
        # Source-free DXC HASH uses the MD5 of the bitcode, excluding its header.
        require(parts[b'HASH'] == bytes(4) + hashlib.md5(payload).digest(), 'DXIL HASH mismatch')
        if stage == 'RayHitGroup':
            check_hit_group(parts[b'RDAT'])


def check_library(library, container, platform):
    # Patched library indexes can point at bytecode from an earlier patch of the same chunk.
    match = re.fullmatch(r'[^/]+/Content/ShaderArchive-[^/]+_Chunk(\d+)-'
                         + platform + '-' + platform + r'\.ushaderbytecode', library)
    require(match and re.fullmatch(r'pakchunk' + match[1] + r'-ShaderBytecode-WindowsClient(?:_\d+_P)?\.utoc',
                                   container), f'inconsistent shader library or container: {library}, {container}')


class ShaderArchive:
    """A validated role directory. Program File paths are relative to directory."""

    def __init__(self, role_dir):
        self.root = Path(role_dir).resolve()
        self.role = self.root.name
        self.directory = self.root / 'Client/Shaders'
        self._programs = {}
        self._digests = {}
        self._maps = {}
        self._bindings = defaultdict(set)
        try:
            self._read()
        except (AttributeError, KeyError, TypeError, ValueError, struct.error, OSError) as exc:
            raise ValueError(f'{self.role} shader archive: {exc}') from exc

    def _read(self):
        source = json.loads((self.root / 'manifest.json').read_text(encoding='utf-8-sig'))
        data = json.loads((self.directory / 'manifest.json').read_text(encoding='utf-8-sig'))
        require(source['ShaderManifest'] == 'Client/Shaders/manifest.json' and
                source['Role'] == data['Role'] == self.role and source['GameBuild'] == data['ClientVersion'],
                'role, client version or manifest path mismatch')
        require(data['UnmatchedMaps'] == [], 'unmatched shader maps')
        materials = {}
        for item in source['Files']:
            if item['Category'] != 'Materials':
                continue
            path = Path(item['File'])
            name = path.stem
            package, _, obj = item['ObjectPath'].rpartition('.')
            require(name == obj == Path(package).name and name not in materials and path.suffix == '.json'
                    and (self.root / path).resolve().is_relative_to(self.root / 'Client/Materials')
                    and (self.root / path).stat().st_size == item['Bytes'], f'invalid material {name}')
            materials[name] = package + '.uasset'

        for item in data['Programs']:
            require(isinstance(item, dict), 'expected a program record')
            try:
                self._add_program(item)
            except (KeyError, TypeError, ValueError, struct.error, OSError) as exc:
                raise ValueError(f"{item.get('File')}: {exc}") from exc
        files = {p.relative_to(self.directory).as_posix() for p in (self.directory / 'Bytecode').rglob('*') if p.is_file()}
        require(files == {p['File'] for p in self._programs.values()}, 'bytecode file list mismatch')
        for item in data['ShaderMaps']:
            self._add_map(item)
        used = {key for item in self._maps.values() for key in item['Programs']}
        require(used == self._programs.keys(), 'unreferenced programs')

        for item in data['MaterialBindings']:
            name, platform = item['Material'], item['Platform']
            path, _, owner = item['ShaderOwner'].rpartition('.')
            key = platform, item['MapHash']
            require(item['Role'] == self.role and materials[name] == item['Package']
                    and path.startswith('/Game/') and owner == path.rsplit('/', 1)[-1] and owner
                    and key in self._maps, f'bad material binding {name}: {key}')
            maps = self._bindings[name, platform, owner]
            require(key not in maps, f'duplicate binding {name}: {key}')
            maps.add(key)
        require({k for group in self._bindings.values() for k in group} == self._maps.keys(), 'unbound maps')
        require({(name, platform) for name, platform, _ in self._bindings} ==
                {(name, platform) for name in materials for platform in FORMATS}, 'missing material platform')
        formats = Counter(p['Format'] for p in self._programs.values())
        totals = dict(Materials=len(materials), ShaderMaps=len(self._maps), RequestedShaderMaps=len(self._maps),
                      Programs=len(self._programs), DXIL=formats['dxil'], DXBC=formats['dxbc'], UnrealPayloads=0)
        counts = source['Counts']
        require(all(data['Stats'][k] == n for k, n in totals.items()) and
                counts['Materials'] == len(materials) and counts['ShaderPrograms'] == len(self._programs)
                and counts['ShaderMaps'] == len(self._maps), 'manifest counts mismatch')

    def _add_program(self, item):
        key, stage, digest = item['Id'], item['Stage'], item['ShaderHash']
        platform = key.partition('/')[0]
        fmt = FORMATS[platform]
        require(re.fullmatch('[A-F0-9]{40}', digest) and key == f'{platform}/{digest}' and key not in self._programs
                and stage in STAGES and item['Format'] == fmt
                and item['File'] == f'Bytecode/{platform}/{stage}/{digest}.{fmt}', f'inconsistent program ID: {key}')
        check_library(item['Library'], item['BytecodeContainer'], platform)
        path = self.directory / item['File']
        require(path.resolve().is_relative_to(self.directory), 'bytecode escapes archive')
        blob = path.read_bytes()
        require(len(blob) == item['Bytes'], 'wrong bytecode size')
        check_container(blob, fmt, stage)
        self._programs[key] = item
        self._digests[key] = hashlib.sha256(blob).digest()

    def _add_map(self, item):
        platform, digest = item['Platform'], item['MapHash']
        key = platform, digest
        ids = item['Programs']
        require(platform in FORMATS and key not in self._maps and ids and len(ids) == len(set(ids)),
                f'invalid or duplicate map {key}')
        check_library(item['Library'], item['LibraryContainer'], platform)
        checksum = hashlib.sha1()
        for program in ids:
            entry = self._programs[program]
            require(program.startswith(platform + '/') and item['Library'] == entry['Library'],
                    f'wrong platform or library for {program} in {key}')
            checksum.update(bytes.fromhex(entry['ShaderHash']))
        require(checksum.hexdigest().upper() == digest, f'invalid map hash {key}')
        seen = set()
        for shader_pass in item['Passes']:
            i = shader_pass['ResourceIndex']
            record = shader_pass['Type'], shader_pass['VertexFactory'], i
            require(type(i) is int and 0 <= i < len(ids) and shader_pass['Program'] == ids[i]
                    and record not in seen and all(re.fullmatch('[A-F0-9]{16}', tag) for tag in record[:2]),
                    f'bad pass in {key}: {shader_pass}')
            seen.add(record)
        self._maps[key] = item

    def owners(self, material_stem: str) -> set[str]:
        return {owner for name, _, owner in self._bindings if name == material_stem}

    def pass_programs(self, material, platform, pass_type):
        return {self._programs[p['Program']]['ShaderHash']
                for (name, target, _), group in self._bindings.items() if name == material and target == platform
                for key in group for p in self._maps[key]['Passes'] if p['Type'] == pass_type}

    def _ids(self, maps):
        return sorted({key for m in maps for key in self._maps[m]['Programs']})

    def _material_ids(self, material, platform):
        return self._ids(key for (name, target, _), group in self._bindings.items()
                         if name == material and platform == target for key in group)

    def material_programs(self, platform: str):
        """Yield (material stem, program record, file SHA-256) once per binding and program."""
        for name in sorted({name for name, target, _ in self._bindings if target == platform}):
            for key in self._material_ids(name, platform):
                yield name, self._programs[key], self._digests[key].hex()

    def programs(self, material_stem: str, platform: str, stage: str) -> list[dict]:
        """Return each referenced program once, ordered by its original Id."""
        return [self._programs[k] for k in self._material_ids(material_stem, platform)
                if self._programs[k]['Stage'] == stage]

    def signature(self, material_stem: str, platform: str, stage: str) -> str:
        """Fingerprint the distinct stage payloads, independent of map order and UE aliases."""
        programs = self.programs(material_stem, platform, stage)
        digests = {self._digests[p['Id']] for p in programs}
        return hashlib.sha256(b''.join(sorted(digests))).hexdigest() if digests else ''

    def rows(self, profiles):
        for (name, platform, owner), maps in sorted(self._bindings.items()):
            ids = self._ids(maps)
            stages = Counter(self._programs[key]['Stage'] for key in ids)
            signature = self.signature(name, 'PCD3D_SM6', 'Pixel')
            require(signature in profiles, f'unknown SM6 pixel signature for {self.role}/{name}: {signature}')
            # Include program IDs in the digest so swapping two files also changes it.
            digest = hashlib.sha256()
            for key in ids:
                digest.update(bytes.fromhex(self._programs[key]['ShaderHash']))
                digest.update(self._digests[key])
            yield (self.role, name, platform, owner, profiles[signature], '|'.join(sorted(h for _, h in maps)),
                   *(stages[s] for s in STAGES), len(ids), sum(len(self._maps[m]['Passes']) for m in maps),
                   signature, digest.hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('resources', type=Path, help='CharacterResources directory')
    parser.add_argument('--check', action='store_true', help='compare to the committed CSV without modifying it')
    args = parser.parse_args()
    output = io.StringIO()
    writer = csv.writer(output, lineterminator='\n')
    writer.writerow(FIELDS)
    profiles = load_profiles()
    manifests = sorted(args.resources.glob('*/manifest.json'))
    if not manifests:
        parser.error('no character manifests found')
    for manifest in manifests:
        archive = ShaderArchive(manifest.parent)
        writer.writerows(archive.rows(profiles))
        print(f'{archive.role}: {len(archive._bindings)} bindings, {len(archive._maps)} maps, '
              f'{len(archive._programs)} unique programs')
    if args.check:
        if TABLE.read_text(encoding='utf-8') != output.getvalue():
            parser.error(f'shader table changed: {TABLE}')
    else:
        TABLE.write_text(output.getvalue(), encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
