"""Use explicit file links for navigation opened through file://."""

from html import unescape
import json
from pathlib import Path
import posixpath
import re

from mkdocs.plugins import event_priority


def on_post_page(output, *, page, config):
    directory = posixpath.dirname(page.file.dest_uri) or "."
    home = posixpath.relpath("index.html", directory)
    output = re.sub(
        r'(<a class="navbar-brand" href=")[^"]*(")',
        lambda match: f"{match[1]}{home}{match[2]}",
        output,
        count=1,
    )
    return re.sub(r'<html lang="([^"]+)"',
                  lambda match: f'<html lang="{match[1].replace("_", "-")}"',
                  output, count=1)


@event_priority(-100)
def on_post_build(*, config):
    site = Path(config.site_dir)
    # MkDocs 1.6.1 still tries to toggle highlight.js styles when using Pygments.
    theme = site / "js/darkmode.js"
    source = theme.read_text(encoding="utf-8")
    theme.write_text(source.replace("    if (mode == 'dark') {",
                                    "    if (!hljs_light || !hljs_dark) return;\n"
                                    "    if (mode == 'dark') {", 1), encoding="utf-8")

    # Local file pages cannot fetch JSON or start MkDocs' search worker. Load the
    # section data as a classic script only when the search dialog is opened.
    search = site / "search"
    docs = json.loads((search / "search_index.json").read_text(encoding="utf-8"))["docs"]
    sections = {doc["location"].partition("#")[0] for doc in docs if "#" in doc["location"]}
    rows = [[doc["location"], unescape(doc["title"]), unescape(doc["text"])]
            for doc in docs if doc["location"] not in sections]
    data = json.dumps(rows, ensure_ascii=False, separators=(",", ":"))
    (search / "sections.js").write_text(f"window.bookSections = {data};\n", encoding="utf-8")
    script = Path(__file__).with_name("book-search.js")
    (search / "main.js").write_text(script.read_text(encoding="utf-8"), encoding="utf-8")
