"""Compose the original chapters and build the locally readable continuation."""

import argparse
from functools import partial
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

from pygments.formatters import HtmlFormatter
import yaml


ROOT = Path(__file__).resolve().parents[1]
EDITION = ROOT / "continuation"
ORIGINAL = EDITION / "original"
WORK = ROOT / "build" / "continuation"
DOCS = WORK / "docs"
EXAMPLES = ROOT / "docs" / "examples"
ICONS = {"fun": "awesomeface.png", "tip": "bulb.png", "warn": "warning.png",
         "story": "book.png", "detail": "question.png"}
EDIT_MARKER = re.compile(r"^<!-- (?:after: (.+)|(append)) -->\s*$", re.MULTILINE)
LAB_MARKER = re.compile(r"^<!-- lab: (\w+) -->$", re.MULTILINE)
UNFINISHED = re.compile(r"\s*[（(]未完工[）)]$")
MAIN_ADDITIONS = {
    "variable_types", "functions", "symbols", "design_overview", "design_variant",
    "design_erasure", "design_concept", "error_code", "cpp_memory", "threading",
    "test_and_safe", "cmake_tutor",
}
PRESETS = {"01_stream": "cxx20", "30_module": "modules",
           "34_cuda": "cuda", "35_reflect": "reflection"}
SOURCE_LANGUAGES = {".c": "c", ".h": "c", ".cpp": "cpp", ".hpp": "cpp",
                    ".cppm": "cpp", ".cu": "cuda"}


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")


def verify_snapshot() -> dict:
    snapshot = json.loads(read(ORIGINAL / "SNAPSHOT.json"))
    for relative, expected in snapshot["files"].items():
        data = (ORIGINAL / relative).read_bytes()
        actual = hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()
        if actual != expected:
            raise ValueError(f"Original file altered: {relative}")
    return snapshot


def fenced_code(code: str, language: str) -> str:
    longest = max((len(run) for run in re.findall(r"`+", code)), default=0)
    fence = "`" * max(3, longest + 1)
    if not code.endswith("\n"):
        code += "\n"
    return f"{fence}{language}\n{code}{fence}"


def render_lab(match: re.Match, *, standards: dict[str, str]) -> str:
    name = match[1]
    path = EXAMPLES / name
    main = path / "main.cpp"
    if name not in standards or not main.is_file():
        raise ValueError(f"Unknown example: {name}")
    files = [main]
    files.extend(
        item for item in sorted(path.rglob("*"))
        if item.is_file() and item != main and item.name != "stdout.txt"
    )
    sections = [
        '<details class="run-case" markdown="1">\n'
        f'<summary>跑一下 · {name} · C++{standards[name]}</summary>'
    ]
    for item in files:
        language = SOURCE_LANGUAGES.get(item.suffix, "text")
        if item.name == "CMakeLists.txt":
            language = "cmake"
        label = item.relative_to(path).as_posix()
        sections.extend((f"`{label}`", fenced_code(read(item), language)))

    preset = PRESETS.get(name, "debug")
    if preset != "debug":
        configure = {
            "cxx20": "cmake --preset cxx20\n",
            "modules": "cmake --preset modules\n",
            "cuda": "cmake --preset cuda -DCMAKE_CUDA_ARCHITECTURES=native\n",
            "reflection": "cmake --preset reflection\n",
        }[preset]
    else:
        configure = ""
    commands = (
        f"{configure}"
        f"cmake --build --preset {preset} --target {name}\n"
        f'ctest --preset {preset} -V -R "^{name}$"\n'
    )
    sections.extend((
        "运行", fenced_code(commands, "sh"),
        "预期输出", fenced_code(read(path / "stdout.txt"), "text"),
        "</details>",
    ))
    return "\n\n".join(sections)


def merge(original: str, addition: str) -> str:
    markers = list(EDIT_MARKER.finditer(addition))
    if not markers:
        return f"{original.rstrip()}\n\n{addition.strip()}\n"
    if addition[:markers[0].start()].strip():
        raise ValueError("Write content after an insertion marker")
    for index, match in enumerate(markers):
        end = markers[index + 1].start() if index + 1 < len(markers) else len(addition)
        part = addition[match.end():end].strip()
        if match[2]:
            original = f"{original.rstrip()}\n\n{part}\n"
            continue
        heading = match[1]
        places = list(re.finditer(rf"^{re.escape(heading)}\s*$", original, re.MULTILINE))
        if len(places) != 1:
            raise ValueError(f"Expected one heading for insertion: {heading}")
        at = places[0].end()
        original = f"{original[:at].rstrip()}\n\n{part}\n\n{original[at:].lstrip(chr(10))}"
    return original


def prepare_placeholders(text: str, stem: str) -> str:
    lines = text.splitlines(keepends=True)
    if stem in MAIN_ADDITIONS:
        lines[0] = UNFINISHED.sub("", lines[0].rstrip()) + "\n"
    text = "".join(lines)
    if stem in MAIN_ADDITIONS | {
        "auto", "cpp_lifetime", "cpp_tricks", "cuda_intro", "hello_world", "lambda",
        "llvm_intro", "no_more_new", "platform", "stl_map", "type_rich_api", "unicode",
    }:
        text = re.sub(r"^\s*TODO(?:[:：].*)?\s*$", "", text, flags=re.MULTILINE)
        text = re.sub(r"^(`{3,})\w*\s*\n\s*\1\s*$", "", text, flags=re.MULTILINE)
    if stem == "functions":
        text = re.sub(r"(int square\(int x\)\s*\{)\s*(\})", r"\1\n    return x * x;\n\2", text, count=1)
    return text


