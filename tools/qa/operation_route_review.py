"""Reproduce a bounded controller proof from saved files only. No engine launch."""
import argparse
import base64
import json
import lzma
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

import mesh_admission_candidate_audit as audit
import mesh_retirement as lifetime
import mesh_retirement_review as archive
import operation_route as route
import operation_witness as witness
from operation_route import digest, read, require, sha
from shipping_saved_artifact_recheck import normalize
from terrain_budget import reasons

ROOT = Path(__file__).resolve().parents[2]
LABELS = ('editor', 'release')
PREFIXES = dict(player='Cairn-windows-x86_64-', export='Cairn-evidence-',
                qualification='Cairn-native-evidence-', linux='Cairn-counter-saved-recheck-')
FOLDERS = dict(player='build/published-player', export='build/downloaded-export-evidence',
               qualification='build/native-qualification-evidence', linux='linux')
JOBS = ('static', 'plan', 'windows / native / native-binaries', 'windows / export-and-test',
        'windows / counter-artifact-recheck')
CANDIDATE = ('portable_sha256', 'portable_bytes', 'exe_sha256', 'pck_sha256',
             'pck_entries_md5_verified', 'pe_imports_verified', 'self_tests_verified')
PREVIOUS = {'m1-operation-witness-cloud-2026-11-09.json':
            '6941f781a5f51d1cbebfbaa207e90612969009df7ff533ea66749b2b2c9bc4a1',
            'm1-operation-witness-saved-review-2026-11-09.json':
            '375f08c893def2ff195b2700f1cf57a44ebbcf7e1ba7bf30c9ebcc86d4cb0cfd'}
REQUESTS = ('operation-route-once.json', 'preparation-demand-once.json', 'preparation-demand-recheck-once.json')
SCHEMA = 'm1-operation-route-saved-1'
EVIDENCE = ROOT/'docs/evidence/m1-operation-route-cloud-2026-12-17.json'
MAX_ARCHIVED_BYTES = 16 * 1024 * 1024


def verify_ci(ci):
    run, source, game = ci['run'], ci['source_commit'], ci['checkout_commit']
    require(run['name'] == 'CI' and run['status'] == 'completed' and run['conclusion'] == 'success'
            and all(re.fullmatch('[0-9a-f]{40}', s) for s in (source, game, ci['source_tree']))
            and ci['checkout_tree'] == ci['source_tree'], 'No exact successful candidate tree')
    jobs = {j['name']: j for j in ci['jobs']}
    require(len(jobs) == len(ci['jobs']) and all(j['run_id'] == run['id'] and j['status'] == 'completed'
            for j in ci['jobs']) and
            all(jobs[n]['conclusion'] == 'success' for n in JOBS) and
            all(j['conclusion'] == 'skipped' for name, j in jobs.items() if name not in JOBS) and
            {'preparation-demand', 'preparation-recheck'} <= set(jobs), 'Required job or disabled launch')
    suites = [s for s in jobs['static']['steps'] if 'with sanitizers' in s['name']]
    require(len(suites) == 12 and all(s['conclusion'] == 'success' for s in suites), 'Sanitizer suites')
    artifacts = ci['artifacts']
    require(set(artifacts) == set(PREFIXES) and len({a['id'] for a in artifacts.values()}) == 4,
            'Expected four distinct archives')
    for label, a in artifacts.items():
        run_info = a['workflow_run']
        require(a['name'] == PREFIXES[label]+game and run_info['id'] == run['id']
                and run_info['head_sha'] == source and run_info['head_branch'] == 'codex/m1-engine-proof'
                and run_info['head_repository_id'] == run_info['repository_id'] == 1357754146
                and re.fullmatch('sha256:[0-9a-f]{64}', a['digest']), 'Cross-run or wrong-source archive')
    require(ci['python_tests']['static'] == ci['python_tests']['windows'] >= 337, 'Python regression results')


