import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "windows"))
import setup as s


def sha(data):
    return hashlib.sha256(data).hexdigest()


class LauncherTransaction(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory()
        self.addCleanup(home.cleanup)
        self.root = Path(home.name)
        self.stock, self.shim_bytes = b"original launcher", b"verified Chinese launcher"
        self.live = self.root / s.STOCK_NAME
        self.backup = self.root / s.BACKUP_NAME
        self.shim = self.root / "shim.exe"
        self.live.write_bytes(self.stock)
        self.shim.write_bytes(self.shim_bytes)
        self.h = sha(self.shim_bytes)

        patcher = patch.object(s, "STOCK_SHA", sha(self.stock))
        patcher.start()
        self.addCleanup(patcher.stop)

    def fake_replace(self, live, stage, backup):
        self.assertFalse(backup.exists())
        live.rename(backup)
        stage.rename(live)

    def transact(self, restore=False, closed=lambda: None):
        s.transaction(self.root, self.shim, self.h, restore,
                      replace=self.fake_replace, closed=closed)

    def test_install_rollback(self):
        self.transact()
        self.assertEqual(self.live.read_bytes(), self.shim_bytes)
        self.assertEqual(self.backup.read_bytes(), self.stock)
        self.transact(True)
        self.assertEqual(self.live.read_bytes(), self.stock)
        self.assertFalse(self.backup.exists())
        self.assertFalse(list(self.root.glob(".re2zh-*")))

    def test_backup_or_live_modified_fails_closed(self):
        self.transact()
        self.backup.write_bytes(b"bad backup")
        with self.assertRaisesRegex(ValueError, "checksum"):
            self.transact(True)
        self.assertEqual(self.live.read_bytes(), self.shim_bytes)
        self.assertEqual(self.backup.read_bytes(), b"bad backup")

    def test_app_running_after_stage(self):
        def closed():
            raise ValueError("game running")
        with self.assertRaisesRegex(ValueError, "game running"):
            self.transact(closed=closed)
        self.assertEqual(self.live.read_bytes(), self.stock)
        self.assertFalse(self.backup.exists())
        self.assertFalse(list(self.root.glob(".re2zh-*")))

    def test_lock_is_exclusive(self):
        with s.exclusive(self.root):
            with self.assertRaisesRegex(ValueError, "interrupted"):
                with s.exclusive(self.root):
                    self.fail("second operation acquired lock")
        self.assertFalse(list(self.root.glob(".re2zh-*")))


if __name__ == "__main__":
    unittest.main()
