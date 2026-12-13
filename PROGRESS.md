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
