"""Read a single bounded operation prefix, independently of the live controller."""
import base64
import json
from pathlib import Path
import struct

import full_height
import operation_witness as wire
from operation_witness import cycles, digest, natural, read, require, sha, uint
import terrain_budget

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ('m1_operation_capture.gd', 'm1_operation_route.gd', 'm1_operation_route_tests.gd',
           'm1_full_height_runtime.gd', 'benchmark.gd', 'benchmark_evaluation.gd',
           'benchmark_frontier.gd', 'benchmark_heavy_ab.gd', 'title.gd')
PHASES = ('preparation', 'work', 'retirement')
LIMITS = (180000000, 174000000, 180000000)
GROUPS = {'upload': (1,), 'deletion': (2, 3), 'data_apply': (4,)}
JOBS = ('generation_jobs', 'mesh_jobs', 'result_jobs', 'main_jobs', 'retired_meshes')
LIFETIME = ('uploads', 'upload_bytes', 'upload_usec', 'upload_max_usec', 'deletion_usec',
            'deletion_max_usec', 'data_apply_usec', 'data_apply_max_usec')
TOTAL = ('count', 'bytes', 'usec', 'max_usec', 'max_bytes', 'max_start_usec', 'max_kind')
FRAME = ('native_frame', 'phase', 'start_usec', 'end_usec', 'phase_boundary', 'frame_terrain_usec',
         'frame_upload_bytes_total', 'frame_single_upload_bytes', 'frame_time_limit_usec',
         'frame_upload_limit_bytes', 'data_apply_nested_usec')
# Expected first reason, last phase and number of completed native operations.
CASES = {'success': ('', 3, 4), 'individual': ('operation', 1, 3), 'frame': ('operation', 2, 2),
         'payload': ('operation', 1, 1), 'frame-bytes': ('operation', 1, 3),
         'counter': ('counter', 1, 1), 'unavailable': ('counter', 1, 1),
         'overflow': ('overflow', 1, 129), 'timeout': ('timeout', 1, 0),
         'writer': ('writer', 3, 4), 'prefix': ('prefix', 2, 3), 'failed-prefix': ('operation', 1, 3)}


def source_metadata(root=ROOT):
    root = Path(root)
    request = read(root/'build/operation-route-once.json')
    require(request == {'enabled': False, 'declaration_sha256': None} and request['enabled'] is False,
            'Operation launch is disabled pending exact review')
    return dict(schema='cairn-operation-route-source-1',
                sources_sha256={s: sha(root/'game/scripts'/s) for s in SCRIPTS},
                inventory_sha256=sha(root/'game/diagnostics/operation_route.json'),
                reader_sha256=sha(root/'tools/qa/operation_route.py'),
                request_sha256=sha(root/'build/operation-route-once.json'))


def verify_metadata(build, entries, root=ROOT):
    require(build['operation_route'] == source_metadata(root) and
            build['operation_witness'] == wire.source_metadata(root), 'Route source identity')
    require(digest(entries['diagnostics/operation_route.json']) == build['operation_route']['inventory_sha256'],
            'Route workload identity')
    for script in SCRIPTS:
        stem = 'scripts/'+script[:-3]
        require(entries[stem+'.gdc'].startswith(b'GDSC') and
                ('res://'+stem+'.gdc').encode() in entries[stem+'.gd.remap'], 'Missing route bytecode '+script)


def load_files(folder):
    files = {}
    size = 0
    for p in Path(folder).iterdir():
        require(p.is_file() and not p.is_symlink(), 'Unexpected evidence directory or link')
        size += p.stat().st_size
        require(size <= wire.OUTPUT_CAP and len(files) < 10, 'Process evidence cap')
        files[p.name] = p.read_bytes()
    return files


def parse(data):
    def unique(items):
        require(len(dict(items)) == len(items), 'Duplicate evidence key')
        return dict(items)
    return json.loads(data.decode('utf-8'), object_pairs_hook=unique)


def enclosed(start, end, begin_usec, end_usec, thread):
    cycles.sequence([start, end])
    require(start['thread_id'] == thread and uint(start['reads'][-1]['wall_after_usec']) <= uint(begin_usec)
            <= uint(end_usec) <= uint(end['reads'][0]['wall_before_usec']), 'Writer/thread enclosure')


def writer(receipt, name, data, thread):
    enclosed(receipt['start'], receipt['end'], receipt['begin_usec'], receipt['end_usec'], thread)
    require(receipt['file'] == name and natural(receipt['bytes']) > 0, 'Wrong publication')
    if data is None:
        require(receipt['passed'] is False and receipt['closed'] is False and
                receipt['sha256'] == '' and natural(receipt['error']) > 0, 'Lost prefix I/O error')
    else:
        require(receipt['passed'] is True and receipt['closed'] is True and natural(receipt['error']) == 0
                and receipt['bytes'] == len(data) and receipt['sha256'] == digest(data), 'Publication receipt')


