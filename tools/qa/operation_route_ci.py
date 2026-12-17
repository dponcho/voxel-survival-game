"""Launch one assigned Windows observation, then replay its saved directory without a game."""
import argparse
import base64
import hashlib
import json
import os
from pathlib import Path, PureWindowsPath
import re
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.request

import operation_route as route
import operation_route_preflight as review
import preparation_demand_ci as prior
from build_support import extract
from operation_route import digest, read, require, sha
from operation_route_preflight import ROOT, DECLARATION, DECLARATION_SHA, REQUEST, TIMEOUT, same

PLAYER = ROOT/'build/published-player/Cairn-windows-x86_64.zip'
DESTINATION = ROOT/'build/operation-player'
REPORT = ROOT/'reports/operation-observation'
DOWNLOADED = ROOT/'build/downloaded-operation'
REF = 'refs/heads/codex/reserved-operation-route-'+DECLARATION_SHA
SOURCES = ('tools/qa/operation_route_ci.py', 'tools/qa/operation_route_preflight.py',
           'tools/qa/operation_route_review.py', 'tools/qa/operation_route.py',
           'tools/qa/operation_witness.py', 'tools/qa/preparation_demand_ci.py',
           'tools/qa/mesh_retirement_review.py', 'tools/ci/build_support.py',
           '.github/workflows/ci.yml', '.github/workflows/operation-route.yml')
ACTIVE = dict(enabled=True, declaration_sha256=DECLARATION_SHA)


def write(path, value):
    with path.open('x', encoding='utf-8', newline='\n') as stream:
        json.dump(value, stream, indent=2, sort_keys=True, allow_nan=False)
        stream.write('\n')


def plan(request=REQUEST):
    item = route.parse(request.read_bytes())
    if same(item, dict(enabled=False, declaration_sha256=None)):
        return False
    require(same(item, ACTIVE) and sha(DECLARATION) == DECLARATION_SHA and
            not prior.plan() and not prior.recheck_plan(), 'Unreviewed or overlapping route request')
    return True


def assignment(preflight):
    ctx = preflight['context']
    return dict(schema='cairn-operation-assignment-1', ref=REF, context=ctx,
                preflight_sha256=digest(json.dumps(preflight, sort_keys=True, separators=(',', ':')).encode()),
                declaration_sha256=DECLARATION_SHA, portable_sha256=preflight['review']['candidate']['portable_sha256'],
                processes=1, automatic_retry=False)


def preflight(ctx, player=PLAYER, active=True):
    return dict(context=ctx, review=review.verify(player, active=active),
                sources={name: sha(ROOT/name) for name in SOURCES}, request=ACTIVE)


def prepare():
    require(sys.platform == 'win32' and plan(), 'Only the explicit Windows request can launch')
    ctx = prior.context()
    REPORT.mkdir(parents=True, exist_ok=False)
    require(not DESTINATION.exists(), 'Existing player directory')
    verified = preflight(ctx)
    extract(PLAYER, DESTINATION)
    check_extraction(verified)
    shutil.copyfile(DECLARATION, REPORT/'declaration.json')
    shutil.copyfile(REQUEST, REPORT/'request.json')
    write(REPORT/'preflight.json', verified)


def check_extraction(before):
    frozen = before['review']['candidate']
    require(sha(DESTINATION/'Cairn.exe') == frozen['exe_sha256'] and
            sha(DESTINATION/'Cairn.pck') == frozen['pck_sha256'], 'Extracted executable or PCK changed')


def check_claim(receipt, before):
    require(receipt['ref'] == REF and re.fullmatch('[0-9a-f]{40}', receipt['commit']),
            'Invalid assignment reference')
    data = base64.b64decode(receipt['base64'], validate=True)
    header = b'blob '+str(len(data)).encode()+b'\0'
    require(0 < len(data) <= 16384 and hashlib.sha1(header+data).hexdigest() == receipt['git_blob_sha'] and
            same(route.parse(data), assignment(before)), 'Wrong run or candidate assignment')


