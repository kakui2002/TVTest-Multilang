#!/usr/bin/env python3
"""Generate TVTest Simplified Chinese resources and the runtime string table."""

from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "src"
L10N = Path(__file__).resolve().parent

SKIP_DIR_PARTS = {"LibISDB", "TVTest_Image", "Help"}
SOURCE_SUFFIXES = {".cpp", ".h"}


def load_maps():
    resource_map = {}
    for entry in json.loads((L10N / "translation_map.json").read_text(encoding="utf-8")):
        jp, cn = entry[1], entry[2]
        if jp and cn and jp != cn:
            resource_map[jp] = cn

    code = json.loads((L10N / "code_strings_map.json").read_text(encoding="utf-8"))
    code_map = {}
    for entry in code["strings"]:
        jp, cn = entry["jp"], entry["cn"]
        if jp and cn and jp != cn:
            code_map[jp] = cn
    for block in code.get("filter_blocks", []):
        for jp, cn in zip(block.get("jp_parts", []), block.get("cn_parts", [])):
            if jp and cn and jp != cn:
                code_map[jp] = cn
    skipped = {entry["jp"] for entry in code.get("skipped", [])}
    return resource_map, code_map, skipped


def unescape_c(text: str) -> str:
    out = []
    i = 0
    while i < len(text):
        if text[i] != "\\" or i + 1 >= len(text):
            out.append(text[i])
            i += 1
            continue
        nxt = text[i + 1]
        mapping = {
            "n": "\n",
            "r": "\r",
            "t": "\t",
            "0": "\0",
            "\\": "\\",
            '"': '"',
            "'": "'",
        }
        if nxt in mapping:
            out.append(mapping[nxt])
            i += 2
            continue
        if nxt == "x":
            j = i + 2
            while j < len(text) and text[j] in "0123456789abcdefABCDEF":
                j += 1
            out.append(chr(int(text[i + 2 : j], 16)))
            i = j
            continue
        out.append(nxt)
        i += 2
    return "".join(out)


def escape_c(text: str) -> str:
    return (
        text.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\r", "\\r")
        .replace("\n", "\\n")
        .replace("\t", "\\t")
        .replace("\0", "\\0")
    )


def unescape_rc(text: str) -> str:
    text = text.replace('""', '"')
    out = []
    i = 0
    while i < len(text):
        if text[i] == "\\" and i + 1 < len(text):
            nxt = text[i + 1]
            mapping = {"t": "\t", "n": "\n", "r": "\r", "\\": "\\"}
            if nxt in mapping:
                out.append(mapping[nxt])
                i += 2
                continue
        out.append(text[i])
        i += 1
    return "".join(out)


def escape_rc(text: str) -> str:
    return (
        text.replace("\\", "\\\\")
        .replace("\t", "\\t")
        .replace("\n", "\\n")
        .replace("\r", "\\r")
        .replace('"', '""')
    )


def has_cjk(text: str) -> bool:
    return any("\u3040" <= ch <= "\u30ff" or "\u4e00" <= ch <= "\u9fff" for ch in text)


def generate_rc(resource_map: dict[str, str]) -> tuple[int, int]:
    src = (SRC / "TVTest.rc").read_text(encoding="utf-8")
    src = src.replace(
        "LANGUAGE LANG_JAPANESE, SUBLANG_DEFAULT",
        "LANGUAGE LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED",
    )
    src = src.replace(
        '#define DIALOG_FONT_NAME "Meiryo UI"',
        '#define DIALOG_FONT_NAME "Microsoft YaHei UI"',
    )
    src = re.sub(r"\nVS_VERSION_INFO VERSIONINFO\b.*\Z", "\n", src, flags=re.S)
    src = src.replace('#include "TVTest.zh-CN.rc"\n', "")

    replaced = 0
    missing = 0

    def repl(match: re.Match[str]) -> str:
        nonlocal replaced, missing
        raw = match.group(1)
        jp = unescape_rc(raw)
        cn = resource_map.get(jp)
        if cn is None:
            if has_cjk(jp):
                missing += 1
            return match.group(0)
        replaced += 1
        return '"' + escape_rc(cn) + '"'

    src = re.sub(r'"((?:[^"]|"")*)"', repl, src)

    # Widen a few controls whose Chinese labels are longer than the Japanese originals.
    src = src.replace(
        "IDC_OPTIONS_ENABLE1SEGFALLBACK, 8, 56, 184, 9",
        "IDC_OPTIONS_ENABLE1SEGFALLBACK, 8, 56, 230, 9",
    )
    src = src.replace(
        "IDC_OPTIONS_JUMPLISTKEEPSINGLETASK, 16, 188, 136, 9",
        "IDC_OPTIONS_JUMPLISTKEEPSINGLETASK, 16, 188, 200, 9",
    )
    src = src.replace(
        "LISTBOX IDC_OPTIONS_LIST, 4, 4, 88, 300,",
        "LISTBOX IDC_OPTIONS_LIST, 4, 4, 96, 300,",
    )

    header = (
        "/* Generated Simplified Chinese resources. Do not edit by hand;\n"
        "   regenerate with tools/l10n/generate_zh_cn.py. */\n\n"
    )
    (SRC / "TVTest.zh-CN.rc").write_text(header + src, encoding="utf-8", newline="\r\n")
    return replaced, missing


