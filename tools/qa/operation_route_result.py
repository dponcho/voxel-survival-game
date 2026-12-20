"""Recheck the consumed operation process from byte-preserved artifacts. Never launch it."""
import argparse
import json
from pathlib import Path
import tempfile

import operation_route_ci as launch
import operation_route_review as review
from operation_route import digest, read, require, sha
from operation_route_preflight import same, PROOF, PROOF_SHA, DECLARATION_SHA

EVIDENCE = review.ROOT/'docs/evidence/m1-operation-observation-2026-12-17.json'
CONTEXT = dict(repository='dponcho/voxel-survival-game', pr=2, run_id='50116570178', run_attempt=1,
               source_commit='ca97baa3968f5abf701de5909d26e2dc0f691729',
               workflow_commit='79c9fc5ea814da9b52582600c2241d67e689d5f1')
RESERVATION = 'f69dbad63f30f88b674004b4f15eca8eb3a7bad4'
PREFIXES = dict(preflight='Cairn-operation-preflight-', windows='Cairn-operation-observation-',
                linux='Cairn-operation-replay-')


def fingerprint(obj):
    return digest(json.dumps(obj, sort_keys=True, separators=(',', ':'), allow_nan=False).encode())


def check_ci(ci):
    require(fingerprint(ci) == '8a217883b6e6834b00eece553a5437f3ce2d10eb05403cebb53f075fb308ecae',
            'Changed CI receipt')
    jobs = {job['name']: job for job in ci['jobs']}
    required = {'static', 'plan', 'operation-route / observe', 'operation-route / replay'}
    require(ci['run']['id'] == int(CONTEXT['run_id']) and ci['run']['conclusion'] == 'success' and
            required <= jobs.keys() and len(jobs) == len(ci['jobs']) and all(
                job['run_id'] == ci['run']['id'] and job['conclusion'] == ('success' if name in required else 'skipped')
                for name, job in jobs.items()), 'Wrong process or job outcome')
    require(set(ci['artifacts']) == set(PREFIXES), 'Unexpected process archive')
    for key, a in ci['artifacts'].items():
        run = a['workflow_run']
        require(run['id'] == ci['run']['id'] and run['head_sha'] == CONTEXT['source_commit'] and
                run['head_branch'] == 'codex/m1-engine-proof' and run['repository_id'] == run['head_repository_id'] == 1357754146
                and a['name'] == PREFIXES[key]+CONTEXT['workflow_commit'], 'Mixed observation archives')


def replay(path, player=None):
    folder = path/'windows'
    before = read(folder/'preflight.json')
    claim = read(folder/'reservation.json')
    launch.check_claim(claim, before)
    require(same(before['context'], CONTEXT) and claim['commit'] == RESERVATION and
            (path/'preflight/preflight.json').read_bytes() == (folder/'preflight.json').read_bytes() and
            sha(folder/'declaration.json') == DECLARATION_SHA and sha(PROOF) == PROOF_SHA and
            same(read(folder/'request.json'), launch.ACTIVE) and
            same(read(folder/'reservation-attempt.json'), dict(context=CONTEXT, ref=launch.REF)), 'Wrong assignment')
    proof = read(PROOF)
    build = review.saved(proof)
    require(same(launch.review.binding(proof, build), before['review']['candidate']) and
            before['review']['declaration_sha256'] == DECLARATION_SHA, 'Candidate or configuration changed')
    observation = launch.read_observation(launch.route.load_files(folder/'raw'), build, proof['candidate']['pck_sha256'])
    process = read(folder/'process.json')
    launch.check_execution(read(folder/'launch.json'), process, CONTEXT, observation['verdict'])
    windows = read(folder/'windows.json')
    linux = read(path/'linux/operation-downloaded-recheck.json')
    records = {p.name: sha(p) for p in folder.iterdir() if p.is_file() and p.name != 'windows.json'}
    require(same(windows, linux) and same(windows, dict(schema='cairn-operation-observation-audit-1',
            context=CONTEXT, reservation_commit=RESERVATION, declaration_sha256=DECLARATION_SHA, process=process,
            observation=observation, evidence_verified=True, qualified=False, shipping_cost=None,
            target_performance='not_run', retry=False, record_sha256=records)), 'Independent observation mismatch')
    if player:
        require(same(windows, launch.audit(folder, CONTEXT, player, active=launch.plan())), 'Portable replay differs')
    return windows


def check(proof, player=None, archives=None):
    check_ci(proof['ci'])
    require(fingerprint(proof['raw']) == '568fd4bd3a54d24c25256e6aac1e2f35ccf65bad68d7b53d0e25d6bd296150da',
            'Changed observation archive')
    raw = review.unbundle(proof['raw'])
    with tempfile.TemporaryDirectory(prefix='cairn-operation-') as tmp:
        root = Path(tmp)
        if archives:
            for key, artifact in proof['ci']['artifacts'].items():
                review.archive.extract_artifact(archives/(key+'.zip'), artifact, root/key)
            actual = {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob('*') if p.is_file()}
            require(raw == actual, 'Original archives differ')
        else:
            for name, data in raw.items():
                path = root/name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
        actual = replay(root, player)
        require(same(proof['audit'], actual), 'Committed observation changed')
        return actual


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--player', type=Path)
    parser.add_argument('--archives', type=Path)
    args = parser.parse_args()
    result = check(read(EVIDENCE), args.player, args.archives)
    print(json.dumps(result['observation']['verdict']))
