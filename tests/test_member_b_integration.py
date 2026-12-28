#!/usr/bin/env python3
"""End-to-end checks for member B menus against the integrated console program.

Usage:
    python tests/test_member_b_integration.py [path-to-built-program]

The script only uses the Python standard library. It feeds full interactive
sessions through stdin and checks the program's stdout, stderr and exit code.
"""

from __future__ import annotations

import re
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_EXE = ROOT / "build" / ("vocab_analysis.exe" if sys.platform == "win32" else "vocab_analysis")
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_EXE

passed = 0
failed = 0

ADD_RECORDS = [
    "4", "banana Apple 42",
    "4", "Hello, world!",
    "4", "ABC abc xyz",
    "4", "",
    "4", "don't STOP_123abc 中国ＡＢＣ",
    "4", "A B C",
]


def check(name: str, condition: bool, details: str = "") -> None:
    global passed, failed
    if condition:
        passed += 1
        print(f"[PASS] {name}")
    else:
        failed += 1
        print(f"[FAIL] {name}")
        if details:
            print(details)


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


def shown_ids(output: str) -> list[int]:
    """Read IDs in the order of crud_show_all's Record blocks."""
    return [int(value) for value in re.findall(r"Record \d+:\n  ID\s+: (\d+)", output)]


def summary_block(output: str) -> str:
    return output.rsplit("--- Statistics Summary ---", 1)[1]


