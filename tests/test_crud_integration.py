#!/usr/bin/env python3
"""End-to-end checks for member D's query/add/delete/modify menus.

Usage:
    python tests/test_crud_integration.py [path-to-built-program]

Only the Python standard library is used. The script starts the real console
program, feeds interactive sessions through stdin and checks stdout, stderr and
the exit code.
"""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_EXE = ROOT / "build" / ("vocab_analysis.exe" if sys.platform == "win32" else "vocab_analysis")
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_EXE

passed = 0
failed = 0

FOUR_RECORDS = [
    "4", "Hello, world! 123",
    "4", "don't STOP_123abc 中国ＡＢＣ",
    "4", "",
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
            print(details[:5000])


def run_session(lines: list[str]) -> tuple[int, str, str]:
    payload = ("\n".join(lines) + "\n").encode("utf-8")
    return run_payload(payload)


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


def shown_ids(output: str) -> list[int]:
    return [int(value) for value in re.findall(r"Record \d+:\n  ID\s+: (\d+)", output)]


def clean_exit(name: str, code: int, out: str, err: str) -> None:
    check(f"{name}: exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check(f"{name}: stderr is empty", err == "", err)
    check(f"{name}: releases records and prints end marker", "Program ended." in out)


def test_empty_states() -> None:
    code, out, err = run_session(["2", "3", "5", "6", "0"])
    clean_exit("empty states", code, out, err)
    check(
        "empty states: display/query/delete/modify each explain the empty list",
        out.count("No records found. The list is empty.") == 4,
        out,
    )
    check(
        "empty states: no implemented CRUD option falls back to not-integrated text",
        "not available yet" not in out,
        out,
    )
    check("empty states: no confirmation is requested for empty delete", "Delete this record?" not in out)
    check("empty states: no new-text prompt is requested for empty modify", "Enter the new text" not in out)


def test_add_and_query() -> None:
    invalid_long_id = "1" * 300
    lines = FOUR_RECORDS + [
        "2",
        "3", "2",
        "3", "99",
        "3", "3",
        "3", "abc", "-3", "2abc", "99999999999999999999", invalid_long_id, "0",
        "0",
    ]
    code, out, err = run_session(lines)
    clean_exit("add/query", code, out, err)
    check("add/query: all four add operations succeed", out.count("Record added successfully.") == 4)
    assigned = [int(x) for x in re.findall(r"Assigned record ID: (\d+)", out)]
    check("add/query: automatic IDs are sequential 1 through 4", assigned == [1, 2, 3, 4], str(assigned))
    check("add/query: show-all reports four records", "Record List (total: 4)" in out)
    check("add/query: show-all preserves insertion order", shown_ids(out) == [1, 2, 3, 4], str(shown_ids(out)))
    check("add/query: two existing-ID queries print a found heading", out.count("Record found:") == 2)
    check(
        "add/query: added record two keeps original text and recomputed metrics",
        "ID                 : 2\n  Text               : don't STOP_123abc 中国ＡＢＣ\n"
        "  Uppercase letters  : 4\n  Lowercase letters  : 7\n  Words              : 4" in out,
        out,
    )
    check(
        "add/query: empty text is stored as a valid record with zero metrics",
        "ID                 : 3\n  Text               : \n  Uppercase letters  : 0\n"
        "  Lowercase letters  : 0\n  Words              : 0" in out,
        out,
    )
    check("add/query: absent ID 99 gets an explicit not-found message", "No record found with ID 99." in out)
    check("add/query: five malformed IDs are rejected and re-prompted", out.count("Invalid ID.") == 5)
    check("add/query: overlong digit line is rejected as a whole", out.count("Invalid ID.") == 5)
    check("add/query: entering zero cancels query", "Query cancelled." in out)
    check("add/query: malformed query never prints record data", out.count("Record found:") == 2)


def test_modify_and_statistics() -> None:
    lines = FOUR_RECORDS + [
        "6", "1", "New Text 42, 中文!",
        "3", "1",
        "6", "3", "replacement for empty",
        "6", "4", "",
        "6", "abc", "0",
        "6", "99",
        "2",
        "3", "2",
        "8",
        "0",
    ]
    code, out, err = run_session(lines)
    clean_exit("modify/statistics", code, out, err)
    check("modify/statistics: three replacements succeed", out.count("Record updated successfully.") == 3)
    check("modify/statistics: each successful replacement shows old record first", out.count("Current record:") == 3)
    check(
        "modify/statistics: replaced record shows new text and recomputed metrics",
        "ID                 : 1\n  Text               : New Text 42, 中文!\n"
        "  Uppercase letters  : 2\n  Lowercase letters  : 5\n  Words              : 2" in out,
        out,
    )
    check(
        "modify/statistics: replacing empty text updates all three metrics",
        "ID                 : 3\n  Text               : replacement for empty\n"
        "  Uppercase letters  : 0\n  Lowercase letters  : 19\n  Words              : 3" in out,
        out,
    )
    check("modify/statistics: one malformed ID is rejected", out.count("Invalid ID.") == 1)
    check("modify/statistics: zero cancels modification", "Modify cancelled. No changes were made." in out)
    check("modify/statistics: missing ID 99 is reported", "No record found with ID 99." in out)
    check(
        "modify/statistics: modification preserves ID order",
        shown_ids(out) == [1, 2, 3, 4],
        str(shown_ids(out)),
    )
    check(
        "modify/statistics: unrelated record keeps original metrics",
        "Record found:\n  ID                 : 2\n  Text               : don't STOP_123abc 中国ＡＢＣ\n"
        "  Uppercase letters  : 4\n  Lowercase letters  : 7\n  Words              : 4" in out,
        out,
    )
    summary = out.rsplit("--- Statistics Summary ---", 1)[-1]
    for expected in [
        "Records: 4",
        "Total uppercase letters: 6",
        "Total lowercase letters: 31",
        "Total letters: 37",
        "Total words: 9",
        "Average words per record: 2.25",
        "Record with the most words: #2 (4 words)",
    ]:
        check(f"modify/statistics: summary reflects updated record values ({expected})", expected in summary, summary)


def test_delete_flow() -> None:
    lines = FOUR_RECORDS + [
        "5", "2", "maybe", "n",
        "2",
        "5", "2", "Y",
        "5", "99",
        "5", "2", "y",
        "3", "2",
        "2",
        "5", "1", "y",
        "5", "4", "y",
        "2",
        "5", "3", "Y",
        "2",
        "0",
    ]
    code, out, err = run_session(lines)
    clean_exit("delete flow", code, out, err)
    check("delete flow: invalid confirmation is rejected once", out.count("Invalid confirmation.") == 1)
    check(
        "delete flow: one declined confirmation preserves the record",
        out.count("Delete cancelled. No changes were made.") == 1,
    )
    check("delete flow: middle ID 2 is deleted exactly once", out.count("Record with ID 2 was deleted successfully.") == 1)
    check("delete flow: head ID 1 is deleted successfully", "Record with ID 1 was deleted successfully." in out)
    check("delete flow: tail ID 4 is deleted successfully", "Record with ID 4 was deleted successfully." in out)
    check("delete flow: final ID 3 empties the list", "Record with ID 3 was deleted successfully." in out)
    for remaining in (3, 2, 1, 0):
        check(
            f"delete flow: successful removal reports {remaining} remaining",
            f"Records remaining: {remaining}." in out,
        )
    check("delete flow: absent ID 99 is reported", "No record found with ID 99." in out)
    check("delete flow: re-deleting removed ID 2 is reported", out.count("No record found with ID 2.") == 2, out)
    check(
        "delete flow: canceled then sequential deletions preserve remaining order",
        shown_ids(out) == [1, 2, 3, 4, 1, 3, 4, 3],
        str(shown_ids(out)),
    )
    check("delete flow: list becomes empty after deleting last record", "No records found. The list is empty." in out)
    check("delete flow: no duplicate success count for declined deletion", out.count("deleted successfully") == 4)


def test_auto_id_after_gap() -> None:
    lines = [
        "4", "one", "4", "two", "4", "three",
        "5", "2", "y",
        "4", "new tail",
        "3", "4",
        "2",
        "0",
    ]
    code, out, err = run_session(lines)
    clean_exit("ID after gap", code, out, err)
    assigned = [int(x) for x in re.findall(r"Assigned record ID: (\d+)", out)]
    check("ID after gap: next ID uses current maximum rather than filling the gap", assigned == [1, 2, 3, 4], str(assigned))
    check("ID after gap: new record is found under ID 4 with its metrics", "Text               : new tail" in out and "Lowercase letters  : 7" in out, out)
    check("ID after gap: order after insertion is 1, 3, 4", shown_ids(out) == [1, 3, 4], str(shown_ids(out)))


def test_long_text() -> None:
    long_text = "a" * 300 + " " + "BBBB"
    lines = ["4", long_text, "3", "1", "0"]
    code, out, err = run_session(lines)
    clean_exit("long text", code, out, err)
    check("long text: add succeeds", "Record added successfully." in out)
    check("long text: no truncation through actual stdin", ("Text               : " + long_text) in out)
    check("long text: metrics use all characters", "Uppercase letters  : 4" in out and "Lowercase letters  : 300" in out and "Words              : 2" in out)
    check(
        "long text: query returns exactly one complete record",
        out.count("Record found:") == 1
        and out.count("Text               : " + long_text) == 2,
        out,
    )


def test_crlf_and_whitespace() -> None:
    payload = ("\r\n".join(["4", "   spaced text  ", "6", "1", "  two  ", "3", "1", "0"]) + "\r\n").encode("utf-8")
    code, out, err = run_payload(payload)
    clean_exit("CRLF/whitespace", code, out, err)
    check("CRLF/whitespace: add strips CRLF but preserves meaningful spaces", "Text               :    spaced text  \n" in out, out)
    check("CRLF/whitespace: add counts lowercase words correctly", "Lowercase letters  : 10" in out and "Words              : 2" in out)
    check("CRLF/whitespace: replacement preserves surrounding spaces", "Text               :   two  \n" in out, out)
    check("CRLF/whitespace: replacement recomputes lowercase count", "Lowercase letters  : 3" in out and "Words              : 1" in out)


def test_eof_paths() -> None:
    code, out, err = run_payload("4\nfinal line without newline".encode("utf-8"))
    check("EOF final add: exits normally", code == 0, f"exit={code}\n{out}\n{err}")
    check("EOF final add: no stderr output", err == "", err)
    check("EOF final add: final unterminated line is accepted and analyzed", "Record added successfully." in out and "Text               : final line without newline" in out and "Lowercase letters  : 23" in out and "Words              : 4" in out, out)
    check("EOF final add: program recognizes closed input after command", "Input closed. Exiting." in out and "Program ended." in out)

    code, out, err = run_session(["4"])
    clean_exit("EOF at add text", code, out, err)
    check("EOF at add text: announced record is not created", "Assigned record ID: 1" in out and "Record added successfully." not in out)

    code, out, err = run_session(["4", "pending delete", "5", "1"])
    clean_exit("EOF at delete confirmation", code, out, err)
    check("EOF at delete confirmation: preview appears but deletion is not performed", "Record to delete:" in out and "deleted successfully" not in out and "Records remaining:" not in out, out)

    code, out, err = run_session(["4", "Keep this", "6", "1"])
    clean_exit("EOF at replacement text", code, out, err)
    check("EOF at replacement text: old record is shown but not updated", "Current record:" in out and "Record updated successfully." not in out, out)

    code, out, err = run_session(["4", "Keep this", "6", "abc", "0", "3", "1", "0"])
    clean_exit("modify cancel", code, out, err)
    check("modify cancel: invalid ID then zero preserves original text", out.count("Invalid ID.") == 1 and "Modify cancelled. No changes were made." in out and "Text               : Keep this" in out and "Lowercase letters  : 7" in out, out)


def main() -> int:
    if not EXE.exists():
        print(f"Executable not found: {EXE}")
        return 2

    print(f"Testing CRUD member interface: {EXE}")
    test_empty_states()
    test_add_and_query()
    test_modify_and_statistics()
    test_delete_flow()
    test_auto_id_after_gap()
    test_long_text()
    test_crlf_and_whitespace()
    test_eof_paths()

    print(f"\nSummary: {passed} passed, {failed} failed")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
