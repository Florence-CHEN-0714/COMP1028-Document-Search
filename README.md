# COMP1028 Document Search and Information Retrieval System in C

## Quick start — included runnable sample

Windows x64: extract the entire archive and double-click `run.bat`. The assessed
production executable is **`build/search.exe`**. It uses the Windows system C
runtime; no GCC, Python, sanitizer DLL or dataset download is needed to run it.

Use these menu inputs:

1. Choose **1 Load collection**, enter `config/sample_documents.txt`.
2. Choose **2 Build index**.
3. Choose **3 Statistics**: expect 3 documents, 8 normalized tokens, 3 unique
   terms and 6 term/document postings.
4. Choose **4 Search**, query `solar`, Top K `5`: documents 1 and 3 match.
   Default ranking is BM25; choose **11** to toggle to the original TF baseline.
   With TF, `solar` scores are doc1=2, doc3=1; `energy` ties doc1/doc2 at1,
   ordered by ascending document ID.
5. Choose **5** and ID `1` to preview; **6** and `sample-report.csv` or
   `sample-report.txt` to export; **7** and `sample.snapshot` to save;
   **8** and the same path to restore; **0** exits.

The sample is synthetic, openly labelled, and intended for an immediate smoke
test. It does not replace the required full corpus or teacher benchmark.
`config/sample_with_empty.txt` adds one intentionally empty document: it must
load safely, count as a document and produce no token matches.

## Compile

Use a working Windows x64 GCC with C11 and math-library support. From the project
root, run one of:

```powershell
./build.bat
./build.bat "C:/path/to/gcc.exe"
./build.ps1 -Gcc "C:/path/to/gcc.exe"
```

GCC on PATH is sufficient for the first command. Both scripts compile exactly
the 13 production `.c` files and link `-lm`, with
`-std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude`.
They do not compile obsolete demos, tests or sanitizers. Do not compile `src/*.c`
alone: member A/B/C sources are also required; use the supplied build scripts.

After changing C sources or headers, rebuild **`build/search.exe`** before
submission. `.gitignore` explicitly permits this one required binary, while
ignoring other build artifacts. Commit it with `git add build/search.exe`.
The software submission ZIP includes it. A GitHub Release may provide an
additional download, but does not by itself place the binary in main's source ZIP.

## Corpus files and manifest format

Choose menu1 and supply a manifest, not a directory. A manifest is plain UTF-8
without BOM, one `.txt` path per line. Relative paths resolve against the
**manifest directory**, not against the current working directory. Blank lines
are skipped. For example, `config/sample_documents.txt` contains:

```text
../data/sample/doc1.txt
../data/sample/doc2.txt
../data/sample/doc3.txt
```

Document IDs follow the manifest order, starting at1. A new successful load
replaces the current collection; a missing/unreadable file rejects the whole
manifest and keeps the previous collection/index/results. Empty documents are
allowed. Queries with no letters are rejected; a valid query with no matches
returns an empty result. Use paths compatible with the original loader and
Windows C runtime; this is not a full Unicode-path or multilingual tokenizer.

The existing `docs/` directory is an older development corpus, accessible via
`config/legacy_documents.txt`. It is not the teacher's BBCSports737 collection.

## Full teacher BBCSports dataset

The raw BBC articles are **not bundled** in this code ZIP. Extract the teacher's
original `bbcsport (1).zip` into the project root so the layout is:

```text
COMP1028-Document-Search/
  build/search.exe
  config/bbcsport_documents.txt
  bbcsport/
    README.TXT
    athletics/001.txt ...
    cricket/001.txt ...
    football/001.txt ...
    rugby/001.txt ...
    tennis/001.txt ...
```

Choose menu1 `config/bbcsport_documents.txt`, then menu2. Its737 paths cover every
article: athletics101, cricket124, football265, rugby147, tennis100. README.TXT is
not an article. Do not flatten the five category folders: numbered names repeat.
The missing dataset is not silently replaced with demo data. Whether raw corpus
files must accompany the final Moodle submission is governed by the teacher's
current Moodle instructions and BBC dataset distribution conditions.

## Other application commands

Menu9 asks for a query TSV file, then a CSV output path. Leave the query-file
prompt blank to use the original five-query suite. A loaded collection AND its
index are required; a legacy index-only load cannot run the raw-text scan.
Menu10 requires queries and binary qrels. The included sample evaluation is
synthetic and is **not official BBC qrels**.