def generate_table(code_map: dict[str, str]) -> None:
    items = sorted(code_map.items(), key=lambda kv: kv[0])
    lines = [
        "/* Generated from tools/l10n/code_strings_map.json. Do not edit by hand. */",
        "",
        '#include "stdafx.h"',
        '#include "LocalizationTable.h"',
        "",
        "namespace TVTest",
        "{",
        "",
        "const LocalizationEntry g_LocalizationTable[] = {",
    ]
    for jp, cn in items:
        lines.append(f'\t{{L"{escape_c(jp)}", L"{escape_c(cn)}"}},')
    lines += [
        "};",
        "",
        f"const int g_LocalizationEntryCount = {len(items)};",
        "",
        "}	// namespace TVTest",
        "",
    ]
    (SRC / "LocalizationTable.cpp").write_text("\n".join(lines), encoding="utf-8", newline="\r\n")
    (SRC / "LocalizationTable.h").write_text(
        """#ifndef TVTEST_LOCALIZATION_TABLE_H
#define TVTEST_LOCALIZATION_TABLE_H

namespace TVTest
{

	struct LocalizationEntry
	{
		const wchar_t *pszJapanese;
		const wchar_t *pszChinese;
	};

	extern const LocalizationEntry g_LocalizationTable[];
	extern const int g_LocalizationEntryCount;

}

#endif
""",
        encoding="utf-8",
        newline="\r\n",
    )


def iter_source_files():
    for path in SRC.rglob("*"):
        if path.suffix not in SOURCE_SUFFIXES:
            continue
        if any(part in SKIP_DIR_PARTS for part in path.parts):
            continue
        if path.name in {
            "Localization.cpp",
            "Localization.h",
            "LocalizationTable.cpp",
            "LocalizationTable.h",
        }:
            continue
        yield path


def skip_ws_and_comments(text: str, i: int) -> int:
    n = len(text)
    while i < n:
        if text[i] in " \t\r\n":
            i += 1
            continue
        if text.startswith("//", i):
            nl = text.find("\n", i)
            return n if nl < 0 else skip_ws_and_comments(text, nl + 1)
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            i = n if end < 0 else end + 2
            continue
        break
    return i


def parse_string_literal(text: str, i: int):
    n = len(text)
    prefix = ""
    start = i
    if text.startswith("TEXT(", i):
        prefix = "TEXT"
        i += 5
        i = skip_ws_and_comments(text, i)
    elif text.startswith("_T(", i):
        prefix = "_T"
        i += 3
        i = skip_ws_and_comments(text, i)
    elif text.startswith('L"', i):
        prefix = "L"
        i += 1
    if i >= n or text[i] != '"':
        return None
    i += 1
    raw = []
    while i < n:
        ch = text[i]
        if ch == "\\":
            raw.append(text[i : i + 2] if i + 1 < n else ch)
            i += 2
            continue
        if ch == '"':
            i += 1
            if prefix in {"TEXT", "_T"}:
                i = skip_ws_and_comments(text, i)
                if i < n and text[i] == ")":
                    i += 1
                else:
                    return None
            return start, i, unescape_c("".join(raw)), prefix
        raw.append(ch)
        i += 1
    return None


