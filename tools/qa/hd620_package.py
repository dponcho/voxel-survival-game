"""Wrap an existing verified player for one rendered check. No engine launch."""
import argparse
import json
from pathlib import Path
import tempfile
import zipfile

import operation_route_result as result
from operation_route import digest, read, require, sha
from operation_route_ci import PLAYER, ROOT, extract, plan, prior
from operation_route_preflight import verify
from mesh_retirement_review import extract_artifact

NAME = 'Cairn-HD620-Check'
DESTINATION = ROOT/'dist'/NAME
LAUNCHER = 'Run-Cairn-Check.cmd'
WRAPPERS = (LAUNCHER, 'Read-me.txt')


def wrapper(name):
    text = (ROOT/'distribution/hd620'/name).read_text(encoding='ascii')
    return text.replace('\n', '\r\n').encode('ascii')


def validate_candidate(player):
    require(not plan() and not prior.plan() and not prior.recheck_plan(), 'Another request is active')
    release = verify(player)
    audit = result.check(read(result.EVIDENCE))
    verdict = audit['observation']['verdict']
    require(verdict['observation_valid'] is True and verdict['phases'] == 3 and not verdict['failure']
            and audit['retry'] is False and audit['declaration_sha256'] == release['declaration_sha256'],
            'No complete saved observation')
    return release['candidate']


def compare(folder, player):
    # Include license files, notices and workload descriptors in the comparison.
    expected = {name: digest(wrapper(name)) for name in WRAPPERS}
    with zipfile.ZipFile(player) as archive:
        for member in archive.infolist():
            if not member.is_dir():
                expected['Player/'+member.filename] = digest(archive.read(member))
    actual = {path.relative_to(folder).as_posix(): sha(path) for path in folder.rglob('*') if path.is_file()}
    require(actual == expected, 'Player or launcher contents changed')
    return dict(files=len(expected), exe=actual['Player/Cairn.exe'], pck=actual['Player/Cairn.pck'],
                launcher=actual[LAUNCHER], instructions=actual['Read-me.txt'])


def package(player, folder):
    validate_candidate(player)
    folder.mkdir(parents=True, exist_ok=False)
    extract(player, folder/'Player')
    for name in WRAPPERS:
        (folder/name).write_bytes(wrapper(name))
    return compare(folder, player)


def inspect(player, artifact, metadata):
    validate_candidate(player)
    require(metadata['name'] == NAME, 'Wrong package name')
    with tempfile.TemporaryDirectory(prefix='Cairn target ') as tmp:
        root = Path(tmp)
        receipt = extract_artifact(artifact, metadata, root)
        return dict(archive=receipt, contents=compare(root, player))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--player', type=Path, default=PLAYER)
    parser.add_argument('--folder', type=Path, default=DESTINATION)
    parser.add_argument('--inspect', type=Path, nargs=2, metavar=('ZIP', 'METADATA'))
    args = parser.parse_args()
    answer = (inspect(args.player, args.inspect[0], read(args.inspect[1])) if args.inspect
              else package(args.player, args.folder))
    print(json.dumps(answer, sort_keys=True))