def trace(files, result, case):
    w = result['witness']
    require(w['schema'] == 'cairn-operation-witness-1' and w['file'] == 'events.bin' and
            w['qualified'] is False and w['perturbing'] is True and w['api'] == 'QueryThreadCycleTime'
            and uint(w['thread']) > 0, 'Native trace provenance')
    enclosed(w['emit_start'], w['emit_end'], w['emit_begin_usec'], w['emit_end_usec'], w['thread'])
    saved = 'events.bin' in files
    require(w['passed'] is saved and w['closed'] is saved and w['io_ok'] is saved, 'Native writer verdict')
    if saved:
        raw = files['events.bin']
        require('failed_base64' not in w and result['trace_sha256'] == digest(raw), 'Trace digest')
    else:
        require(result['trace_sha256'] is None and result['failure'], 'Silent native open failure')
        raw = base64.b64decode(w['failed_base64'], validate=True)
    h, events = wire.decode(raw)
    all_events = case == 'overflow'
    require(h['retain_all'] == int(all_events) and w['selection'] == ('control-retain-all' if all_events else
            'phase-and-process-maxima-first-failure-counter-error'), 'Recorder mode')
    require(w['integrity_passed'] is (not (h['counter_errors'] or h['context_errors'] or h['overflow'])) and
            natural(w['bytes']) == len(raw) <= natural(w['serialization_capacity_bytes']) <= wire.OUTPUT_CAP and
            natural(w['record_cap']) == wire.CAP and natural(w['output_cap_bytes']) == wire.OUTPUT_CAP and
            natural(w['fixed_storage_bytes']) == h['storage_bytes'] and natural(w['record_count']) == h['size']
            and uint(w['first_failure_id']) == h['first_failure'], 'Trace bounds/first failure/integrity')
    for key in ('completed', 'selected', 'overflow', 'counter_errors', 'context_errors'):
        require(uint(w[key]) == h[key], 'Trace receipt '+key)
    require(h['counter_errors'] <= h['completed'] + 2*h['cancelled'] and
            (not h['overflow'] or h['size'] == wire.CAP), 'Impossible error or overflow count')
    require(h['overflow'] or h['counter_errors'] <= sum(bool(e['flags'] & 2) for e in events) + 2*h['cancelled'],
            'Unobserved counter error')
    return h, events


def expand(row):
    require(len(row) == 15 and type(row[4]) is bool, 'Frame format')
    f = dict(zip(FRAME, row[:11]))
    for i, k in enumerate(GROUPS, 11):
        require(len(row[i]) == len(TOTAL), 'Frame operation totals format')
        f[k] = dict(zip(TOTAL, map(natural, row[i])))
    for k in FRAME:
        if k != 'phase_boundary':
            natural(f[k])
    f['before'] = natural(row[-1])
    return f


def check_selection(h, events, thread, case):
    """Only new maxima, first failure and invalid reads can enter sparse output."""
    maxima, lookup = {}, {e['id']: e for e in events}
    previous = None
    for e in events:
        k = e['kind']
        phase = (e['phase'], 'deletion' if k in (2, 3) else k)
        require(e['thread_begin'] == thread and (case in ('individual', 'failed-prefix') or not e['injected_usec']),
                'Injected dose or wrong thread')
        if previous:
            # Completion order differs from entry order for an enclosing
            # application. Compare the next read that must follow this commit.
            following = e['reads'][2 if previous['parent'] == e['id'] else 0]
            require(previous['commit_end'] <= uint(following['wall_before_usec']),
                    'Cross-event completion clock')
            if e['status'] == previous['status'] == 'measured':
                require(uint(previous['reads'][3]['cycles']) <= uint(following['cycles']),
                        'Cross-event thread counter reversal')
        previous = e
        selected = e['elapsed_usec'] > min(maxima.get(k, -1), maxima.get(phase, -1))
        require(h['retain_all'] or selected or e['id'] == h['first_failure'] or e['flags'] & 6,
                'Non-maximum or later tie retained without cause')
        for key in (k, phase):
            maxima[key] = max(maxima.get(key, -1), e['elapsed_usec'])
        if e['parent']:
            require(k != 4, 'Unexpected nested completed-task owner')
            p = lookup.get(e['parent'])
            if p:
                require(p['kind'] == 4 and p['phase'] == e['phase'] and p['frame'] == e['frame']
                        and p['start'] <= e['start'] <= e['commit_end'] <= p['end'] and
                        p['completion'] > e['completion'] and p['nested'] >= e['elapsed_usec'], 'Nested owner')
            else:
                require(h['completed'] > len(events) and e['completion'] < h['completed'], 'Missing parent')
        if e['kind'] in (3, 4):
            require(e['bytes'] == 0, 'Non-payload operation charged bytes')
    # Clock resolution can tie two reads. The outside pair of a retained
    # parent encloses the child in program order even if all clocks tie.
    for child in events:
        parent = lookup.get(child['parent'])
        if parent:
            require(uint(parent['reads'][1]['wall_after_usec']) <= child['start'] and
                    child['commit_end'] <= uint(parent['reads'][2]['wall_before_usec']),
                    'Nested read bracket')
            if child['status'] == parent['status'] == 'measured':
                require(uint(parent['reads'][1]['cycles']) <= uint(child['reads'][0]['cycles']) and
                        uint(child['reads'][3]['cycles']) <= uint(parent['reads'][2]['cycles']),
                        'Nested counter ownership')
    if not h['overflow'] and h['completed'] == len(events):
        require(h['outside_usec'] == sum(e['commit_end']-e['end'] for e in events), 'Post-wall time')
        for e in events:
            if e['kind'] == 4:
                require(e['nested'] == sum(r['elapsed_usec'] for r in events if r['parent'] == e['id']),
                        'Child charge differs')


