# CS Foundations Lab — product guide and edition specification

**Public engineering preview; no paid edition is available.** Product focus: Reproducible C11 algorithm practice for learning and interviews. Community and the merged preview are implemented; other tier descriptions are proposed requirements.

## Setup and first workflow

C11 compiler, Make, Python 3 and Linux/POSIX. Run `make test`, `make sanitize CC=clang`, and `make bench`.

The seeded exercise in `tests/test_seeded_sort.c` uses seed 42 and arrays of lengths 1–256. It compares merge sort with libc qsort and validates binary-search results. The test is included in `make test`. Keep compiler/OS and flags with benchmark evidence.

## Verification and troubleshooting

- Run the README verification commands on the checked-out revision.
- [Post-merge CI evidence](https://github.com/srikarreddy-dev/cs-foundations-lab/actions/runs/48640419751) is historical, not a warranty.
- Reproduce with synthetic inputs. Record commit, environment, configuration and sanitized errors in bug reports. Do not upload secrets or confidential data.
- If a report is incomplete or fails, investigate rather than assuming a safe or correct result.

## Edition specification

| Edition | Scope | Release requirement |
|---|---|---|
| Community | Existing documented core | Available; version and limitations in README |
| Pro | Seeded sort/search exercises and configurable JSON correctness report; extended exercise catalogue and performance reports | Preview available; remaining features require documented API, positive and negative tests, clean-install verification and versioned outputs |
| Team | Shared curricula, reviewed fixtures and progress summaries | Planned; demonstrate scope isolation, authorized collaboration, configuration history and conflict handling |
| Enterprise | Isolated execution environment, controlled assessment data, accessibility and verified retention | Planned; threat model, least privilege, recovery/retention tests, independent review and support terms |
| Commercial/OEM | Support, integration and separately negotiated add-ons | Not offered; ownership, dependency and written agreement review required |

## Security and operational boundaries

Local educational code only; not a grader for untrusted submissions or a production shell/allocator. No service-level agreement, hosted service or compliance certification is promised. Use only supported, trusted inputs.

## Licensing and distribution

Existing MIT grants remain unchanged. Publicly released preview code is not proprietary or paywalled. Future paid offerings may provide support, managed services or separately developed add-ons only after rights and dependency review. This guide sets no commercial terms, pricing, or entitlement service.

## Release checklist

- [ ] Complete remaining Pro functionality with end-to-end tests.
- [ ] Complete Team and Enterprise isolation, governance and audit controls.
- [ ] Confirm ownership and notices; obtain approval of commercial terms.
- [ ] Publish versioned artifacts, user/administrator guides and upgrade/rollback notes.
- [ ] Independently review and document support/security contact arrangements.

## Configurable exercise report preview

After `make test`, run `./build/test_seeded_sort 17 16`. It checks all lengths from 1 through 16 with seed 17 and emits a JSON correctness record on success. Supported seeds are unsigned 32-bit values; maximum length is 1–256. Invalid arguments exit 2; a failed assertion is a test failure. Run the same seed and compiler flags to reproduce a problem. This executable tests the bundled trusted algorithms, not arbitrary user-submitted code.

## Shared exercise profiles (local collaboration preview)

After `make test`, run `python3 tools/exercise_profile.py examples/exercise-profile.json`. The bounded JSON profile carries schema version, ID, revision, seed and maximum exercise length. Optional `--expected-sha256 DIGEST` pins the reviewed file bytes. Output retains the profile and fingerprint. Only the bundled trusted test executable is invoked, with fixed numeric arguments and a timeout; arbitrary executable names and shell commands are not accepted. This is not a sandbox or a hosted assessment system.

## Audit evidence preview

Run `python3 tools/exercise_profile.py examples/exercise-profile.json --receipt` after `make test`. Receipt includes the profile hash, result and bundled executable SHA-256 checked before and after execution. This does not defend against a malicious host or transient binary replacement. Verify with `verify_receipt(report, expected_sha256)` against a separate trusted anchor. No sandbox, remote assessment or signed attestation.

## Release source inventory

Run `python3 tools/release_inventory.py > /tmp/source-inventory.json` from a clean repository root and `python3 tools/release_inventory.py --verify /tmp/source-inventory.json` against the same revision. CI tests the inventory tool and archives a bounded, deterministic manifest of tracked regular files, Git blob IDs and SHA-256 hashes of checkout bytes. Dirty tracked files and unsupported file types fail closed; untracked files are intentionally excluded. This requires a trusted checkout with no concurrent writer, and line-ending conversion can change hashes. It is a source inventory, not a dependency SBOM, signed provenance, reproducible binary build or security certification. Retain the manifest independently.
