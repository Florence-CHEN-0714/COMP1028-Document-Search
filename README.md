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
