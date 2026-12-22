"""Choose a conservative per-language review threshold on held-out recordings."""
import json
import math
import sys


def calibrate(grid, rows):
    """Each recording contributes its original and per-threshold error totals."""
    if not grid or any(type(t) not in (float, int) or not math.isfinite(t)
                       for t in grid) or grid != sorted(set(grid)):
        raise ValueError("Provide a strictly increasing list of finite cutoffs")
    groups = {}
    for row in rows:
        language, source = row["language"], row["source"]
        if not all(isinstance(s, str) and s.strip() for s in (language, source)):
            raise ValueError("Missing language or source identifier")
        counts = [row["baseline"], *row["errors"]]
        if len(counts) != len(grid) + 1 or any(type(x) is not int or x < 0 for x in counts):
            raise ValueError("Expected nonnegative integer error counts for each cutoff")
        group = groups.setdefault(language, {})
        if source in group:
            raise ValueError("Combine all noise variants of one recording first")
        group[source] = counts

    def choose(totals):
        # Abstain on ties with no intervention. Otherwise prefer the higher cutoff.
        best = min(totals)
        if best == totals[0]:
            return None
        return next(t for t, loss in reversed(list(zip(grid, totals[1:]))) if loss == best)

    result = {}
    for language, group in groups.items():
        total = list(map(sum, zip(*group.values())))
        folds = [choose([a-b for a, b in zip(total, row)]) for row in group.values()]
        result[language] = dict(cutoff=choose(total), sources=len(group),
                                active_without_one=sum(t is not None for t in folds),
                                baseline=total[0], errors=min(total))
    return result


if __name__ == "__main__":
    grid_and_rows = json.load(sys.stdin)
    print(json.dumps(calibrate(**grid_and_rows), indent=2, allow_nan=False))
