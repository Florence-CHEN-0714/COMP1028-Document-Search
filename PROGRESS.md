# Main source ZIP preparation and verification progress

Current stage: M1/M2/M3 local preparation and validation complete. The downloaded
GitHub main ZIP was checked on 2026-12-13 as described below.

- Baseline: user-provided COMP1028-Document-Search-main.zip, SHA256
  84b8df895c18de00dbfa1d3a261abfccc3eef1b1814d8f252e00795154618441.
- Removed only src/Tokenizer.c, src/text_processing.c, src/file loader.c;
  neither build entry referenced them. Original ZIP is preserved externally.
- Replaced three empty sample files with labelled runnable synthetic text;
  added sample/empty manifests, synthetic sample query/qrels and legacy manifest.
- README documents build/run, expected sample output, manifest resolution, full
 737-article corpus placement, binary location and separate Moodle deliverables.
- .gitignore permits build/search.exe, while other generated files stay ignored.
- Imported verified minimal SYSTEM content-validation and staging-path fixes;
  A and retrieval/scoring algorithms are unchanged. Regression source/tool added.
- This preparation was subsequently uploaded to GitHub main and checked against
  a fresh main download; see the final section for the exact verified snapshot.

## M2 functional checks completed
- Both production build scripts compiled successfully under strict C11/Werror.
- Included 3-document sample: total8 tokens,3 unique terms,6 postings; TF solar
  scores2/1 and tie behavior verified; preview, TXT/CSV and snapshot roundtrip pass.
- Intentional empty fourth document loads; empty/punctuation queries, zero K,
  invalid/overlong menu, missing file/index and failed-load preservation pass.
- Sample evaluation matches independently known macro P@5=.3, R=.75, MRR=.75,
  MAP=.75; all53 legacy documents also load/build/search.
- Real Git ignore-rule fixture proves build/search.exe can be staged normally
  while build/test.exe remains ignored; fixture is not project Git history.
- A and C files unchanged vs provided main ZIP; exactly13 production C files,
  all named in the build scripts, with only the three requested obsolete files removed.
- Full regression/sanitizer checks and isolated packaged737-article run were
  subsequently completed as recorded in M3.

## M3 final local artifact validation completed
- ZIP CRC and all file hashes pass; independent extraction launches the included
  ordinary Windows executable with only system directories in PATH.
- Extracted code rebuilds strictly without access to development-tree headers.
- Supplied teacher corpus was extracted ONLY into the validation copy, exactly
  as README instructs. All737 documents load/build/stats/search/preview/export/
  snapshot successfully;22 queries x2 modes x5K and full index/statistics/rankings
  match the independently checked BBC benchmark byte-for-byte.
- Extracted new regression suite passes GCC/UBSan; project regression additionally
  passes ASan+UBSan/guarded failures, including same-count corruption and INDEX1/2.
- Raw BBC articles, ASan DLLs and test executables are not in the software ZIP.
- Local preparation deliverable: COMP1028_main_ready.zip. build/search.exe is
  included and explicitly not ignored by Git.

## Downloaded GitHub main verification (2026-12-13)
- Downloaded archive: COMP1028-Document-Search-main.zip, SHA256
  BF8AE9274C85CE0FA8C459B4CAF67E65DF7C95F4EC9D65EBC3F1FB9A0321BD39.
- The archive's 109 files match the GitHub main tree at commit
  3f265ee14ea472648ed6ff825d42f1c43998b17f by Git blob hash. The three
  obsolete src files named above are absent. This check predates the present
  PROGRESS.md edit, so a later documentation commit will have a new tree hash.
- From a fresh extraction, strict C11 compilation and GCC/UBSan snapshot
  regressions passed. The included executable completed the synthetic sample
  evaluation and Cranfield evaluation on 1,400 documents and 225 queries.
- Raw BBC articles are still external to the code ZIP; the earlier 737-article
  M3 run used a separate validation copy with the teacher corpus installed.

## Query-file benchmark extension (Q1/Q2/Q3 complete)
- Baseline is the user-provided main (2).zip, SHA256
  6295fcd1b7961027ac273899126cfbea915992f74bc5af05bfa9073a9a3e46a3.
- Preserve A/B/C byte-for-byte and existing search/scoring/timing algorithms.
- Stage Q1: TSV query reader, shared benchmark loop, backwards-compatible CLI
  and menu9; stage Q2: parser/state/output/allocation regressions and full data;
  stage Q3: README, rebuilt ordinary EXE, independent ZIP/rebuild test and diff list.