```powershell
New-Item -ItemType Directory -Force results
# New: benchmark every record in your query file (five rounds, both methods).
./build/search.exe --benchmark config/sample_documents.txt config/sample_queries.tsv results/sample-benchmark.csv
# Full BBCSports: install the dataset as described above first.
./build/search.exe --benchmark config/bbcsport_documents.txt config/bbcsport_benchmark_queries.tsv results/bbc-benchmark.csv
# Compatible old command: retains the original fixed five queries and CSV schema.
./build/search.exe --benchmark config/bbcsport_documents.txt results/bbc-default-benchmark.csv
./build/search.exe --evaluate config/sample_documents.txt config/sample_queries.tsv config/sample_qrels.tsv 5 results/sample-quality.csv
```

`config/bbcsport_benchmark_queries.tsv` contains 22 **tester-selected** sports,
multiword, case/punctuation, common/rare and no-match queries. These are not an
official teacher-specified set or relevance judgments. Replace this file with
your required query set using the format below; there is no five-query file limit.

### Benchmark query-file format

Plain UTF-8/ASCII TSV, one **positive, unique decimal integer ID**, a real tab,
then the query text per record. There is no header. Example (the separation is
a tab, not the two literal characters backslash and t):

```text
1	football world cup
2	TENNIS, grand slam!
3	zzzznomatchword
```

LF/CRLF, a UTF-8 BOM at the very beginning, a final line without a newline,
blank/space/tab-only lines, and `#` comment lines (optionally indented) are
accepted. IDs must contain digits only, fit `size_t`, and exceed zero; duplicate
IDs (including `1` and `01`), missing tabs and queries with no ASCII letters are
rejected with the file path and physical line number. A valid no-match query is
allowed. Query lines are dynamically allocated; the 64 KiB regression confirms
they are not truncated to 64 bytes. Tokenization remains A/C's ASCII rules, not
Unicode language segmentation. Embedded NUL bytes and read/allocation errors
fail the whole operation. A query file is validated completely before reserving
the output; an invalid late record cannot replace an existing report.

Keep the query input and report output at distinct filesystem locations. The API
rejects identical path strings; portable C does not canonicalize path aliases.
The output parent directory must already exist. Existing `.tmp`/`.bak` staging
files block replacement and are preserved with their paths in the diagnostic.

The file-based CSV appends `query_id` after the original 13 columns; each query
produces 10 rows: five rounds times two methods. IDs and original query text
allow exact pairing with the input; CSV quotes are escaped and formula-leading
text is prefixed with an apostrophe for spreadsheet safety. The old three-argument
`benchmark_run` API and old CLI retain their original five queries/13 columns.

Timing preserves the existing loop: Top K=10, alternating indexed/linear order,
adaptive repetitions (target 0.05 seconds, cap 65,536), with query normalization,
allocation, scoring, sorting and result cleanup included. Both paths return
document ID/score only. Corpus loading, index construction, query-file parsing,
preflight full-ranking comparison, CSV writing and display are outside query
timing; build time is printed separately. Complete indexed/scan rankings and
scores must agree before each query is measured. CSV reports elapsed time per
query, repetitions, matches, ranking mode, corpus/index sizes and throughput.
Use repeated runs on a quiet machine when drawing performance conclusions.

Add `--tf` as the last argument for TF. The teacher corpus/image supplied no
query-level relevance judgments, so topic categories must not be presented as
official Precision/Recall/MRR/MAP ground truth.

## Retrieval-quality evaluation: queries, qrels and metrics

Quality evaluation is separate from the elapsed-time benchmark: `--benchmark`
does not read relevance judgments. Use menu10 or `--evaluate` for quality:

```powershell
New-Item -ItemType Directory -Force results
./build/search.exe --evaluate config/sample_documents.txt config/sample_queries.tsv config/sample_qrels.tsv 5 results/sample-quality.csv
./build/search.exe --evaluate config/sample_documents.txt config/sample_queries.tsv config/sample_qrels.tsv 5 results/sample-quality-tf.csv --tf
```

The batch command loads the manifest and builds the index. In menu10, first load
and build (or restore an index), then enter queries path, qrels path, K and output
path in that order. Menu10 and `--evaluate` accept K=1..1,000,000; the API requires a
positive `size_t` K. Keep output distinct from both input files; its parent
directory must already exist. The final `--tf` argument selects TF for batch
commands; menu10 uses the current menu ranking mode. Default is BM25.

### Evaluation query file

Use plain UTF-8/ASCII **without BOM**, no header, with real tabs:

