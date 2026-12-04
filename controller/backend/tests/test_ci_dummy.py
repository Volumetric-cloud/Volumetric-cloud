import unittest


class CiDummyTest(unittest.TestCase):
    def test_pipeline_runs_tests(self):
        """Bewijst dat de CI-pipeline tests vindt en uitvoert."""
        self.assertEqual(1 + 1, 2)


if __name__ == "__main__":
    unittest.main()