import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location("dev", Path(__file__).resolve().parents[1] / "scripts/dev.py")
dev = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dev)


def device(address, vid="0x303A", pid="0x1001"):
    return {"port": {"address": address, "protocol": "serial", "properties": {"vid": vid, "pid": pid}}}


class PortSelectionTests(unittest.TestCase):
    def test_ignores_unrelated_serial_ports(self):
        ports = [device("/dev/other", "0x1234"), device("/dev/xiao")]
        self.assertEqual(dev.select_port(ports), "/dev/xiao")

    def test_no_candidate_does_not_guess(self):
        with self.assertRaises(RuntimeError):
            dev.select_port([device("/dev/other", "0x1234")])

    def test_multiple_candidates_require_explicit_choice(self):
        ports = [device("/dev/xiao1"), device("/dev/xiao2")]
        with self.assertRaises(RuntimeError):
            dev.select_port(ports)
        self.assertEqual(dev.select_port(ports, "/dev/xiao2"), "/dev/xiao2")

    def test_explicit_missing_port_is_rejected(self):
        with self.assertRaises(RuntimeError):
            dev.select_port([device("/dev/xiao")], "/dev/disconnected")


if __name__ == "__main__":
    unittest.main()