def collect_literal_group(text: str, i: int):
    n = len(text)
    app_name = text.startswith("APP_NAME", i) and (
        i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")
    )
    start = i
    decoded_parts = []
    spans = []

    if app_name:
        j = skip_ws_and_comments(text, i + len("APP_NAME"))
        lit = parse_string_literal(text, j)
        if lit is None:
            return None
        decoded_parts.append("TVTest")
        i = j
    elif parse_string_literal(text, i) is None:
        return None

    while True:
        lit = parse_string_literal(text, i)
        if lit is None:
            break
        lit_start, lit_end, decoded, prefix = lit
        spans.append((lit_start, lit_end, decoded, prefix))
        decoded_parts.append(decoded)
        nxt = skip_ws_and_comments(text, lit_end)
        if parse_string_literal(text, nxt) is None:
            i = lit_end
            break
        i = nxt

    if not spans:
        return None
    return {
        "start": start,
        "end": spans[-1][1],
        "app_name": app_name,
        "spans": spans,
        "concat": "".join(decoded_parts),
    }


def wrap_sources(code_map: dict[str, str]) -> tuple[int, list[str]]:
    wrapped = 0
    leftovers = []

    for path in iter_source_files():
        original = path.read_text(encoding="utf-8")
        out = []
        i = 0
        n = len(original)
        changed = False

        while i < n:
            if original.startswith("//", i):
                nl = original.find("\n", i)
                end = n if nl < 0 else nl + 1
                out.append(original[i:end])
                i = end
                continue
            if original.startswith("/*", i):
                end = original.find("*/", i + 2)
                end = n if end < 0 else end + 2
                out.append(original[i:end])
                i = end
                continue
            if original[i] == "'":
                j = i + 1
                while j < n:
                    if original[j] == "\\":
                        j += 2
                        continue
                    if original[j] == "'":
                        j += 1
                        break
                    j += 1
                out.append(original[i:j])
                i = j
                continue

            # Already wrapped.
            if original.startswith("TR(", i) or original.startswith("TVTest::Tr(", i):
                out.append(original[i])
                i += 1
                continue

            group = collect_literal_group(original, i)
            if group is None:
                out.append(original[i])
                i += 1
                continue

            concat = group["concat"]
            if "\0" in concat:
                out.append(original[group["start"] : group["end"]])
                i = group["end"]
                continue

            if concat in code_map:
                out.append(f'TR(TEXT("{escape_c(concat)}"))')
                wrapped += 1
                changed = True
                i = group["end"]
                continue

            # Fall back to wrapping individual mapped literals.
            cursor = group["start"]
            if group["app_name"]:
                out.append("APP_NAME")
                cursor = group["start"] + len("APP_NAME")
            for lit_start, lit_end, decoded, prefix in group["spans"]:
                out.append(original[cursor:lit_start])
                if decoded in code_map and "\0" not in decoded:
                    out.append(f'TR(TEXT("{escape_c(decoded)}"))')
                    wrapped += 1
                    changed = True
                else:
                    out.append(original[lit_start:lit_end])
                    if has_cjk(decoded):
                        leftovers.append(f"{path.relative_to(ROOT)}: {decoded}")
                cursor = lit_end
            i = group["end"]

        if changed:
            path.write_text("".join(out), encoding="utf-8")

    return wrapped, leftovers


def ensure_rc_include():
    rc = SRC / "TVTest.rc"
    text = rc.read_text(encoding="utf-8")
    needle = '#include "TVTest.zh-CN.rc"'
    if needle not in text:
        rc.write_text(text.rstrip() + "\r\n\r\n" + needle + "\r\n", encoding="utf-8")


def main():
    resource_map, code_map, _skipped = load_maps()
    replaced, missing = generate_rc(resource_map)
    generate_table(code_map)
    wrapped, leftovers = wrap_sources(code_map)
    ensure_rc_include()
    print(f"RC strings replaced: {replaced}")
    print(f"RC Japanese strings without map entry: {missing}")
    print(f"Code literals wrapped: {wrapped}")
    print(f"Unmapped Japanese literals left: {len(leftovers)}")
    for item in leftovers[:60]:
        print("  ", item)


if __name__ == "__main__":
    main()
