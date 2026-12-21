"""Saved laptop report intake. No test can produce a qualified result."""
import copy
from pathlib import Path
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import hd620_report as report


class ReportTests(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.root = Path(t.name)
        self.run = 'M1-2026-12-20T12-45-17-32-1-3456'
        self.path = self.root/'Cairn-Report.zip'

    def test_raw_deadline_boundary_and_contradictory_summary(self):
        path = self.root/'frames.csv'
        path.write_text('frame,interval_ms,callback_usec\n1,33.333,50000\n2,33.334,83334\n3,10,93334\n')
        scenario = dict(samples=3, maximum_ms=33.334, deadline_misses=1, average_fps=3000000/76667)
        result = report.frames(path, scenario)
        self.assertTrue(result['p99_exceeds_deadline'])
        self.assertFalse(result['below_30_fps'])
        self.assertEqual(result['misses'], [dict(frame=2, interval_usec=33334, callback_usec=83334)])
        for change in (dict(deadline_misses=0), dict(samples=4), dict(average_fps=40), dict(maximum_ms=33.333)):
            with self.assertRaises(RuntimeError):
                report.frames(path, dict(scenario, **change))

    def test_both_windows_separators_preserve_partial(self):
        for sep in ('/', '\\'):
            with zipfile.ZipFile(self.path, 'w') as archive:
                archive.writestr('exit-code.txt', '1\r\n')
                archive.writestr(self.run+sep+'summary.json', '{}')
            saved = report.review(self.path)
            self.assertFalse(saved['qualified'])
            self.assertEqual(saved['state'], 'partial')
            self.assertNotIn('summary.json', saved['missing'])
            self.assertIn('report-finalization.json', saved['missing'])

    def test_cross_run_alias_and_outside_names_rejected(self):
        for name in ('../summary.json', self.run+'/../summary.json', self.run+'\\summary.json',
                     self.run+'1/summary.json', self.run+'/extra.txt'):
            with zipfile.ZipFile(self.path, 'w') as archive:
                archive.writestr(self.run+'/summary.json', '{}')
                archive.writestr(name, '{}')
            with self.assertRaises(RuntimeError):
                report.review(self.path)

    def test_headless_or_wrong_settings_block_target_claims(self):
        s = dict(machine=dict(platform='Windows', display='Windows', cpu='Intel Core i7-7600U',
                              gpu='Intel(R) HD Graphics 620', logical_processors=4, installed_ram_bytes=8422072320,
                              renderer='gl_compatibility', ac_power=1),
                 configuration=dict(workers=1, actual_workers=1, render_scale=1, resolution=[1280, 720],
                                    reported_window_size=[1280, 720]),
                 scenarios=[dict(peaks=dict(draw_calls=320, triangles=300000))])
        self.assertTrue(all(report.target_checks(s).values()))
        for group, key, value in [('machine', 'display', 'headless'), ('machine', 'gpu', ''),
                                  ('machine', 'ac_power', 0), ('configuration', 'actual_workers', 2),
                                  ('configuration', 'reported_window_size', [0, 0])]:
            changed = copy.deepcopy(s)
            changed[group][key] = value
            self.assertFalse(all(report.target_checks(changed).values()))

    def test_count_bounds_match_exhaustive_integer_durations(self):
        from itertools import combinations_with_replacement
        # All possible duration lists for these counts and observed peaks.
        totals = {}
        for count in range(1, 6):
            for durations in combinations_with_replacement(range(8), count):
                key = count, sum(durations), max(durations)
                totals.setdefault(key, []).append(sum(x > 3 for x in durations))
        for key, counts in totals.items():
            self.assertEqual(report.overrun_bounds(*key, limit=3), (min(counts), max(counts)))
        self.assertEqual(report.overrun_bounds(0, 0, 0), (0, 0))
        self.assertEqual(report.overrun_bounds(2, 1500, 750), (0, 0))
        self.assertEqual(report.overrun_bounds(2, 1502, 751), (2, 2))
        for impossible in [(1, 850, 825), (2, 600, 900), (0, 1, 0), (-1, 0, 0)]:
            with self.assertRaises(RuntimeError):
                report.overrun_bounds(*impossible)

    def test_aggregate_rows_are_not_individual_uploads(self):
        import csv
        fields = ('native_frame', 'frame_terrain_usec', 'frame_time_limit_usec', 'upload_count',
                  'upload_usec', 'upload_max_usec', 'upload_bytes', 'upload_max_bytes',
                  'data_apply_count', 'data_apply_usec', 'data_apply_max_usec',
                  'deletion_count', 'deletion_usec', 'deletion_max_usec')
        path = self.root/'events.csv'
        with path.open('w', newline='') as stream:
            w = csv.writer(stream)
            w.writerow(fields)
            w.writerow([1, 1900, 2000, 3, 1900, 900, 600, 200, 0, 0, 0, 0, 0, 0])
            w.writerow([2, 2000, 2000, 1, 750, 750, 200, 200, 1, 1250, 1250, 0, 0, 0])
            w.writerow([3, 2050, 2000, 1, 950, 950, 200, 200, 0, 0, 0, 2, 1100, 600])
        phases = [dict(phase='sample', raw_operations=path.name, peak_frame_terrain_usec=2050)]
        a = report.operation_breakdown(self.root, phases)['sample']
        self.assertEqual(a['terrain_over_native_frames'], [3])
        self.assertEqual(a['single_upload_by_bytes'], {200: dict(calls=2, over=1, peak_usec=950)})
        self.assertEqual(a['operations']['upload'], dict(calls=5, active_rows=3, rows_over=2,
                         min_over=2, max_over=3, peak_usec=950, first_over_native_frame=1))
        self.assertEqual(a['operations']['data_apply']['min_over'], 1)
        self.assertEqual(a['operations']['deletion']['max_over'], 0)
