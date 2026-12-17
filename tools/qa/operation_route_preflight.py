"""Reproduce the prospective decision for one frozen player. Never runs an engine."""
import argparse
import json
from pathlib import Path

import operation_route_review as review
from operation_route import digest, read, require, sha

ROOT = review.ROOT
PROOF = review.EVIDENCE
PROOF_SHA = '29cee2be4660d680552e8af3b1f4d5aebb0710349360cf512e48801ddf6d325c'
REVIEW_SHA = 'c3471f94baad946724a4628d61f24a5115d8dd8d99a02476706babefa00f8555'
REQUEST = ROOT/'build/operation-route-once.json'
DECLARATION = ROOT/'docs/evidence/m1-operation-route-declaration-2026-12-17.json'
DECLARATION_SHA = '0491bd6a3deb5768b67c6325adf814c8f5ad87f8e6e7970c588520363b617fa7'
ARTIFACT = 16815123729
RUN = 49381077138
TIMEOUT = 600


def binding(proof, build):
    candidate = proof['candidate']
    ci = proof['ci']
    return dict(schema='cairn-operation-declaration-1', authorized=True, processes=1,
                automatic_retry=False, stop_on_first_failure=True, timeout_seconds=TIMEOUT,
                build_run=RUN, player_artifact=ARTIFACT, proof_sha256=PROOF_SHA,
                source_commit=ci['source_commit'], source_tree=ci['source_tree'],
                game_commit=build['game_commit'], native_source_key=build['native_source_key'],
                workload_sha256=build['operation_route']['inventory_sha256'],
                reader_sha256=build['operation_route']['reader_sha256'],
                exe_sha256=candidate['exe_sha256'], pck_sha256=candidate['pck_sha256'],
                portable_sha256=candidate['portable_sha256'], portable_bytes=candidate['portable_bytes'],
                workload=proof['sources']['workload'], release_only=True, headless=True,
                target_performance='not_run', shipping_cost_qualified=False, qualified=False)


def same(a, b):
    # Distinguish JSON booleans, numbers and strings, including nested flags.
    return json.dumps(a, sort_keys=True, allow_nan=False) == json.dumps(b, sort_keys=True, allow_nan=False)


def prepared(windows):
    result = {}
    for label in review.LABELS:
        previous = windows['full_height']['m1-full-height-'+label]
        baseline, current = previous['baseline'], previous['prepared']
        movement = current['observation']
        require(previous['passed'] is True and current['bounded_acceptance'] is True and
                current['qualified'] is False and current['preparation_enabled'] is True and
                current['coverage_alarms'] == 0 and baseline['coverage_alarms'] > 0 and
                current['edits']['submitted'] == 288 and current['edit_p95_upper_usec'] <= 100000 and
                current['edit_max_usec'] <= 200000 and not current['resource_limit_failures'] and
                not current['failed_operation_phases'] and movement['rows'] == 4322 and
                movement['data_evicted_and_reloaded'] is True and movement['mesh_evicted_and_reloaded'] is True
                and movement['command_hash'] == 1241625024, 'Prepared workload or retained baseline changed')
        result[label] = dict(command_hash=movement['command_hash'], baseline_alarms=baseline['coverage_alarms'],
                             prepared_alarms=current['coverage_alarms'], submitted=current['edits']['submitted'],
                             p95_upper_usec=current['edit_p95_upper_usec'], max_usec=current['edit_max_usec'])
    return result


def check_sources(proof, build):
    # The launch request is a CI input. Its original disabled hash stays in the
    # exported build. Validate the live request separately from runtime sources.
    frozen = proof['sources']
    metadata = build['operation_route']
    require(sha(Path(review.__file__)) == REVIEW_SHA and review.audit.input_hash() == build['native_source_key']
            and review.witness.source_metadata() == build['operation_witness'] and
            metadata['inventory_sha256'] == sha(ROOT/'game/diagnostics/operation_route.json') and
            metadata['reader_sha256'] == sha(ROOT/'tools/qa/operation_route.py') and
            all(sha(ROOT/'game/scripts'/name) == value for name, value in metadata['sources_sha256'].items())
            and all(sha(ROOT/'tools/qa'/name) == value for name, value in frozen['reader_files'].items())
            and all(sha(ROOT/'docs/evidence'/name) == value for name, value in frozen['historical_proofs'].items()),
            'Candidate source, native inputs or saved readers changed')
    require(all(same(read(ROOT/'build'/name), frozen['requests'][name]) and
                frozen['requests'][name]['enabled'] is False for name in review.REQUESTS[1:]),
            'Historical request changed')


def check_player(player, proof, build):
    require(read(player.parent/'BUILD_INFO.json') == build and
            (player.parent/'SHA256SUMS.txt').read_text(encoding='utf-8-sig').splitlines() ==
            [proof['candidate']['portable_sha256']+'  '+player.name], 'Player sidecars')
    entries = review.archive.portable(player, proof['candidate'], build)
    require(digest(entries['diagnostics/operation_route.json']) == build['operation_route']['inventory_sha256']
            and same(json.loads(entries['diagnostics/operation_route.json']), proof['sources']['workload']),
            'Packed workload changed')


def verify(player, *, active=False):
    require(sha(PROOF) == PROOF_SHA, 'Controller proof changed')
    proof = read(PROOF)
    build = review.saved(proof)
    require(proof['ci']['run']['id'] == RUN and proof['ci']['artifacts']['player']['id'] == ARTIFACT,
            'Unexpected candidate')
    check_sources(proof, build)
    check_player(player, proof, build)
    declaration = binding(proof, build)
    require(sha(DECLARATION) == DECLARATION_SHA and same(review.route.parse(DECLARATION.read_bytes()), declaration),
            'Declaration changed')
    if not active:
        require(review.sources(build) == proof['sources'], 'Review requires original disabled request')
    else:
        require(same(review.route.parse(REQUEST.read_bytes()),
                     dict(enabled=True, declaration_sha256=sha(DECLARATION))), 'Launch request differs')
    windows = json.loads(review.unbundle(proof['raw'])['windows.json'])
    return dict(declaration_sha256=sha(DECLARATION), candidate=declaration, controls=proof['controls'],
                prepared=prepared(windows), review_engine_processes=0, qualified=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('player', type=Path)
    args = parser.parse_args()
    print(json.dumps(verify(args.player), sort_keys=True))


if __name__ == '__main__':
    main()
