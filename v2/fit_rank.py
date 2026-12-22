"""Fit a local 34- or 39-feature review head from explicitly labelled candidates."""
import argparse
import numpy as np

def _coefficients(features, labels, penalty):
    x = np.asarray(features, dtype=np.float64)
    y = np.asarray(labels, dtype=np.float64)
    if x.ndim != 2 or x.shape[1] not in (34,39) or y.shape != (len(x),):
        raise ValueError("expected features [N,34] or [N,39] and labels [N]")
    if not np.isfinite(x).all() or np.any(np.abs(x) >= 31.999):
        raise ValueError("features must fit signed Q10")
    if set(np.unique(y)) != {0., 1.}:
        raise ValueError("need both binary labels")
    if not np.isfinite(penalty) or penalty <= 0:
        raise ValueError("penalty must be positive")
    x = np.column_stack((np.ones(len(x)), x))
    w = np.zeros(x.shape[1])
    w[0] = np.log(y.mean() / (1-y.mean()))
    reg = np.eye(len(w)) * penalty
    reg[0, 0] = 0

    def objective(z):
        a = x @ z
        return np.logaddexp(0, a).sum() - a @ y + z @ reg @ z / 2

    for _ in range(25):
        p = 1 / (1 + np.exp(-np.clip(x @ w, -40, 40)))
        grad = x.T @ (p-y) + reg @ w
        step = np.linalg.solve((x.T * (p * (1-p))) @ x + reg, grad)
        if np.linalg.norm(step) < 1e-7:
            break
        rate = 1.
        before = objective(w)
        while rate > 1e-6 and objective(w-step*rate) > before:
            rate *= .5
        w -= rate * step
    return w


def fit(features, labels, penalty=0.1, *, damage=None, cost=0.5):
    """Learn a benefit logit, optionally subtracting a weighted damage logit."""
    w = _coefficients(features, labels, penalty)
    if damage is not None:
        if not np.isfinite(cost) or cost < 0:
            raise ValueError("damage cost must be finite and nonnegative")
        bad = _coefficients(features, damage, penalty)
        if np.any((np.asarray(labels) == 1) & (np.asarray(damage) == 1)):
            raise ValueError("an edit cannot improve and worsen the same example")
        w -= cost * bad
    q = np.rint(w * 1024)
    if not np.isfinite(q).all() or q.min() < -32768 or q.max() > 32767:
        raise ValueError("rank head overflow, increase regularization")
    return q.astype(np.int16)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument("archive", help="NPZ containing features and labels")
    parser.add_argument("--penalty", type=float, default=.1)
    parser.add_argument("--damage-cost", type=float,
                        help="subtract this multiple of the logit trained on damage")
    args = parser.parse_args()
    with np.load(args.archive, allow_pickle=False) as data:
        options = {}
        if args.damage_cost is not None:
            if "damage" not in data:
                parser.error("--damage-cost requires a damage array in the archive")
            options = dict(damage=data["damage"], cost=args.damage_cost)
        print(*fit(data["features"], data["labels"], args.penalty, **options))