def verify_native(ci, native, build):
    manifest = native['manifest']
    key = build['native_source_key']
    require(manifest['engine_inputs'] == build['engine_inputs'] == key and
            build['game_commit'] == ci['checkout_commit'] and build['target_performance'] == 'not_run' and
            build['ci_run'] == 'https://github.com/dponcho/voxel-survival-game/actions/runs/'+str(ci['run']['id']),
            'Native source or exported game changed')
    identity = {k: manifest[k] for k in ('engine_inputs', 'godot_commit', 'voxel_commit')}
    require(all(build[k] == v for k, v in identity.items()) and
            build['engine_binaries'] == {k: v for k, v in manifest['files'].items() if k.endswith('.exe')} and
            {'editor.exe', 'template_debug.exe', 'template_release.exe'} <= set(build['engine_binaries']),
            'Editor/template identity')
    require(set(native['qualification']) == {'editor', 'debug', 'release'} and
            all(q == dict(errors=[], game_commit=ci['checkout_commit'], identity=identity, passed=True)
                for q in native['qualification'].values()), 'Native qualification failed')
    choice, restored = native['selection'], native['restore']
    require(choice['key'] == key and choice['source'] in ('built', 'artifact', 'cache') and
            (choice['source'] == 'artifact') == bool(restored), 'Bundle selection or restore')
    if restored:
        require(restored['artifact_id'] == choice['artifact_id'] and
                restored['run_id'] == choice['artifact_run_id'] and
                re.fullmatch('sha256:[0-9a-f]{64}', restored['digest']), 'Native reuse mismatch')
    if choice['source'] == 'cache':
        cached = ci['native_artifact']
        run = cached['workflow_run']
        require(cached['id'] == choice['artifact_id'] and run['id'] == choice['artifact_run_id'] and
                cached['name'] == 'Cairn-native-windows-native-v2-'+key and
                run['head_repository_id'] == run['repository_id'] == 1357754146 and
                run['head_branch'] == 'codex/m1-engine-proof' and
                re.fullmatch('sha256:[0-9a-f]{64}', cached['digest']), 'Native cache provenance')


def sources(build, root=ROOT):
    require(audit.input_hash(root) == build['native_source_key'] and
            build['operation_route'] == route.source_metadata(root) and
            build['operation_witness'] == witness.source_metadata(root), 'Candidate sources differ')
    require(all(sha(root/'docs/evidence'/k) == v for k, v in PREVIOUS.items()), 'Historical proofs changed')
    prior = read(root/'docs/evidence'/next(iter(PREVIOUS)))
    requests = {k: read(root/'build'/k) for k in REQUESTS}
    require(all(v['enabled'] is False for v in requests.values()) and
            all(requests[k] == v for k, v in prior['consumed_requests'].items()), 'Consumed request changed')
    return dict(requests=requests, historical_proofs=PREVIOUS,
                reservation=prior['permanent_consumed_reservation']['commit'],
                workload=read(root/'game/diagnostics/operation_route.json'),
                reader_files={name: sha(root/'tools/qa'/name) for name in
                    ('operation_route.py', 'operation_witness.py', 'mesh_admission_candidate_audit.py',
                     'cpu_cycle_saved_recheck.py', 'terrain_budget.py', 'full_height.py')})


def bundle(files):
    # A single compressed copy deduplicates repeated build metadata across
    # independent processes. Each reader still checks its original raw byte cap.
    raw = b''.join(files[name] for name in sorted(files))
    require(len(raw) <= MAX_ARCHIVED_BYTES, 'Archive size')
    return dict(lengths={k: len(v) for k, v in files.items()}, bytes=len(raw), sha256=digest(raw),
                base64_xz=base64.b64encode(lzma.compress(raw, preset=6)).decode('ascii'))


def unbundle(item):
    count = item['bytes']
    require(type(count) is int and 0 <= count <= MAX_ARCHIVED_BYTES and
            0 < len(item['lengths']) <= 256, 'Archive size or member count')
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_XZ, memlimit=32*1024*1024)
    data = decoder.decompress(base64.b64decode(item['base64_xz'], validate=True), max_length=count+1)
    require(len(data) == count and decoder.eof and not decoder.unused_data and
            digest(data) == item['sha256'], 'Damaged or oversized archive')
    files, offset = {}, 0
    for name, size in sorted(item['lengths'].items()):
        require(type(size) is int and 0 <= size <= len(data)-offset and
                all(re.fullmatch('[a-zA-Z0-9][a-zA-Z0-9_.-]*', part) for part in name.split('/')),
                'Invalid saved member or length')
        files[name] = data[offset:offset+size]
        offset += size
    require(offset == len(data), 'Uncounted saved bytes')
    require(len({k.casefold() for k in files}) == len(files), 'Ambiguous archive member')
    return files


