"""MkDocs hook: renders the root README.md and LICENSE as the docs/readme.md and
docs/license.md pages.

The README is written for GitHub, so its links and syntax are adapted here:
- links to docs/xxx.md become links to the page xxx.md;
- links to LICENSE become links to the page license.md;
- links to other files of the repository point to GitHub;
- GitHub alerts (> [!NOTE]) become MkDocs admonitions;
- HTML blocks get markdown="1" so the Markdown inside them is rendered.
"""

import re
from pathlib import Path

REPO_URL = "https://github.com/EpitechPGE3-2026/G-ING-500-PAR-5-1-rtype-2/blob/main/"


def _link(match):
    text, target = match.group(1), match.group(2)
    if re.match(r"^(https?:|mailto:|#)", target):
        return match.group(0)
    if target == "LICENSE":
        return f"[{text}](license.md)"
    if target.startswith("docs/"):
        return f"[{text}]({target[len('docs/'):]})"
    return f"[{text}]({REPO_URL}{target})"


def _alert(match):
    kind = match.group(1).lower()
    body = re.sub(r"^> ?", "    ", match.group(2), flags=re.MULTILINE)
    return f"!!! {kind}\n\n{body}\n"


def on_page_markdown(markdown, page, config, files):
    root = Path(config["config_file_path"]).parent
    if page.file.src_uri == "license.md":
        license_text = (root / "LICENSE").read_text(encoding="utf-8")
        return f"# License\n\n```text\n{license_text}```\n"
    if page.file.src_uri != "readme.md":
        return markdown
    text = (root / "README.md").read_text(encoding="utf-8")
    text = re.sub(r"(?<!!)\[((?:[^\[\]]|!?\[[^\]]*\]\([^)]*\))*)\]\(([^)\s]+)\)", _link, text)
    text = re.sub(r"^> \[!(\w+)\]\n((?:>.*\n?)+)", _alert, text, flags=re.MULTILINE)
    text = re.sub(r"<(div|details)([^>]*)>", r'<\1\2 markdown="1">', text)
    return text
