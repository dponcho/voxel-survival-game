"""Independent sparse reader and partial-process controls. No engine required."""
import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import operation_route as route
from test_operation_witness import fixture


def sparse():
    raw = fixture()
    # First failure then a new maximum, with a third, unselected completion.
    for index, value in ((2, 3), (3, 3), (11, 12), (13, 0)):
        struct.pack_into('<Q', raw, 16+8*index, value)
    struct.pack_into('<Q', raw, 144, 3)
    return route.wire.decode(bytes(raw))


def empty():
    return route.wire.totals([])


def phase():
    h, events = sparse()
    upload = route.wire.totals(events)
    upload.update(count=3, bytes=576, usec=1661)
    start = dict(upload_usec=0, deletion_usec=0, data_apply_usec=0)
    frames = []
    for i, event in enumerate(events):
        t = route.wire.totals([event])
        frames.append([i+1, 1, event['start'], event['commit_end'], False, event['elapsed_usec'],
                       192, 192, 1000, 524288, 0, list(t.values()), list(empty().values()), list(empty().values()), i])
    tail = dict(count=1, bytes=192, usec=10, max_usec=10, max_bytes=192, max_start_usec=1820, max_kind=1)
    frames.append([3, 1, 1810, 1900, True, 10, 192, 192, 1000, 524288, 0,
                   list(tail.values()), list(empty().values()), list(empty().values()), 2])
    p = dict(upload=upload, deletion=empty(), data_apply=empty(), data_apply_nested_usec=0, frames=3, id=1,
             dropped_frames=0, tracing=True, terrain_accounting_version=2, peak_frame_terrain_usec=900,
             peak_single_upload_bytes=192, terrain_time_overruns=0, terrain_upload_overruns=0)
    return dict(frames=frames, phase=p, begin_usec=50, end_usec=1950, status=h, native_start=start,
                native_end=dict(start, upload_usec=1661)), events


class OperationRouteTests(unittest.TestCase):
    def test_genuine_sparse_first_failure_and_later_maximum(self):
        h, events = sparse()
        route.check_selection(h, events, 44, '')
        self.assertEqual((h['first_failure'], h['max_ids'][0], h['size'], h['completed']), (1, 2, 2, 3))
        packet, rows = phase()
        self.assertEqual(route.check_frames(packet, rows, 0, None, 'individual')[0], 3)

    def test_no_injected_observation(self):
        h, rows = sparse()
        rows[0]['injected_usec'] = 1
        with self.assertRaisesRegex(RuntimeError, 'Injected'):
            route.check_selection(h, rows, 44, '')

    def test_late_tie_is_not_a_new_maximum(self):
        h, rows = sparse()
        rows[1]['elapsed_usec'] = rows[0]['elapsed_usec']
        with self.assertRaisesRegex(RuntimeError, 'tie'):
            route.check_selection(h, rows, 44, '')

    def test_first_tie_phase_ownership_cannot_change(self):
        packet, rows = phase()
        packet['phase']['upload']['max_start_usec'] += 1
        with self.assertRaisesRegex(RuntimeError, 'phase maximum'):
            route.check_frames(packet, rows, 0, None, 'individual')

    def test_unrelated_thread_and_native_frame_swaps(self):
        h, rows = sparse()
        with self.assertRaisesRegex(RuntimeError, 'thread'):
            route.check_selection(h, rows, 45, '')
        packet, rows = phase()
        rows[0]['frame'] = 2
        with self.assertRaises(RuntimeError):
            route.check_frames(packet, rows, 0, None, 'individual')

    def test_clock_carry_bytes_nesting_and_completion_cannot_change(self):
        packet, rows = phase()
        for field, value in ((1, 2), (2, 150), (3, 850), (5, 754), (6, 193), (7, 10), (8, 2000),
                             (9, 1048576), (10, 1), (14, 1)):
            changed = copy.deepcopy(packet)
            changed['frames'][0][field] = value
            with self.subTest(field=field), self.assertRaises(RuntimeError):
                route.check_frames(changed, rows, 0, None, 'individual')

    def test_missing_unselected_segment_keeps_phase_totals(self):
        packet, rows = phase()
        packet['frames'][-1][0] = 4
        packet['phase']['frames'] = 4
        route.check_frames(packet, rows, 0, None, 'individual')
        packet['phase']['upload']['usec'] = 0
        with self.assertRaises(RuntimeError):
            route.check_frames(packet, rows, 0, None, 'individual')

    def test_evidence_cap_counts_unexpected_sidecar(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p/'events.bin').write_bytes(bytes(38144))
            (p/'result.json').write_bytes(bytes(262144-38144))
            self.assertEqual(len(route.load_files(p)), 2)
            (p/'more').write_bytes(b'1')
            with self.assertRaisesRegex(RuntimeError, 'cap'):
                route.load_files(p)

    def test_duplicate_proof_key(self):
        with self.assertRaisesRegex(RuntimeError, 'Duplicate'):
            route.parse(b'{"failure":"writer","failure":""}')

    def test_ordinary_build_refuses_an_active_observation_request(self):
        import operation_route_ci as launch
        if launch.plan():
            with self.assertRaisesRegex(RuntimeError, 'disabled'):
                route.source_metadata()
        else:
            self.assertIs(route.read(launch.REQUEST)['enabled'], False)
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)/'build'
            p.mkdir()
            (p/'operation-route-once.json').write_text(json.dumps(dict(enabled=True, declaration_sha256=None)))
            with self.assertRaisesRegex(RuntimeError, 'disabled'):
                route.source_metadata(p.parent)


if __name__ == '__main__':
    unittest.main()
