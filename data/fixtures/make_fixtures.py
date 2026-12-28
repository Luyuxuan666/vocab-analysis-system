# -*- coding: utf-8 -*-
"""Regenerate the data-format fixtures for the word statistics project.

Run from the repository root:
    python data/fixtures/make_fixtures.py

All fixtures are written as raw bytes so that CR, LF, TAB and NUL are exact.
"""
from pathlib import Path

HERE = Path(__file__).resolve().parent


def write_bytes(name, data):
    (HERE / name).write_bytes(data)


def main():
    # Normal and boundary fixtures
    write_bytes("valid_basic.txt",
                b"1\tHello, world!\n"
                b"2\tABC abc 123\n"
                b"8\tTab\tseparated\n")
    write_bytes("valid_crlf_no_final_lf.txt",
                b"1\tHello\r\n"
                b"2\tWorld")
    write_bytes("valid_empty_text.txt", b"3\t\n")
    write_bytes("valid_extra_tabs.txt", b"8\ta\tb\tc\n")
    write_bytes("valid_leading_zero.txt", b"0007\tx\n")
    write_bytes("valid_max_id.txt", b"2147483647\tx\n")
    write_bytes("valid_long_line.txt",
                b"1\t" + b"a" * 5000 + b" " + b"z" * 5000 + b"\n")
    write_bytes("valid_empty_file.txt", b"")
    write_bytes("valid_trailing_spaces.txt", b"1\tabc   \n")
    write_bytes("valid_cr_in_text.txt", b"1\ta\rb\n")

    # Invalid fixtures
    write_bytes("invalid_blank_line.txt", b"1\tok\n\n2\tbad\n")
    write_bytes("invalid_missing_tab.txt", b"1 hello\n")
    write_bytes("invalid_id_zero.txt", b"0\tx\n")
    write_bytes("invalid_id_negative.txt", b"-3\tx\n")
    write_bytes("invalid_id_text.txt", b"12x\tx\n")
    write_bytes("invalid_id_overflow.txt", b"2147483648\tx\n")
    write_bytes("invalid_duplicate.txt", b"1\ta\n0001\tb\n")
    write_bytes("invalid_leading_space.txt", b" 1\tx\n")
    write_bytes("invalid_cr_only_line.txt", b"\r\n")
    write_bytes("invalid_embedded_nul.bin", b"1\tabc\x00def\n")

    print("fixtures written to", HERE)


if __name__ == "__main__":
    main()
