from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def q16(value: int) -> int:
    return value


def q16_mul(left: int, right: int) -> int:
    product = left * right
    return abs(product) // 65536 * (-1 if product < 0 else 1)


def q16_div(left: int, right: int) -> int:
    if right == 0:
        raise ZeroDivisionError("Q16.16 division by zero")
    numerator = left * 65536
    magnitude = abs(numerator) // abs(right)
    return magnitude * (-1 if (numerator < 0) != (right < 0) else 1)


class NumericFixtureTests(unittest.TestCase):
    def test_fixedpoint_fixtures(self) -> None:
        path = ROOT / "integrations" / "kaskad" / "fixedpoint-fixtures.v1.json"
        payload = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(payload["schema"], "hyr.numeric-fixtures/v1")
        operations = {
            "add": lambda a, b: a + b,
            "mul": q16_mul,
            "div": q16_div,
        }
        for case in payload["cases"]:
            with self.subTest(case=case["id"]):
                self.assertEqual(
                    operations[case["op"]](case["a"], case["b"]),
                    case["expected"],
                )


if __name__ == "__main__":
    unittest.main()
