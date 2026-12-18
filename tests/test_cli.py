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
            for source, message in [
                ("fn ok() {}\nfn f() { let x = 1\n}", "Parser error: expected SEMICOLON, got RBRACE at 3:1"),
                ("fn f() { 1 < 2 == 3 }", "Parser error: comparison operators cannot be chained at 1:16"),
                ("fn f() { 18446744073709551616 }", "Parser error: integer literal out of range at 1:10"),
                ("fn f() { @ }", "Lexer error: illegal character '@' at 1:10"),
            ]:
                with self.subTest(source=source):
                    path.write_text(source, encoding="utf-8")
                    result = run_gibc("--ast", path)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertEqual(result.stdout, "")
                    self.assertEqual(result.stderr, f"{path}: {message}\n")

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
        self.assertIn("Gibberish language", help_result.stdout)
        self.assertIn("Gibberish source file", help_result.stdout)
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
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(path.name, result.stderr)
            self.assertIn("Lexer error: illegal character '@' at 2:3", result.stderr)
            self.assertEqual(result.stdout, "")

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
                    self.assertNotEqual(result.returncode, 0)
                    self.assertIn("invalid UTF-8 at 1:10", result.stderr)
                    self.assertEqual(result.stdout, "")


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        GIBC = Path(sys.argv.pop(1)).resolve()
    unittest.main()
