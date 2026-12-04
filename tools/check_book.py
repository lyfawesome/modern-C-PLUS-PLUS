"""Check the book's case references and CMake example inventory."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
EDITION = ROOT / "continuation"
EXAMPLES = ROOT / "docs" / "examples"


def main() -> int:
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
            for line in manuscript.read_text(encoding="utf-8").splitlines():
                if not line.startswith("<!-- lab:"):
                    continue
                marker = re.fullmatch(r"<!-- lab: (\w+) -->", line)
                if marker is None or marker[1] not in registered:
                    errors.append(f"Unknown case marker in {manuscript.name}: {line}")
                    continue
                linked.add(marker[1])

    for error in errors:
        print(error, file=sys.stderr)
    if errors:
        return 1
    print(f"{len(registered)} buildable examples, {len(linked)} referenced by the book")
    return 0


if __name__ == "__main__":
    sys.exit(main())
