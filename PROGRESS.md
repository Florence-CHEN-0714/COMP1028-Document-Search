# Main source ZIP preparation progress

Current stage: M1/M2/M3 local preparation and validation complete; remote upload/merge/main-download verification pending repository access.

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
- Repository URL supplied by user; GitHub connector returned404 for repository
  and main. No remote commit/merge/download has been claimed. This is a prepared
  local copy of the uploaded main ZIP, pending upload and real-main verification.
- Next: strict build, sample/error/737-article/standalone regression checks,
  isolated ZIP extraction and rebuild, produce upload patch and validated binary.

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
- Full regression/sanitizer checks and isolated packaged737-article run next.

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
- Deliverable: COMP1028_main_ready.zip; patch and complete local evidence supplied
  separately. build/search.exe is included and explicitly not ignored by Git.
- GitHub connector authenticated as the user's account but repository/main reads
  returned404. No remote push/merge or fresh GitHub main download was performed.
  After upload/merge, download main and rerun build/sample/regression; grant the
  connection access or provide the merged ZIP for the last remote-main check.
