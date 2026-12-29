"""Compile the 0.9.0 C++ checks with an installed host compiler. No engine required."""
import argparse
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile


PROJECT = Path(__file__).resolve().parents[1]
PRIVATE = PROJECT / "Source/HouseRunner/Private"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--profiles-only", action="store_true", help="No LFS data needed")
    mode.add_argument("--compile-only", action="store_true", help="Link all sources without loading LFS data")
    parser.add_argument("--day", action="store_true",
                        help="Also replay the ranked day and pack starts, and print the totals to compare")
    args = parser.parse_args()
    if args.day and (args.profiles_only or args.compile_only):
        parser.error("--day needs the full simulation")
    sources = [PROJECT / "Tests/PortableChecks.cpp"]
    defines = ["HR_PORTABLE_CHECKS=1", "HOUSERUNNER_API=", "WITH_EDITOR=0"]
    data = PROJECT / "Content/RunnerData"
    if args.profiles_only:
        defines.append("HR_PROFILE_ONLY=1")
        sources.extend(PRIVATE / "Game" / name for name in
                       ("settings.cpp", "RunnerProfileChecks.cpp", "RunnerFiles.cpp"))
    else:
        for name, size in (("room.d3", 164130920), ("fracture.bin", 1069254460)):
            path = data / "assets" / name
            if not args.compile_only and (not path.is_file() or path.stat().st_size != size):
                parser.error(f"Missing or incomplete {path}. Use --profiles-only without LFS.")
        sources.extend(sorted((PRIVATE / "Game").glob("*.cpp")))
        sources.extend(PRIVATE / name for name in
                       ("RunnerBed.cpp", "RunnerSession.cpp", "RunnerContacts.cpp"))

    with tempfile.TemporaryDirectory(prefix="HouseRunner checks ") as folder:
        # Run outside the source and data trees to catch cwd dependencies.
        msvc = os.name == "nt"
        binary = Path(folder) / ("checks.exe" if msvc else "checks")
        if msvc:
            command = ["cl", "/nologo", "/std:c++20", "/EHsc", "/fp:precise", "/utf-8",
                       "/O2", "/MP4", "/D_CRT_SECURE_NO_WARNINGS", f"/Fe:{binary}"]
        else:
            compiler = os.environ.get("CXX", "c++")
            command = [compiler, "-std=c++20", "-O2", "-pthread",
                       "-ffp-contract=off", "-o", str(binary)]
            # UnrealBuildTool's Clang targets reject shadowed names that MSVC
            # accepts. GCC's -Wshadow is a different, broader warning.
            banner = subprocess.run([compiler, "--version"], capture_output=True, text=True, check=True).stdout
            if "clang" in banner:
                command += ["-Wshadow", "-Werror=shadow"]
        command += ["-D" + define for define in defines] + ["-I" + str(PRIVATE)]
        command += list(map(str, sources))
        print(platform.system(), platform.machine(), command[0], len(sources), "sources", flush=True)
        subprocess.run(command, cwd=folder, check=True)
        if args.compile_only:
            print("PASS standalone compile and link only")
            return
        run = [binary] if args.profiles_only else [binary, data]
        if args.day:
            run.append("--day")
        subprocess.run(run, cwd=folder, check=True)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        sys.exit(f"{error.cmd[0]} exited with {error.returncode}")
    except OSError as error:
        sys.exit(f"Unable to run standalone checks: {error}")
