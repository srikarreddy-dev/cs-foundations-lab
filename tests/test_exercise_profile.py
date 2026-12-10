import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from exercise_profile import load_profile, run_profile


class ProfileTests(unittest.TestCase):
    def test_reviewed_profile(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "profile.json"
            data = {"schema_version": 1, "profile_id": "lab", "revision": 2,
                    "seed": 17, "max_length": 16}
            raw = json.dumps(data).encode()
            path.write_bytes(raw)
            digest = hashlib.sha256(raw).hexdigest()
            report = run_profile(path, digest)
            self.assertEqual(report["profile_sha256"], digest)
            self.assertEqual(report["exercise"]["exercises"], 16)
            from exercise_profile import verify_receipt
            receipt = run_profile(path, digest, receipt=True)
            anchor = receipt["receipt_sha256"]
            self.assertEqual(len(receipt["binary_sha256"]), 64)
            self.assertTrue(verify_receipt(receipt, anchor))
            receipt["exercise"]["passed"] = False
            self.assertFalse(verify_receipt(receipt, anchor))
            path.write_bytes(raw + b" ")
            with self.assertRaises(ValueError):
                load_profile(path, digest)
            for invalid in ({"seed": True}, {"schema_version": 2}, {"max_length": 0}):
                path.write_text(json.dumps({**data, **invalid}))
                with self.assertRaises(ValueError):
                    load_profile(path)
            path.write_text('{"revision":1,"revision":2}')
            with self.assertRaises(ValueError):
                load_profile(path)


if __name__ == "__main__":
    unittest.main()