- The old 5-query CLI/API remains; the new file format is positive unique numeric
  query_id<TAB>query, matching existing evaluation examples. All input is checked
  before output reservation. BBC test queries remain tester-selected, not qrels.
- Fresh project outputs/COMP1028-Document-Search-benchmark; old archives preserved.
  Evidence work/benchmark-file. Read this record before resuming after interruption.

## Q1 saved: implementation complete. Modified src/benchmark.c, src/main.c, src/interface.c and include/benchmark.h; added config/bbcsport_benchmark_queries.tsv. Strict release build passed. Q2 parser/state/CSV/compatibility and sanitizer/full-corpus tests pending; Q3 docs and independent final package pending.

## Q2 saved: all query-file, existing snapshot, UI/CLI, export/state and allocation regressions pass under strict GCC, UBSan and ASan variants; 65 targeted failures preserve state/report/live allocations, final guard live=0. Full BBC737 file suite (440 timing rows, both modes) and independent posting/ranking/snapshot checks pass. Cranfield1400/225-query full ranking and K=5/10/20/1400 evaluation both modes pass. Added tests/test_benchmark_file.c, tools/verify_benchmark_file.py; README drafted. Q3 remaining: final build, independent ZIP extraction/rebuild/runtime and change-list packaging.

## Q3 completed: final delivery validation (2026-12-13)
- Q1/Q2/Q3 complete. No outstanding failures in the executed test matrix.
- Changed D benchmark reader/shared loop, CLI/menu and public D header only;
  A/B/C and all other production algorithms/files remain byte-identical to
  main (2).zip. Existing 5-query API/CLI and 13-column CSV remain compatible.
- New TSV reader validates the complete file (positive unique IDs, optional
  initial BOM, comments, blank/CRLF/no-final-newline, dynamically sized queries)
  before opening output. New CSV appends query_id; menu9 blank selects old suite.
- Added regression C/runner and 22 explicitly tester-selected BBC queries;
  README explains formats, commands, CSV/timer scope, paths and tests.
- GCC strict C11 -Wall -Wextra -Wpedantic -Werror release builds passed through
  BOTH .bat and .ps1. Rebuilt ordinary Windows x64 build/search.exe is included.
- Existing snapshot suite: GCC, UBSan, ASan+UBSan and guarded failures pass;
  same-count word/frequency corruption, INDEX1/2 and staging paths covered.
- New query-file suite: GCC, UBSan, ASan+UBSan and guard pass; 65 targeted
  allocation failures preserve state/output/live count; final guard live=0.
  Empty/malformed/duplicate/overflow/NUL/missing/directory queries, CSV quoting,
  64 KiB token, growing vector, old default schema and failure recovery covered.
- Functional tests pass for loading/build/search/statistics/preview/TXT+CSV/
  save+restore, invalid inputs, empty documents/queries, failed-load preservation,
  sample qrels numeric oracle, all 53 legacy documents, both new CLI modes and
  old CLI/menu compatibility. Every protected member file matches baseline.
- Full BBC737: 22 queries x 5 rounds x 2 methods x 2 scoring modes = 440 new
  file-driven timing rows verified. Separate GCC and ASan complete-rank probes
  pass 220 indexed/scan comparisons and 44 snapshot comparisons per run;
  statistics, every posting and full ranking match the prior independent oracle.
- Cranfield1400: all 225 complete indexed/linear query rankings agree for TF
  and BM25; qrels evaluation at K=5/10/20/1400 succeeds (existing CLI unchanged).
- Candidate ZIP CRC/hashes pass. Independent extraction runs its included EXE
  without compiler/sanitizer PATH, exercises old/new CLI, rebuilds from its own
  sources, and passes the expected external BBC737 layout/search/export/snapshot
  flow. Final ZIP is repacked with this completed progress record and checked.
- Artifacts: COMP1028_benchmark_final.zip plus the external Chinese change list,
  changed-files-only ZIP and validation-evidence ZIP. No corpus, test binaries,
  sanitizer DLLs or toolchains are added to the final source/runtime archive.
- Native Windows ASan/UBSan and guarded counts are not LeakSanitizer. No new
  LSan claim, official relevance judgments or guaranteed grade is implied.
- Next action: upload the listed changed files with their relative paths and
  build/search.exe into the repository; this task does not push/merge remotely.
  If interrupted after this record, compare deliverable hashes and evidence in
  work/benchmark-file before resuming; do not reapply Q1 edits.
