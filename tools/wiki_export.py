"""Mirror repository Markdown into a flat GitHub wiki checkout.

Run `python3 tools/wiki_export.py ../wiki-preview` from the project.
Compare this local preview with the current wiki and retain its edits.
No pages are deleted.
"""

import argparse
import os
from pathlib import Path, PurePosixPath
import posixpath
import re
import subprocess
from urllib.parse import quote, unquote, urlsplit, urlunsplit

ROOT = Path(__file__).resolve().parents[1]
REPO = "https://github.com/LeEz1219/HouseRunner"
RAW = "https://raw.githubusercontent.com/LeEz1219/HouseRunner/main"
WIKI = REPO + "/wiki"
IMAGES = {".png", ".jpg", ".jpeg", ".svg", ".gif", ".webp", ".avif"}
GUIDES = {
    "01": ("Source code deep dive", "Follow the game loop, physics, rendering and audio into the symbol reference."),
    "02": ("Player guide", "Learn flight, choose a class and survive the first night."),
    "03": ("Character art gallery", "Inspect the Blender projects, animation timing and sound banks."),
    "04": ("Game AI deep dive", "Study perception, the Director, navigation and the limits of the search algorithm."),
    "05": ("Balancing methods", "Reproduce the trials and compare difficulty across play styles."),
    "06": ("Build the game", "Build and test v0.2.0 with CMake. Follow the UE5 instructions for v0.9.0."),
}


def sources():
    """Include staged, unstaged and new docs, ignoring local build products."""
    if (ROOT / ".git").exists():
        files = subprocess.check_output(
            ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
            cwd=ROOT,
        )
        paths = [ROOT / os.fsdecode(f) for f in files.split(b"\0") if f]
    else:  # Source ZIP without Git metadata
        paths = [p for p in ROOT.rglob("*")
                 if not any(part.startswith((".", "build-")) or part in {"dist", "build", "Ubuntu", "Windows", "Apple", "check", "work"}
                            for part in p.relative_to(ROOT).parts)]
    # Only top-level UE5 guides are pages. Exclude staged notices and
    # historical checkpoints even when exporting a source ZIP.
    return sorted({p.relative_to(ROOT).as_posix() for p in paths
                   if p.suffix.lower() == ".md" and p.is_file() and not p.is_symlink()
                   and ("UE5" not in p.relative_to(ROOT).parts or p.parent == ROOT / "UE5")})


def slug(path):
    """Keep the six numbered pages recognizable and disambiguate READMEs."""
    if path == "README.md":
        return "Release-overview"
    if path == "UE5/README.md":
        return "UE5-Rebuild"
    parts = list(PurePosixPath(path).with_suffix("").parts)
    if parts[0] == "docs":
        parts.pop(0)
    if parts[-1].lower() == "readme":
        parts[-1] = "index"
    return re.sub(r"[^A-Za-z0-9]+", "-", "-".join(parts)).strip("-")


def wiki_name(path):
    """Preserve the native wiki's U+2010 filenames without changing Pages URLs."""
    name = slug(path)
    return name.replace("-", "\u2010") if path.startswith("UE5/") else name


def link(source, target, pages):
    url = urlsplit(target)
    if url.scheme or url.netloc or not url.path or url.path.startswith("/"):
        return target
    path = posixpath.normpath(posixpath.join(posixpath.dirname(source), unquote(url.path)))
    if path == ".." or path.startswith("../"):
        raise ValueError(f"{source} links outside HouseRunner at {target}")
    file = ROOT / path
    if file.is_dir() and path + "/README.md" in pages:
        path += "/README.md"
    if path in pages:
        dest = f"{WIKI}/{quote(pages[path])}"
    elif file.suffix.lower() in IMAGES:
        dest = f"{RAW}/{quote(path)}"
    else:
        kind = "tree" if file.is_dir() else "blob"
        dest = f"{REPO}/{kind}/main/{quote(path)}"
    return urlunsplit(("", "", dest, url.query, url.fragment))


# Match destinations independently of labels. This also catches both halves of
# [![caption](image)](image). Preserve code spans such as C++ operator[](int i).
INLINE = re.compile(r"(?P<ticks>`+).*?(?P=ticks)|(?<=\]\()(?P<url>[^\s()<>]+)(?=\)|\s+[\"'])")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})")
DEFINITION = re.compile(r"^( {0,3}\[[^\]]+\]:\s+)(\S+)")


def mirror(source, original, pages):
    lines = []
    marker = ""
    for line in original.splitlines(keepends=True):
        fence = FENCE.match(line)
        if marker:
            if fence and fence[1].startswith(marker) and not line[fence.end():].strip():
                marker = ""
        elif fence:
            marker = fence[1]
        elif not line.startswith(("    ", "\t")):
            line = INLINE.sub(lambda m: link(source, m["url"], pages)
                              if m["url"] else m[0], line)
            line = DEFINITION.sub(lambda m: m[1] + link(source, m[2], pages), line)
        lines.append(line)
    origin = f"{REPO}/blob/main/{quote(source)}"
    return "".join(lines).rstrip() + f"\n\n---\n\n[Wiki home]({WIKI}/Home) · [Source page]({origin})\n"


