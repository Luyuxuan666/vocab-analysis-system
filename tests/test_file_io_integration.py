#!/usr/bin/env python3
"""End-to-end tests for menu 1/10 and their integration with the other modules.

Usage:
    python tests/test_file_io_integration.py [path-to-executable]

Only Python's standard library is used. Temporary files are written below
ROOT/build/test_file_io_tmp, which is ignored by Git.
"""

from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TMP_REL = "build/test_file_io_tmp"
TMP = ROOT / TMP_REL
DEFAULT_EXE = ROOT / "build" / ("vocab_analysis.exe" if sys.platform == "win32" else "vocab_analysis")
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_EXE

SAMPLE = (
    "1\tHello, world! I am learning C.\n"
    "2\tUPPER and lower 123, plus 中文!\n"
    "3\t\n"
    "4\tdon't state-of-the-art abc123def 99Bottles\n"
    "5\tMixed CASE, 2026! A a Z z.\n"
    "6\t你好，世界！123 ---\n"
    "8\tTab\tseparated\twords stay intact.\n"
)

passed = 0
failed = 0


def check(name: str, condition: bool, details: str = "") -> None:
    global passed, failed
    if condition:
        passed += 1
        print(f"[PASS] {name}")
    else:
        failed += 1
        print(f"[FAIL] {name}")
        if details:
            print(details[:4000])


def run_session(lines: list[str]) -> tuple[int, str, str]:
    return run_payload(("\n".join(lines) + "\n").encode("utf-8"))


def run_payload(payload: bytes) -> tuple[int, str, str]:
    completed = subprocess.run(
        [str(EXE)],
        input=payload,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        cwd=str(ROOT),
        timeout=20,
    )
    out = completed.stdout.decode("utf-8", errors="replace").replace("\r\n", "\n")
    err = completed.stderr.decode("utf-8", errors="replace").replace("\r\n", "\n")
    return completed.returncode, out, err


def clean(name: str, code: int, out: str, err: str) -> None:
    check(f"{name}: exits normally", code == 0, f"exit={code}\n{out[-1200:]}\n{err}")
    check(f"{name}: stderr is empty", err == "", err)
    check(f"{name}: cleanup/end marker printed", "Program ended." in out)


def shown_ids(out: str) -> list[int]:
    return [int(v) for v in re.findall(r"Record \d+:\n  ID\s+: (\d+)", out)]


def fixture(name: str, content: bytes) -> str:
    path = TMP / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)
    return path.relative_to(ROOT).as_posix()


def test_load_display_statistics_and_round_trip() -> None:
    sample = fixture("sample.txt", SAMPLE.encode("utf-8"))
    saved = TMP / "saved.txt"
    saved_rel = saved.relative_to(ROOT).as_posix()
    code, out, err = run_session(["1", sample, "2", "8", "3", "2", "0", "10", saved_rel, "0"])
    # Note: the first "0" exits main before reaching 10, so save is tested separately.
    clean("load/display/statistics", code, out, err)
    check("sample loads seven records", "Loaded 7 record(s)" in out, out[-2500:])
    check("all seven IDs displayed in original order", shown_ids(out) == [1, 2, 3, 4, 5, 6, 8], str(shown_ids(out)))
    check("loaded records have recomputed metrics",
          "ID                 : 1\n  Text               : Hello, world! I am learning C.\n"
          "  Uppercase letters  : 3\n  Lowercase letters  : 19\n  Words              : 6" in out
          and "ID                 : 8\n  Text               : Tab\tseparated\twords stay intact.\n"
              "  Uppercase letters  : 1\n  Lowercase letters  : 26\n  Words              : 5" in out)
    check("Chinese and fullwidth characters preserved on display", "plus 中文!" in out and "你好，世界！123 ---" in out)
    check("summary from loaded records is correct",
          all(p in out for p in ["Records: 7", "Total uppercase letters: 17", "Total lowercase letters: 92",
                                 "Total letters: 109", "Total words: 30", "Average words per record: 4.29",
                                 "Record with the most words: #4 (9 words)"]))
    check("query after load returns ID 2 with metrics", "Record found:" in out and "ID                 : 2\n  Text               : UPPER and lower 123, plus 中文!\n"
          "  Uppercase letters  : 5\n  Lowercase letters  : 12\n  Words              : 4" in out)

    code, out, err = run_session(["1", sample, "10", saved_rel, "0"])
    clean("save loaded records", code, out, err)
    check("save reports seven records", "Saved 7 record(s)" in out, out[-1500:])
    check("saved bytes are canonical UTF-8/LF and round-trip identically", saved.exists() and saved.read_bytes() == SAMPLE.encode("utf-8"))

    code, out, err = run_session(["1", saved_rel, "8", "0"])
    clean("reload saved file", code, out, err)
    check("reload reports seven records and same totals", "Loaded 7 record(s)" in out
          and "Total uppercase letters: 17" in out and "Total lowercase letters: 92" in out and "Total words: 30" in out)


