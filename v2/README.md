# AdaptAffix 2.21.0 · experimental

[New in 2.21 · Review number spellings](cardinal.md)

[New in 2.20 · Protect trusted forms during final review](trusted.md)

[New in 2.19 · Word form retrieval](form_index.md)

[Quick start and example pack](demo.md)
[New in 2.18.1 · Compact pair lookup](pair_index.md)

[New in 2.18 · Joint sequence review](sequence.md)

[New in 2.17 · Review personal corrections with counterexamples](history.md)

[New in 2.16 · Stable substitutions](stable.md)

[New in 2.15 · Phrase votes from recognition alternatives](phrase_vote.md)

[New in 2.14 · Review a possible word join](join.md)

[New in 2.13 · Per-language review thresholds](gate.md)

[New in 2.12 · Penalize harmful edits during fitting](rank.md#learn-the-cost-of-a-wrong-edit)

[New in 2.11 · Cross-boundary search](nearby.md)

[New in 2.10 · Local ranking for review](rank.md)

[New in 2.9 · Review suggestions from multiple sources](review.md)

CPU post-editor for normalized text. Keep the source transcript and treat changes as suggestions. The 1.x pair scorer remains available in the parent directory. No source recordings, corpora, weights or feedback logs are distributed here. The portable C++17 scoring path has no Python dependency.

### Design

1. Preserve protected tokens, digits, very short words, unsupported letters and familiar contexts. The host supplies language and normalized UTF-8 tokens. Turkish lowercasing must distinguish I and İ.
2. Search shared deletion signatures and a coarse sound key for nearby words. Turkish mode can remove one recognized suffix, try a related stem with a matching last vowel class and reattach the suffix. This approximate rule can propose nonexistent words. It is not a full morphological analyzer.
3. Keep up to four replacements per position, ranked by unigrams, left and right bigrams, edit distance, sound similarity and affix features. The original word remains available. The base search has no predetermined confusion pairs. Modes 5 and above add span edits.
4. Score the 24 features with a small feed-forward network. The optional reranker uses seven hashed word and suffix slots, learned positions, a single cross-attention query, a residual connection and a feed-forward output. In cascade mode, only candidates with an absolute classifier logit under 2.5 go to attention. This is a small Transformer-style reranker, not a generative language model.
5. Change a token only if its best score exceeds the chosen threshold. The host should display differences to the user. Never execute a command on the strength of a predicted correction.

### Train and run

Build with GCC, GNU Make and Bash. Training needs NumPy and PyTorch on CPU. Use little-endian machines with 32-bit floats. All paths below are relative to this directory. Use a separate private directory for data.

```sh
make test
umask 077
mkdir -p local
# Provide local/tr.exclude with held-out normalized phrases (at least 3 words each).
# An empty file is acceptable only when no test corpus is involved.
# Input rows are grouped by language, one language code + TAB + text per line.
./collect local < corpus.tsv 2>local/collect.log
./aff2 local/tr tr sample < contexts.txt > local/tr.rows
python train.py local/model.aff local/tr.rows
./aff2 local/tr tr parity local/model.aff 1 0 < local/model.aff.parity
./aff2 local/tr tr predict local/model.aff 3 2 < normalized.txt
./aff2 local/tr tr bench local/model.aff 3 2 < normalized.txt
```

The collector streams tr, en and es, each as one contiguous group. It ignores other source labels. Its normalization targets the Latin alphabets of these languages. Training counts are approximate. The collector periodically prunes rare terms and uses a bounded cancellation table for bigrams. The desktop training table uses 256 MiB plus dictionary storage. Inference reads up to 40,000 terms and 200,000 quantized bigrams per loaded language. Use a representative sample of normalized sentences with at least three words for contexts.txt. The sampler introduces random edits and lexically generated alternatives while retaining negative examples. Pass several .rows files to train a shared classifier.

Modes 0, 1, 2 and 3 select the initial ranking, affix classifier, full attention and gated attention respectively. Tune each threshold on development data. The example threshold is illustrative. Mode 0 accepts a dash for the weight path. The bench command reports median and p95 microseconds, peak resident KiB on Linux, candidate-bearing positions, candidate count, attention calls and an output checksum. It measures warm token processing, excluding text normalization and loading. The dump command uses all scorers with space-delimited fields and semicolon-delimited candidates.

### Correct a mistake

The learn operation takes an explicit user correction and a zero-based position. The latest confirmation in the same immediate left and right context wins. Pass the original word to veto a change. Confirmed spellings are protected, and two confirmations can add a spelling to the general candidate pool. Protected commands remain outside this path.

```sh
umask 077
echo 'ben yakın sabah gideceğim' | ./aff2 local/tr tr learn local/me.journal 1 yarın
echo 'ben yakın sabah gideceğim' | ./aff2 local/tr tr predict local/model.aff 3 2 local/me.journal
```

The local journal holds the last 128 confirmations including surrounding words in plaintext. Use private local storage and a single writer. Delete the journal to reset personalization. Never commit it. The model never trains from raw predictions.

### Optional domain vocabulary

To propose additional spellings from recurring neighbors in independent training data run `python domain.py < clean_training.txt > local/tr.domain`. Remove this file to disable the extension. It keeps up to 12 likely adjacent words per context with a minimum of four observations, and permits an extra edit for context-supported words. It also adds the difference in local support to the rankers. A repetitive domain can cause confident changes in ordinary conversations. Calibrate with the same vocabulary configuration and evaluate independently.

## 2.1 · Span decoding

Mode 5 expands the cascade with a graph of alternative word boundaries. Each edge consumes one or two input tokens and emits one or two words. The decoder maximizes the sum of scores above the supplied cutoff over non-overlapping edits. Unchanged paths cost zero and win ties. The scores are heuristics, not probabilities.

- Split an unknown token, combine a pair or move a misplaced space. A shifted boundary needs corpus evidence for the new pair.
- Try up to three missing words among the 64 most common terms when both adjacent pairs have evidence. This cannot reconstruct a missing clause.
- Turkish adds a compact sound index for soft ğ, vowel and voicing variants. These rules can confuse distinct words.
- Two confirmations with the same source and a shared neighbor can suggest a personal term in a new context. Exact local corrections override suggestions. A conflicting partial vote suppresses the partial rule. Evaluate this separately before enabling it.

Mode 6 also considers collapsing five or more adjacent identical blocks of 4–32 words with at least four distinct words and 24 redundant tokens. Its score of 101 can bypass the ordinary threshold of 99. Even intentional repetitions may be lost. Keep original text and request review. Use mode 5 to disable this rule.

With a trained model and normalized lowercase input, try the following commands.

```bash
./aff2 local/tr tr predict local/model.aff 5 3.25 < normalized.txt
./aff2 local/tr tr dump local/model.aff 6 3.25 < normalized.txt
./aff2 local/tr tr bench local/model.aff 6 3.25 < normalized.txt
```

In these modes each semicolon-delimited dump entry contains the inclusive input start, exclusive end, score, rule and output tokens. Indices start at zero. Legacy modes 0–3 retain their original format. No change to AAF2 weights is required.

## 2.2 · Compact lookup

Mode 7 adds a second pronunciation index to mode 6. It reads rows 40,001 through 120,000 from the same frequency-ranked word file. It stores one length-prefixed string per eligible entry plus an eight-byte index entry. The lookup verifies the full sound key after a hash match. Only unknown tokens request up to eight candidates. Small packs, including the demo, have no tail. Modes 5–7 now narrow pair lookups using a directory of 16,384 buckets.

```bash
./aff2 local/tr tr predict local/model.aff 7 3.25 < normalized.txt
```

The replay score rose by just one net word edit over mode 6. Start with mode 5 for review, especially if repetitions are meaningful. All span modes are experimental. The score threshold must be validated for your corpus.

## 2.3 · Phrase search

Mode 8 adds a dictionary of up to 32,000 two- and three-word phrases plus up to 64 directional character edits to mode 7. Mode 9 penalizes spacing proposals without positive external pair evidence. Both include the optional long-loop behavior of mode 6. For applications that must preserve intentional repetition, use mode 5 or keep the raw transcript alongside every suggestion.

Build a sidecar from independently collected lowercase text and a separate set of aligned transcripts. Each TSV row has a prompt ID, recognized text and verified text. Use one ID for all noisy versions of the same prompt. A repeated edit contributes at most one vote per ID. Provide an empty TSV to test spacing alone.

```bash
python phrases.py local/tr.contexts local/train.tsv > local/tr.phrases
./aff2 local/tr tr dump local/model.aff 8 3.25 < normalized.txt
```

Each P row holds a count and phrase. Each E row holds a count and two short character strings with a dash for the empty side. The pack can contain sensitive training phrases. Keep personal files local and exclude all evaluation material. The builder expects a finite training sample and keeps counts in RAM. Only the decoder runs on-device.

The decoder concatenates up to three input words. It probes a packed index for an exact normalized spelling and, if a word is unfamiliar, tries one learned edit at each matching position. It verifies the full key on lookup. There is no free-form generation. Very long, unfamiliar or heavily distorted phrases often remain unchanged. Accuracy varied by language and the stricter mode regressed in our replay. Keep these as opt-in experiments.

## 2.4 · Optional short-word guard

Mode 14 uses the same sidecar, weights and loop handling as mode 8. If a single input token would split into multiple words and at least one output has at most two normalized letters, it subtracts four score units. This is a heuristic. A low cutoff can still allow the edit. Modes 10–13 were reserved for research and are not shipped.

```sh
./aff2 local/tr tr predict local/model.aff 14 3.25 < normalized.txt
```

Use mode 8 when joining an article or preposition to a neighboring word is a common input error. Mode 14 can help when legitimate words are getting split into fragments. Both are review modes. Keep original text and never use these proposals to authorize actions.

We chose this penalty after looking at the replay. The same 216 transcripts had 776 errors in mode 14 and 783 in mode 8. On new text-only prompts with a missing space beside a short word, mode 14 left 159 word edits versus 90 in mode 8. This separate stress test uses simulated corruption and does not estimate recognition accuracy.

## 2.5 · Optional partial-cycle cleanup

Mode 16 extends mode 14. It applies the same long-loop detector, then checks for an incomplete final copy of the repeating block. The fragment must reach the end of the input, match the start of the block exactly and be at least four words and half a cycle long. A mismatched continuation keeps the whole tail. The detector skips a proposed span containing a confirmed correction. Older modes keep their previous behavior.

```sh
./aff2 local/tr tr dump local/model.aff 16 3.25 < normalized.txt
```

This handles one specific decoder failure. A speaker who intentionally repeats a phrase could lose genuine words. Use mode 5 to disable loop removal, keep the source transcript and display proposed edits. The loop proposal has a score of 101, so a cutoff of 99 still permits it.

On the reused speech replay, two outliers explain the entire improvement from mode 14. Independent recordings are needed before making claims about accuracy in everyday use. No neural boundary model or additional weights are required.

## 2.6 · Faster lookup with unchanged scores

Mode 16 still uses the 2.5 weights, thresholds and text format. All modes now use the high 14 bits of a key to restrict the search in sorted word signatures and bigrams. Short buckets use a linear scan and crowded buckets use binary search. The bridge search shares the bigram index. Word IDs fit in 16 bits under the enforced 40,000-word cap. Edit distance skips common prefixes and suffixes after the original length checks.

The two Linux release binaries produced identical mode 16 candidate dumps and predictions across 216 stored transcripts, 6,000 synthetic tests, development and control inputs. Replay remained at 752 edits on 4,494 words (83.27% using 100 × (1 − WER)). Only 41 of 216 transcripts matched exactly. The synthetic exact match was 3,061 of 6,000.

| Desktop CPU | 2.5 median ms | 2.6 median ms | 2.6 p95 ms | 2.6 peak RSS MiB |
|---|---:|---:|---:|---:|
| Turkish | 0.516 | 0.396 | 1.506 | 15.43 |
| English | 0.182 | 0.173 | 0.506 | 13.80 |
| Spanish | 0.270 | 0.211 | 0.815 | 14.35 |

Median of three process runs per version on an Intel i5-10210U, 72 transcripts per language, one warmup and five measured calls per input. Timings cover only post-editing after model loading. RSS covers the scorer process including the language pack. The development and evaluation language packs are private. The toy pack checks the interface only. No mobile battery measurement was made.

## 2.7 · Review missing spaces

Mode 18 offers a two- or three-word reading of a single unknown token. It reuses the existing word list and bigram table. For each possible UTF-8 split it requires every output word and every new internal pair to be known. A fragment of one or two letters also needs evidence from a neighboring word. Protected terms, personal vetoes and intact matches returned by the rare-word lookup remain guarded.

```sh
echo 'yarınsabaherken' | ./aff2 demo/tr tr dump demo/model.aff 18 3.25
```

A record like `0 1 3.6875 seam yarın sabah erken;` means that token 0 could become three words. The end index is exclusive. The score is a ranking feature, not a probability. Dump includes proposals below the threshold and older rules can propose the same text. Filter for the reason `seam`, deduplicate by range and output, then ask the user. Keep the original if the user declines. Only dump and bench accept mode 18. Use mode 16 for the previous prediction path.

In a text stress test with one missing space per input, hypothetical selection at 3.25 reduced word edits from 333 to 261 across 253 examples. Exact matches rose from 85 to 122. Both decoders left one error on 132 intact controls. The same procedure on 216 stored speech transcripts raised errors from 752 to 758. This is why the new suggestions are for review only. No new dictionary or model is needed.

In a separate simulation on the same 132 prompts we concatenated three adjacent words per sentence. The previous path reconstructed 3 sentences exactly. Hypothetical use of mode 18 reconstructed 53. These text corruptions are artificial and do not measure speech recognition.

## 2.8 · Local phrase decisions

Record one to four normalized source tokens and one to four replacement tokens. Only explicit decisions should enter a journal. For an insertion or deletion, include a shared adjacent token on both sides of the edit. Separate journals by user and language. The journal stores plaintext including the two immediate neighbors. Keep it private, outside version control. The CLI never updates a journal during prediction.

```sh
umask 077
dir=$(mktemp -d)
printf 'yeni men es tik bugün\nmnestic\n' | ./aff2 - tr confirm 1 3 > "$dir/local.journal"
echo 'yeni men es tik bugün' | ./aff2 demo/tr tr predict demo/model.aff 20 3.25 "$dir/local.journal"
```

The arguments to confirm are the zero-based start and source length. The second line is the replacement. The command prints one record in the format `left right count source... replacement...`. The file accepts at most 128 records of up to 350 bytes each. Manage rotation in the host. The latest entry for a phrase with the same immediate neighbors wins. To veto edits there, confirm the original phrase unchanged. Overlapping matches preserve the input range. Digits, protected words and unsupported tokens cannot be recorded as source or target.

Mode 20 uses exact neighbors, including sentence edges. A one-word substitution involving a word of at most two letters needs two real neighbors. Other positions retain mode 16 behavior. Mode 19 adds suggestions when two different contexts support the same neighbor on one side and all stored targets agree. Only dump and bench accept mode 19. Filter dump records for transfer and ask the user first. Context matching cannot identify the speaker's intent. Keep original text for undo. A journal used by the older learn command has a different format.

The 2.8 test used simulated confirmations from separate development prompts. Mode 20 gave 3,142 exact sentences out of 6,000 synthetic inputs, up from 3,061. All gains came from familiar patterns. On 216 stored speech transcripts no output changed. The score is still 83.27% by 100 × (1 − WER). In a separate ambiguity probe, automatic one-sided transfer would have damaged all 72 deliberately literal uses. This is why transfer is restricted to review.
