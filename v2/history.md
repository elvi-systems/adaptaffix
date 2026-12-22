# Review personal corrections with counterexamples

Use this C++17 header after retrieving the history for **one exact source phrase**, one language and one user. It operates on IDs supplied by the host. No storage, speech recognition or automatic replacement is performed.

```cpp
#include "history.hpp"
#include <iostream>
int main() {
    // Recording 17 confirmed replacement 42 between neighbors 5 and 8.
    aff::HistoryEvent decisions[]={{17,42,5,8},{23,0,5,8}};
    auto first=aff::suggest_history(decisions,1,5,8,true);
    auto updated=aff::suggest_history(decisions,2,5,8,true);
    std::cout<<first.target<<" "<<updated.target<<"\n"; // 42 0
}
```

Compile with `c++ -I. -std=c++17 example.cpp -o example`.

## Evidence contract

- Use stable nonzero IDs. Reserve zero in the target field for a confirmed choice to keep the source. Reserve zero in neighbor fields for a true boundary. A boundary alone cannot support transfer.
- A recording ID identifies one independent original event. Replaying it, generating another noise variant or retrying a decode cannot add votes. Store only the user's latest decision for a given occurrence. Never learn silently from model output.
- Supply all decisions for the source, up to 128 events. The function declines larger histories. Do not truncate away contradictions. Remove forgotten decisions in the host store and rebuild the slice before querying again.
- Pass false for eligibility when either side is protected, exceeds the host's token limit, contains sensitive commands or numbers, or permission is missing. Keep profiles local and isolated. IDs can still disclose context.
- A competing target anywhere in this history or an exact keep decision vetoes a suggestion. The default Exact policy requires both neighbors to match, at least one real neighbor and no keep evidence on either side.
- Optional `aff::HistoryPolicy::Transfer` requires two independent exact confirmations or at least three more supporting than opposing recordings with a matching left or right neighbor. The exact veto still applies. Always ask for review.
- A zero target means abstain. Priority orders competing spans. Give ten points for any exact support and up to eight for distinct recordings sharing at least one real neighbor. Leave the transcript unchanged until the user accepts a proposal.

## Scope of evidence

On a simulated Turkish history, Exact removed 523 of 3,102 remaining word errors across 6,000 synthetic inputs. The gains occurred in familiar contexts only. Transfer removed 1,089 errors and added three. Neither policy improved the 216 archived speech hypotheses. The benchmark simulates confirmed decisions using disjoint development references and is exploratory. These results are not a measure of a real user's future gains.
