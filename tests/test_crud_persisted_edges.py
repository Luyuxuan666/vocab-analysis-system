#!/usr/bin/env python3
"""Persistence-boundary checks for member D's CRUD menus on the merged program.

Usage:
    python tests/test_crud_persisted_edges.py [path-to-built-program]

These sessions load real data files, use menu options 2-6, save to another
file and reload it. Only the Python standard library is used.
"""

from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TMP = ROOT / "build" / "test_crud_persisted_edges_tmp"
DEFAULT_EXE = ROOT / "build" / ("vocab_analysis.exe" if sys.platform == "win32" else "vocab_analysis")
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_EXE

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
            print(details[:5000])


def run_session(lines: list[str]) -> tuple[int, str, str]:
    payload = ("\n".join(lines) + "\n").encode("utf-8")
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


def clean_exit(name: str, code: int, out: str, err: str) -> None:
    check(f"{name}: exits normally", code == 0, f"exit={code}\n{out[-1800:]}\n{err}")
    check(f"{name}: stderr is empty", err == "", err)
    check(f"{name}: program-end marker is present", "Program ended." in out)


def shown_ids(out: str) -> list[int]:
    return [int(value) for value in re.findall(r"Record \d+:\n  ID\s+: (\d+)", out)]


def fixture(name: str, content: bytes) -> tuple[Path, str]:
    path = TMP / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)
    return path, path.relative_to(ROOT).as_posix()


def summary_block(out: str) -> str:
    return out.rsplit("--- Statistics Summary ---", 1)[-1]


def test_max_id_guard_after_load() -> None:
    content = b"2147483647\tUpper lower 123\n"
    source, source_rel = fixture("max_id.txt", content)
    saved = TMP / "max_id_saved.txt"
    code, out, err = run_session(
        ["1", source_rel, "4", "2", "8", "10", saved.relative_to(ROOT).as_posix(), "0"]
    )
    clean_exit("max-ID load", code, out, err)
    check("max-ID load: the file's single record loads", "Loaded 1 record(s)" in out, out)
    check(
        "max-ID load: add is refused before asking for text",
        "Cannot add a record: the ID range is exhausted." in out
        and "Assigned record ID:" not in out
        and "Record added successfully." not in out,
        out,
    )
    check("max-ID load: list still has only INT_MAX", shown_ids(out) == [2147483647], str(shown_ids(out)))
    check(
        "max-ID load: the record keeps its original text and metrics",
        "Text               : Upper lower 123" in out
        and "Uppercase letters  : 1" in out
        and "Lowercase letters  : 9" in out
        and "Words              : 2" in out,
        out,
    )
    check("max-ID load: saving reports one record", "Saved 1 record(s)" in out)
    check("max-ID load: saved bytes equal the original canonical file", saved.exists() and saved.read_bytes() == content)


def test_whitespace_tabs_and_dynamic_growth_survive_roundtrip() -> None:
    sample = (
        "5\t  leading and trailing  \n"
        "9\tTab\tinside\textra\n"
        "12\t\n"
    ).encode("utf-8")
    source, source_rel = fixture("whitespace_source.txt", sample)
    saved = TMP / "whitespace_saved.txt"
    saved_rel = saved.relative_to(ROOT).as_posix()
    long_text = "  " + ("a" * 140) + "\t" + ("B" * 3) + "  "
    code, out, err = run_session(
        ["1", source_rel, "2", "6", "5", "  Aa\tbb  ", "4", long_text, "10", saved_rel, "0"]
    )
    clean_exit("whitespace round-trip", code, out, err)
    check("whitespace round-trip: three original records load", "Loaded 3 record(s)" in out and shown_ids(out) == [5, 9, 12], out)
    check(
        "whitespace round-trip: original leading/trailing spaces and inner tabs show intact",
        "Text               :   leading and trailing  " in out
        and "Text               : Tab\tinside\textra" in out,
        out,
    )
    check(
        "whitespace round-trip: modifying loaded record recalculates mixed-case counts",
        "Record updated successfully." in out
        and "Text               :   Aa\tbb  " in out
        and "Uppercase letters  : 1" in out
        and "Lowercase letters  : 3" in out
        and "Words              : 2" in out,
        out,
    )
    check(
        "whitespace round-trip: add after max loaded ID 12 allocates 13",
        "Assigned record ID: 13" in out and "Record added successfully." in out,
        out,
    )
    check(
        "whitespace round-trip: long text over stdin is fully counted",
        "Uppercase letters  : 3" in out
        and "Lowercase letters  : 140" in out
        and "Words              : 2" in out
        and long_text in out,
        out,
    )
    expected = (
        "5\t  Aa\tbb  \n"
        "9\tTab\tinside\textra\n"
        "12\t\n"
        "13\t" + long_text + "\n"
    ).encode("utf-8")
    check("whitespace round-trip: save preserves spaces, tabs, empty text and order byte-for-byte", saved.exists() and saved.read_bytes() == expected, repr(saved.read_bytes()) if saved.exists() else "missing")

    code, out, err = run_session(["1", saved_rel, "3", "5", "3", "13", "8", "2", "0"])
    clean_exit("whitespace reload", code, out, err)
    check("whitespace reload: four records come back", "Loaded 4 record(s)" in out and shown_ids(out) == [5, 9, 12, 13], out)
    check(
        "whitespace reload: modified record retains exact whitespace and metrics",
        "Record found:\n  ID                 : 5\n  Text               :   Aa\tbb  \n"
        "  Uppercase letters  : 1\n  Lowercase letters  : 3\n  Words              : 2" in out,
        out,
    )
    check(
        "whitespace reload: long added record is complete and metrics match",
        f"Record found:\n  ID                 : 13\n  Text               : {long_text}\n"
        "  Uppercase letters  : 3\n  Lowercase letters  : 140\n  Words              : 2" in out,
        out,
    )
    summary = summary_block(out)
    for expected_line in [
        "Records: 4",
        "Total uppercase letters: 5",
        "Total lowercase letters: 156",
        "Total letters: 161",
        "Total words: 7",
        "Average words per record: 1.75",
        "Record with the most words: #9 (3 words)",
    ]:
        check(f"whitespace reload: summary uses persisted values ({expected_line})", expected_line in summary, summary)


