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


def run_profile(path, expected_sha256=None):
    data, digest = load_profile(path, expected_sha256)
    run = subprocess.run([str(ROOT / "build" / "test_seeded_sort"),
                          str(data["seed"]), str(data["max_length"])],
                         capture_output=True, text=True, timeout=30, check=True)
    result = json.loads(run.stdout)
    if result != {"schema_version": 1, "seed": data["seed"],
                   "exercises": data["max_length"], "passed": True}:
        raise ValueError("unexpected exercise result")
    return {"schema_version": 1, "profile": data, "profile_sha256": digest,
            "exercise": result}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("profile")
    parser.add_argument("--expected-sha256")
    args = parser.parse_args()
    try:
        print(json.dumps(run_profile(args.profile, args.expected_sha256), sort_keys=True))
    except (OSError, ValueError, RecursionError, subprocess.SubprocessError) as error:
        print("exercise review failed: " + type(error).__name__, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
