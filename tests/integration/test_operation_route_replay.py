"""Small synthetic complete/partial release prefixes, never engine or performance results."""
import json
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import operation_route as route
from operation_route import digest

BUILD = dict(engine_binaries={'template_release.exe': 'a'*64}, native_source_key='b'*64,
             operation_route={'inventory_sha256': 'c'*64})
PCK, DECLARATION = 'd'*64, 'e'*64


def encoded(item):
    return json.dumps(item, separators=(',', ':')).encode()


def cycles(t):
    return dict(schema='cairn-cpu-cycle-observation-1', status='measured', platform='windows', thread_id='42',
                process_api='QueryProcessCycleTime', thread_api='QueryThreadCycleTime',
                reads=[dict(kind=k, available=True, success=True, error=0, cycles=str(t+i),
                            wall_before_usec=str(t+i), wall_after_usec=str(t+i+1))
                       for i, k in enumerate(('process_lo', 'thread_lo', 'thread_hi', 'process_hi'))])


def receipt(name, t, data):
    return dict(file=name, start=cycles(t), end=cycles(t+10), begin_usec=str(t+4), end_usec=str(t+9),
                bytes=len(data), sha256=digest(data), closed=True, passed=True, error=0)


def configuration():
    return dict(version='cairn-operation-route-1', workload='H2', fixture=3, actors=24,
                edit_rate=4, rain_instances=256, seconds=72, physics_hz=60, max_physics_steps=4,
                route_origin=[10, 72, 10], player_start=[10, 72, 10], autosave_interval_s=1,
                camera_fov=75, camera_far=96, resolution=[1280, 720], render_scale=1, render_block=32,
                workers=1, visual_radius=96, data_radius=128, triangle_colliders=False,
                terrain_bounds=[-4096, -64, -4096, 8192, 256, 8192], admission_policy='priority',
                admission_trace=False, edit_trace=True, operation_trace=True, render_queries=False,
                full_height_observation=False, sparse_operation_witnesses=True,
                native_policy=dict(frame_usec=2000, frame_upload_bytes=1048576, single_upload_bytes=262144,
                                   terrain_jobs=64, mesh_results=16, mesh_result_bytes=33554432),
                frontier_preparation=dict(enabled=True, viewer_count=1, viewer_radius_m=96, lead_m=32,
                                          resident_mesh_bound=448),
                fog=dict(enabled=True, mode='depth', density=1, height_density=0, begin_m=16, end_m=96, curve=1))