def check_boundaries(packets, r, events):
    """Synchronous counters persist across writers. Worker queues may change."""
    last = None
    for i, (packet, receipt) in enumerate(zip(packets, r['prefixes'])):
        begin, end = packet['native_start'], packet['native_end']
        phase = packet['phase']
        require(all(natural(begin[k]) <= natural(end[k]) and (not last or begin[k] == last[k])
                    for k in LIFETIME), 'Synchronous counters changed at phase handover')
        require(end['uploads']-begin['uploads'] == phase['upload']['count'] and
                end['upload_bytes']-begin['upload_bytes'] == phase['upload']['bytes'] and
                all(end[k+'_max_usec'] == max(begin[k+'_max_usec'], phase[k]['max_usec']) for k in GROUPS),
                'Lifetime upload population or peak')
        low = uint(r['prefixes'][i-1]['end']['reads'][2]['cycles']) if i else 0
        high = uint(receipt['start']['reads'][1]['cycles'])
        require(all(low <= uint(e['reads'][0]['cycles']) <= uint(e['reads'][3]['cycles']) <= high
                    for e in events if e['phase'] == i+1 and e['status'] == 'measured'),
                'Event counters outside phase writers')
        last = end
    require(all(natural(r['final_native'][k]) == last[k] for k in LIFETIME),
            'Synchronous counters changed after final phase')


def check_frames(packet, events, before, previous, case):
    p = packet['phase']
    frames = list(map(expand, packet['frames']))
    count = sum(natural(p[k]['count']) for k in GROUPS)
    require(0 < len(frames) <= min(130, natural(p['frames'])) and p['tracing'] is True and
            p['dropped_frames'] == 0 and p['terrain_accounting_version'] == 2, 'Missing phase frames')
    first, last = frames[0], frames[-1]
    require(last['native_frame']-first['native_frame']+1 == p['frames'] and first['before'] == before
            and packet['begin_usec'] <= first['start_usec'] <= last['end_usec'] <= packet['end_usec'],
            'Phase/frame boundaries')
    used = set()
    for i, f in enumerate(frames):
        frame = f['native_frame']
        require(f['phase'] == p['id'] and f['phase_boundary'] is (i == len(frames)-1) and
                f['start_usec'] <= f['end_usec'] and (not previous or
                (previous['end_usec'] <= f['start_usec'] and previous['native_frame'] <= frame and
                 (i == 0 or previous['native_frame'] < frame))), 'Native segment order/ownership')
        limits = (1000, 524288) if case and p['id'] == 1 else (2000, 1048576)
        carry = previous if previous and previous['native_frame'] == frame else None
        time, payload, single = (carry[k] for k in FRAME[5:8]) if carry else (0, 0, 0)
        if carry and any(carry[k]['count'] for k in GROUPS):
            limits = (carry['frame_time_limit_usec'], carry['frame_upload_limit_bytes'])
        work = sum(f[k]['usec'] for k in GROUPS) - f['data_apply_nested_usec']
        require(f['data_apply_nested_usec'] <= f['data_apply']['usec'] and
                f['frame_terrain_usec'] == time + work and f['frame_upload_bytes_total'] == payload + f['upload']['bytes']
                and f['frame_single_upload_bytes'] >= max(single, f['upload']['max_bytes']), 'Frame charge/carry')
        # An idle new segment of an already charged frame retains its limits.
        require((f['frame_time_limit_usec'], f['frame_upload_limit_bytes']) == limits, 'Frame limits')
        n = sum(f[k]['count'] for k in GROUPS)
        start = f['before']
        require(before <= start <= start+n <= before+count and (not i or start >= prev_end), 'Frame completion span')
        prev_end = start+n
        own = [e for e in events if e['frame'] == frame]
        require(i in (0, len(frames)-1) or own, 'Unexpected unrelated frame')
        for e in own:
            require(start < e['completion'] <= start+n and f['start_usec'] <= e['start'] <= e['commit_end'] <= f['end_usec']
                    and (e['frame_limit'], e['frame_byte_limit']) == limits and
                    time <= e['charged_before'] <= e['charged_after'] <= f['frame_terrain_usec'] and
                    payload <= e['frame_bytes'] <= f['frame_upload_bytes_total'], 'Event outside its frame')
            if e['kind'] == 1:
                require(e['bytes'] <= f['frame_single_upload_bytes'] and e['frame_bytes'] >= payload+e['bytes'],
                        'Event upload ownership')
            if e['parent']:
                require(f['data_apply']['count'] > 0 and e['completion'] < start+n and
                        e['elapsed_usec'] <= f['data_apply_nested_usec'], 'Missing application in child frame')
            used.add(e['id'])
        for group, kinds in GROUPS.items():
            t = f[group]
            subset = [e for e in own if e['kind'] in kinds]
            require(t['count'] >= len(subset) and t['usec'] >= sum(e['elapsed_usec'] for e in subset)
                    and t['bytes'] >= sum(e['bytes'] for e in subset) and t['max_usec'] <= t['usec'] and
                    t['max_bytes'] <= t['bytes'] and
                    all(e['elapsed_usec'] <= t['max_usec'] for e in subset) and
                    (not t['count'] or t['max_kind'] in kinds and
                     f['start_usec'] <= t['max_start_usec'] <= f['end_usec']-t['max_usec']), 'Frame totals')
            if t['count'] == len(subset):
                require(t == wire.totals(subset), 'Frame event totals')
        if len(own) == n:
            require(f['data_apply_nested_usec'] == sum(e['nested'] for e in own) and
                    f['frame_single_upload_bytes'] == max([single]+[e['bytes'] for e in own if e['kind'] == 1]),
                    'Frame nesting/maximum payload')
            charged, uploaded = time, payload
            for e in own:
                if e['kind'] == 1:
                    uploaded += e['bytes']
                charged += e['elapsed_usec']-e['nested']
                require(e['charged_after'] == charged and e['frame_bytes'] == uploaded, 'In-frame charge order')
        previous = f
    require(prev_end == before+count and len(used) == len(events), 'Missing event/frame join')
    for group, kinds in GROUPS.items():
        t = p[group]
        subset = [e for e in events if e['kind'] in kinds]
        if t['count'] == 0:
            require(not subset and t == wire.totals([]), 'Empty phase maximum')
        elif not packet['status']['overflow']:
            largest = wire.totals(subset)
            require(all(t[k] == largest[k] for k in TOTAL[3:]), 'Missing first phase maximum')
        for key in TOTAL[:3]:
            observed = sum(f[group][key] for f in frames)
            require(t[key] >= observed and (len(frames) < p['frames'] or t[key] == observed), 'Phase totals')
        require(t['max_usec'] >= max(f[group]['max_usec'] for f in frames) and
                t['max_bytes'] <= t['bytes'], 'Phase maximum below retained frame')
        require(packet['native_end'][group+'_usec']-packet['native_start'][group+'_usec'] == t['usec'],
                'Phase/lifetime delta')
    if len(frames) == p['frames']:
        terrain_budget.reconcile_rows(frames, p)
    elif not packet['status']['overflow']:
        require(p['terrain_time_overruns'] >= sum(f['frame_terrain_usec'] > f['frame_time_limit_usec'] for f in frames)
                and p['terrain_upload_overruns'] >= sum(f['frame_upload_bytes_total'] > f['frame_upload_limit_bytes']
                                                        for f in frames), 'Omitted retained frame failure')
    require(sum(f['data_apply_nested_usec'] for f in frames) <= natural(p['data_apply_nested_usec'])
            <= min(p['data_apply']['usec'], p['upload']['usec']+p['deletion']['usec']),
            'Impossible phase nesting')
    for key, field in (('peak_frame_terrain_usec', 'frame_terrain_usec'),
                       ('peak_single_upload_bytes', 'frame_single_upload_bytes')):
        require(p[key] >= max(f[field] for f in frames), 'Phase peak below retained frame')
    return before+count, last