```text
1	solar
2	wind
3	energy
4	zzzznomatch
```

Each record is `query_id<TAB>query`. Use positive decimal query IDs for files
shared with benchmark. The existing evaluation parser also accepts numeric ID
0; all IDs must fit `size_t`, contain digits only and be unique (`1` and `01`
denote the same ID). IDs need not be consecutive or equal document IDs. Queries
must contain at least one ASCII letter after A/C normalization; a valid query
with no matches is allowed. Query lines are dynamically allocated.

The evaluation parser retains its original contract: LF/CRLF and a last line
without a newline work; **empty lines and lines beginning with `#` in column1**
are skipped. Space-only lines, indented comments and an initial BOM are not
supported. These rules differ from the more permissive new benchmark reader;
do not assume every benchmark TSV is directly valid for `--evaluate`.

### Binary relevance judgments (qrels)

Use a separate UTF-8/ASCII file without BOM or header, with exactly three
tab-separated integer fields per data line:

```text
1	1	1
1	3	1
2	2	1
2	3	1
3	1	1
3	2	1
4	1	0
```

| Field | Meaning and validation |
|---|---|
| `query_id` | Must name a query in the evaluation query file. |
| `document_id` | Must name a document in the current index, including empty documents. Manifest IDs are assigned in file order starting at1; filenames alone do not define IDs. |
| `grade` | Binary integer: 1=relevant, 0=non-relevant. Other values are rejected. |

Numeric fields must fit `size_t` and have no signs, surrounding spaces or inline
comments. Grade must have numeric value0 or1. A `(query_id,document_id)` pair
may occur only once, even if both copies have the same grade. Unknown query IDs,
unknown document IDs, duplicate pairs, extra fields and malformed numbers cause
failure. Each query needs **at least one judgment record**; a query with only
grade0 records is a valid zero-relevant query. Empty lines and column1 `#`
comments are skipped; whitespace-only/indented-comment/BOM rules are the same
as for evaluation queries. Qrels lines are bounded by the existing 8192-byte
reader buffer: at most8191 bytes before LF, including any CR.

The set of relevant documents for a query is exactly its grade1 records;
documents absent from its qrels are treated as non-relevant for these metrics.
Supply the complete intended relevance set to make recall/AP meaningful.
Preserve the manifest order, or remap qrels document IDs when that order changes.

Raw TREC qrels (often four whitespace-separated fields and string document IDs)
and graded Cranfield judgments cannot be passed directly to this three-column
binary reader. First map external document/query identifiers to this manifest
and query file, select and record a deterministic binary threshold (for example,
positive grades become1), then export three actual tab-separated fields. Keep
the original judgments and conversion policy with the experiment evidence.
BBC category labels and the included synthetic examples are not official qrels.

### Metric definitions and CSV interpretation

For one query let R be the number of grade1 qrels, m the number of returned
results (at mostK), rel(i) be1 if the result at rank i is relevant and0 otherwise,
and H the number of relevant results among ranks1..m. This implementation uses:

| CSV field | Exact definition |
|---|---|
| `query_id` | ID from the evaluation query file; rows follow its record order. |
| `k` | Requested cutoff K. |
| `relevant` | R, the total grade1 count in the qrels, not just hits in Top K. |
| `precision_at_k` | H/K, even if fewer than K results are returned. |
| `recall_at_k` | H/R when R>0; otherwise0. |
| `rr_at_k` | 1/rank of the first relevant result within Top K; otherwise0. |
| `ap_at_k` | Sum of `rel(i) * (relevant hits through rank i / i)` for i=1..m, divided by R when R>0; otherwise0. Its denominator is all R, not min(R,K). |

The final `MACRO_MEAN` row is the unweighted mean across **all** queries, including
zero-relevant/no-match queries. Its `relevant` cell is blank. Mean RR at a cutoff
is **MRR@K**; call it unrestricted MRR only when K covers the full indexed
collection. The mean AP column is **MAP@K** under the denominator convention
above. With zero relevant documents, all four metrics are0. For the included
sample at K=5, macro P@5=0.3, Recall@5=0.75, MRR@5=0.75 and MAP@5=0.75.

To check complete indexed/linear rankings and evaluate several cutoffs:

```powershell
./build/search.exe --validate config/sample_documents.txt config/sample_queries.tsv config/sample_qrels.tsv results/sample-validation
```

