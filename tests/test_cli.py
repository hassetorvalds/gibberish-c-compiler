import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


TESTS = Path(__file__).resolve().parent
EXAMPLE = TESTS.parent / "examples" / "sum.c"
GIBC = TESTS.parent / "build" / "gibc"


def run_gibc(*args):
    return subprocess.run(
        [str(GIBC), *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        universal_newlines=True, timeout=10,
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

    def test_arguments(self):
        help_result = run_gibc("--help")
        self.assertEqual(help_result.returncode, 0)
        self.assertIn("--tokens", help_result.stdout)
        for args in [(), ("--unknown", EXAMPLE), (EXAMPLE, EXAMPLE), (TESTS / "missing.c",)]:
            with self.subTest(args=args):
                result = run_gibc(*args)
                self.assertNotEqual(result.returncode, 0)
                self.assertTrue(result.stderr)

    def test_lexer_error(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad source.c"
            path.write_bytes(b"int x;\r\n  @")
            result = run_gibc("--tokens", path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(path.name, result.stderr)
            self.assertIn("Lexer error: illegal character '@' at 2:3", result.stderr)
            self.assertEqual(result.stdout, "")


if __name__ == "__main__":
    if len(sys.argv) > 1 and not sys.argv[1].startswith("-"):
        GIBC = Path(sys.argv.pop(1)).resolve()
    unittest.main()
