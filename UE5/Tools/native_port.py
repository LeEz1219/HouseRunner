"""Build and check HouseRunner 0.9.0 Development on a native Linux or Mac host."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

PROJECT = Path(__file__).resolve().parents[1]
MAP = "/Game/HouseRunner/Apartment"
HOSTS = {"Linux": ("Linux", "x86_64"), "Mac": ("Darwin", "arm64")}
# SHA-256 of sorted "sha256  relative/path\n" entries at ca2c774. Include
# spelling, notices and every file's bytes, independently of Git and Git LFS.
CONTENT = {
    "HouseRunner": (5287, "7cbdf67d83447691048d8357b3d6a60a30ba9e836e37ed3e007c0c729c923354"),
    "RunnerData": (208, "f84cfd849419e9b41923592a62381db658f0a345ed50cd538459d4d6e19bd8d8"),
}


def tree_digest(root):
    names = sorted(p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file())
    manifest = hashlib.sha256()
    for name in names:
        digest = hashlib.sha256()
        with (root / name).open("rb") as stream:
            first = stream.read(128)
            if first.startswith(b"version https://git-lfs.github.com/spec/"):
                raise ValueError(f"Git LFS pointer in {root / name}")
            digest.update(first)
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        manifest.update(f"{digest.hexdigest()}  {name}\n".encode())
    return len(names), manifest.hexdigest()


def check_content(root):
    count, digest = tree_digest(root)
    if (count, digest) != CONTENT[root.name]:
        raise ValueError(f"Expected the 0.9.0 {root.name} tree, got {count} files, SHA-256 {digest} in {root}")
    print(f"{root.name}: {count} files match 0.9.0")


def preflight():
    game = (PROJECT / "Config/DefaultGame.ini").read_text(encoding="utf-8")
    version = (PROJECT / "Source/HouseRunner/Private/Game/game.hpp").read_text(encoding="utf-8")
    for line in ("ProjectVersion=0.9.0", f'+MapsToCook=(FilePath="{MAP}")',
                 '+DirectoriesToAlwaysStageAsNonUFS=(Path="RunnerData")'):
        if line not in game.splitlines():
            raise ValueError(f"Missing 0.9.0 setting {line}")
    if '#define HR_VERSION "0.9.0"' not in version.splitlines():
        raise ValueError("In-game version differs from 0.9.0")
    for name in CONTENT:
        check_content(PROJECT / "Content" / name)


def require_host(target):
    if (platform.system(), platform.machine()) != HOSTS[target]:
        raise ValueError(f"Use a native {target} {HOSTS[target][1]} host. Use plan to inspect commands.")


def commands(target, engine, stage):
    batch = engine / "Build/BatchFiles"
    project = PROJECT / "HouseRunner.uproject"
    for module in ("HouseRunnerEditor", "HouseRunner"):
        yield ["bash", str(batch / target / "Build.sh"), module, target, "Development",
               f"-Project={project}", "-WaitMutex", "-NoHotReloadFromIDE"]
    yield ["bash", str(batch / "RunUAT.sh"), "BuildCookRun", f"-project={project}",
           "-noP4", f"-platform={target}", "-clientconfig=Development", "-nocompileuat",
           "-skipbuildeditor", "-nocompileeditor", "-skipbuild", "-unattended", "-utf8output",
           "-cook", "-stage", "-pak", "-iostore", "-nodebuginfo", f"-map={MAP}",
           f"-stagingdirectory={stage}"]


def build(target, engine, stage):
    require_host(target)
    if os.path.lexists(stage):
        raise ValueError(f"Choose a new stage directory, already exists: {stage}")
    version = json.loads((engine / "Build/Build.version").read_text(encoding="utf-8-sig"))
    if [version[k] for k in ("MajorVersion", "MinorVersion", "PatchVersion")] != [5, 9, 0]:
        raise ValueError("HouseRunner 0.9.0 requires UE 5.9.0")
    steps = list(commands(target, engine, stage))
    for command in steps:
        if not Path(command[1]).is_file():
            raise ValueError(f"Missing engine script {command[1]}")
    preflight()
    stage.mkdir(parents=True, exist_ok=False)
    for command in steps:
        print(shlex.join(command), flush=True)
        subprocess.run(command, cwd=PROJECT, check=True)
    verify(target, stage)


def layout(target, package):
    if target == "Mac":
        contents = package / "HouseRunner.app/Contents"
        return contents / "MacOS/HouseRunner", contents / "UE"
    return package / "HouseRunner/Binaries/Linux/HouseRunner", package


def verify(target, stage):
    require_host(target)
    package = stage / target
    binary, root = layout(target, package)
    if not binary.is_file() or not os.access(binary, os.X_OK):
        raise ValueError(f"Missing or non-executable client {binary}")
    if target == "Mac":
        subprocess.run(["lipo", str(binary), "-verify_arch", "arm64"], check=True)
        subprocess.run(["codesign", "--verify", "--deep", "--strict",
                        str(package / "HouseRunner.app")], check=True)
    else:
        launcher = package / "HouseRunner.sh"
        if not launcher.is_file() or not os.access(launcher, os.X_OK):
            raise ValueError(f"Missing or non-executable launcher {launcher}")
        with binary.open("rb") as stream:
            header = stream.read(20)
        if header[:6] != b"\x7fELF\x02\x01" or header[18:20] != b"\x3e\x00":
            raise ValueError("Expected an x86-64 Linux executable")
    if not (root / "Engine").is_dir():
        raise ValueError(f"Missing Engine directory under {root}")
    content = root / "HouseRunner/Content"
    paks = content / "Paks"
    if not any(all(p.with_suffix(ext).is_file() and p.with_suffix(ext).stat().st_size
                   for ext in (".pak", ".utoc", ".ucas")) for p in paks.glob("HouseRunner*.pak")):
        raise ValueError(f"Incomplete game containers in {paks}")
    check_content(content / "RunnerData")
    print(f"Verified staged layout and data for {target}. Client has not run yet.")


def check_log(text, rendered):
    required = ["Updated 726 indexed contact surfaces", "LogExit: Exiting."]
    if rendered:
        required += ["Dog bed query surfaces: 20 of 20", "HouseRunner fracture bank: 4838 indexed surfaces",
                     "routes 72,", "supported drops 20,", "failures 0,", "PASS RunnerBedTest"]
        if not re.search(r"native moves [1-9]\d*\b", text):
            raise ValueError("No native movement recorded")
    else:
        required += ["PASS RunnerChecks:"]
    if re.search(r": (?:Error|Fatal):|Fatal error:|Runner failed|Ensure condition failed|"
                 r"Using source contacts for invalid fracture record", text, re.I):
        raise ValueError("Client logged an error, assertion or invalid contact record")
    for marker in required:
        if marker not in text:
            raise ValueError(f"Client log missing {marker!r}")


def smoke(target, stage, rendered):
    verify(target, stage)
    logs = Path(tempfile.mkdtemp(prefix="HouseRunner-logs-", dir=stage.parent))
    print(f"Client logs: {logs}", flush=True)
    with tempfile.TemporaryDirectory(prefix="HouseRunner-", dir=stage.parent) as scratch:
        package = Path(scratch) / target
        if target == "Mac":
            package.mkdir()
            subprocess.run(["ditto", str(stage / target / "HouseRunner.app"),
                            str(package / "HouseRunner.app")], check=True)
            client, _ = layout(target, package)
        else:
            shutil.copytree(stage / target, package, symlinks=True)
            client = package / "HouseRunner.sh"
        for graphics in ([False, True] if rendered else [False]):
            name = "bed" if graphics else "checks"
            log = logs / (name + ".log")
            flags = (["-RunnerTour", "-RunnerBedTest", "-windowed", "-ResX=1280", "-ResY=800"]
                     if graphics else ["-RunnerChecks", "-nullrhi"])
            subprocess.run([str(client), "-RunnerTestProfile", "-nosound", "-nosplash", "-unattended",
                            f"-UserDir={Path(scratch) / name}", f"-abslog={log}", *flags],
                           cwd=scratch, timeout=600, check=True)
            text = log.read_text(encoding="utf-8-sig", errors="replace")
            check_log(text, graphics)
            for line in text.splitlines():
                if any(marker in line for marker in ("Using Default RHI:", "indexed contact surfaces",
                                                     "RunnerBedTest corner", "PASS Runner", "LogExit: Exiting.")):
                    print(line)
            print(f"PASS {target} packaged {name} ({log})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    actions.add_parser("preflight")
    for name in ("plan", "build", "verify", "smoke"):
        sub = actions.add_parser(name)
        sub.add_argument("target", choices=HOSTS)
        sub.add_argument("--stage", required=True, type=Path)
        if name in ("plan", "build"):
            sub.add_argument("--engine", type=Path, required=True, help="UE 5.9.0 Engine directory")
        if name == "smoke":
            sub.add_argument("--render", action="store_true", help="Also run the live GPU/pawn test")
    args = parser.parse_args()
    if args.action == "preflight":
        preflight()
        return
    stage = args.stage.expanduser().absolute()
    if args.action in ("plan", "build"):
        engine = args.engine.expanduser().resolve()
        if args.action == "plan":
            for command in commands(args.target, engine, stage):
                print(shlex.join(command))
        else:
            build(args.target, engine, stage)
    elif args.action == "verify":
        verify(args.target, stage)
    else:
        smoke(args.target, stage, args.render)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        sys.exit(f"Port check failed: {error}")