`--validate` compares full rankings and scores, then writes quality CSVs at
K=5,10,20 and the collection document count N, named `<prefix>_K<K>.csv`.
If N equals an earlier cutoff, that filename is reused. Add final `--tf` to
validate TF. Each CSV is staged separately; the multi-file
validation command is not an all-or-nothing transaction across all cutoffs.

An evaluation error returns a nonzero batch exit status (or menu failure), does
not replace existing search results, and discards its staged output rather than
publishing partial metrics. Existing `.tmp`/`.bak` files block output replacement.
Resolve malformed inputs and staging conflicts before retrying; do not interpret
a retained older CSV as a fresh successful evaluation.

## Architecture and persistence

A handles loading and ASCII lowercase letter tokenization; B owns the inverted
index and AVL term lookup; C matches postings, scores, ranks and selects Top K;
D integrates the application, menu, reports, independent scan and evaluation.
`src/abc_adapter.c` connects them and supplies a sorted binary-search view.
Default BM25 uses k1=1.2,b=0.75; duplicate query words are counted once, matching
is OR, scores descend, and ties use ascending document ID.

SYSTEM1 snapshots preserve source paths, original text, statistics, ranking mode
and INDEX2. Save and restore validate the structure AND exact normalized
term/document/frequency relationships against original text, using A's unchanged
tokenizer on private metadata. Equal counters alone are insufficient. Failed
operations preserve existing state/output. Legacy INDEX1/2 files still load in
index-only mode, with no original-text previews. Existing `.tmp`/`.bak` files
block replacement and report their actual path; inspect/recover them before
retrying. Staging protects ordinary failures, not concurrent writes or power loss.

### Persistence format reference

The following describes the existing writers/readers; it introduces no format
or code change. Files contain ASCII decimal metadata and original path/text
bytes, not native C struct dumps. Application-generated document IDs are positive
and fit `int`; the application search adapter requires positive IDs even though
B's low-level legacy parser also permits ID0. Counts must fit the receiving C
types (`size_t` for term counts, `int` for document/term-frequency fields).
Use the program to save files instead of editing internal fields by hand.

#### INDEX 2: current standalone index

The writer emits LF-separated records, in this order:

```text
INDEX 2
N T
document_id                    [repeat N times, one ID per line]
word total_frequency doc_count [repeat T term blocks]
document_id frequency          [repeat doc_count times within that term block]
```

Bracketed annotations above are explanations, not file content. N is the number
of registered documents, including empty ones; T is the unique-term count.
Document IDs are unique. Words are nonempty, whitespace-free tokens with no
embedded NUL, dynamically sized rather than limited to64 bytes. Each term's
document IDs must exist in the registry and be unique within that posting list.
Posting frequencies are positive; their sum must equal total_frequency, and
doc_count must match the number of postings. Terms must be unique; their stored
order and registry order need not be sorted. Lookup acceleration is reconstructed
in memory rather than serialized. Only trailing whitespace may follow the index.

A complete valid example: document1 contains `solar solar`, document2 is empty.

```text
INDEX 2
2 1
1
2
solar 2 1
1 2
```

INDEX stores no paths, original text, last query/results or ranking mode.
Loading it through menu8 enters index-only mode: search remains available,
while raw-document preview and linear-scan benchmark require a loaded original
collection/SYSTEM snapshot. The current application scoring mode is retained.

#### INDEX 1: legacy compatibility

The legacy header is `INDEX 1`, followed by `N T` and the same T term/posting
blocks, **without** the N-line document registry. The reader reconstructs document
IDs from postings and requires the distinct-ID count to equal N. Consequently,
an empty document absent from all postings cannot be represented in this format.
The writer uses INDEX2 for new standalone saves; INDEX1 is a read compatibility
format. Complete valid example:

```text
INDEX 1
1 1
solar 2 1
1 2
```

The standalone index reader accepts whitespace separators (including LF/CRLF)
and rejects malformed/truncated numbers, duplicate terms/IDs, inconsistent
counts/frequencies, unknown posting IDs and non-whitespace trailing data.
These are structural checks; an index-only file has no original text against
which to prove its word identity. SYSTEM1 supplies that stronger check.

#### SYSTEM 1: collection snapshot with embedded INDEX 2

Menu7 saves SYSTEM1 when original documents are present, or a standalone INDEX2
when the application is already in index-only mode. A snapshot is opened in
binary mode: delimiters emitted by the writer are **single LF bytes**. Its exact
layout is:

```text
SYSTEM 1\n
ranking_mode\n
N\n
```

