param([string]$Gcc='gcc')
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Force build | Out-Null
    $flags=@('-std=c11','-Wall','-Wextra','-Wpedantic','-Werror','-O2','-Iinclude')
    $sources=@('members/A/src/loader.c','members/A/src/tokenizer.c','members/B/src/Index.c','members/B/src/persistence.c','members/B/src/index_stats.c','members/C/src/query_tokenizer.c','members/C/src/search.c','src/abc_adapter.c','src/system.c','src/report.c','src/benchmark.c','src/interface.c','src/main.c')
    & $Gcc @flags @sources -lm -o build/search.exe
    if($LASTEXITCODE -ne 0){throw 'Compilation failed'}
    Write-Output 'Built build/search.exe'
} finally {Pop-Location}
