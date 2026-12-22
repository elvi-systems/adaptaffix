from calibrate import calibrate

grid = [1, 2, 3]
a = dict(language="tr", source="one", baseline=3, errors=[1, 1, 4])
b = dict(a, source="two", baseline=1, errors=[1, 1, 1])
c = dict(b, language="es")
out = calibrate(grid, [a, b, c])
assert out["tr"] == dict(cutoff=2, sources=2, active_without_one=1, baseline=4, errors=2)
assert out["es"]["cutoff"] is None
assert calibrate(grid, []) == {}
for g, rows in [(grid,[a,a]), ([2,1,3],[a]), ([float("nan")],[a]), ([],[]),
                (grid,[dict(a, errors=[1, -2, 0])]), (grid,[dict(a, source="")]),
                (grid,[dict(a, errors=[1])])]:
    try:
        calibrate(g, rows)
    except ValueError:
        continue
    raise AssertionError((g, rows))
print("Calibration checks passed")
