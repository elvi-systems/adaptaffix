"""Run with Python and NumPy, independently of the C++ tests."""
import unittest
import numpy as np
from fit_rank import fit, _coefficients


class FitTest(unittest.TestCase):
    def setUp(self):
        self.x = np.zeros((6, 39))
        self.x[:, 0] = [-3, -2, -1, 1, 2, 3]
        self.good = [0, 0, 0, 0, 1, 1]
        self.bad = [1, 1, 0, 0, 0, 0]

    def test_fold_before_rounding(self):
        for x in (self.x, self.x[:, :34]):
            good = _coefficients(x, self.good, .1)
            bad = _coefficients(x, self.bad, .1)
            expected = np.rint((good - .5 * bad) * 1024)
            np.testing.assert_array_equal(fit(x, self.good, damage=self.bad), expected)
            np.testing.assert_array_equal(fit(x, self.good, damage=self.bad, cost=0),
                                          fit(x, self.good))

    def test_invalid(self):
        for damage in (self.good, [0]*6, self.bad[:-1]):
            with self.assertRaises(ValueError):
                fit(self.x, self.good, damage=damage)
        for cost in (-1, np.nan, np.inf):
            with self.assertRaises(ValueError):
                fit(self.x, self.good, damage=self.bad, cost=cost)


if __name__ == "__main__":
    unittest.main()
