#!/usr/bin/env python3
"""Makes the PDF of the README.

    python -m pip install -r docs/pdf/requirements.txt
    python docs/pdf/build_pdf.py --version 2027.01.02-1030 --output OberheimXpanderMidiSpec.pdf

Adapted from XplorerEditor, same owner: docs/manual/tools/build_manual.py.
"""
import argparse
import pathlib
import re
import shutil
import tempfile

import pypandoc
import typst

HERE = pathlib.Path(__file__).resolve().parent
README = HERE.parents[1] / "README.md"
# Pandoc writes this name for a line; the included text sees none of its definitions
LINE = "#let horizontalrule = line(length: 100%, stroke: 0.5pt + luma(190))\n\n"
LINE_BREAK = "`#linebreak()`{=typst}"
SEPARATOR = re.compile(r"\|(?: *:?-+:? *\|)+")


def without_title_and_contents(text: str) -> str:
    """The cover shows the title, and Typst makes the contents with the page numbers."""
    text, titles = re.subn(r"\A# .+\n", "", text)
    text, contents = re.subn(r"^\*\*Contents\*\*\n.*?(?=^# )", "", text, flags=re.MULTILINE | re.DOTALL)
    if titles != 1 or contents != 1:
        raise SystemExit("error: the title or the contents of the README were not found")
    return text


def check_links(text: str) -> None:
    """Refuses a link to a chapter that does not exist, with the names that GitHub gives."""
    anchors = set()
    for heading in re.findall(r"^#{1,6} +(.+)$", text, re.MULTILINE):
        name = re.sub(r"\s", "-", re.sub(r"[^\w\s-]", "", heading.strip().lower()))
        number = 0
        while (anchor := f"{name}-{number}" if number else name) in anchors:
            number += 1
        anchors.add(anchor)
    missing = sorted(set(re.findall(r"\]\(#([^)\s]+)\)", text)) - anchors)
    if missing:
        raise SystemExit(f"error: links to missing chapters: {', '.join(missing)}")


def with_column_widths(text: str) -> str:
    """Pandoc gives the columns of a wide table the proportions of its dashes: here, those of the texts."""
    lines = text.split("\n")
    for i, line in enumerate(lines):
        if not SEPARATOR.fullmatch(line.strip()):
            continue
        end = i
        while end < len(lines) and lines[end].startswith("|"):
            end += 1
        rows = [re.split(r"(?<!\\)\|", row.strip().strip("|")) for row in (lines[i - 1], *lines[i + 1:end])]
        widths = []
        for column in zip(*rows):
            parts = [part.strip() for cell in column for part in cell.split("<br>")]
            longest_word = max(len(word) for part in parts for word in re.sub(r"\]\([^)]*\)", "]", part).split() or [""])
            widths.append(max(4, min(longest_word, 40) + 1, min(70, *[max(map(len, parts))])))
        lines[i] = "|" + "|".join("-" * width for width in widths) + "|"
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description="Makes the PDF of the README")
    parser.add_argument("--version", required=True, help="version shown on the cover")
    parser.add_argument("--output", type=pathlib.Path, required=True)
    arguments = parser.parse_args()

    source = README.read_text(encoding="utf-8")
    check_links(source)
    text = with_column_widths(without_title_and_contents(source)).replace("<br>", LINE_BREAK)
    body = pypandoc.convert_text(text, "typst", format="gfm+raw_attribute", extra_args=["--wrap=none"])
    with tempfile.TemporaryDirectory() as name:
        work = pathlib.Path(name)
        shutil.copyfile(HERE / "document.typ", work / "document.typ")
        (work / "body.typ").write_text(LINE + body, encoding="utf-8", newline="\n")
        arguments.output.parent.mkdir(parents=True, exist_ok=True)
        typst.compile(str(work / "document.typ"), output=str(arguments.output), root=str(work),
                      font_paths=[str(HERE / "fonts")], ignore_system_fonts=True, sys_inputs={"version": arguments.version})
    print(f"{arguments.output}: {arguments.output.stat().st_size} bytes")


if __name__ == "__main__":
    main()
