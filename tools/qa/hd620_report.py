"""Read the rendered HD 620 diagnostic. Never start a game or qualify a profile."""
import argparse
import csv
import json
import math
from pathlib import Path
import re
import tempfile
import zipfile

import full_height
from operation_route import read, require, sha
from operation_route_preflight import PROOF, PROOF_SHA
from operation_route_review import saved

FRAME = full_height.ID + '-frames.csv'
OPS = [full_height.ID + tag + '-frames.csv.operations.csv' for tag in ('-preparation', '', '-retirement')]
FILES = {'summary.json', 'full-height-summary.json', 'report-finalization.json', 'summary.txt',
         'full-height-observations.jsonl', FRAME+'.proxy.tmp', *OPS}
for name in OPS:
    FILES.update({name.removesuffix('.operations.csv')+ext for ext in ('', '.edits.jsonl')})


def unpack(path, root):
    # Framework ZIPs can use either separator. Only fixed, flat filenames are
    # written and no supplied directory name is used as an extraction path.
    directory = None
    with zipfile.ZipFile(path) as archive:
        items = archive.infolist()
        require(0 < len(items) <= 20 and sum(i.file_size for i in items) <= 320*1024**2,
                'Unexpected report size')
        for item in items:
            name = item.orig_filename.replace('\\', '/').removeprefix('Reports/')
            if name == '' and item.file_size == 0:
                continue
            if name == 'exit-code.txt':
                leaf = name
            else:
                prefix, _, leaf = name.partition('/')
                require(re.fullmatch(r'M1-\d{4}-\d\d-\d\dT\d\d-\d\d-\d\d-32-1-\d+', prefix)
                        and directory in (None, prefix), 'Wrong run directory or mixed report')
                directory = prefix
                if not leaf and item.file_size == 0:
                    continue
                require(leaf in FILES, 'Unexpected report entry')
            target = root/leaf
            require(not target.exists() and item.file_size <= 64*1024**2, 'Duplicate or excessive report entry')
            target.write_bytes(archive.read(item))


def frames(path, scenario):
    intervals, misses = [], []
    with path.open(encoding='utf-8-sig', newline='') as stream:
        for i, row in enumerate(csv.DictReader(stream), 1):
            us = float(row['interval_ms'])*1000
            require(i <= 100000 and int(row['frame']) == i and us > 0 and
                    math.isclose(us, round(us), rel_tol=0, abs_tol=1e-6), 'Invalid frame interval')
            us = round(us)
            intervals.append(us)
            if us > 33333:
                misses.append(dict(frame=i, interval_usec=us, callback_usec=int(row['callback_usec'])))
    require(0 < len(intervals) == scenario['samples'], 'Missing frame rows')
    fps = len(intervals)*1e6/sum(intervals)
    require(math.isclose(fps, scenario['average_fps'], rel_tol=1e-6) and
            math.isclose(max(intervals), scenario['maximum_ms']*1000, abs_tol=1e-6)
            and len(misses) == scenario['deadline_misses'], 'Frame totals differ')
    intervals.sort()
    quantiles = {k: intervals[math.ceil(len(intervals)*q)-1]
                 for k, q in [('p50', .5), ('p95', .95), ('p99', .99), ('p99_9', .999)]}
    return dict(samples=len(intervals), average_fps=fps, raw_usec=dict(quantiles, maximum=intervals[-1]),
                below_30_fps=fps < 30, p99_exceeds_deadline=quantiles['p99'] > 33333,
                misses=misses, attribution='unresolved' if misses else 'no raw misses')


