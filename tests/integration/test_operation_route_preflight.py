"""Prospective decisions stay bound to their original candidate and failed baselines."""
import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import operation_route_preflight as preflight


class PreflightTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = preflight.read(preflight.PROOF)
        cls.audit = json.loads(preflight.review.unbundle(cls.proof['raw'])['windows.json'])
        cls.build = cls.audit['build']

    def test_original_declaration_reconstructed_from_evidence(self):
        self.assertEqual(preflight.sha(preflight.PROOF), preflight.PROOF_SHA)
        self.assertEqual(preflight.sha(preflight.DECLARATION), preflight.DECLARATION_SHA)
        self.assertTrue(preflight.same(preflight.binding(self.proof, self.build), preflight.read(preflight.DECLARATION)))

    def test_forbidden_changes_to_workload_and_retry_policy(self):
        expected = preflight.binding(self.proof, self.build)
        for change in (dict(processes=True), dict(timeout_seconds=601), dict(automatic_retry=0),
                       dict(headless=False), dict(stop_on_first_failure=False), dict(pck_sha256='a'*64),
                       dict(workload=dict(expected['workload'], evidence_bytes=262145))):
            self.assertFalse(preflight.same(expected, dict(expected, **change)))

    def test_prepared_comparison_must_keep_failure_and_work(self):
        self.assertEqual(set(preflight.prepared(self.audit)), {'editor', 'release'})
        for path, change in [('baseline', dict(coverage_alarms=0)), ('prepared', dict(edit_p95_upper_usec=100001)),
                             ('prepared', dict(edits=dict(submitted=287))), ('prepared', dict(qualified=True)),
                             ('prepared', dict(resource_limit_failures=['mesh']))]:
            bad = copy.deepcopy(self.audit)
            bad['full_height']['m1-full-height-release'][path].update(change)
            with self.subTest(path=path, change=change), self.assertRaisesRegex(RuntimeError, 'workload'):
                preflight.prepared(bad)

    def test_correct_sidecars_cannot_pass_a_different_player(self):
        with tempfile.TemporaryDirectory() as td:
            folder = Path(td)
            player = folder/'Cairn-windows-x86_64.zip'
            player.write_bytes(b'x')
            (folder/'BUILD_INFO.json').write_text(json.dumps(self.build), encoding='utf-8')
            (folder/'SHA256SUMS.txt').write_text(self.audit['portable_sha256']+'  '+player.name+'\n')
            with self.assertRaisesRegex(RuntimeError, 'portable candidate'):
                preflight.check_player(player, self.proof, self.build)


if __name__ == '__main__':
    unittest.main()