def check_fixture(case, r, h, events, packets, files):
    reason, count, completed = CASES[case]
    require((reason, count, completed) == (r['failure'], len(packets), h['completed']) and
            r['work'] == dict(dispatch=True, steps=0 if case == 'timeout' else count)
            and r['work_bytes'] == 0 and h['cancelled'] == 0, 'Control stop or continuation')
    require(('events.bin' in files) == (case != 'writer') and
            bool(r['failed_prefix']) == (case in ('prefix', 'failed-prefix')), 'Control publication')
    require(h['overflow'] == int(case == 'overflow') and h['counter_errors'] == int(case in ('counter', 'unavailable'))
            and bool(h['first_failure']) == (reason == 'operation'), 'Triggering error lost')
    kinds = [e['kind'] for e in events]
    if case in ('individual', 'failed-prefix'):
        a, b = events
        require(kinds == [1, 1] and h['first_failure'] == a['id'] == 1 and h['max_ids'][0] == b['id'] == 2
                and a['injected_usec'] == 2000 and b['injected_usec'] == a['elapsed_usec']+2000
                and b['elapsed_usec'] > a['elapsed_usec'] > 750 and a['bytes'] == b['bytes'] == 192
                and packets[0]['phase']['upload']['bytes'] == 576, 'Sparse first failure or maximum')
    elif case == 'frame':
        a, b = events
        require(kinds == [4, 4] and a['frame'] == b['frame'] and a['flags'] == 0 and b['flags'] == 8 and
                min(a['elapsed_usec'], b['elapsed_usec']) >= 550 and a['charged_after'] == b['charged_before'],
                'Same-frame time control')
    elif case == 'payload':
        require(kinds == [1] and events[0]['flags'] == 32 and events[0]['bytes'] == 262145, 'Upload control')
    elif case == 'frame-bytes':
        require(events[-1]['id'] == 3 and events[-1]['flags'] == 16 and events[-1]['frame_bytes'] == 524480
                and packets[0]['phase']['peak_single_upload_bytes'] == 262144, 'Frame byte control')
    elif case in ('counter', 'unavailable'):
        require(kinds == [3] and events[0]['status'] == ('failed' if case == 'counter' else 'unavailable')
                and all(v['available'] == (case == 'counter') and v['cycles'] is None and not v['success']
                        and v['error'] > 0 for v in events[0]['reads']), 'Counter control')
    elif case == 'overflow':
        require(kinds == [3]*128 and h['selected'] == 129, 'Real event cap control')
    elif case == 'timeout':
        require(not events and h['attempts'] == 0, 'Timeout did not stop dispatch')
    else:
        require(kinds == [1, 3, 4, 3][:completed] and events[0]['bytes'] == 192 and
                events[1]['parent'] == events[2]['id'] == 2 and events[2]['nested'] == events[1]['elapsed_usec'],
                'Real nested control')
    for n in [r['final_native']] + [p[k] for p in packets for k in ('native_start', 'native_end')]:
        require(all(n[k] == 0 for k in (*JOBS, 'overloads', 'generated', 'meshed')), 'Unexpected fixture work')


