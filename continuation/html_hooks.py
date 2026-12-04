"""Use explicit file links for navigation opened through file://."""

import posixpath
import re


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
