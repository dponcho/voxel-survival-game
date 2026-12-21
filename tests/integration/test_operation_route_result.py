"""Historical evidence is a saved replay, independent of the active CI plan."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import operation_route_result as result


class ObservationTests(unittest.TestCase):
    def setUp(self):
        self.proof = result.read(result.EVIDENCE)

    def test_archived_replay_preserves_actual_measurement_and_scope(self):
        verified = result.check(self.proof)
        self.assertIs(verified['retry'], False)
        self.assertIs(verified['qualified'], False)
        self.assertEqual(verified['process']['engine_processes'], 1)
        data = verified['observation']
        self.assertEqual(data['header']['maxima'], [196, 608, 54, 266])
        self.assertEqual(data['work']['edit_trace']['submitted'], 288)
        self.assertEqual(len(data['rejected']), 8)
        self.assertTrue(data['verdict']['observation_valid'])

    def test_another_run_is_rejected(self):
        self.proof['ci']['artifacts']['windows']['workflow_run']['id'] += 1
        with self.assertRaisesRegex(RuntimeError, 'CI receipt'):
            result.check(self.proof)

    def test_omitted_record_is_rejected(self):
        raw = result.review.unbundle(self.proof['raw'])
        del raw['windows/process.log']
        self.proof['raw'] = result.review.bundle(raw)
        with self.assertRaisesRegex(RuntimeError, 'archive'):
            result.check(self.proof)

    def test_promoting_valid_observation_to_qualification_is_rejected(self):
        self.proof['audit']['qualified'] = True
        with self.assertRaisesRegex(RuntimeError, 'Committed observation'):
            result.check(self.proof)