def index(pages, documents):
    groups = {"UE5 Rebuild": [], "Release": [], "Code reference": [], "Authoring tools": [],
              "Simulation studies": []}
    guides = []
    for path, name in pages.items():
        title = re.search(r"^# (.+)$", documents[path], re.MULTILINE)
        label = title[1].strip() if title else name.replace("-", " ")
        number = name[:2]
        if "/" not in path and name[2:3] == "-" and number in GUIDES:
            title, description = GUIDES[number]
            guides.append((f"[{number} · {title}]({WIKI}/{quote(name)})", description))
            continue
        if path.startswith("UE5/"):
            group = "UE5 Rebuild"
        elif path.startswith("docs/reference/"):
            group = "Code reference"
        elif path.startswith("tools/"):
            group = "Authoring tools"
        elif path.startswith("docs/") or path == "DEVELOPMENT.md":
            group = "Simulation studies"
            if path.startswith(("docs/lab/", "docs/encounters/")):
                cohort = "Release" if path.startswith("docs/encounters/") else "Baseline"
                label = f"{cohort} trials · {PurePosixPath(path).stem.capitalize()}"
        else:
            group = "Release"
        groups[group].append(f"- [{label}]({WIKI}/{quote(name)})")

    # Reuse the overview's version, platform status and actual editor images.
    overview = documents["README.md"]
    intro = overview.split("[Play on Windows]", 1)[0].strip()
    home = [
        intro, "",
        f"[Release overview]({WIKI}/Release-overview) · [All 103 models]({WIKI}/Release-overview#model-gallery) · "
        f"[Player guide]({WIKI}/02-Game-Guide) · [Build the game]({WIKI}/06-Build-TheGame) · "
        f"[Release notes]({WIKI}/RELEASE)", "",
        "Fly through the apartment in Exploration or survive a hunt against 10, 25 or 40 animals. "
        "Choose from 33 heroes in eight classes. Both modes have sudden flashes, close-ups and loud scares.", "",
        "## Guides", "", "| Guide | What you can do |", "|---|---|",
    ]
    home.extend(f"| {label} | {description} |" for label, description in guides)
    home.extend([
        "", f"[UE5 build and staging]({WIKI}/{quote(pages['UE5/README.md'])}) · "
        f"[Platform checks]({WIKI}/{quote(pages['UE5/VERIFICATION.md'])})", "",
        "## Apartment gallery", "",
        "The UE 5.9.0 editor views below show the pin-up prints and the Garnet and Pearl lingerie sets. "
        "They were captured at 1280 × 800 with reduced settings on a 4 GB GPU. "
        "Full High gameplay was not captured.", "",
    ])
    for line in overview.splitlines():
        if "](docs/ue5/" in line:
            if line.startswith("|"):
                home.extend(["| Garnet | Pearl |", "|---|---|"])
            home.extend([INLINE.sub(lambda m: link("README.md", m["url"], pages)
                                    if m["url"] else m[0], line), ""])
    sidebar = [f"**[HouseRunner]({WIKI}/Home)**", "", f"**[Guides]({WIKI}/Home#guides)**", ""]
    sidebar.extend(f"- {label}" for label, _ in guides)
    sidebar.extend(["", f"- [Release overview]({WIKI}/Release-overview)",
                    f"- [Model gallery]({WIKI}/Release-overview#model-gallery)"])
    for group in ("Release", "UE5 Rebuild"):
        entries = groups.pop(group)
        if group == "Release":
            entries = [row for row in entries if "/Release-overview)" not in row]
        home.extend([f"## {group}", "", *entries, ""])
        sidebar.extend(["", f"**{group}**", "", *entries])
    for group, entries in groups.items():
        if entries:
            home.extend(["", f"## {group}", "", *entries])
    home.extend(["", f"[Repository]({REPO}) · [Edit the source]({REPO}/blob/main/README.md)"])
    sidebar.extend(["", f"- [Code reference]({WIKI}/Home#code-reference)",
                    f"- [Authoring tools]({WIKI}/Home#authoring-tools)",
                    f"- [Simulation studies]({WIKI}/Home#simulation-studies)",
                    f"- [Repository]({REPO})"])
    return {"Home": "\n".join(home) + "\n", "_Sidebar": "\n".join(sidebar) + "\n"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="External folder or GitHub wiki checkout")
    destination = parser.parse_args().destination.resolve()
    if destination == ROOT or ROOT in destination.parents:
        parser.error("Choose a destination outside the game source tree.")
    pages = {path: wiki_name(path) for path in sources()}
    names = [name.casefold() for name in pages.values()] + ["home", "_sidebar"]
    if not all(names) or len(names) != len(set(names)):
        parser.error("Two Markdown files share a wiki name. Disambiguate them in slug().")
    docs = {path: (ROOT / path).read_text(encoding="utf-8") for path in pages}
    output = {name: mirror(path, docs[path], pages) for path, name in pages.items()}
    output.update(index(pages, docs))
    destination.mkdir(exist_ok=True, parents=True)
    for name, data in output.items():
        target = destination / f"{name}.md"
        if target.is_symlink():
            parser.error(f"Refusing to follow the destination symlink {target}")
        content = data.encode("utf-8")
        if not target.exists() or target.read_bytes() != content:
            target.write_bytes(content)
    print(f"Mirrored {len(pages)} Markdown documents plus Home and _Sidebar to {destination}")


if __name__ == "__main__":
    main()
