import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


TESTS = Path(__file__).resolve().parent
EXAMPLE = TESTS.parent / "examples" / "sum.gib"
GIBC = TESTS.parent / "build" / "gibc"


def run_gibc(*args):
    return subprocess.run(
        [str(GIBC), *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        encoding="utf-8", timeout=10,
    )


class CliTest(unittest.TestCase):
    def assert_diagnostic(self, result, path, line, column):
        self.assertEqual(result.returncode, 1, result.stderr)
        self.assertEqual(result.stdout, "")
        self.assertIn(str(path), result.stderr)
        self.assertRegex(result.stderr, rf"(?<!\d){line}:{column}(?!\d)")

    def test_tokens(self):
        expected = (TESTS / "sum.tokens").read_text(encoding="utf-8")
        for args in [("--tokens", EXAMPLE), (EXAMPLE,)]:
            with self.subTest(args=args):
                result = run_gibc(*args)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout, expected)
                self.assertEqual(result.stderr, "")

    def test_ast(self):
        result = run_gibc("--ast", EXAMPLE)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, (TESTS / "sum.ast").read_text(encoding="utf-8"))
        self.assertEqual(result.stderr, "")

    def test_ast_errors(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad source.gib"
            for source, line, column in [
                ("fn ok() {}\nfn f() { let x = 1\n}", 3, 1),
                ("fn f() { 1 < 2 == 3 }", 1, 16),
                ("fn f() { 18446744073709551616 }", 1, 10),
                ("fn f() { @ }", 1, 10),
            ]:
                with self.subTest(source=source):
                    path.write_text(source, encoding="utf-8")
                    result = run_gibc("--ast", path)
                    self.assert_diagnostic(result, path, line, column)

    def test_token_table(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "table.gib"
            path.write_bytes(b"// no tokens\n")
            result = run_gibc(path)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, "")

            result = run_gibc("--ast", path)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, "Program\n")

            source = 'x\n' + '\n' * 9998 + ' ' * 999 + '"你好\t🙂\r\n\\n\x00\x1b"'
            path.write_bytes(source.encode("utf-8"))
            result = run_gibc(path)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, (
                " Line   Col  Type            Lexeme\n"
                "-----  ----  --------------  ------\n"
                "    1     1  IDENTIFIER      x\n"
                '10000  1000  STRING_LITERAL  "你好\\t🙂\\r\\n\\n\\0\\x1B"\n'
            ))

    def test_arguments(self):
        help_result = run_gibc("--help")
        self.assertEqual(help_result.returncode, 0)
        self.assertIn("--tokens", help_result.stdout)
        self.assertIn("--ast", help_result.stdout)
        for args in [(), ("--unknown", EXAMPLE), (EXAMPLE, EXAMPLE), (TESTS / "missing.gib",),
                     ("--ast", "--tokens", EXAMPLE)]:
            with self.subTest(args=args):
                result = run_gibc(*args)
                self.assertNotEqual(result.returncode, 0)
                self.assertTrue(result.stderr)

    def test_lexer_error(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad source.gib"
            path.write_bytes(b"let x = 1;\r\n  @")
            result = run_gibc("--tokens", path)
            self.assert_diagnostic(result, path, 2, 3)

    def test_invalid_utf8(self):
        invalid = [
            b"\x80", b"\xc0\xaf", b"\xe0\x80\x80", b"\xed\xa0\x80",
            b"\xf0\x80\x80\x80", b"\xf4\x90\x80\x80", b"\xf0\x9f",
        ]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "invalid.gib"
            for data in invalid:
                with self.subTest(data=data):
                    path.write_bytes(b'let x = "' + data)
                    result = run_gibc(path)
                    self.assert_diagnostic(result, path, 1, 10)


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        GIBC = Path(sys.argv.pop(1)).resolve()
    unittest.main()
