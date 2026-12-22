# Review suggestions from multiple sources

An example transcript contains *yakın sabah*. A local vocabulary lookup and a decoder alternative both suggest *yarın sabah*. The review command names the affected words and returns the proposed replacement. It never writes the change to a transcript or a journal.

```sh
./aff2 review <<'INPUT'
yakın sabah okula gideceğim
0 0 1 2 yarın
1 0 1 1 yarın
.
INPUT
```

Expected output

```text
0 1 3 2 yarın
.
```

Here the first two numbers identify the original range [0,1), the score is 3, and two producers agree. Show the original and suggested text to the user. A rejection should leave the original intact.

## Input contract

Pass one or more blocks of whitespace-separated fields, each ending with a period on its own line. Use normalized lowercase UTF-8 with LF endings. Each block starts with the original words. Supply zero or more proposals in the following form.

```text
source_id start end score replacement_words...
```

The host supplies the proposals. Examples include a local dictionary, a phonetic search or alternative words from a speech recognizer for this same recording. Give each producer a stable integer ID from 0 through 15. Reusing a decoder with different beam ranks is still one source. IDs are trusted and the command cannot establish independence. Keep private lookup tables and speech data on the user's device.

- Use zero-based token indices with an exclusive end. Each proposal consumes one through eight tokens and emits zero through eight. An empty output suggests deletion. Anchor an insertion by including an adjacent original word on both sides of the edit.
- Use comparable finite scores. Each source contributes its highest score for a particular range and replacement, clipped to [−3,3]. Negative votes count as support if supplied, so omit rejected or disabled proposals.
- Each range and replacement needs at least two distinct producers. Sum the votes and add two points per additional producer beyond the first two. Select a nonoverlapping set that maximizes the sum of scores after subtracting 1.5 per edit. Equal value to skipping an edit favors the skip. Scores are heuristic and do not represent calibrated probabilities.
- The existing word filter skips unchanged proposals, protected command tokens, numbers and unsupported spellings in the edited range or replacement. It cannot enforce semantic safety. Keep human review for consequential decisions.
- Use at most 256 input words and 4,096 proposals per block. The source line accepts up to 16,384 bytes and a proposal line up to 1,024 bytes. Validate untrusted stream lengths in the host before forwarding. Malformed records abort the command.

## Output contract

Each output block ends with a period, including blocks with no suggestions. Suggested spans are sorted in original token coordinates. Each line contains start, end, combined score, distinct source count and proposed words. No model pack is needed for this command. The private corpus index and the candidate generators used in experiments are not bundled.