def test_full_edit_sort_save_reload() -> None:
    sample = fixture("flow_sample.txt", SAMPLE.encode("utf-8"))
    saved = TMP / "flow_saved.txt"
    saved_rel = saved.relative_to(ROOT).as_posix()
    lines = [
        "1", sample,
        "4", "New line: Hello 中文 123!",
        "6", "9", "ABC abc XYZ",
        "3", "9",
        "5", "9", "y",
        "7", "2", "D",
        "10", saved_rel,
        "0",
    ]
    code, out, err = run_session(lines)
    clean("full flow", code, out, err)
    check("add after loading assigns next ID 9", "Assigned record ID: 9" in out and "Record added successfully." in out)
    check("modify recomputes metrics after load", "Record updated successfully." in out and "Uppercase letters  : 6\n  Lowercase letters  : 3\n  Words              : 3" in out)
    check("modification visible to query", "ID                 : 9\n  Text               : ABC abc XYZ\n"
          "  Uppercase letters  : 6\n  Lowercase letters  : 3\n  Words              : 3" in out)
    check("delete after load succeeds", "Record with ID 9 was deleted successfully." in out)
    sorted_part = out[out.find("Records sorted successfully."):]
    check("sort after load: stable descending word-count order", shown_ids(sorted_part) == [4, 1, 5, 8, 2, 3, 6], str(shown_ids(sorted_part)))
    check("save occurs after sorting and reports seven", "Saved 7 record(s)" in out)
    expected_saved = (
        "4\tdon't state-of-the-art abc123def 99Bottles\n"
        "1\tHello, world! I am learning C.\n"
        "5\tMixed CASE, 2026! A a Z z.\n"
        "8\tTab\tseparated\twords stay intact.\n"
        "2\tUPPER and lower 123, plus 中文!\n"
        "3\t\n"
        "6\t你好，世界！123 ---\n"
    ).encode("utf-8")
    check("saved file follows current sorted order and canonical format", saved.exists() and saved.read_bytes() == expected_saved)

    code, out, err = run_session(["1", saved_rel, "2", "8", "0"])
    clean("reload flow result", code, out, err)
    check("reload keeps sorted order, metrics and totals", shown_ids(out) == [4, 1, 5, 8, 2, 3, 6]
          and "Total uppercase letters: 17" in out and "Total lowercase letters: 92" in out and "Total words: 30" in out)


def test_cancel_and_io_failures() -> None:
    sample = fixture("cancel_sample.txt", SAMPLE.encode("utf-8"))
    code, out, err = run_session(["1", "", "10", "", "0"])
    clean("cancelled paths", code, out, err)
    check("empty input path cancels load", "Load cancelled." in out)
    check("empty output path cancels save", "Save cancelled." in out)
    check("cancelled load leaves zero records", "Records in memory: 0" in out)

    missing = (TMP / "missing.txt").relative_to(ROOT).as_posix()
    code, out, err = run_session(["1", missing, "0"])
    clean("missing input", code, out, err)
    check("missing input reports open failure", "Load failed: could not open the file." in out)

    bad_dir = (TMP / "no_such_dir" / "out.txt").relative_to(ROOT).as_posix()
    code, out, err = run_session(["1", sample, "10", bad_dir, "0"])
    clean("unwritable output", code, out, err)
    check("save to missing directory reports failure", "Save failed: could not open the file." in out)

    code, out, err = run_payload(b"1")
    check("EOF at input path exits normally", code == 0 and err == "" and "Input closed. Exiting." in out and "Program ended." in out, f"exit={code}\n{out[-1000:]}\n{err}")
    code, out, err = run_payload("4\nKeep in memory\n10".encode("utf-8"))
    check("EOF at output path exits without saving", code == 0 and err == "" and "Record added successfully." in out and "Input closed. Exiting." in out and "Saved " not in out, f"exit={code}\n{out[-1000:]}\n{err}")

    code, out, err = run_session(["4", "Keep in memory", "10", bad_dir, "0"])
    clean("failed save keeps data", code, out, err)
    check("failed save does not claim success", "Saved " not in out)