def check_configuration(c):
    fixed = dict(version='cairn-operation-route-1', workload='H2', fixture=3, actors=24, edit_rate=4,
                 rain_instances=256, seconds=72, physics_hz=60, max_physics_steps=4,
                 route_origin=[10, 72, 10], player_start=[10, 72, 10], autosave_interval_s=1,
                 camera_fov=75, camera_far=96, resolution=[1280, 720], render_scale=1,
                 render_block=32, workers=1, visual_radius=96, data_radius=128, triangle_colliders=False,
                 terrain_bounds=[-4096, -64, -4096, 8192, 256, 8192], admission_policy='priority',
                 admission_trace=False, edit_trace=True, operation_trace=True, render_queries=False,
                 full_height_observation=False, sparse_operation_witnesses=True)
    require(all(c.get(k) == v for k, v in fixed.items()) and
            c['native_policy'] == dict(frame_usec=2000, frame_upload_bytes=1048576, single_upload_bytes=262144,
                                       terrain_jobs=64, mesh_results=16, mesh_result_bytes=33554432),
            'Route configuration or budgets')
    prep = c['frontier_preparation']
    require(prep['enabled'] is True and prep['viewer_count'] == 1 and prep['viewer_radius_m'] == 96 and
            prep['lead_m'] == 32 and prep['resident_mesh_bound'] == 448 and
            c['fog'] == dict(enabled=True, mode='depth', density=1, height_density=0, begin_m=16, end_m=96, curve=1),
            'Route fog or preparation')


