# Calibrate review suggestions per language

A host can disable suggestions for a language when no tested threshold improves its development error count. This extension is optional. The command-line predictor is unchanged.

## Measure first

Generate candidate scores with your own retrieval and scoring path. Deduplicate outputs and filter protected spans before sending them to the gate. For each position, subtract half the positive runner-up score from the best score. Keep the earlier candidate on a tie. Resolve overlapping edits in the host. Measure the resulting word edit distance at each cutoff, using identical overlap rules at evaluation and inference.

Hold out entire recordings from training. Add the error counts of all noise variants of a recording together. Use one row per language and source. Keep a separate test set untouched until calibration is finished.

## Select a cutoff

Run this example from the directory containing calibrate.py. It needs only Python 3.

```sh
python3 calibrate.py <<'JSON'
{
  "grid": [1, 2, 3],
  "rows": [
    {"language":"tr","source":"a","baseline":3,"errors":[1,1,4]},
    {"language":"tr","source":"b","baseline":1,"errors":[1,1,1]},
    {"language":"es","source":"c","baseline":1,"errors":[1,1,1]}
  ]
}
JSON
```

The Turkish example chooses 2. The Spanish example returns null. The fitter prefers the highest cutoff among equally effective choices and abstains on a tie with the baseline. The field `active_without_one` counts how many leave-one-recording-out fits enabled any cutoff. It is a sensitivity check. A small sample can still give unstable results.

## Apply in C++17

Use one fresh gate per position. Map a missing language or a null threshold to `std::nullopt`. The gate stores only the best two scores and the preferred candidate ID. It borrows no text, performs no allocation and rejects nonfinite input. The caller owns normalization, candidates and scoring.

```cpp
#include "gate.hpp"
#include <cassert>
int main() {
    aff::ReviewGate gate;
    gate.offer(17, 3.0);
    gate.offer(18, 2.0);
    auto choice = gate.choose(2.0);
    assert(choice && choice->id == 17 && choice->score == 2.0);
    assert(!gate.choose(std::nullopt));
}
```

Show accepted suggestions for review. Never treat one as permission to execute a command.
