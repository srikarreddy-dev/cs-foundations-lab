"""Run the bundled, trusted seeded exercise using a reviewed JSON profile."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate profile key")
        result[key] = value
    return result


def load_profile(path, expected_sha256=None):
    with Path(path).open("rb") as stream:
        raw = stream.read(16385)
    if len(raw) > 16384:
        raise ValueError("profile too large")
    digest = hashlib.sha256(raw).hexdigest()
    if expected_sha256 is not None and digest != expected_sha256:
        raise ValueError("profile fingerprint mismatch")
    data = json.loads(raw, object_pairs_hook=unique)
    if not isinstance(data, dict) or set(data) != {
        "schema_version", "profile_id", "revision", "seed", "max_length"
    }:
        raise ValueError("invalid profile fields")
    for field, low, high in (("schema_version", 1, 1), ("revision", 1, 2147483647),
                             ("seed", 0, 4294967295), ("max_length", 1, 256)):
        if type(data[field]) is not int or not low <= data[field] <= high:
            raise ValueError("invalid " + field)
    if not isinstance(data["profile_id"], str) or not re.fullmatch(
            r"[A-Za-z0-9_-]{1,64}", data["profile_id"]):
        raise ValueError("invalid profile ID")
    return data, digest


def run_profile(path, expected_sha256=None, *, receipt=False):
    data, digest = load_profile(path, expected_sha256)
    binary = ROOT / "build" / "test_seeded_sort"
    before = binary_digest(binary) if receipt else None
    run = subprocess.run([str(binary),
                          str(data["seed"]), str(data["max_length"])],
                         capture_output=True, text=True, timeout=30, check=True)
    result = json.loads(run.stdout)
    if result != {"schema_version": 1, "seed": data["seed"],
                   "exercises": data["max_length"], "passed": True}:
        raise ValueError("unexpected exercise result")
    report = {"schema_version": 1, "profile": data, "profile_sha256": digest,
              "exercise": result}
    if receipt:
        if before != binary_digest(binary):
            raise ValueError("exercise binary changed")
        report["binary_sha256"] = before
        report["receipt_sha256"] = fingerprint(report)
    return report


def fingerprint(value):
    raw = json.dumps(value, sort_keys=True, separators=(",", ":"), allow_nan=False)
    return hashlib.sha256(raw.encode()).hexdigest()


def binary_digest(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while chunk := stream.read(65536):
            digest.update(chunk)
    return digest.hexdigest()


def verify_receipt(report, expected_sha256):
    try:
        body = {key: value for key, value in report.items() if key != "receipt_sha256"}
        return report["receipt_sha256"] == expected_sha256 == fingerprint(body)
    except (AttributeError, KeyError, TypeError, ValueError, RecursionError):
        return False


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("profile")
    parser.add_argument("--expected-sha256")
    parser.add_argument("--receipt", action="store_true")
    args = parser.parse_args()
    try:
        print(json.dumps(run_profile(args.profile, args.expected_sha256, receipt=args.receipt), sort_keys=True))
    except (OSError, ValueError, RecursionError, subprocess.SubprocessError) as error:
        print("exercise review failed: " + type(error).__name__, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
