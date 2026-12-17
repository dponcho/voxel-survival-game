"""Saved evidence must fail closed when jobs, sources or downloads are mixed."""
import base64
import copy
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools/qa'))
import operation_route_review as review
from preparation_owner_review import embedded


class RouteReviewTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Earlier real Windows, Linux and native evidence exercises the common
        # checks without pinning future execution to a new runtime source key.
        cls.prior = review.read(ROOT/'docs/evidence/m1-operation-witness-cloud-2026-11-09.json')
        cls.windows = json.loads(embedded(cls.prior['windows_independent_audit']))
        cls.linux = embedded(cls.prior['linux_complete_audit_log'])
        cls.summary = json.loads(embedded(cls.prior['linux_replay']))

    def test_three_complete_saved_audits_and_different_paths(self):
        review.compare(self.windows, self.linux, self.windows, self.summary, self.summary)
        other = copy.deepcopy(self.windows)
        other['ordinary']['heavy'][1]['reasons'].append('previously omitted failure')
        with self.assertRaisesRegex(RuntimeError, 'audit mismatch'):
            review.compare(self.windows, self.linux, other, self.summary, self.summary)

    def test_no_missing_duplicate_or_partial_linux_report(self):
        for log in (b'', self.linux+b'\n'+self.linux):
            with self.subTest(size=len(log)), self.assertRaisesRegex(RuntimeError, 'audit mismatch'):
                review.compare(self.windows, log, self.windows, self.summary, self.summary)
        with self.assertRaisesRegex(RuntimeError, 'verdict'):
            review.compare(self.windows, self.linux, self.windows, self.summary,
                           dict(self.summary, engine_executed=True))

    def test_mixed_qualification_manifest_restore_and_checkout(self):
        native = self.prior['native']
        review.verify_native(self.prior['ci'], native, self.prior['build'])
        for change in (lambda n: n['qualification']['debug'].update(game_commit='b'*40),
                       lambda n: n['manifest']['files'].update({'editor.exe': '0'*64}),
                       lambda n: n['qualification']['editor'].update(passed=False),
                       lambda n: n['restore'].update(run_id=1),
                       lambda n: n['selection'].update(key='0'*64)):
            copy_native = copy.deepcopy(native)
            change(copy_native)
            with self.subTest(change=change), self.assertRaises(RuntimeError):
                review.verify_native(self.prior['ci'], copy_native, self.prior['build'])

    def test_distinct_member_paths_raw_bytes_and_bounds(self):
        raw = {'editor/one/receipt.json': b'hello', 'release/zero/events.bin': b'\0\xff', 'x': b''}
        item = review.bundle(raw)
        self.assertEqual(review.unbundle(item), raw)
        for name in ('../escape', 'C:/file', 'path\\file', '/absolute', 'dir//empty', 'dir/../sibling'):
            with self.subTest(name=name), self.assertRaisesRegex(RuntimeError, 'member'):
                review.unbundle(review.bundle({name: b'no'}))
        for size in (False, -1, 4, 65536):
            changed = copy.deepcopy(item)
            changed['lengths']['editor/one/receipt.json'] = size
            with self.subTest(size=size), self.assertRaises(RuntimeError):
                review.unbundle(changed)
        with self.assertRaises(RuntimeError):
            review.unbundle(dict(item, sha256='0'*64))
        data = base64.b64decode(item['base64_xz'])
        for size in (True, item['bytes']-1, item['bytes']+1, review.MAX_ARCHIVED_BYTES+1):
            with self.subTest(count=size), self.assertRaises(RuntimeError):
                review.unbundle(dict(item, bytes=size))
        for stream in (data[:-1], data+data):
            with self.assertRaises(RuntimeError):
                review.unbundle(dict(item, base64_xz=base64.b64encode(stream)))
        with self.assertRaisesRegex(RuntimeError, 'Ambiguous'):
            review.unbundle(review.bundle({'a': b'x', 'A': b'y'}))

    def test_cross_run_tree_head_and_more_than_one_process(self):
        # Structural CI fixture only. It supplies no evidence of a new run.
        original = self.prior['ci']
        ci = dict(original, source_tree='c'*40, checkout_tree='c'*40,
                  python_tests=dict(windows=337, static=337),
                  artifacts={k: next(v for v in original['artifacts'] if v['name'].startswith(prefix))
                             for k, prefix in review.PREFIXES.items()})
        review.verify_ci(ci)
        for change in (lambda c: c.update(checkout_tree='d'*40),
                       lambda c: c['artifacts']['player']['workflow_run'].update(head_sha='c'*40),
                       lambda c: c['artifacts']['linux']['workflow_run'].update(id=1),
                       lambda c: c['artifacts']['qualification'].update(id=c['artifacts']['export']['id']),
                       lambda c: c['jobs'][0].update(conclusion='failure'),
                       lambda c: next(j for j in c['jobs'] if j['name'] == 'preparation-demand').update(conclusion='success'),
                       lambda c: c['python_tests'].update(windows=336)):
            changed = copy.deepcopy(ci)
            change(changed)
            with self.subTest(change=change), self.assertRaises(RuntimeError):
                review.verify_ci(changed)


class ArchivedControllerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = review.read(review.EVIDENCE)

    def test_replay_actual_controls_without_current_game_or_engine(self):
        build = review.saved(self.proof)
        self.assertEqual(build['game_commit'], self.proof['ci']['checkout_commit'])
        self.assertEqual(self.proof['controls']['operation_route_controls'], dict(cases=24, faults=306))

    def test_lost_measurements_or_swapped_edit_groups(self):
        for change in (lambda f: f['edits'].pop(),
                       lambda f: f['edits'].extend(f.pop('fifo_comparison_edits')),
                       lambda f: f['edits'][0]['edit_visibility'].update(p95_upper_usec=100000),
                       lambda f: f['summary_sha256'].popitem()):
            p = copy.deepcopy(self.proof)
            change(p['failures'])
            with self.subTest(change=change), self.assertRaisesRegex(RuntimeError, 'summaries|measurement'):
                review.saved(p)

    def test_repeated_actual_process_marker(self):
        p = copy.deepcopy(self.proof)
        files = review.unbundle(p['raw'])
        files['operation-route-release-timeout.log'] *= 2
        p['raw'] = review.bundle(files)
        with self.assertRaisesRegex(RuntimeError, 'controller dispatch'):
            review.saved(p)

    def test_cache_artifact_must_belong_to_verified_source_and_run(self):
        p = self.proof
        for change in (lambda c: c.update(id=1), lambda c: c['workflow_run'].update(id=1),
                       lambda c: c.update(name='other'), lambda c: c['workflow_run'].update(head_repository_id=1)):
            ci = copy.deepcopy(p['ci'])
            change(ci['native_artifact'])
            with self.subTest(change=change), self.assertRaisesRegex(RuntimeError, 'provenance'):
                review.verify_native(ci, p['native'], self.build())

    def build(self):
        return json.loads(review.unbundle(self.proof['raw'])['windows.json'])['build']


if __name__ == '__main__':
    unittest.main()