def replay_controls(root, build, candidate):
    # Use each original validator, including re-signed corruptions.
    controls = route.saved_controls(root, build, candidate['pck_sha256'])
    legacy = witness.saved_controls(root, build)
    retirement = lifetime.saved_controls(root, build)
    for label in LABELS:
        require(set(controls[label]) == set(route.CASES) and
                len(legacy[label]['cases']) == 15 and len(retirement[label]['cases']) == 10 and
                all(item['observation_valid'] is False and item['qualified'] is False
                    for item in controls[label].values()), 'Control case population or qualification')
        for case, (reason, phases, _) in route.CASES.items():
            log = (root/f'operation-route-{label}-{case}.log').read_text(encoding='utf-8-sig')
            markers = [json.loads(s.split('CAIRN_OPERATION_CONTROL=', 1)[1])
                       for s in log.splitlines() if 'CAIRN_OPERATION_CONTROL=' in s]
            require('ERROR:' not in log and markers == [dict(case=case, passed=True, blocked=True,
                    steps=0 if case == 'timeout' else phases, phases=phases, failure=reason,
                    route_executed=False)], 'Missing, failed or repeated controller dispatch')
    return dict(operation_route_controls=controls, operation_witness_controls=legacy,
                mesh_retirement_controls=retirement)


def control_summary(groups):
    return {k: dict(cases=sum(len(g) if k == 'operation_route_controls' else len(g['cases']) for g in v.values()),
                faults=sum(len(row['rejected']) for g in v.values() for row in g.values())
                if k == 'operation_route_controls' else sum(len(g['mutations_rejected']) for g in v.values()))
            for k, v in groups.items()}


def failures(reports):
    rows, edits, baselines, report_hashes = [], [], [], {}
    for path in sorted(reports.rglob('summary.json')):
        summary = read(path)
        name = path.relative_to(reports)
        report_hashes[name.as_posix()] = sha(path)
        folder = name.parts[0]
        for phase in summary.get('operation_phases', []):
            problems = reasons(phase)
            if problems:
                rows.append(dict(folder=folder, scenario=phase['scenario'], phase=phase['phase'],
                    reasons=problems, totals={k: phase[k] for k in (*route.GROUPS, 'terrain_time_overruns',
                      'terrain_upload_overruns', 'peak_frame_terrain_usec', 'peak_single_upload_bytes')},
                    event_cpu_available=False))
        for scenario in summary.get('scenarios', []):
            e = scenario.get('edit_visibility', {})
            if e.get('p95_upper_usec', 0) > 100000 or e.get('max_usec', 0) > 200000:
                bucket = baselines if '-fifo-' in folder else edits
                bucket.append(dict(folder=folder, scenario=scenario['id'], edit_visibility=e,
                    reasons=scenario['reasons'], qualified=scenario['qualified']))
    return dict(terrain=rows, edits=edits, fifo_comparison_edits=baselines, summary_sha256=report_hashes)


def compare(windows, linux_raw, local, replay, local_replay):
    marker = 'CAIRN_INDEPENDENT_AUDIT='
    lines = [json.loads(line.split(marker, 1)[1]) for line in linux_raw.decode('utf-8-sig').splitlines()
             if marker in line]
    require(len(lines) == 1 and normalize(windows) == normalize(lines[0]) == normalize(local),
            'Complete Windows/Linux/local audit mismatch')
    require(windows['passed'] is True and windows['published_download_roundtrip'] is True and
            windows['qualified'] is False and windows['target_performance'] == 'not_run' and
            windows['target_action_required_now'] is False and windows['self_tests_verified'] == 8 and
            replay == local_replay and replay['passed'] is True and replay['engine_executed'] is False and
            replay['qualified'] is False and replay['candidate_audit_reproduced'] is True and
            replay['target_performance'] == 'not_run' and replay['target_action_required_now'] is False and
            replay['counter_capability'] == windows['counter_capability'] and
            replay['portable_sha256'] == windows['portable_sha256'], 'Portable or downloaded replay verdict')