def reserve(folder=REPORT, env=None, opener=None, clock=time.monotonic, pause=time.sleep):
    env = os.environ if env is None else env
    ctx = prior.context(env)
    before = read(folder/'preflight.json')
    require(same(ctx, before['context']), 'Wrong preflight context')
    write(folder/'reservation-attempt.json', dict(context=ctx, ref=REF))
    token = env.get('CAIRN_RESERVATION_READ_TOKEN', '')
    require(token, 'Missing read-only token')
    opener = opener or urllib.request.build_opener(prior.NoRedirect)

    def get(path):
        request = urllib.request.Request('https://api.github.com/repos/'+prior.REPOSITORY+path, headers={
            'Authorization': 'Bearer '+token, 'Accept': 'application/vnd.github+json',
            'X-GitHub-Api-Version': '2022-11-28'})
        with opener.open(request, timeout=15) as response:
            require(response.status == 200, 'Assignment read refused')
            return json.load(response)

    # Only a missing, not-yet-created assignment may be polled. Never create,
    # replace or delete it in CI. The verification step alone has a read token.
    deadline = clock()+420
    while True:
        try:
            ref = get('/git/ref/'+REF.removeprefix('refs/'))
            break
        except urllib.error.HTTPError as exc:
            if exc.code != 404 or clock() >= deadline:
                raise
            pause(5)
    commit = ref['object']['sha']
    require(ref['ref'] == REF and ref['object']['type'] == 'commit' and
            re.fullmatch('[0-9a-f]{40}', commit), 'Wrong permanent reference')
    item = get('/contents/build/operation-route-assignment.json?ref='+commit)
    require(item['encoding'] == 'base64' and 0 < item['size'] <= 16384, 'Assignment encoding')
    receipt = dict(ref=REF, commit=commit, base64=item['content'].replace('\n', ''), git_blob_sha=item['sha'])
    check_claim(receipt, before)
    write(folder/'reservation.json', receipt)


def command(player, folder):
    return [str(player), '--headless', '--', '--operation-route',
            '--operation-declaration='+str(folder/'declaration.json'),
            '--operation-output='+str(folder/'raw')]


def execute_once(folder, exe, ctx, env, spawn=subprocess.Popen, clock=time.monotonic):
    require(not (folder/'raw').exists(), 'Output already exists')
    args = command(exe, folder)
    write(folder/'launch.json', dict(context=ctx, command=args, timeout_seconds=TIMEOUT, automatic_retry=False))
    begin = clock()
    result = dict(spawn_attempts=1, engine_processes=0, pid=None, returncode=None, timed_out=False, error=None)
    with (folder/'process.log').open('xb') as log:
        try:
            proc = spawn(args, cwd=exe.parent, stdout=log, stderr=subprocess.STDOUT, env=env)
            result.update(engine_processes=1, pid=proc.pid)
            try:
                result['returncode'] = proc.wait(timeout=max(0, TIMEOUT-(clock()-begin)))
            except subprocess.TimeoutExpired:
                result['timed_out'] = True
                proc.kill()
                result['returncode'] = proc.wait()
        except OSError as error:
            result['error'] = type(error).__name__
    result['elapsed_seconds'] = clock()-begin
    write(folder/'process.json', result)
    return result


def run():
    require(sys.platform == 'win32' and plan(), 'Only the assigned Windows process may run')
    ctx = prior.context()
    before = read(REPORT/'preflight.json')
    require(same(before, preflight(ctx)) and sha(REPORT/'declaration.json') == DECLARATION_SHA and
            (REPORT/'request.json').read_bytes() == REQUEST.read_bytes(), 'Preflight changed')
    check_claim(read(REPORT/'reservation.json'), before)
    check_extraction(before)
    user = ROOT/'build/operation-userdata'
    user.mkdir(exist_ok=False)
    env = {k: v for k, v in os.environ.items() if k.upper() in (
        'SYSTEMROOT', 'WINDIR', 'SYSTEMDRIVE', 'TEMP', 'TMP', 'PATH', 'COMSPEC', 'NUMBER_OF_PROCESSORS',
        'PROCESSOR_ARCHITECTURE', 'USERPROFILE', 'PROGRAMDATA')}
    env.update(APPDATA=str(user), LOCALAPPDATA=str(user))
    result = execute_once(REPORT, DESTINATION/'Cairn.exe', ctx, env)
    print(json.dumps(result))
    require(result['returncode'] in (0, 1) and not result['timed_out'] and not result['error'],
            'Process unavailable or incomplete. Preserve output without another attempt.')


def read_observation(files, build, pck):
    def validate(data):
        return route.validate(data, build, 'release', pck, declaration=DECLARATION_SHA)

    verdict = validate(files)
    # Re-sign the result and terminal receipt. A digest-only rejection
    # would not demonstrate rejection of a changed workload or outcome.
    def changed(edit):
        data = dict(files)
        result = route.parse(data['result.json'])
        receipt = route.parse(data['receipt.json'])
        edit(result, receipt)
        data['result.json'] = json.dumps(result, separators=(',', ':')).encode()
        receipt['result'].update(bytes=len(data['result.json']), sha256=digest(data['result.json']))
        data['receipt.json'] = json.dumps(receipt, separators=(',', ':')).encode()
        return data

    validate(changed(lambda *args: None))
    faults = dict(declaration=lambda r, t: r['work'].update(declaration_sha256='0'*64),
                  retry=lambda r, t: r.update(automatic_retry=True),
                  identity=lambda r, t: r['identity'].update(exe_sha256='0'*64),
                  tick=lambda r, t: r['work'].update(ticks=4321),
                  writer=lambda r, t: t['result'].update(closed=False),
                  counter=lambda r, t: r['witness'].update(completed='999999999'),
                  qualification=lambda r, t: r.update(qualified=True),
                  prefix=lambda r, t: r['prefixes'][0].update(sha256='0'*64))
    for name, edit in faults.items():
        try:
            validate(changed(edit))
        except RuntimeError:
            continue
        raise RuntimeError('Accepted observation corruption '+name)
    result = route.parse(files['result.json'])
    w = result['witness']
    header, events = route.wire.decode(files['events.bin'] if w['passed'] else
                                       base64.b64decode(w['failed_base64'], validate=True))
    selected = set(header['max_ids']) | {header['first_failure']}
    fields = ('id', 'kind', 'phase', 'frame', 'parent', 'elapsed_usec', 'bytes', 'charged_after',
              'flags', 'status', 'body_cycles', 'full_cycles', 'uncertainty_cycles')
    work = result['work']
    return dict(verdict=verdict, rejected=sorted(faults), header=header,
                maxima_and_first_failure=[{k: e[k] for k in fields} for e in events if e['id'] in selected],
                work={k: work[k] for k in ('ticks', 'actors', 'accepted', 'saves', 'command_hash',
                      'edit_trace', 'readiness', 'samples', 'deadline_misses', 'peak_interval_usec', 'peaks')},
                files={k: dict(bytes=len(v), sha256=digest(v)) for k, v in files.items()})