def overrun_bounds(count, total, peak, limit=750):
    """Tight count bounds from integer microseconds, ignoring all other constraints."""
    require(0 <= peak <= total <= count * peak and count >= 0, 'Impossible operation aggregate')
    if peak <= limit:
        return 0, 0
    # Each exceeding call can account for at most peak - limit of the excess.
    # At least one call took peak. Any additional offender took >= limit + 1.
    excess = total - count * limit
    per_call = peak - limit
    lower = max(1, (excess + per_call - 1) // per_call)
    upper = min(count, 1 + (total - peak) // (limit + 1))
    return lower, upper


def operation_breakdown(folder, phases):
    """Summarize already reconciled ledgers. A row may represent many calls."""
    analysis = {}
    for phase in phases:
        kinds = {k: dict(calls=0, active_rows=0, rows_over=0, min_over=0, max_over=0,
                         peak_usec=0, first_over_native_frame=None) for k in ('upload', 'data_apply', 'deletion')}
        single = {}
        over_frames = []
        with (folder/phase['raw_operations']).open(encoding='utf-8-sig', newline='') as stream:
            for raw in csv.DictReader(stream):
                row = {name: int(value) for name, value in raw.items()}
                if row['frame_terrain_usec'] > row['frame_time_limit_usec']:
                    over_frames.append(row['native_frame'])
                for kind, group in kinds.items():
                    count = row[kind+'_count']
                    peak = row[kind+'_max_usec']
                    low, high = overrun_bounds(count, row[kind+'_usec'], peak)
                    group['calls'] += count
                    group['active_rows'] += count > 0
                    group['peak_usec'] = max(group['peak_usec'], peak)
                    group['min_over'] += low
                    group['max_over'] += high
                    if low:
                        group['rows_over'] += 1
                        if group['first_over_native_frame'] is None:
                            group['first_over_native_frame'] = row['native_frame']
                # Only a singleton assigns the whole row's time to one known
                # payload. For multi-upload rows max_bytes belongs to the slowest.
                if row['upload_count'] == 1:
                    size = row['upload_bytes']
                    require(size == row['upload_max_bytes'], 'Inconsistent single upload size')
                    bucket = single.setdefault(size, dict(calls=0, over=0, peak_usec=0))
                    bucket['calls'] += 1
                    bucket['over'] += row['upload_usec'] > 750
                    bucket['peak_usec'] = max(bucket['peak_usec'], row['upload_usec'])
        analysis[phase['phase']] = dict(operations=kinds, single_upload_by_bytes=single,
                                         terrain_over_native_frames=over_frames,
                                         peak_frame_terrain_usec=phase['peak_frame_terrain_usec'])
    return analysis


def target_checks(summary):
    m, c = summary['machine'], summary['configuration']
    return dict(windows=m['platform'] == 'Windows', display=m['display'].lower() == 'windows',
                resolution=c['resolution'] == c['reported_window_size'] == [1280, 720] and c['render_scale'] == 1,
                cpu='i7-7600U' in m['cpu'] and m['logical_processors'] == 4,
                gpu='intel' in m['gpu'].lower() and '620' in m['gpu'] and 'hd' in m['gpu'].lower(),
                memory=round(m['installed_ram_bytes']/2**30) == 8, ac=m['ac_power'] == 1,
                renderer=m['renderer'] == 'gl_compatibility', workers=c['actual_workers'] == c['workers'] == 1,
                geometry=all(summary['scenarios'][0]['peaks'].get(k, 0) > 0 for k in ('draw_calls', 'triangles')))


def review(path):
    with tempfile.TemporaryDirectory(prefix='Cairn-report-') as temp:
        folder = Path(temp)
        unpack(path, folder)
        missing = sorted((FILES | {'exit-code.txt'}) - {p.name for p in folder.iterdir()})
        status = (folder/'exit-code.txt').read_text().strip() if (folder/'exit-code.txt').exists() else None
        report = dict(qualified=False, archive_sha256=sha(path), exit_code=status, missing=missing)
        if missing or status != '0':
            return dict(report, state='partial', instruction='Preserve and inspect the original files.')
        require(sha(PROOF) == PROOF_SHA, 'Reference candidate changed')
        proof = read(PROOF)
        s = read(folder/'summary.json')
        candidate = proof['candidate']
        r = s['scenarios'][0]
        require(s['executable_sha256'] == candidate['exe_sha256'] and s['pack_sha256'] == candidate['pck_sha256']
                and s['build'] == saved(proof), 'Wrong player or data pack')
        require(r['raw_frames'] == FRAME and r['edit_visibility_events'] == FRAME+'.edits.jsonl'
                and [p['raw_operations'] for p in s['operation_phases']] == OPS, 'Invalid ledger reference')
        checks = target_checks(s)
        data = full_height.reconcile(folder, s['build'], True)
        # The original validator reports cloud scope even on a rendered run.
        # Carry forward its measurements only. Completion never implies a pass.
        return dict(report, state='review_required' if all(checks.values()) else 'target_unverified',
                    initial_machine=s['machine'], checks=checks, frames=frames(folder/FRAME, r),
                    phase_breakdown=operation_breakdown(folder, s['operation_phases']),
                    workload={k: data[k] for k in ('coverage_alarms', 'coverage_by_leg', 'edits',
                        'edit_p95_upper_usec', 'edit_max_usec', 'failed_operation_phases', 'terrain',
                        'resource_limit_failures', 'reasons', 'scenario_evaluation')},
                    peaks=r['peaks'], gpu_timing=r['gpu_timing'], gpu_memory=r['gpu_memory'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    print(json.dumps(review(parser.parse_args().archive), indent=2, allow_nan=False))