def route_work(files, partial):
    work = dict(declaration_sha256=DECLARATION, ticks=0, actors=0, accepted=0, saves=0, rejected=0, readiness=0,
                checkpoints=[], proxy={}, configuration={}, work_start_usec=0, command_hash=0,
                last_command_usec=0, last_frame_usec=0, edits=[], samples=0, deadline_misses=0, peak_interval_usec=0)
    if partial:
        return work
    data = encoded(dict(proxy_tick=4320, accepted_edits=288, payload='x'*32768))
    files.update({'work': b'', 'work.edits.jsonl': b'', 'work.operations.csv': b'', 'work.proxy.tmp': data})
    value, points, edits = 0, [], []
    for tick in range(1, 4321):
        value = route.full_height.command_hash(tick, value)
        when = 3000 + tick*1000000//60
        if tick % 1440 == 0:
            x, _, z = route.full_height.target(tick)
            points.append([tick, value, x, 64, z, tick*24, tick//15, tick//60, when])
        if tick % 15 == 0:
            x, y, z = route.full_height.edit_position(tick)
            targets = [[[x//32+i, y//32, z//32], tick+i, True] for i in (-1, 0)]
            edits.append([tick//15, when, when+500, 'submitted', [x, y, z], targets])
    trace = dict(enabled=False, accepted=288, submitted=288, pending=0, queued=0, overflow=0, superseded=0,
                 cancelled=0, timeout=0, unavailable=0, max_usec=500, p95_upper_usec=1000)
    return dict(work, ticks=4320, command_checks=4320, actors=103680, accepted=288, saves=72,
                distance=468, preparation_age=5, position_error_m=.001, policy_failed=False, integration_failures=[],
                command_hash=value, configuration=configuration(), checkpoints=points, edits=edits,
                work_start_usec=3000, last_command_usec=72003000, last_frame_usec=72004000,
                samples=4321, peak_interval_usec=17000, edit_trace=trace,
                proxy=dict(start=cycles(2200), end=cycles(72005000), bytes=len(data), sha256=digest(data),
                           worker=dict(completed=72, joined=True, failed=False)),
                coverage=dict(samples=4321, measured_samples=4321, evaluation='passed', exposed_samples=0,
                              invalid_samples=0, inconclusive_samples=0),
                peaks=dict(private_bytes=1000000, working_set=2000000, resident_data=5200, resident_mesh=390,
                           pool_voxel_total=10000, retired_high_water=480, generation_jobs=30, mesh_jobs=20,
                           main_jobs=7, result_jobs=4))


def fixture(partial=False):
    # A real reader must handle both a non-injected failure before work and
    # a complete three-phase record with sparse selection enabled.
    files = {}
    work = route_work(files, partial)
    n = 1 if partial else 3
    reason = 'operation' if partial else ''
    times = [(100, 1500, 1, 800 if partial else 20), (2000, 72006000, 1, 10), (72007000, 72009000, 3, 30)]
    native = dict.fromkeys((*route.JOBS, 'overloads', 'upload_usec', 'deletion_usec', 'data_apply_usec',
                            'uploads', 'upload_bytes', 'upload_max_usec', 'deletion_max_usec', 'data_apply_max_usec',
                            'retired_high_water'), 0)
    rows, prefixes = bytearray(), []
    for i, (begin, end, kind, elapsed) in enumerate(times[:n], 1):
        first = begin+100
        payload = 192 if kind == 1 else 0
        finish = first+elapsed
        rows.extend(struct.pack('<20Q2I', i, 0, i, i, i, 42, 42, first, finish, payload, 0, 0,
                                elapsed, finish+1, 0, i, i, 2000, payload, 1048576, kind, int(partial)))
        for j, t in enumerate((first, first+2, finish-4, finish-2)):
            rows.extend(struct.pack('<QQQII', t+1, t, t+1, 3, 0))
        totals = [route.wire.totals([]) for _ in range(3)]
        totals[int(kind == 3)] = dict(count=1, bytes=payload, usec=elapsed, max_usec=elapsed, max_bytes=payload,
                                      max_start_usec=first, max_kind=kind)
        phase = dict(id=i, tracing=True, terrain_accounting_version=2, frames=1, dropped_frames=0,
                     upload=totals[0], deletion=totals[1], data_apply=totals[2], data_apply_nested_usec=0,
                     peak_frame_terrain_usec=elapsed, peak_single_upload_bytes=payload,
                     terrain_time_overruns=0, terrain_upload_overruns=0)
        frame = [i, i, begin+1, end-1, True, elapsed, payload, payload, 2000, 1048576, 0,
                 *[list(t.values()) for t in totals], i-1]
        old = native.copy()
        native['deletion_usec' if kind == 3 else 'upload_usec'] += elapsed
        if kind == 1:
            native['uploads'] += 1
            native['upload_bytes'] += payload
            native['upload_max_usec'] = max(native['upload_max_usec'], elapsed)
        else:
            native['deletion_max_usec'] = elapsed
            native['retired_high_water'] = 480
        status = dict(completed=i, first_failure=int(partial), counter_errors=0, context_errors=0, depth=0, overflow=0)
        packet = dict(label=route.PHASES[i-1], phase=phase, frames=[frame], begin_usec=begin, end_usec=end,
                      limit_usec=route.LIMITS[i-1], native_start=old, native_end=native, status=status,
                      joins=[[i, i, i, i, 0]], failure=reason)
        name = f'phase-{i}.json'
        files[name] = encoded(packet)
        prefixes.append(receipt(name, end+1, files[name]))
    head = bytearray(b'CAIRNOP1'+struct.pack('<II', 1, 296))
    head.extend(struct.pack('<16Q', 128, n, n, n, 0, n, 0, 0, 0, int(partial), n, n*4, 40456, 0, 0, 0))
    head.extend(struct.pack('<12Q', min(n, 2), 0, int(n == 3), 0, times[0][-1], 0, 30 if n == 3 else 0, 0,
                            1, 0, 3 if n == 3 else 0, 0))
    raw = files['events.bin'] = bytes(head+bytes(16)+rows)
    writer = dict(schema='cairn-operation-witness-1', file='events.bin', qualified=False, perturbing=True,
                  api='QueryThreadCycleTime', thread='42', emit_start=cycles(end+20), emit_end=cycles(end+30),
                  emit_begin_usec=str(end+24), emit_end_usec=str(end+29), passed=True, closed=True, io_ok=True,
                  selection='phase-and-process-maxima-first-failure-counter-error', integrity_passed=True,
                  bytes=len(raw), serialization_capacity_bytes=38144, record_cap=128, output_cap_bytes=262144,
                  fixed_storage_bytes=40456, record_count=n, completed=str(n), selected=str(n), overflow='0',
                  counter_errors='0', context_errors='0', first_failure_id=str(int(partial)))
    result = dict(schema='cairn-operation-result-1', identity=dict(build=BUILD, inventory_sha256='c'*64,
                  exe_sha256='a'*64, pck_sha256=PCK), control='', route_executed=True, qualified=False,
                  automatic_retry=False, failure=reason, phase_count=n, prefixes=prefixes, failed_prefix={},
                  witness=writer, trace_sha256=digest(raw), work=work, work_bytes=len(files.get('work.proxy.tmp', b'')),
                  final_native=native)
    prior = sum(map(len, files.values()))
    files['result.json'] = encoded(result)
    files['receipt.json'] = encoded(dict(schema='cairn-operation-receipt-1', failure=reason,
        terminal_write_included=False, prior_bytes=prior, result=receipt('result.json', end+50, files['result.json'])))
    return files


def replay(files):
    return route.validate(files, BUILD, 'release', PCK, declaration=DECLARATION)


def resign(files, mutation):
    changed = dict(files)
    report = route.parse(changed['result.json'])
    terminal = route.parse(changed['receipt.json'])
    mutation(report)
    changed['result.json'] = encoded(report)
    terminal['result'].update(bytes=len(changed['result.json']), sha256=digest(changed['result.json']))
    changed['receipt.json'] = encoded(terminal)
    return changed


class RouteReplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = fixture()

    def test_complete_record_and_failed_early_prefix(self):
        valid = replay(self.files)
        self.assertTrue(valid['observation_valid'])
        self.assertFalse(valid['qualified'])
        result = replay(fixture(True))
        self.assertEqual((result['failure'], result['first_failure'], result['phases']), ('operation', 1, 1))
        self.assertFalse(result['observation_valid'])

    def test_re_signed_workload_identity_and_final_drain(self):
        for attack in (lambda r: r['work']['configuration'].update(data_radius=96),
                       lambda r: r['work']['configuration']['native_policy'].update(frame_usec=2100),
                       lambda r: r['work'].update(command_checks=4319),
                       lambda r: r['work']['checkpoints'][1].__setitem__(1, 0),
                       lambda r: r['work'].update(preparation_age=9),
                       lambda r: r['work']['coverage'].update(exposed_samples=1),
                       lambda r: r['final_native'].update(result_jobs=1),
                       lambda r: r['work']['proxy']['worker'].update(joined=False),
                       lambda r: r['identity'].update(pck_sha256='f'*64),
                       lambda r: r['work'].update(declaration_sha256='0'*64),
                       lambda r: r['work'].update(peak_interval_usec=35000)):
            with self.subTest(attack=attack), self.assertRaises(RuntimeError):
                replay(resign(self.files, attack))

    def test_both_edit_targets_revisions_and_latency(self):
        for attack in (lambda e: e[5].pop(), lambda e: e[5][0].__setitem__(1, 1),
                       lambda e: e[5][1].__setitem__(2, False), lambda e: e[4].__setitem__(0, 47),
                       lambda e: e.__setitem__(2, e[1]+201000)):
            with self.subTest(attack=attack), self.assertRaises(RuntimeError):
                replay(resign(self.files, lambda r: attack(r['work']['edits'][2])))

    def test_changed_last_receipt_or_hidden_stream(self):
        for name in ('receipt.json', 'work', 'work.proxy.tmp', 'phase-2.json', 'events.bin'):
            bad = self.files.copy()
            bad[name] += b'x'
            with self.subTest(name=name), self.assertRaises((RuntimeError, ValueError)):
                replay(bad)

    def test_sequential_thread_clocks_across_events_and_writers(self):
        # Each group alone is monotone. Only a cross-event/writer check can
        # reject these independently shifted clocks with a fresh trace digest.
        for value in (10, 1400, 72007000):
            bad = self.files.copy()
            raw = bytearray(bad['events.bin'])
            for i in range(4):
                struct.pack_into('<Q', raw, 256+296+168+32*i, value+i)
            bad['events.bin'] = bytes(raw)
            with self.subTest(value=value), self.assertRaisesRegex(RuntimeError, 'counter'):
                replay(resign(bad, lambda r: r.update(trace_sha256=digest(raw))))

    def test_terminal_clock_counter_and_resource_attacks(self):
        for attack in (lambda r: r['work'].update(last_frame_usec=999999999),
                       lambda r: r['work']['peaks'].update(result_jobs=-1),
                       lambda r: r['work']['peaks'].update(generation_jobs=-1, mesh_jobs=65),
                       lambda r: r['work']['peaks'].update(retired_high_water=0),
                       lambda r: r['work']['coverage'].update(measured_samples=4320),
                       lambda r: r['work']['coverage'].update(inconclusive_samples=1),
                       lambda r: r['final_native'].update(upload_usec=0),
                       lambda r: r['final_native'].update(deletion_max_usec=0),
                       lambda r: r['final_native'].update(uploads=1),
                       lambda r: r['final_native'].update(upload_bytes=0)):
            with self.subTest(attack=attack), self.assertRaises(RuntimeError):
                replay(resign(self.files, attack))

    def test_border_target_order_and_uniqueness(self):
        shuffled = resign(self.files, lambda r: r['work']['edits'][4][5].reverse())
        with self.assertRaisesRegex(RuntimeError, 'border'):
            replay(shuffled)
        def repeat(report):
            targets = report['work']['edits'][4][5]
            targets[1] = targets[0]
        with self.assertRaisesRegex(RuntimeError, 'border'):
            replay(resign(self.files, repeat))

    def test_no_work_before_published_preparation(self):
        for attack in (lambda r: r['work'].update(last_frame_usec=1),
                       lambda r: r['work'].update(samples=1),
                       lambda r: r['work'].update(edits=[[]])):
            with self.subTest(attack=attack), self.assertRaisesRegex(RuntimeError, 'before preparation'):
                replay(resign(fixture(True), attack))

    def test_missing_or_wrong_declaration_is_fatal(self):
        with self.assertRaisesRegex(RuntimeError, 'declaration'):
            route.validate(self.files, BUILD, 'release', PCK)
        with self.assertRaisesRegex(RuntimeError, 'binary'):
            route.validate(self.files, BUILD, 'editor', None, declaration=DECLARATION)

    def test_unpublished_prefix_and_nonexistent_success_rejected(self):
        bad = fixture(True)
        del bad['phase-1.json']
        with self.assertRaises(RuntimeError):
            replay(bad)
        with self.assertRaises(RuntimeError):
            replay(resign(fixture(True), lambda r: r.update(failure='')))


if __name__ == '__main__':
    unittest.main()