def check_execution(launch, process, ctx, verdict):
    args = launch['command']
    exe = PureWindowsPath(args[0])
    folder = PureWindowsPath(args[-1].removeprefix('--operation-output=')).parent
    require(exe.is_absolute() and folder.is_absolute() and exe.name == 'Cairn.exe' and
            exe.parent.name == 'operation-player' and folder.name == 'operation-observation' and
            folder.parent.parent == exe.parent.parent.parent and
            same(launch, dict(context=ctx, command=command(exe, folder), timeout_seconds=TIMEOUT,
                              automatic_retry=False)), 'Unexpected command, context or timeout')
    require(process['spawn_attempts'] == process['engine_processes'] == 1 and
            type(process['pid']) is int and process['pid'] > 0 and process['error'] is None and
            process['timed_out'] is False and 0 < process['elapsed_seconds'] <= TIMEOUT and
            process['returncode'] == int(bool(verdict['failure'])), 'Exit or process population mismatch')


def audit(folder, ctx, player=PLAYER, active=True):
    before = read(folder/'preflight.json')
    require(same(before, preflight(ctx, player, active)) and
            sha(folder/'declaration.json') == DECLARATION_SHA and
            same(route.parse((folder/'request.json').read_bytes()), ACTIVE) and
            same(read(folder/'reservation-attempt.json'), dict(context=ctx, ref=REF)), 'Preflight or inputs changed')
    reservation = read(folder/'reservation.json')
    check_claim(reservation, before)
    log = (folder/'process.log').read_text(encoding='utf-8-sig', errors='replace')
    require('SCRIPT ERROR:' not in log and 'CAIRN_OPERATION_DECLARATION_REQUIRED' not in log and
            'CAIRN_OPERATION_CONTROL=' not in log and 'ERROR:' not in log, 'Engine or dispatch error')
    raw = route.load_files(folder/'raw')
    observation = read_observation(raw, read(player.parent/'BUILD_INFO.json'), before['review']['candidate']['pck_sha256'])
    process = read(folder/'process.json')
    check_execution(read(folder/'launch.json'), process, ctx, observation['verdict'])
    expected = {'preflight.json', 'request.json', 'declaration.json', 'reservation-attempt.json',
                'reservation.json', 'launch.json', 'process.json', 'process.log', 'raw'}
    require({p.name for p in folder.iterdir()} - {'windows.json'} == expected, 'Unexpected observation artifact')
    return dict(schema='cairn-operation-observation-audit-1', context=ctx, reservation_commit=reservation['commit'],
                declaration_sha256=DECLARATION_SHA, process=process, observation=observation,
                evidence_verified=True, qualified=False, shipping_cost=None, target_performance='not_run',
                retry=False, record_sha256={n: sha(folder/n) for n in sorted(expected-{'raw'})})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('plan', 'prepare', 'reserve', 'run', 'audit', 'replay'))
    action = parser.parse_args().action
    if action == 'plan':
        with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as out:
            out.write('operation='+str(plan()).lower()+'\n')
    elif action in ('prepare', 'reserve', 'run'):
        {'prepare': prepare, 'reserve': reserve, 'run': run}[action]()
    else:
        downloaded = action == 'replay'
        result = audit(DOWNLOADED if downloaded else REPORT, prior.context())
        if downloaded:
            require(same(read(DOWNLOADED/'windows.json'), result), 'Windows/Linux saved evidence differs')
            (ROOT/'reports').mkdir(exist_ok=True)
            write(ROOT/'reports/operation-downloaded-recheck.json', result)
        else:
            write(REPORT/'windows.json', result)
        print(json.dumps(result['observation']['verdict']))


if __name__ == '__main__':
    main()
