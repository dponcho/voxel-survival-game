"""No game executes. Check the one-process gate and both saved outcomes."""
import base64
import hashlib
import io
import json
from pathlib import Path, PureWindowsPath
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch
import urllib.error

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'tools/qa'))
import operation_route_ci as launch
import test_operation_route_replay as fixture


def response(value):
    stream = io.BytesIO(json.dumps(value).encode())
    stream.status = 200
    return stream


class LaunchTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.ctx = dict(repository=launch.prior.REPOSITORY, pr=2, source_commit='a'*40,
                        workflow_commit='b'*40, run_id='11111', run_attempt=1)
        self.before = dict(context=self.ctx, review=dict(candidate=dict(portable_sha256='c'*64)))
        launch.write(self.root/'preflight.json', self.before)
        self.env = dict(CAIRN_RESERVATION_READ_TOKEN='test-only')
        self.folder = PureWindowsPath('D:/project/reports/operation-observation')
        self.exe = PureWindowsPath('D:/project/build/operation-player/Cairn.exe')

    def claim(self, before):
        data = json.dumps(launch.assignment(before)).encode()
        return dict(encoding='base64', content=base64.b64encode(data).decode(), size=len(data),
                    sha=hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest())

    def test_only_exact_declaration_and_exclusive_request(self):
        for i, (obj, expected) in enumerate(((dict(enabled=False, declaration_sha256=None), False),
                (launch.ACTIVE, True), (dict(launch.ACTIVE, enabled=1), None),
                (dict(launch.ACTIVE, declaration_sha256='a'*64), None), (dict(launch.ACTIVE, retry=True), None))):
            request = self.root/str(i)
            launch.write(request, obj)
            if expected is None:
                with self.assertRaises(RuntimeError):
                    launch.plan(request)
            else:
                self.assertIs(launch.plan(request), expected)
        with patch.object(launch.prior, 'plan', return_value=True), self.assertRaises(RuntimeError):
            launch.plan(self.root/'1')

    def test_missing_assignment_then_read_only_permanent_claim(self):
        api = Mock()
        api.open.side_effect = [urllib.error.HTTPError('url', 404, 'not assigned', {}, None),
            response(dict(ref=launch.REF, object=dict(type='commit', sha='d'*40))), response(self.claim(self.before))]
        with patch.object(launch.prior, 'context', return_value=self.ctx):
            launch.reserve(self.root, self.env, api, pause=lambda _: None)
            with self.assertRaises(FileExistsError):
                launch.reserve(self.root, self.env, api)
        self.assertEqual(api.open.call_count, 3)
        self.assertTrue(all(c.args[0].get_method() == 'GET' for c in api.open.call_args_list))
        receipt = launch.read(self.root/'reservation.json')
        self.assertNotIn('test-only', json.dumps(receipt))
        for field, value in [('run_id', '22222'), ('run_attempt', 2), ('workflow_commit', 'e'*40)]:
            with self.assertRaisesRegex(RuntimeError, 'Wrong run'):
                launch.check_claim(receipt, dict(self.before, context=dict(self.ctx, **{field: value})))
        with self.assertRaises(RuntimeError):
            launch.check_claim(dict(receipt, git_blob_sha='0'*40), self.before)

    def test_uncertain_assignment_never_starts_or_retries(self):
        api = Mock()
        api.open.side_effect = urllib.error.URLError('unknown')
        with patch.object(launch.prior, 'context', return_value=self.ctx):
            with self.assertRaises(urllib.error.URLError):
                launch.reserve(self.root, self.env, api)
            with self.assertRaises(FileExistsError):
                launch.reserve(self.root, self.env, api)
        self.assertEqual(api.open.call_count, 1)
        self.assertFalse((self.root/'reservation.json').exists())
        self.assertFalse((self.root/'launch.json').exists())

    def test_timeout_kills_once_and_refuses_replacement(self):
        proc = Mock(pid=12)
        proc.wait.side_effect = [subprocess.TimeoutExpired('test', 600), -9]
        spawn = Mock(return_value=proc)
        actual = launch.execute_once(self.root, self.exe, self.ctx, {}, spawn)
        proc.kill.assert_called_once()
        self.assertTrue(actual['timed_out'])
        with self.assertRaises(FileExistsError):
            launch.execute_once(self.root, self.exe, self.ctx, {}, spawn)
        self.assertEqual(spawn.call_count, 1)
        self.assertEqual(actual['engine_processes'], 1)

    def test_spawn_error_consumes_attempt_and_preserves_unknown_exit(self):
        spawn = Mock(side_effect=OSError('spawn'))
        actual = launch.execute_once(self.root, self.exe, self.ctx, {}, spawn)
        self.assertEqual(actual['engine_processes'], 0)
        self.assertIsNone(actual['returncode'])
        with self.assertRaises(FileExistsError):
            launch.execute_once(self.root, self.exe, self.ctx, {}, spawn)
        self.assertEqual(spawn.call_count, 1)

    def test_exact_windows_command_and_exit_must_agree_with_failed_prefix(self):
        record = dict(command=launch.command(self.exe, self.folder), context=self.ctx,
                      automatic_retry=False, timeout_seconds=600)
        process = dict(spawn_attempts=1, engine_processes=1, pid=4, error=None, timed_out=False,
                       elapsed_seconds=12.5, returncode=1)
        verdict = dict(failure='operation')
        launch.check_execution(record, process, self.ctx, verdict)
        for change in (dict(timeout_seconds=1200), dict(automatic_retry=True),
                       dict(command=record['command']+['--operation-route-check'])):
            with self.assertRaises(RuntimeError):
                launch.check_execution(dict(record, **change), process, self.ctx, verdict)
        for change in (dict(returncode=0), dict(pid=True), dict(timed_out=True), dict(spawn_attempts=2)):
            with self.assertRaises(RuntimeError):
                launch.check_execution(record, dict(process, **change), self.ctx, verdict)

    def test_both_synthetic_outcomes_reject_every_resigned_mutation(self):
        def assign(result):
            work = result['work']
            work.update(declaration_sha256=launch.DECLARATION_SHA)
            work.setdefault('peaks', {})
            work.setdefault('edit_trace', {})
        for partial in (False, True):
            files = fixture.resign(fixture.fixture(partial), assign)
            audit = launch.read_observation(files, fixture.BUILD, fixture.PCK)
            self.assertEqual(len(audit['rejected']), 8)
            self.assertIs(audit['verdict']['observation_valid'], not partial)
            self.assertIs(audit['verdict']['qualified'], False)
            self.assertEqual(set(audit['files']), set(files))

    def test_workflow_only_observes_once_and_separates_replay(self):
        workflow = (launch.ROOT/'.github/workflows/operation-route.yml').read_text()
        self.assertEqual(workflow.count('operation_route_ci.py run'), 1)
        self.assertNotIn('write-all', workflow)
        self.assertNotIn('contents: write', workflow)
        self.assertNotIn('pipeline.py', workflow)
        self.assertNotIn('strategy:', workflow)
        self.assertNotIn('operation_route_ci.py run', workflow.split('  replay:')[1])
        self.assertEqual(workflow.count("artifact-ids: '16815123729'"), 2)
        self.assertIn("needs.plan.outputs.operation != 'true'", (launch.ROOT/'.github/workflows/ci.yml').read_text())


if __name__ == '__main__':
    unittest.main()
