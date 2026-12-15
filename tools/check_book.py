"""Check the book's case references and CMake example inventory."""

import argparse
from collections import Counter
from html import unescape
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
EDITION = ROOT / "continuation"
EXAMPLES = ROOT / "docs" / "examples"


def check_site(errors: list[str], registered: set[str]) -> None:
    """Check what the reader actually gets after Markdown processing and highlighting."""
    site = ROOT / "site"
    expected = Counter()
    for folder in ("additions", "extensions"):
        for manuscript in (EDITION / folder).glob("*.md"):
            markers = re.findall(r"^<!-- lab: (\w+) -->$", manuscript.read_text("utf-8"), re.M)
            for name in markers:
                expected[manuscript.stem, name] += 1

    seen = Counter()
    for page in site.glob("*.html"):
        html = page.read_text("utf-8")
        if page.stem in {"index", "auto"} and "styles/syntax.css" not in html:
            errors.append(f"{page.name}: no highlighting stylesheet")
        for block in re.findall(r'<details class="run-case">(.*?)</details>', html, re.S):
            label = re.search(r"<summary>跑一下 · (\w+) · C\+\+\d+</summary>", block)
            if not label or label[1] not in registered:
                errors.append(f"{page.name}: missing or unknown example label")
                continue
            name = label[1]
            seen[page.stem, name] += 1
            if "<a " in block or '<span class=' not in block:
                errors.append(f"{page.name}/{name}: unexpected link or unhighlighted case")
            code = [unescape(re.sub(r"<[^>]+>", "", pre)).rstrip("\n")
                    for pre in re.findall(r"<pre>(.*?)</pre>", block, re.S)]
            directory = EXAMPLES / name
            files = [directory / "main.cpp"] + [
                p for p in sorted(directory.rglob("*"))
                if p.is_file() and p not in (directory / "main.cpp", directory / "stdout.txt")
            ]
            if len(code) != len(files) + 2:
                errors.append(f"{page.name}/{name}: missing source, input, command or output")
                continue
            for path, content in zip(files + [directory / "stdout.txt"], code[:-2] + code[-1:]):
                if content != path.read_text("utf-8").rstrip("\n"):
                    errors.append(f"{page.name}/{name}: displayed text differs from {path.name}")
            if not all(part in code[-2] for part in (
                    "cmake --preset ", f"--target {name}\n", f'-R "^{name}$"')):
                errors.append(f"{page.name}/{name}: incomplete commands")
    if seen != expected:
        errors.append(f"Rendered cases differ: missing {expected - seen}, unexpected {seen - expected}")
    if not (site / "index.html").is_file() or not (site / "styles/syntax.css").is_file():
        errors.append("Build the site first with tools/build_continuation.py")
    if not errors:
        print(f"{sum(seen.values())} inline examples verified in rendered HTML")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--site", action="store_true", help="verify the generated offline book")
    args = parser.parse_args()
    errors = []
    registrations = re.findall(
        r"^\s*add_example\((\w+) \d+\b",
        (EXAMPLES / "CMakeLists.txt").read_text(encoding="utf-8"),
        re.MULTILINE,
    )
    registered = set(registrations)
    if len(registrations) != len(registered):
        errors.append("Duplicate CMake example registration")

    source_cases = {path.parent.name for path in EXAMPLES.glob("*/main.cpp")}
    for name in sorted(registered ^ source_cases):
        errors.append(f"Case directory and CMake registration differ: {name}")
    for name in sorted(registered):
        if not (EXAMPLES / name / "stdout.txt").is_file():
            errors.append(f"Missing expected output: {name}/stdout.txt")

    linked = set()
    for directory in (EDITION / "additions", EDITION / "extensions"):
        for manuscript in sorted(directory.glob("*.md")):
            local_cases = set()
            for line in manuscript.read_text(encoding="utf-8").splitlines():
                if not line.startswith("<!-- lab:"):
                    continue
                marker = re.fullmatch(r"<!-- lab: (\w+) -->", line)
                if marker is None or marker[1] not in registered:
                    errors.append(f"Unknown case marker in {manuscript.name}: {line}")
                    continue
                if marker[1] in local_cases:
                    errors.append(f"Repeated example in {manuscript.name}: {marker[1]}")
                local_cases.add(marker[1])
                linked.add(marker[1])

    for name in sorted(registered - linked):
        errors.append(f"No corresponding lesson for {name}")
    if args.site and not errors:
        check_site(errors, registered)
    for error in errors:
        print(error, file=sys.stderr)
    if errors:
        return 1
    print(f"{len(registered)} buildable examples, {len(linked)} referenced by the book")
    return 0


if __name__ == "__main__":
    sys.exit(main())
