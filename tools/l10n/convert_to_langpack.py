#!/usr/bin/env python3
"""Move hard-coded UI strings into string resources and emit language-pack inputs."""

from __future__ import annotations

import json
import os
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "src"
L10N = Path(__file__).resolve().parent

SKIP_DIRS = {"LibISDB", "TVTest_Image", "Help"}
SOURCE_SUFFIXES = {".cpp", ".h"}
IDS_FIRST = 40000

JP_CHAR = re.compile(r"[\u3040-\u30ff\u3400-\u9fff]")
TR_LIT = re.compile(
    r"\b(?:TR|Tr)\s*\(\s*(?:TEXT\s*\(\s*)?(L)?\"((?:\\.|[^\"\\])*)\"\s*\)\s*\)?"
)
# TR(TEXT("x")) has an extra closing paren; handle both forms explicitly.
TR_TEXT = re.compile(r"\b(?:TR|Tr)\s*\(\s*TEXT\s*\(\s*\"((?:\\.|[^\"\\])*)\"\s*\)\s*\)")
TR_PLAIN = re.compile(r"\b(?:TR|Tr)\s*\(\s*\"((?:\\.|[^\"\\])*)\"\s*\)")
TEXT_LIT = re.compile(r"\bTEXT\s*\(\s*\"((?:\\.|[^\"\\])*)\"\s*\)")

SKIP_STRINGS = {
    "メイリオ",
    "Meiryo",
    "Meiryo UI",
    "Microsoft YaHei UI",
    "Microsoft YaHei",
    "Segoe UI",
}


def unescape_c(text: str) -> str:
    out = []
    i = 0
    while i < len(text):
        if text[i] != "\\" or i + 1 >= len(text):
            out.append(text[i])
            i += 1
            continue
        n = text[i + 1]
        mapping = {
            "n": "\n",
            "r": "\r",
            "t": "\t",
            "0": "\0",
            "\\": "\\",
            '"': '"',
            "'": "'",
        }
        if n in mapping:
            out.append(mapping[n])
            i += 2
        elif n == "x":
            j = i + 2
            hexdigits = ""
            while j < len(text) and text[j] in "0123456789abcdefABCDEF" and len(hexdigits) < 4:
                hexdigits += text[j]
                j += 1
            out.append(chr(int(hexdigits, 16)) if hexdigits else "x")
            i = j
        else:
            out.append(n)
            i += 2
    return "".join(out)


def escape_c(text: str) -> str:
    return (
        text.replace("\\", "\\\\")
        .replace("\"", "\\\"")
        .replace("\r", "\\r")
        .replace("\n", "\\n")
        .replace("\t", "\\t")
        .replace("\0", "\\0")
    )


def escape_rc(text: str) -> str:
    return (
        text.replace("\\", "\\\\")
        .replace("\"", "\"\"")
        .replace("\r", "\\r")
        .replace("\n", "\\n")
        .replace("\t", "\\t")
    )


def load_cn_maps():
    cn = {}
    code_path = L10N / "code_strings_map.json"
    if code_path.exists():
        code = json.loads(code_path.read_text(encoding="utf-8"))
        for entry in code.get("strings", []):
            jp, val = entry.get("jp"), entry.get("cn")
            if jp and val:
                cn[jp] = val
        for block in code.get("filter_blocks", []):
            for jp, val in zip(block.get("jp_parts", []), block.get("cn_parts", [])):
                if jp and val:
                    cn[jp] = val
    loc = SRC / "LocalizationTable.cpp"
    if loc.exists():
        text = loc.read_text(encoding="utf-8")
        for jp, val in re.findall(r'\{L"((?:\\.|[^"\\])*)",\s*L"((?:\\.|[^"\\])*)"\}', text):
            cn.setdefault(unescape_c(jp), unescape_c(val))
    return cn


def iter_sources():
    for dirpath, dirs, files in os.walk(SRC):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
        for name in files:
            if Path(name).suffix in SOURCE_SUFFIXES and not name.startswith("Localization"):
                yield Path(dirpath) / name


def is_ui_string(text: str) -> bool:
    if not text or text in SKIP_STRINGS:
        return False
    return bool(JP_CHAR.search(text))


def collect_strings():
    found = []
    seen = set()

    def add(text: str):
        if text not in seen and is_ui_string(text):
            seen.add(text)
            found.append(text)

    for path in iter_sources():
        raw = path.read_text(encoding="utf-8")
        for match in TR_TEXT.finditer(raw):
            add(unescape_c(match.group(1)))
        for match in TR_PLAIN.finditer(raw):
            add(unescape_c(match.group(1)))
        for line in raw.splitlines():
            if "TRACE(" in line or line.strip().startswith("//"):
                continue
            for match in TEXT_LIT.finditer(line):
                add(unescape_c(match.group(1)))
    # Stable order keeps IDs reproducible.
    found.sort()
    return found