def saved(proof):
    """Reproduce raw controls and complete audit agreement after artifact expiry."""
    require(proof['schema'] == SCHEMA and proof['decision'] == dict(controller_verified=True,
            qualified=False, route_processes=0, observation_declared=False, retry=False, laptop_action=False,
            target_performance='not_run', shipping_cost=None, historical_failures_waived=False), 'Decision changed')
    ci = proof['ci']
    verify_ci(ci)
    raw = unbundle(proof['raw'])
    windows = json.loads(raw.pop('windows.json'))
    linux = raw.pop('linux.log')
    local = json.loads(raw.pop('local.json'))
    summary = json.loads(raw.pop('recheck.json'))
    compare(windows, linux, local, summary, json.loads(raw.pop('local-recheck.json')))
    build, candidate = windows['build'], proof['candidate']
    require({k: windows[k] for k in CANDIDATE} == candidate and windows['native_manifest'] ==
            proof['native']['manifest'] and windows['native_key'] == build['native_source_key'] and
            candidate['exe_sha256'] == build['engine_binaries']['template_release.exe'], 'Candidate changed')
    verify_native(ci, proof['native'], build)
    # Keep every original summary so omitting failed edits or replacing a FIFO
    # baseline with a prepared result remains detectable after Actions expiry.
    summaries = {name for name in raw if name.endswith('/summary.json')}
    require(len(summaries) == 50 and summaries == set(proof['failures']['summary_sha256']),
            'Missing or substituted scenario summaries')
    with tempfile.TemporaryDirectory(prefix='cairn-controller-check-') as tmp:
        reports = Path(tmp)
        for name, data in raw.items():
            path = reports/name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        require(failures(reports) == proof['failures'], 'Saved measurement failures changed')
        controls = replay_controls(reports, build, candidate)
    require(all(windows[k] == v for k, v in controls.items()) and
            control_summary(controls) == proof['controls'], 'Raw evidence disagrees with the complete audit')
    ordinary = windows['ordinary']
    require(proof['ordinary'] == {k: v for k, v in ordinary.items() if k != 'heavy'} and
            all(any(row['folder'] == issue['folder'] and row['scenario'] == issue['scenario'] and
                    row['phase'] == issue['phase'] and row['totals'][issue['kind']]['max_usec'] == issue['max_usec']
                    for row in proof['failures']['terrain']) for issue in ordinary['retained_operation_exceedances']),
            'Lost ordinary operation failure')
    return build