def test_malformed_files_preserve_existing_data() -> None:
    sample = fixture("valid_for_error.txt", SAMPLE.encode("utf-8"))
    bad_cases = [
        ("empty_line.txt", b"1\tok\n\n2\tbad\n", "invalid data format at line 2"),
        ("missing_tab.txt", b"1 no tab\n", "invalid data format at line 1"),
        ("zero_id.txt", b"0\tzero\n", "invalid data format at line 1"),
        ("negative_id.txt", b"-3\tnegative\n", "invalid data format at line 1"),
        ("junk_id.txt", b"12x\tbad\n", "invalid data format at line 1"),
        ("overflow_id.txt", b"2147483648\ttoo large\n", "invalid data format at line 1"),
        ("duplicate_id.txt", b"5\tfirst\n6\tsecond\n5\tthird\n", "duplicate record ID at line 3"),
        ("embedded_nul.txt", b"1\tabc\x00def\n", "invalid data format at line 1"),
    ]
    for fname, content, expected in bad_cases:
        bad = fixture(fname, content)
        code, out, err = run_session(["1", sample, "1", bad, "3", "2", "0", "0"])
        clean("reject " + fname, code, out, err)
        check("reject " + fname + ": exact error with line number", f"Load failed: {expected}" in out, out[out.find("Load failed"):out.find("Load failed") + 300] if "Load failed" in out else out[-1500:])
        check("reject " + fname + ": old data survives", "Existing data was kept unchanged." in out and "Record found:" in out and "UPPER and lower 123, plus 中文!" in out)


def test_encodings_long_lines_and_unicode_paths() -> None:
    crlf = fixture("crlf_no_final.txt", "7\tFirst\r\n10\tSecond without final newline".encode("utf-8"))
    code, out, err = run_session(["1", crlf, "2", "8", "0"])
    clean("CRLF and no final newline", code, out, err)
    check("CRLF stripped and final unterminated line loaded", "Loaded 2 record(s)" in out and "First\n" in out and "Second without final newline" in out and "\r" not in out)
    check("CRLF file metrics computed", "Records: 2" in out and "Total words: 5" in out)

    long_text = "A" * 5000 + " " + "z" * 5000
    long_file = fixture("long_line.txt", f"2147483647\t{long_text}\n".encode("ascii"))
    saved_long = TMP / "long_saved.txt"
    saved_rel = saved_long.relative_to(ROOT).as_posix()
    code, out, err = run_session(["1", long_file, "2", "8", "10", saved_rel, "0"])
    clean("long line", code, out, err)
    check("over-5000-byte line loaded intact", "Loaded 1 record(s)" in out and long_text in out)
    check("long-line metrics exact", "Total uppercase letters: 5000" in out and "Total lowercase letters: 5000" in out and "Total words: 2" in out)
    check("long line saved byte-for-byte", saved_long.exists() and saved_long.read_bytes() == f"2147483647\t{long_text}\n".encode("ascii"))

    spaced_dir = TMP / "folder with spaces"
    spaced_dir.mkdir(parents=True, exist_ok=True)
    spaced_path = spaced_dir / "输出 文件.txt"
    spaced_path.write_bytes(SAMPLE.encode("utf-8"))
    spaced_rel = spaced_path.relative_to(ROOT).as_posix()
    out_path = spaced_dir / "保存 结果.txt"
    out_rel = out_path.relative_to(ROOT).as_posix()
    code, out, err = run_session(["1", f'"{spaced_rel}"', "10", f'"{out_rel}"', "0"])
    clean("quoted Unicode paths", code, out, err)
    check("quoted Chinese/space paths load and save seven records", "Loaded 7 record(s)" in out and "Saved 7 record(s)" in out and out_path.exists())
    check("Unicode output path round-trip bytes", out_path.exists() and out_path.read_bytes() == SAMPLE.encode("utf-8"))


def main() -> int:
    if not EXE.exists():
        print(f"Executable not found: {EXE}")
        print("Build all six .c files first.")
        return 2
    if TMP.exists():
        shutil.rmtree(TMP)
    TMP.mkdir(parents=True)

    test_load_display_statistics_and_round_trip()
    test_full_edit_sort_save_reload()
    test_cancel_and_io_failures()
    test_malformed_files_preserve_existing_data()
    test_encodings_long_lines_and_unicode_paths()

    print(f"\nSummary: {passed} passed, {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