def check_edits(work, phase_end, success):
    edits, s = work['edits'], work['edit_trace']
    revisions, latency = {}, []
    require(len(edits) == work['accepted'] == s['accepted'] and
            sorted(e[0] for e in edits) == list(range(1, len(edits)+1)), 'Edit population')
    require(all(sum(e[3] == k for e in edits) == natural(s[k]) for k in
                ('submitted', 'superseded', 'cancelled', 'timeout', 'unavailable')) and
            s['enabled'] is False and s['pending'] == s['queued'] == s['overflow'] == 0,
            'Edit outcome counts or incomplete trace')
    prev = work['work_start_usec']
    for i, begin, end, outcome, voxel, targets in sorted(edits):
        require(prev <= begin <= end <= phase_end and outcome in
                ('submitted', 'superseded', 'cancelled', 'timeout', 'unavailable'), 'Edit clock or outcome')
        prev = begin
        x, y, z = full_height.edit_position(i*15)
        expected = [[x//32-1, y//32, z//32], [x//32, y//32, z//32]]
        cells = [t[0] for t in targets]
        require(voxel == [x, y, z] and cells == expected,
                'Edit border targets')
        for block, revision, submitted in targets:
            cell = tuple(block)
            require(type(submitted) is bool and (submitted or outcome != 'submitted') and
                    natural(revision) > revisions.get(cell, 0), 'Original revision submission')
            revisions[cell] = revision
        if outcome != 'submitted':
            require(not success, 'Invalid edit on a complete route')
            continue
        latency.append(end-begin)
    require(len(latency) == s['submitted'] and max(latency, default=0) == s['max_usec'], 'Submission count or latency')
    p95 = sorted(latency)[(len(latency)*95+99)//100-1] if latency else None
    bound = 0 if p95 is None else (p95//1000+1)*1000 if p95 < 1000000 else max(latency)
    require(s['p95_upper_usec'] == bound, 'Edit p95')
    if success:
        require(s['submitted'] == 288 and s['p95_upper_usec'] <= 100000 and s['max_usec'] <= 200000 and
                all(s[k] == 0 for k in ('pending', 'queued', 'overflow', 'superseded', 'cancelled', 'timeout',
                                        'unavailable')), 'Edit budgets')


def check_work(r, files, packets, declaration):
    work = r['work']
    require(declaration and work['declaration_sha256'] == declaration and len(declaration) == 64,
            'Unbound release declaration')
    ticks = natural(work['ticks'])
    require(ticks <= 4320 and natural(work['actors']) == 24*ticks and natural(work['accepted']) <= ticks//15
            and natural(work['saves']) <= ticks//60, 'Route work counts')
    fingerprint = 0
    previous = work['work_start_usec']
    if len(packets) == 1:
        require(ticks == work['work_start_usec'] == work['last_command_usec'] == work['samples'] ==
                work['last_frame_usec'] == 0 and not work['edits'] and not work['proxy'] and
                not work['configuration'], 'Work before preparation closed')
    else:
        check_configuration(work['configuration'])
        check_edits(work, packets[1]['end_usec'], not r['failure'])
        require(work['proxy'] or r['failure'] == 'policy', 'Missing work writer')
    require(len(work['checkpoints']) == ticks//1440, 'Missing route checkpoint')
    for tick in range(1, ticks+1):
        fingerprint = full_height.command_hash(tick, fingerprint)
        if tick % 1440 == 0:
            row = work['checkpoints'][tick//1440-1]
            pos = full_height.target(tick)
            require(row[:2] == [tick, fingerprint] and row[5] == 24*tick and
                    previous <= row[8] <= work['last_command_usec'] <= packets[1]['end_usec'], 'Route clock')
            if not r['failure'] or tick < ticks:
                require(abs(row[2]-pos[0]) < .01 and abs(row[4]-pos[2]) < .01 and 64 <= row[3] <= 64.01
                        and row[6:8] == [tick//15, tick//60], 'Route checkpoint')
            previous = row[8]
    require(work['command_hash'] == fingerprint and len(work['checkpoints']) == ticks//1440, 'Fixed movement')
    proxy = work['proxy']
    if proxy:
        cycles.sequence([r['prefixes'][0]['end'], proxy['start'], proxy['end'], r['prefixes'][1]['start']])
        require(proxy['start']['thread_id'] == r['witness']['thread'] and
                packets[1]['begin_usec'] <= uint(proxy['start']['reads'][0]['wall_before_usec']) and
                uint(proxy['start']['reads'][3]['wall_after_usec']) <= work['work_start_usec'] and
                (not ticks or work['work_start_usec'] <= work['last_command_usec']) and
                work['work_start_usec'] <= work['last_frame_usec'] and
                max(work['last_command_usec'], work['last_frame_usec']) <= uint(proxy['end']['reads'][0]['wall_before_usec']) and
                uint(proxy['end']['reads'][3]['wall_after_usec']) <= packets[1]['end_usec'], 'Proxy lifetime')
        if not r['failure']:
            require(proxy['worker']['joined'] is True and proxy['worker']['failed'] is False and
                    proxy['worker']['completed'] == work['saves'], 'Proxy not drained')
    if 'work.proxy.tmp' in files:
        data = files['work.proxy.tmp']
        require(proxy['bytes'] == len(data) == r['work_bytes'] <= 33000 and proxy['sha256'] == digest(data),
                'Proxy bytes')
        if not r['failure']:
            require(parse(data) == dict(proxy_tick=4320, accepted_edits=288, payload='x'*32768), 'Proxy work')
    else:
        require(r['work_bytes'] == 0 and r['failure'], 'Missing proxy')
    if r['failure']:
        return
    require(len(packets) == 3 and (ticks, work['accepted'], work['saves']) == (4320, 288, 72) and
            work['command_checks'] == ticks and 0 <= work['position_error_m'] < .01 and
            1 <= work['preparation_age'] <= 8 and previous == work['last_command_usec'] <= work['last_frame_usec'] and
            work['readiness'] == work['rejected'] == 0 and not work['integration_failures'] and
            work['distance'] >= 467 and work['policy_failed'] is False, 'Incomplete or unsafe work')
    require(all(p['phase']['upload']['count'] for p in packets[:2]) and
            packets[2]['phase']['deletion']['count'] and all(r['final_native'][k] == 0 for k in JOBS)
            and r['final_native']['overloads'] == 0, 'Missing actual terrain work or retirement')
    require(0 < natural(work['samples']) == work['coverage']['samples'] == work['coverage']['measured_samples'] <= 500000 and
            work['coverage']['evaluation'] == 'passed' and work['coverage']['exposed_samples'] ==
            work['coverage']['invalid_samples'] == work['coverage']['inconclusive_samples'] == 0 and
            natural(work['deadline_misses']) <= work['samples'] and
            0 < natural(work['peak_interval_usec']) <= work['last_frame_usec'] - work['work_start_usec'] and
            bool(work['deadline_misses']) == (work['peak_interval_usec'] > 33333) and
            0 < work['work_start_usec'] <= work['last_frame_usec'], 'Coverage/clock')
    peak = work['peaks']
    require(all(natural(peak[k]) >= 0 for k in ('private_bytes', 'working_set', 'resident_data', 'resident_mesh',
                'pool_voxel_total', 'retired_high_water', 'generation_jobs', 'mesh_jobs', 'main_jobs', 'result_jobs')) and
            0 < peak['private_bytes'] <= 2147483648 and 0 < peak['working_set'] <= 1610612736 and
            0 < peak['resident_mesh'] <= 512 and 0 < peak['resident_data'] <= 8192 and
            peak['pool_voxel_total'] <= 201326592 and peak['retired_high_water'] == r['final_native']['retired_high_water'] <= 768 and
            peak['generation_jobs'] + peak['mesh_jobs'] <= 64 and peak['result_jobs'] <= 16, 'Resources')


def validate(files, build, label, pck_sha256, case='', declaration=None):
    """No fixture assumption for a release prefix. Never returns a qualification."""
    require(label in ('editor', 'release') and (case in CASES or not case and label == 'release'),
            'Wrong binary or control')
    total = sum(map(len, files.values()))
    require(total <= wire.OUTPUT_CAP and len(files['receipt.json']) <= 8192, 'Complete process evidence cap')
    r, terminal = (parse(files[n]) for n in ('result.json', 'receipt.json'))
    require(r['schema'] == 'cairn-operation-result-1' and r['qualified'] is False and
            r['control'] == case and r['route_executed'] is (not case) and r['automatic_retry'] is False,
            'Control, retry or qualification changed')
    exe = 'editor.exe' if label == 'editor' else 'template_release.exe'
    require(r['identity'] == dict(build=build, inventory_sha256=build['operation_route']['inventory_sha256'],
            exe_sha256=build['engine_binaries'][exe], pck_sha256=pck_sha256) and
            ((label == 'editor' and pck_sha256 is None) or (label == 'release' and len(pck_sha256) == 64)),
            'Build, native or PCK changed')
    h, events = trace(files, r, case)
    w = r['witness']
    check_selection(h, events, uint(w['thread']), case)
    require(terminal['schema'] == 'cairn-operation-receipt-1' and terminal['terminal_write_included'] is False and
            terminal['failure'] == r['failure'] and natural(terminal['prior_bytes']) ==
            total-len(files['receipt.json'])-len(files['result.json']), 'Terminal receipt')
    writer(terminal['result'], 'result.json', files['result.json'], w['thread'])
    expected = {'result.json', 'receipt.json'}
    if w['passed']:
        expected.add('events.bin')
    if not case and r['work']['proxy']:
        for name in ('work', 'work.edits.jsonl', 'work.operations.csv'):
            require(files[name] == b'', 'Uncounted telemetry')
            expected.add(name)
        if 'work.proxy.tmp' in files:
            expected.add('work.proxy.tmp')
    packets, observations, before, previous = [], [], 0, None
    count = natural(r['phase_count'])
    require(1 <= count == len(r['prefixes']) <= 3, 'Phase population')
    reason = ''
    for i, receipt in enumerate(r['prefixes'], 1):
        require(not reason, 'Continued after terminal failure')
        name = f'phase-{i}.json'
        data = files.get(name)
        writer(receipt, name, data, w['thread'])
        if data is not None:
            expected.add(name)
        else:
            require(i == count and r['failed_prefix'], 'Missing prefix')
        packet = parse(data) if data is not None else r['failed_prefix']
        packets.append(packet)
        require(packet['label'] == PHASES[i-1] and packet['phase']['id'] == i and
                natural(packet['begin_usec']) <= natural(packet['end_usec']) <= uint(receipt['start']['reads'][0]['wall_before_usec'])
                and (not observations or uint(observations[-1]['reads'][3]['wall_after_usec']) <= packet['begin_usec']),
                'Phase identity or writer handover')
        observations.extend((receipt['start'], receipt['end']))
        limit = (0 if case == 'timeout' else 5000000) if case else LIMITS[i-1]
        require(natural(packet['limit_usec']) == limit, 'Deadline changed')
        own = [e for e in events if e['phase'] == i]
        require(packet['joins'] == [[e[k] for k in ('id', 'completion', 'phase', 'frame', 'parent')] for e in own],
                'Event index/owner join')
        before, previous = check_frames(packet, own, before, previous, case)
        s = packet['status']
        require(natural(s['completed']) == before and natural(s['depth']) == natural(s['context_errors']) == 0
                and all(e['completion'] <= before for e in own), 'Open or unowned operations')
        require(all(natural(s[k]) <= h[k] for k in ('first_failure', 'overflow', 'counter_errors')) and
                (not s['first_failure'] or s['overflow'] or any(e['id'] == s['first_failure'] for e in own)),
                'Stop outside triggering phase')
        if s['first_failure']:
            reason = 'operation'
        elif s['counter_errors']:
            reason = 'counter'
        elif s['overflow']:
            reason = 'overflow'
        elif packet['end_usec']-packet['begin_usec'] >= limit:
            reason = 'timeout'
        elif not case:
            require(packet['failure'] in ('', 'work', 'proxy', 'coverage', 'resources', 'edits', 'policy',
                    'acknowledgement', 'cancelled'), 'Unexpected route outcome')
            reason = packet['failure']
        require(packet['failure'] == reason and bool(terrain_budget.reasons(packet['phase'])) ==
                bool(s['first_failure']), 'Operation or stop verdict')
        if not receipt['passed'] and not reason:
            reason = 'prefix'
    require(set(files) == expected and bool(r['failed_prefix']) == (not r['prefixes'][-1]['passed'])
            and sum(len(files[k]) for k in files if k.startswith('phase-')) <= 65536, 'Extra/missing evidence')
    require(before == h['completed'] and all(s[k] == h[k] for k in
            ('first_failure', 'counter_errors', 'overflow', 'context_errors')) and
            all(1 <= e['phase'] <= count for e in events), 'Status/raw ledger disagreement')
    for k, kinds in GROUPS.items():
        require(sum(p['phase'][k]['count'] for p in packets) == sum(h['counts'][i-1] for i in kinds),
                'Kind count disagreement')
    cycles.sequence(observations + [w['emit_start'], w['emit_end'], terminal['result']['start'], terminal['result']['end']])
    check_boundaries(packets, r, events)
    require(r['failure'] == (reason or ('writer' if not w['passed'] else '')) and (r['failure'] or count == 3),
            'Failure changed or incomplete success')
    if case:
        check_fixture(case, r, h, events, packets, files)
    else:
        check_work(r, files, packets, declaration)
    return dict(failure=r['failure'], phases=count, completed=before, retained=len(events), bytes=total,
                first_failure=h['first_failure'], maxima=h['max_ids'], integrity=w['integrity_passed'],
                trace_saved=w['passed'], prefix_saved=not r['failed_prefix'], qualified=False,
                observation_valid=not case and not r['failure'],
                target_performance='not_run', shipping_cost_qualified=False)


def mutations(files, build, label, pck_sha256, case):
    """Re-sign nested files and sizes. Digest failures alone are insufficient."""
    def altered(fn):
        data = dict(files)
        r, receipt = parse(data['result.json']), parse(data['receipt.json'])
        first = parse(data['phase-1.json']) if 'phase-1.json' in data else r['failed_prefix']
        raw = bytearray(data.get('events.bin', b''))
        fn(r, first, raw, receipt)
        if raw:
            data['events.bin'] = bytes(raw)
            r['trace_sha256'] = digest(raw)
        if 'phase-1.json' in data:
            data['phase-1.json'] = json.dumps(first).encode()
            r['prefixes'][0].update(bytes=len(data['phase-1.json']), sha256=digest(data['phase-1.json']))
        data['result.json'] = json.dumps(r).encode()
        receipt['result'].update(bytes=len(data['result.json']), sha256=digest(data['result.json']))
        receipt['prior_bytes'] = sum(len(v) for k, v in data.items() if k not in ('result.json', 'receipt.json'))
        data['receipt.json'] = json.dumps(receipt).encode()
        return data
    faults = dict(qualification=lambda r, p, b, t: r.update(qualified=True),
                  build=lambda r, p, b, t: r['identity'].update(exe_sha256='0'*64),
                  retry=lambda r, p, b, t: r.update(automatic_retry=True),
                  publication=lambda r, p, b, t: r['prefixes'][0].update(closed=not r['prefixes'][0]['closed']),
                  writer=lambda r, p, b, t: t['result'].update(end_usec='0'),
                  lifetime=lambda r, p, b, t: r['final_native'].update(uploads=r['final_native']['uploads']+1),
                  stop=lambda r, p, b, t: p.update(failure='lost'),
                  ownership=lambda r, p, b, t: p['frames'][0].__setitem__(1, 9))
    if case != 'timeout':
        faults['join'] = lambda r, p, b, t: p['joins'][0].__setitem__(4, 9999)
    if case not in ('timeout', 'writer'):
        faults['thread'] = lambda r, p, b, t: struct.pack_into('<QQ', b, wire.HEADER+40, 0, 0)
        faults['selection'] = lambda r, p, b, t: struct.pack_into('<Q', b, 16+13*8, int(case != 'overflow'))
        faults['frame'] = lambda r, p, b, t: struct.pack_into('<Q', b, wire.HEADER+32, 9999999)
        faults['payload'] = lambda r, p, b, t: struct.pack_into('<Q', b, wire.HEADER+72, 9999999)
    if case == 'success':
        faults['parent'] = lambda r, p, b, t: struct.pack_into('<Q', b, wire.HEADER+wire.RECORD+8, 0)
        # A fully monotone but impossibly early group of four readings.
        def reversal(r, p, b, t):
            for i in range(4):
                struct.pack_into('<Q', b, wire.HEADER+3*wire.RECORD+168+32*i, i)
        faults['counter-order'] = reversal
    if case == 'individual':
        faults['first'] = lambda r, p, b, t: struct.pack_into('<Q', b, 16+9*8, 2)
        faults['maximum'] = lambda r, p, b, t: struct.pack_into('<Q', b, 208, 1)
    if case == 'frame':
        faults['carry'] = lambda r, p, b, t: p['frames'][0].__setitem__(5, 0)
    if case == 'writer':
        faults['recovery'] = lambda r, p, b, t: r['witness'].update(failed_base64='')
    # First prove that re-encoding alone is accepted.
    validate(altered(lambda *args: None), build, label, pck_sha256, case)
    for name, fault in faults.items():
        changed = altered(fault)
        try:
            validate(changed, build, label, pck_sha256, case)
        except RuntimeError:
            continue
        raise RuntimeError(f'Accepted re-signed route corruption: {case}/{name}')
    return sorted(faults)


def audit_case(folder, build, label, pck_sha256, case):
    files = load_files(folder)
    result = validate(files, build, label, pck_sha256, case)
    result['rejected'] = mutations(files, build, label, pck_sha256, case)
    return result


def run_controls(exe, label, game=None):
    from build_support import REPORTS, run, write_json
    folder = REPORTS/('operation-route-'+label)
    folder.mkdir()
    build = read(ROOT/'game/build_info.json')
    pck = sha(Path(exe).with_name('Cairn.pck')) if label == 'release' else None
    args = [exe, '--headless'] + (['--path', game] if game is not None else [])
    results = {}
    for case, (reason, count, _) in CASES.items():
        output = folder/case
        output.mkdir()
        log = run(args+['--', '--operation-route-check', '--operation-case='+case,
                        '--operation-output='+str(output)], 'operation-route-'+label+'-'+case, timeout=45)
        markers = [json.loads(line.split('CAIRN_OPERATION_CONTROL=', 1)[1])
                   for line in log.splitlines() if 'CAIRN_OPERATION_CONTROL=' in line]
        require(markers == [dict(case=case, passed=True, blocked=True, steps=0 if case == 'timeout' else count,
                                 phases=count, failure=reason, route_executed=False)]
                and 'SCRIPT ERROR:' not in log and 'ERROR:' not in log, 'Controller dispatch failed '+case)
        results[case] = audit_case(output, build, label, pck, case)
    write_json(folder/'validation.json', results)
    return results


def saved_controls(reports, build, pck_sha256):
    result = {}
    for label in ('editor', 'release'):
        folder = Path(reports)/('operation-route-'+label)
        require({p.name for p in folder.iterdir()} == set(CASES) | {'validation.json'}, 'Control population')
        pck = pck_sha256 if label == 'release' else None
        saved = {case: audit_case(folder/case, build, label, pck, case) for case in CASES}
        require(read(folder/'validation.json') == saved, 'Saved route controls differ '+label)
        result[label] = saved
    return result
