param(
    [int]$Repeats = 5,
    [int]$Threads = 4,
    [int]$BS = 32,
    [int]$NFixed = 1024,
    [int[]]$Sizes = @(256, 512, 1024, 2048),
    [int[]]$ThreadList = @(1, 2, 4),
    [int[]]$BlockList = @(8, 16, 32, 64, 128, 256),
    [ValidateSet('-O0','-O1','-O2','-O3')][string]$Opt = '-O3',
    [string]$Out = 'results.csv'
)
$ErrorActionPreference = 'Stop'
$oldBind = $env:OMP_PROC_BIND
$oldPlaces = $env:OMP_PLACES
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:OMP_PROC_BIND = 'close'
    $env:OMP_PLACES = 'cores'
    & gcc $Opt -std=c11 -Wall -Wextra -fopenmp main.c matmul.c -o matmul.exe -lm
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    $exe = Join-Path $PSScriptRoot 'matmul.exe'
    foreach ($m in 0..3) {
        & $exe 65 16 $Threads $m 1 1 | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Validation failed: method $m" }
    }
    'experiment,method,N,BS,threads,repeats,time,min_time,gflops,error,checksum' | Set-Content -LiteralPath $Out -Encoding ascii
    function Run-Case($Experiment, $N, $BlockSize, $P, $Method) {
        $line = & $exe $N $BlockSize $P $Method $Repeats 0
        if ($LASTEXITCODE -ne 0) { throw "Benchmark failed: $Experiment N=$N BS=$BlockSize threads=$P method=$Method" }
        if (@($line).Count -ne 1 -or ($line -split ',').Count -ne 10) { throw "Unexpected CSV output: $line" }
        $row = "$Experiment,$line"
        Add-Content -LiteralPath $Out -Value $row -Encoding ascii
        Write-Host $row
    }
    foreach ($n in $Sizes) {
        foreach ($m in 0..3) { Run-Case 'size' $n $BS $Threads $m }
    }
    foreach ($p in $ThreadList) {
        foreach ($m in 1,3) { Run-Case 'threads' $NFixed $BS $p $m }
    }
    foreach ($b in $BlockList) {
        foreach ($m in 2,3) { Run-Case 'blocks' $NFixed $b $Threads $m }
    }
    Write-Host "Completed: $Out"
} finally {
    $env:OMP_PROC_BIND = $oldBind
    $env:OMP_PLACES = $oldPlaces
    Pop-Location
}