def macros(text: str) -> str:
    text = re.sub(r"{%\s*set icon = icon2\s*%}\n?", "", text)
    text = re.sub(
        r"{{\s*icon2?\.(fun|tip|warn|story|detail)\s*}}",
        lambda m: f'<img class="book-icon" src="img/{ICONS[m[1]]}" alt="" />',
        text,
    )
    text = re.sub(r"{{\s*build_date\s*}}", "2026年03月21日 14:33:09 (UTC+08:00)", text)
    text = re.sub(r"{{\s*config\.repo_url\s*}}", "https://github.com/parallel101/cppguidebook", text)
    return re.sub(r"^(`{3,})txt\s*$", r"\1text", text, flags=re.MULTILINE)


def compose() -> tuple[Path, int]:
    snapshot = verify_snapshot()
    upstream_docs = ORIGINAL / "docs"
    shutil.copytree(upstream_docs, DOCS, dirs_exist_ok=True)
    shutil.copytree(EDITION / "assets", DOCS, dirs_exist_ok=True)
    shutil.copytree(EXAMPLES, DOCS / "lab", dirs_exist_ok=True)
    shutil.copy2(ORIGINAL / "LICENSE", DOCS / "LICENSE.txt")
    additions = {path.stem: path for path in (EDITION / "additions").glob("*.md")}
    if not MAIN_ADDITIONS.issubset(additions):
        raise ValueError(f"Missing continuation: {sorted(MAIN_ADDITIONS - additions.keys())}")
    standards = dict(re.findall(r"^\s*add_example\((\w+) (\d+)\b",
                                read(EXAMPLES / "CMakeLists.txt"), re.MULTILINE))
    render_case = partial(render_lab, standards=standards)
    used = set()
    for path in sorted(upstream_docs.glob("*.md")):
        text = read(path)
        if path.stem in additions:
            addition = read(additions[path.stem])
            used.update(LAB_MARKER.findall(addition))
            try:
                text = merge(prepare_placeholders(text, path.stem), addition)
            except ValueError as error:
                raise ValueError(f"{path.name}: {error}") from error
        write(DOCS / path.name, LAB_MARKER.sub(render_case, macros(text)))

    extension_nav = yaml.safe_load(read(EDITION / "extension-nav.yml"))
    extension_pages = {path.name: path for path in (EDITION / "extensions").glob("*.md")}
    listed_pages = [page for item in extension_nav for page in item.values()]
    if set(listed_pages) != extension_pages.keys() or len(listed_pages) != len(extension_pages):
        raise ValueError("Extension navigation and files differ")
    for page in listed_pages:
        text = read(extension_pages[page])
        used.update(LAB_MARKER.findall(text))
        write(DOCS / page, LAB_MARKER.sub(render_case, macros(text)))

    guide = read(EDITION / "reader.md").replace("{original-revision}", snapshot["revision"])
    write(DOCS / "continuation.md", guide)

    styles = HtmlFormatter(style="friendly").get_style_defs(".codehilite")
    styles += "\n" + HtmlFormatter(style="monokai").get_style_defs('[data-bs-theme="dark"] .codehilite')
    write(DOCS / "styles" / "syntax.css", styles + "\n")

    config = yaml.safe_load(read(EDITION / "layout.yml"))
    nav = yaml.safe_load(read(ORIGINAL / "mkdocs.yml"))["nav"]
    config.update(docs_dir=str(DOCS), site_dir=str(ROOT / "site"),
                  nav=[*nav, {"接着学": extension_nav}, {"跑案例与版本": "continuation.md"}],
                  hooks=[str(EDITION / "html_hooks.py")])
    # The snapshot predates several newer MkDocs link checks. Keep the original
    # authored links intact and separately test resolved local links in the site.
    config["validation"] = {"links": {"anchors": "info", "not_found": "info"}}
    config_path = WORK / "mkdocs.yml"
    write(config_path, yaml.safe_dump(config, sort_keys=False, allow_unicode=True))
    print(f"{len(snapshot['files'])} original files verified, {len(additions)} continuation files, "
          f"{len(extension_pages) - 1} new chapters, "
          f"{len(used)} testable lab links", flush=True)
    return config_path, len(used)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prepare", action="store_true", help="compose Markdown without building HTML")
    parser.add_argument("--serve", action="store_true", help="serve the composed book on localhost")
    args = parser.parse_args()
    config, _ = compose()
    if args.prepare:
        return 0
    command = ["serve", "--dev-addr", "127.0.0.1:8000"] if args.serve else ["build", "--strict"]
    return subprocess.call([sys.executable, "-m", "mkdocs", *command, "-f", str(config)], cwd=ROOT)


if __name__ == "__main__":
    sys.exit(main())