Here `\n` denotes one LF byte, not a literal backslash-n in the file.
ranking_mode=0 means BM25,
1 means TF. N>0 is the number of document records. For each document, write:

| Field/block, in order | Encoding and meaning |
|---|---|
| `document_id` + LF | Positive decimal ID, at most INT_MAX. |
| `text_length` + LF | Number of original text bytes; excludes a C NUL terminator and the following framing LF. |
| `path_length` + LF | Number of stored path bytes; excludes a NUL terminator and framing LF; at most the Document.path capacity minus1. |
| `total_terms` + LF | Total normalized token occurrences in this document. |
| `unique_terms` + LF | Distinct normalized terms, at most total_terms. |
| `checksum` + LF | Unsigned decimal 32-bit checksum described below. |
| `path_bytes`, then LF | Exactly path_length bytes, no stored NUL terminator. |
| `original_text_bytes`, then LF | Exactly text_length bytes, preserving original case/punctuation/newlines, no stored NUL terminator. |

Immediately after all N records comes one complete INDEX2 block in the format
above. Lengths are **bytes, not Unicode character counts**. Embedded NULs in raw
path/text blocks are rejected. A newline already present inside the original
text counts toward text_length; the extra framing LF remains separate. Do not
convert all newlines in a saved snapshot or treat it as a line-only CSV file:
binary framing and preserved CR/LF bytes matter. No original source file needs
to be reread when restoring; paths are saved labels for restored documents.

Checksum algorithm (32-bit FNV-1a, modulo2^32): start at2166136261; for each
input byte x update `h = (h XOR x) * 16777619`. Feed these fields in this order:
document_id, text_length, path_length, total_terms, unique_terms, each encoded as
an unsigned 64-bit integer in **little-endian byte order**; then the exact path
bytes, then exact original text bytes. Do not include decimal field text,
separating LFs or C NUL terminators in this checksum. It detects accidental
corruption, not malicious changes; it is not authentication/encryption.

Complete valid example for ID1, stored path `d.txt`, raw text `solar` with no
internal newline, and BM25 mode (checksum 3092621063):

```text
SYSTEM 1
0
1
1
5
5
1
1
3092621063
d.txt
solar
INDEX 2
1 1
1
solar 1 1
1 1
```

SYSTEM save/restore validates index structure, document identities, totals and
checksums where applicable, and requires **every normalized word/document/
frequency relationship to match the raw text**. Changing only an index word or
frequency while retaining aggregate counts is rejected. Restoration constructs
temporary state and publishes it only after validation succeeds; a failed load
preserves the previous collection/index/query/results. A successful SYSTEM
restore replaces the collection/index/mode and clears old query/results, which
are not serialized. To inspect results, issue a new search after restoring.

All saves use `<target>.tmp` and, when replacing an existing target, `<target>.bak`
for staged replacement. Existing staging files cause failure with their exact
paths reported. Ordinary write/close/rename failures preserve the prior target
where rollback succeeds; retain a surviving `.bak` for manual recovery if a
rollback itself fails. This is not a power-loss or concurrent-writer transaction.

## Regression checks and evidence

`tests/test_snapshot_review.c` covers equal-count word/frequency tampering,
save/restore preservation, TF/BM25, empty documents, INDEX1/2, staging conflicts
and (in the guarded variant) allocation failures. It does not enter the normal
production executable. With Python3 and a sanitizer-capable GCC:

```powershell
python tools/verify_snapshot_review.py . "C:/path/to/gcc.exe" test-output
```

The query-file regression additionally checks malformed/empty/BOM/CRLF files,
IDs, CSV escaping/row identities, no-match and 64 KiB queries, old API/CSV
compatibility, state/output preservation, staging conflicts and 65 targeted
allocation failures in its guarded build:

```powershell
python tools/verify_benchmark_file.py . "C:/path/to/gcc.exe" benchmark-test-output
```

Both verification scripts write fixtures and logs only to the build directory
you specify. Do not use the project root as that directory.

An optional fourth compiler argument selects the matching LLVM-MinGW clang.exe
for ASan+UBSan and guarded checks; no sanitizer runtime is a production dependency.
Current local preparation/testing state is recorded in PROGRESS.md. Full test
evidence is supplied separately so it does not inflate the code/runtime ZIP.

This archive is the software/source/runtime-materials deliverable. Official final
report, engineering and AI-use logs, Git history/link, and video links are separate
PDF-required submission materials and must reflect actual work and assistance.
