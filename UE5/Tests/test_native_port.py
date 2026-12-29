"""Offline tests of command construction, package checks and client log gates."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
import native_port as port


class NativePortTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="HouseRunner tests ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / "stage"
        self.root.mkdir()
        # Fixture verification must never appear as a real package pass in CI.
        output = mock.patch.object(port, "print", create=True)
        output.start()
        self.addCleanup(output.stop)

    def test_native_commands(self):
        for target in port.HOSTS:
            steps = list(port.commands(target, self.root, self.root / "stage here"))
            self.assertEqual([cmd[2:5] for cmd in steps[:2]],
                             [[name, target, "Development"] for name in ("HouseRunnerEditor", "HouseRunner")])
            self.assertEqual(Path(steps[0][1]), self.root / "Build/BatchFiles" / target / "Build.sh")
            self.assertIn(f"-Project={port.PROJECT / 'HouseRunner.uproject'}", steps[0])
            for arg in [f"-platform={target}", "-clientconfig=Development", "-cook", "-stage",
                        "-pak", "-iostore", "-map=/Game/HouseRunner/Apartment",
                        f"-stagingdirectory={self.root / 'stage here'}"]:
                self.assertIn(arg, steps[2])

    def test_wrong_host_and_existing_stage(self):
        with mock.patch.object(port.platform, "system", return_value="Windows"):
            for target in port.HOSTS:
                with self.assertRaisesRegex(ValueError, "native"):
                    port.build(target, self.root, self.root / "unused")
        with mock.patch.object(port, "require_host"):
            marker = self.root / "keep.txt"
            marker.write_bytes(b"existing")
            with self.assertRaisesRegex(ValueError, "already exists"):
                port.build("Mac", self.root, self.root)
            self.assertEqual(marker.read_bytes(), b"existing")

    def test_lfs_and_manifest(self):
        name = self.root / "bank"
        name.write_bytes(b"version https://git-lfs.github.com/spec/v1\n")
        with self.assertRaisesRegex(ValueError, "LFS pointer"):
            port.tree_digest(self.root)
        name.write_bytes(b"bank contents")
        original = port.tree_digest(self.root)
        name.write_bytes(b"bank contentS")
        self.assertNotEqual(port.tree_digest(self.root), original)
        name.write_bytes(b"bank contents")
        name.rename(self.root / "temporary")
        (self.root / "temporary").rename(self.root / "Bank")
        self.assertNotEqual(port.tree_digest(self.root), original)

    def fixture(self, target):
        binary, root = port.layout(target, self.root / target)
        binary.parent.mkdir(parents=True)
        binary.write_bytes(b"\x7fELF\x02\x01" + bytes(12) + b"\x3e\x00")
        binary.chmod(0o755)
        if target == "Linux":
            launcher = self.root / "Linux/HouseRunner.sh"
            launcher.write_bytes(b"#!/bin/sh\n")
            launcher.chmod(0o755)
        (root / "Engine").mkdir(parents=True)
        content = root / "HouseRunner/Content"
        (content / "Paks").mkdir(parents=True)
        for ext in ("pak", "utoc", "ucas"):
            (content / "Paks" / f"HouseRunner-{target}.{ext}").write_bytes(b"container")
        data = content / "RunnerData"
        data.mkdir()
        (data / "NOTICES.md").write_bytes(b"notice")
        return content

    def test_linux_stage_and_missing_container(self):
        content = self.fixture("Linux")
        data = content / "RunnerData"
        with mock.patch.object(port, "require_host"), mock.patch.dict(
                port.CONTENT, RunnerData=port.tree_digest(data)):
            port.verify("Linux", self.root)
            (content / "Paks/HouseRunner-Linux.utoc").unlink()
            with self.assertRaisesRegex(ValueError, "containers"):
                port.verify("Linux", self.root)

    def test_mac_bundle_checks_inner_data_and_signature(self):
        content = self.fixture("Mac")
        data = content / "RunnerData"
        self.assertEqual(content, self.root / "Mac/HouseRunner.app/Contents/UE/HouseRunner/Content")
        with mock.patch.object(port, "require_host"), mock.patch.dict(
                port.CONTENT, RunnerData=port.tree_digest(data)), mock.patch.object(subprocess, "run") as run:
            port.verify("Mac", self.root)
            self.assertEqual([call.args[0][0] for call in run.call_args_list], ["lipo", "codesign"])
            self.assertTrue(all(call.kwargs["check"] for call in run.call_args_list))
            (data / "NOTICES.md").unlink()
            with self.assertRaisesRegex(ValueError, "RunnerData"):
                port.verify("Mac", self.root)

    def test_smoke_log_requires_success_and_shutdown(self):
        head = "Updated 726 indexed contact surfaces\n"
        done = "LogExit: Exiting."
        checks = head + "PASS RunnerChecks: simulation\n" + done
        bed = head + ("Dog bed query surfaces: 20 of 20\nHouseRunner fracture bank: 4838 indexed surfaces\n"
                      "routes 72, supported drops 20, failures 0, native moves 1200\n"
                      "PASS RunnerBedTest\n") + done
        port.check_log(checks, False)
        port.check_log(bed, True)
        for bad, rendered in [(checks, True), (bed, False), (checks.replace(done, ""), False),
                              (bed.replace("failures 0", "failures 1"), True),
                              (bed.replace("moves 1200", "moves 0"), True),
                              (checks + "\nLogTemp: Error: bank", False),
                              (bed + "\nEnsure condition failed", True)]:
            with self.assertRaises(ValueError):
                port.check_log(bad, rendered)

    def test_render_targets(self):
        engine = (port.PROJECT / "Config/DefaultEngine.ini").read_text(encoding="utf-8")
        self.assertIn("DefaultGraphicsRHI=DefaultGraphicsRHI_DX12", engine)
        for target, rhi in (("Mac", "METAL"), ("Linux", "VULKAN")):
            section = f"[/Script/{target}TargetPlatform.{target}TargetSettings]"
            self.assertIn(f"+TargetedRHIs=SF_{rhi}_SM6", engine.split(section)[1].split("\n[")[0])
            override = port.PROJECT / "Config" / target / f"{target}Engine.ini"
            self.assertIn("r.OIT.Method=0", override.read_text(encoding="utf-8"))

    def test_profile_isolation_and_client_failure(self):
        self.fixture("Linux")
        with mock.patch.object(port, "verify"), mock.patch.object(subprocess, "run",
                side_effect=subprocess.CalledProcessError(1, "client")) as run:
            with self.assertRaises(subprocess.CalledProcessError):
                port.smoke("Linux", self.root, False)
            args = run.call_args.args[0]
            self.assertIn("-RunnerTestProfile", args)
            self.assertIn("-nullrhi", args)
            self.assertTrue(any(a.startswith("-UserDir=") for a in args))
            self.assertNotIn("-RunnerDay", args)


if __name__ == "__main__":
    unittest.main()
