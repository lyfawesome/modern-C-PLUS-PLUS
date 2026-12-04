"""Fetch the pinned, checksum-verified upstream snapshot for this edition."""

from concurrent.futures import ThreadPoolExecutor
from hashlib import sha1
import json
from pathlib import Path
from urllib.parse import quote
from urllib.request import Request, urlopen


ROOT = Path(__file__).resolve().parents[1]
REVISION = "551c72a330afc47b1405b1f80311ec622800671d"
REPO = "parallel101/cppguidebook"
DESTINATION = ROOT / "continuation" / "original"
PROJECT_FILES = {"LICENSE", "README.md", "mkdocs.yml", "main.py", "CMakeLists.txt"}


def fetch(url: str) -> bytes:
    for attempt in range(4):
        try:
            with urlopen(Request(url, headers={"User-Agent": "cppguidebook-reader"}), timeout=35) as response:
                return response.read()
        except OSError:
            if attempt == 3:
                raise
    raise AssertionError("Download exhausted")


def download(entry: dict) -> None:
    relative = entry["path"]
    path = (DESTINATION / relative).resolve()
    if not path.is_relative_to(DESTINATION.resolve()):
        raise ValueError(f"Invalid upstream path: {relative}")

    def matches(content: bytes) -> bool:
        header = f"blob {len(content)}\0".encode("ascii")
        return sha1(header + content).hexdigest() == entry["sha"]

    if path.is_file() and matches(path.read_bytes()):
        return
    data = fetch(f"https://raw.githubusercontent.com/{REPO}/{REVISION}/{quote(relative)}")
    if not matches(data):
        raise ValueError(f"Git blob checksum mismatch: {relative}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def main() -> None:
    manifest = json.loads(fetch(f"https://api.github.com/repos/{REPO}/git/trees/{REVISION}?recursive=1"))
    if manifest["sha"] != REVISION or manifest["truncated"]:
        raise ValueError("The upstream manifest does not match the pinned revision")
    entries = [
        item for item in manifest["tree"] if item["type"] == "blob" and (
            item["path"] in PROJECT_FILES or item["path"].startswith(("docs/", "examples/"))
        )
    ]
    with ThreadPoolExecutor(max_workers=16) as pool:
        list(pool.map(download, entries))
    (DESTINATION / "SNAPSHOT.json").write_text(
        json.dumps({"revision": REVISION, "files": {entry["path"]: entry["sha"] for entry in entries}},
                   indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    print(f"Verified {len(entries)} original Git blobs at {REVISION}")


if __name__ == "__main__":
    main()