def test_declined_then_confirmed_delete_persists() -> None:
    original = b"4\tAlpha\n8\tBeta\n6\tGamma\n"
    source, source_rel = fixture("delete_source.txt", original)
    saved = TMP / "delete_saved.txt"
    saved_rel = saved.relative_to(ROOT).as_posix()
    code, out, err = run_session(
        ["1", source_rel, "5", "4", "n", "5", "8", "maybe", "y", "2", "10", saved_rel, "0"]
    )
    clean_exit("delete persistence", code, out, err)
    check("delete persistence: loaded three records", "Loaded 3 record(s)" in out)
    check("delete persistence: declining n prints cancellation", out.count("Delete cancelled. No changes were made.") == 1, out)
    check("delete persistence: invalid confirmation is rejected before y", out.count("Invalid confirmation.") == 1, out)
    check(
        "delete persistence: only the confirmed record is removed",
        "Record with ID 8 was deleted successfully." in out
        and "Records remaining: 2." in out
        and out.count("deleted successfully") == 1,
        out,
    )
    check("delete persistence: memory order after removal is 4 then 6", shown_ids(out) == [4, 6], str(shown_ids(out)))
    expected = b"4\tAlpha\n6\tGamma\n"
    check("delete persistence: saved file omits only ID 8 and preserves remaining bytes", saved.exists() and saved.read_bytes() == expected)
    check("delete persistence: original source file is not modified by in-memory deletion", source.read_bytes() == original)

    code, out, err = run_session(["1", saved_rel, "3", "8", "2", "0"])
    clean_exit("delete reload", code, out, err)
    check("delete reload: two records return", "Loaded 2 record(s)" in out and shown_ids(out) == [4, 6], out)
    check("delete reload: removed ID 8 remains absent", "No record found with ID 8." in out, out)
    check("delete reload: surviving text Alpha and Gamma is intact", "Text               : Alpha" in out and "Text               : Gamma" in out, out)


def test_in_memory_changes_do_not_auto_save() -> None:
    original = b"1\tOriginal one\n2\tOriginal two\n"
    source, source_rel = fixture("unsaved_source.txt", original)
    code, out, err = run_session(
        ["1", source_rel, "6", "1", "Changed in memory", "4", "Added in memory", "5", "2", "y", "0"]
    )
    clean_exit("no auto-save", code, out, err)
    check(
        "no auto-save: modify, add and delete all report success",
        "Record updated successfully." in out
        and "Record added successfully." in out
        and "Record with ID 2 was deleted successfully." in out,
        out,
    )
    check("no auto-save: source file remains byte-for-byte unchanged", source.read_bytes() == original)
    code, out, err = run_session(["1", source_rel, "2", "0"])
    clean_exit("no auto-save reload", code, out, err)
    check(
        "no auto-save: next run sees original records, not unsaved memory state",
        "Loaded 2 record(s)" in out
        and shown_ids(out) == [1, 2]
        and "Text               : Original one" in out
        and "Text               : Original two" in out
        and "Changed in memory" not in out
        and "Added in memory" not in out,
        out,
    )


def main() -> int:
    if not EXE.exists():
        print(f"Executable not found: {EXE}")
        return 2
    if TMP.exists():
        shutil.rmtree(TMP)
    TMP.mkdir(parents=True)
    try:
        test_max_id_guard_after_load()
        test_whitespace_tabs_and_dynamic_growth_survive_roundtrip()
        test_declined_then_confirmed_delete_persists()
        test_in_memory_changes_do_not_auto_save()
    finally:
        shutil.rmtree(TMP, ignore_errors=True)

    print(f"\nSummary: {passed} passed, {failed} failed")
    return 0 if passed > 0 and failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