def fresh(stage):
    # Copy only trusted checked-in readers and inputs. Artifacts are data and
    # never added to the module path. The existing replay requires a fresh tree.
    for name in ('game', 'native', 'tools', 'docs', 'tests/fixtures', 'build/config', 'build/patches'):
        shutil.copytree(ROOT/name, stage/name, ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
    for name in ('dependencies.lock.json', *REQUESTS):
        shutil.copy2(ROOT/'build'/name, stage/'build'/name)
    result = subprocess.run([sys.executable, '-E', '-s', str(stage/'tools/qa/cpu_cycle_saved_recheck.py')],
                            cwd=stage, capture_output=True, timeout=300, check=False)
    require(result.returncode == 0, 'Fresh saved audit failed '+result.stderr.decode(errors='replace')[-2200:])
    return stage/'reports'


def derive(ci, archives):
    verify_ci(ci)
    with tempfile.TemporaryDirectory(prefix='cairn-controller-replay-') as tmp:
        stage = Path(tmp)
        targets = {k: stage/v for k, v in FOLDERS.items()}
        for label, destination in targets.items():
            archive.extract_artifact(archives/(label+'.zip'), ci['artifacts'][label], destination)
        reports = fresh(stage)
        downloaded = targets['export']/'reports'
        native = targets['qualification']/'reports'
        player = targets['player']
        windows = read(downloaded/'m1-mesh-admission-independent-audit.json')
        build = read(player/'BUILD_INFO.json')
        candidate = {k: windows[k] for k in CANDIDATE}
        require(windows['build'] == build, 'Exported identity changed')
        contents = archive.portable(player/'Cairn-windows-x86_64.zip', candidate, build)
        route.verify_metadata(build, contents)
        selection = read(native/'native-selection.json')
        restore = native/'native-restore.json'
        bundle_info = dict(manifest=read(targets['qualification']/'build/engine-bundle/manifest.json'),
            selection=selection, restore=read(restore) if restore.exists() else None,
            qualification={k: read(native/f'qualification-{k}.json') for k in ('editor', 'debug', 'release')})
        raw = {'windows.json': (downloaded/'m1-mesh-admission-independent-audit.json').read_bytes(),
               'linux.log': (targets['linux']/'counter-candidate-recheck.log').read_bytes(),
               'local.json': (reports/'m1-mesh-admission-independent-audit.json').read_bytes(),
               'recheck.json': (targets['linux']/'cpu-cycle-downloaded-recheck.json').read_bytes(),
               'local-recheck.json': (reports/'cpu-cycle-downloaded-recheck.json').read_bytes()}
        for path in downloaded.rglob('summary.json'):
            raw[path.relative_to(downloaded).as_posix()] = path.read_bytes()
        for label in LABELS:
            for prefix in ('operation-route-', 'mesh-retirement-', 'operation-witness-'):
                for path in sorted((downloaded/(prefix+label)).rglob('*')):
                    if path.is_file():
                        raw[path.relative_to(downloaded).as_posix()] = path.read_bytes()
            for name in route.CASES:
                log = f'operation-route-{label}-{name}.log'
                raw[log] = (downloaded/log).read_bytes()
        groups = {key: windows[key] for key in
                  ('operation_route_controls', 'operation_witness_controls', 'mesh_retirement_controls')}
        proof = dict(schema=SCHEMA, ci=ci, candidate=candidate, native=bundle_info, sources=sources(build),
            raw=bundle(raw), controls=control_summary(groups), failures=failures(reports),
            ordinary={k: v for k, v in windows['ordinary'].items() if k != 'heavy'},
            decision=dict(controller_verified=True, qualified=False, route_processes=0, observation_declared=False,
                retry=False, laptop_action=False, target_performance='not_run', shipping_cost=None,
                historical_failures_waived=False))
        require(saved(proof) == build, 'Embedded identity differs')
        return proof


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archives', type=Path, help='Directory with player, export, qualification and linux ZIPs')
    parser.add_argument('--check', type=Path, help='Committed saved evidence')
    parser.add_argument('--ci', type=Path, help='Original Actions run, source and artifact metadata')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    if args.check:
        expected = read(args.check)
        require(sources(saved(expected)) == expected['sources'], 'Reviewed source identity changed')
        if args.archives:
            rebuilt = derive(expected['ci'], args.archives)
            # Platform-specific missing-file messages are normalized by compare().
            require({k: v for k, v in rebuilt.items() if k != 'raw'} ==
                    {k: v for k, v in expected.items() if k != 'raw'}, 'Reconstructed proof differs')
            fixed, actual = unbundle(expected['raw']), unbundle(rebuilt['raw'])
            require(fixed.keys() == actual.keys() and all(fixed[k] == actual[k] for k in fixed
                    if k != 'local.json'), 'Original evidence differs')
        proof = expected
    elif args.archives and args.ci and args.output:
        proof = derive(read(args.ci), args.archives)
        args.output.write_text(json.dumps(proof, sort_keys=True, indent=2)+'\n', encoding='utf-8')
    else:
        parser.error('Provide --check or --ci, --archives and --output')
    print(json.dumps(dict(controls=proof['controls'], portable=proof['candidate']['portable_sha256'],
                          archived_replay=bool(args.archives), engine_processes=0, qualified=False)))


if __name__ == '__main__':
    main()