def test_sort_words_descending() -> None:
    code, out, err = run_session(ADD_RECORDS + ["2", "7", "2", "D", "0"])

    check("descending session exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("descending session has no stderr output", err == "", err)
    check("all six add operations succeed", out.count("Record added successfully.") == 6)
    check(
        "new records receive sequential IDs 1 through 6",
        [int(x) for x in re.findall(r"Assigned record ID: (\d+)", out)] == [1, 2, 3, 4, 5, 6],
    )
    check(
        "show-all preserves insertion order before sorting",
        shown_ids(out)[:6] == [1, 2, 3, 4, 5, 6],
    )
    check("word-count sort reports success", out.count("Records sorted successfully.") == 1)
    check(
        "word-count descending order is 5,3,6,1,2,4",
        shown_ids(out)[6:] == [5, 3, 6, 1, 2, 4],
    )
    check(
        "equal word counts keep their previous relative order",
        shown_ids(out)[6:] == [5, 3, 6, 1, 2, 4],
    )
    check("mixed Chinese/full-width text reaches display unchanged", "中国ＡＢＣ" in out)
    check(
        "added record kept its computed metrics",
        "ID                 : 5\n  Text               : don't STOP_123abc 中国ＡＢＣ\n"
        "  Uppercase letters  : 4\n  Lowercase letters  : 7\n  Words              : 4" in out,
    )
    check("program releases memory and exits after sorting", "Program ended." in out)


def test_sort_lower_ascending() -> None:
    code, out, err = run_session(ADD_RECORDS + ["7", "4", "A", "0"])

    check("lowercase ascending session exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("lowercase ascending session has no stderr output", err == "", err)
    check("lowercase ascending sort reports success", out.count("Records sorted successfully.") == 1)
    check(
        "lowercase ascending order is 4,6,3,5,2,1",
        shown_ids(out) == [4, 6, 3, 5, 2, 1],
    )


def check_summary_values(block: str, *, records: int, upper: int, lower: int,
                         letters: int, words: int, average: str, max_id: int,
                         max_words: int) -> None:
    expected = [
        f"Records: {records}",
        f"Total uppercase letters: {upper}",
        f"Total lowercase letters: {lower}",
        f"Total letters: {letters}",
        f"Total words: {words}",
        f"Average words per record: {average}",
        f"Record with the most words: #{max_id} ({max_words} words)",
    ]
    check(
        f"summary prints expected values for {records} records",
        all(line in block for line in expected),
        block,
    )


def test_summary_and_delete_integration() -> None:
    code, out, err = run_session(ADD_RECORDS + ["8", "5", "2", "y", "2", "8", "0"])

    check("summary/delete session exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("summary/delete session has no stderr output", err == "", err)
    parts = out.split("--- Statistics Summary ---")
    check("summary is printed once before and once after deletion", len(parts) == 3)
    if len(parts) == 3:
        check_summary_values(
            parts[1], records=6, upper=12, lower=32, letters=44,
            words=14, average="2.33", max_id=5, max_words=4,
        )
        check(
            "delete reports the correct removed ID and remaining count",
            "Record with ID 2 was deleted successfully." in parts[1]
            and "Records remaining: 5." in parts[1],
            parts[1],
        )
        check_summary_values(
            parts[2], records=5, upper=11, lower=23, letters=34,
            words=12, average="2.40", max_id=5, max_words=4,
        )
    check("record list after deletion contains 1,3,4,5,6", shown_ids(out) == [1, 3, 4, 5, 6])
    check("program exits cleanly after deletion and summary", "Program ended." in out)


def test_eof_during_sort() -> None:
    code, out, err = run_session(["4", "one two", "7", "2"])

    check("EOF during sort exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("EOF during sort has no stderr output", err == "", err)
    check("sort command reports input closed", "Input closed; sort cancelled." in out)
    check("main program exits instead of looping at EOF", "Input closed. Exiting." in out and "Program ended." in out)


def test_loaded_sample_sort_summary_and_round_trip() -> None:
    sample = ROOT / "data" / "sample_text.txt"
    source_lines = sample.read_text(encoding="utf-8").splitlines()
    by_id = {int(line.split("\t", 1)[0]): line for line in source_lines}
    expected_order = [4, 1, 5, 8, 2, 3, 6]

    with tempfile.TemporaryDirectory(prefix="member_b_round_trip_") as tmp:
        saved = Path(tmp) / "sorted_records.txt"
        code, out, err = run_session(
            ["1", "data/sample_text.txt", "8", "7", "2", "D", "10", str(saved), "0"]
        )

        check("load/sort/save session exits normally", code == 0, f"exit={code}\n{out}\n{err}")
        check("load/sort/save session has no stderr output", err == "", err)
        check("sample file loads seven records", "Loaded 7 record(s)" in out)
        check(
            "sample loaded metrics are recomputed correctly",
            "Uppercase letters  : 3\n  Lowercase letters  : 19\n  Words              : 6" in out
            and "Uppercase letters  : 0\n  Lowercase letters  : 0\n  Words              : 0" in out
            and "Uppercase letters  : 1\n  Lowercase letters  : 26\n  Words              : 5" in out,
        )
        check_summary_values(
            summary_block(out), records=7, upper=17, lower=92, letters=109,
            words=30, average="4.29", max_id=4, max_words=9,
        )
        check("word-count descending sort succeeds", out.count("Records sorted successfully.") == 1)
        check(
            "loaded sample sorts stably to 4,1,5,8,2,3,6",
            shown_ids(out) == expected_order,
        )
        check(
            "save after sorting reports seven records",
            out.count("Saved 7 record(s)") == 1,
        )
        expected_bytes = "".join(by_id[record_id] + "\n" for record_id in expected_order).encode("utf-8")
        check(
            "saved bytes follow current sorted order and canonical LF format",
            saved.exists() and saved.read_bytes() == expected_bytes,
            repr(saved.read_bytes()) if saved.exists() else "saved file missing",
        )

        code, out, err = run_session(["1", str(saved), "2", "8", "0"])
        check("reloading saved file exits normally", code == 0, f"exit={code}\n{out}\n{err}")
        check("reloading saved file has no stderr output", err == "", err)
        check("saved file reloads seven records", "Loaded 7 record(s)" in out)
        check(
            "reloaded records keep sorted order 4,1,5,8,2,3,6",
            shown_ids(out) == expected_order,
        )
        check_summary_values(
            summary_block(out), records=7, upper=17, lower=92, letters=109,
            words=30, average="4.29", max_id=4, max_words=9,
        )


def test_loaded_sample_modify_recompute_summary_and_sort() -> None:
    code, out, err = run_session(
        ["1", "data/sample_text.txt", "6", "4", "ABC abc XYZ", "8", "7", "2", "D", "0"]
    )

    check("load/modify/sort session exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("load/modify/sort session has no stderr output", err == "", err)
    check(
        "modifying loaded record recomputes all three metrics through record_recompute",
        "Record updated successfully." in out
        and "Uppercase letters  : 6\n  Lowercase letters  : 3\n  Words              : 3" in out,
    )
    check_summary_values(
        summary_block(out), records=7, upper=22, lower=66, letters=88,
        words=24, average="3.43", max_id=1, max_words=6,
    )
    check(
        "sorting after modification reflects new word count and remains stable",
        shown_ids(out) == [1, 5, 8, 2, 4, 3, 6],
    )


def main() -> int:
    if not EXE.exists():
        print(f"Executable not found: {EXE}")
        return 2

    print(f"Testing integrated program: {EXE}")
    test_sort_words_descending()
    test_sort_lower_ascending()
    test_summary_and_delete_integration()
    test_eof_during_sort()
    test_loaded_sample_sort_summary_and_round_trip()
    test_loaded_sample_modify_recompute_summary_and_sort()

    print(f"\nSummary: {passed} passed, {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