def replace_sources(id_of):
    changed = 0
    for path in iter_sources():
        raw = path.read_text(encoding="utf-8")
        original = raw

        def repl_tr(match):
            text = unescape_c(match.group(1))
            sid = id_of.get(text)
            if sid is None:
                return match.group(0)
            return f"UiString({sid})"

        raw = TR_TEXT.sub(repl_tr, raw)
        raw = TR_PLAIN.sub(repl_tr, raw)

        lines = raw.splitlines(keepends=True)
        new_lines = []
        in_table = False
        for line in lines:
            stripped = line.lstrip()
            if re.search(r"\b(?:static\s+)?const\b.*=\s*\{", line) or stripped.startswith("{"):
                in_table = True
            if in_table and "};" in line:
                # keep table lines unchanged so static initializers stay constant
                new_lines.append(line)
                in_table = False
                continue
            if in_table or "TRACE(" in line:
                new_lines.append(line)
                continue

            def repl_text(match):
                text = unescape_c(match.group(1))
                sid = id_of.get(text)
                if sid is None:
                    return match.group(0)
                return f"UiString({sid})"

            new_lines.append(TEXT_LIT.sub(repl_text, line))
        raw = "".join(new_lines)
        raw = raw.replace("Tr(", "Tr(")  # keep table lookups
        if raw != original:
            path.write_text(raw, encoding="utf-8", newline="\r\n")
            changed += 1
    return changed


def write_ids(strings):
    lines = [
        "#ifndef TVTEST_UI_STRING_IDS_H",
        "#define TVTEST_UI_STRING_IDS_H",
        "",
        "// Generated by tools/l10n/convert_to_langpack.py. Do not edit by hand.",
        "",
        f"#define IDS_UI_FIRST {IDS_FIRST}",
        f"#define IDS_UI_COUNT {len(strings)}",
        "",
    ]
    for i, _ in enumerate(strings):
        lines.append(f"#define IDS_UI_{i:04d} {IDS_FIRST + i}")
    lines += ["", "#endif", ""]
    (SRC / "UiStringIds.h").write_text("\n".join(lines), encoding="utf-8", newline="\r\n")


def write_stringtable(path: Path, strings, translate, language_line, font_comment):
    lines = [
        f"/* {font_comment} */",
        language_line,
        "#pragma code_page(65001)",
        "",
        "STRINGTABLE",
        "BEGIN",
    ]
    for i, jp in enumerate(strings):
        text = translate(jp)
        lines.append(f'    {IDS_FIRST + i}, "{escape_rc(text)}"')
    lines += ["END", ""]
    path.write_text("\n".join(lines), encoding="utf-8", newline="\r\n")


def append_include(rc_path: Path, include_name: str):
    text = rc_path.read_text(encoding="utf-8")
    needle = f'#include "{include_name}"'
    if needle not in text:
        if not text.endswith("\n"):
            text += "\n"
        text += f"\n{needle}\n"
        rc_path.write_text(text, encoding="utf-8", newline="\r\n")


def main():
    cn = load_cn_maps()
    en_path = L10N / "en_map.json"
    en = json.loads(en_path.read_text(encoding="utf-8")) if en_path.exists() else {}

    strings = collect_strings()
    id_of = {text: IDS_FIRST + i for i, text in enumerate(strings)}
    write_ids(strings)

    catalog = []
    missing_cn = []
    missing_en = []
    for i, jp in enumerate(strings):
        zh = cn.get(jp, jp)
        english = en.get(jp)
        if jp not in cn:
            missing_cn.append(jp)
        if not english:
            missing_en.append(jp)
            english = jp
        catalog.append({"id": IDS_FIRST + i, "ja": jp, "zh-CN": zh, "en": english})

    (L10N / "ui_strings.json").write_text(
        json.dumps(catalog, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    (L10N / "missing_en.json").write_text(
        json.dumps(missing_en, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    (L10N / "missing_cn.json").write_text(
        json.dumps(missing_cn, ensure_ascii=False, indent=2), encoding="utf-8"
    )

    write_stringtable(
        SRC / "UiStrings_ja.rc",
        strings,
        lambda s: s,
        "LANGUAGE LANG_JAPANESE, SUBLANG_DEFAULT",
        "Japanese UI strings moved out of source files.",
    )
    write_stringtable(
        SRC / "UiStrings_zh-CN.rc",
        strings,
        lambda s: cn.get(s, s),
        "LANGUAGE LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED",
        "Simplified Chinese UI strings.",
    )
    write_stringtable(
        SRC / "UiStrings_en.rc",
        strings,
        lambda s: en.get(s, s),
        "LANGUAGE LANG_ENGLISH, SUBLANG_DEFAULT",
        "English UI strings.",
    )

    changed = replace_sources(id_of)
    append_include(SRC / "TVTest.rc", "UiStrings_ja.rc")
    print(f"strings {len(strings)} files_changed {changed}")
    print(f"missing_cn {len(missing_cn)} missing_en {len(missing_en)}")


if __name__ == "__main__":
    main()
