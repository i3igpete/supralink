[CmdletBinding()]
param([string]$Go = 'go', [string]$Inputs, [string]$Distro = 'Ubuntu')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    if (!$Inputs) { $Inputs = Join-Path $root 'local-inputs' }
    if ($Go -eq 'go' -and (Test-Path build/toolchain/go/bin/go.exe)) {
        $Go = (Resolve-Path build/toolchain/go/bin/go.exe).Path
    }
    $name = 'SupraLink-DME18-v0.1.0-Windows-x64'
    $out = Join-Path $root 'build/dme18'
    $package = Join-Path $out $name
    New-Item -ItemType Directory -Force -Path $package | Out-Null
    $data = Join-Path $root 'installer/cmd/scanner/data'
    $ids = '4AAB 4A36 5530 554C 5593 5594 565B 565D 5717 5745 5746 5776 57AD 57DB 580B 5804 5806 594F'.Split(' ')
    $catalog = Import-Csv docs/diagnostics/idle-comparison.csv -Encoding UTF8
    $fields = foreach ($id in $ids) {
        $match = @($catalog | Where-Object Request -eq "22$id")
        if ($match.Count -ne 1 -or !$match[0].Measurement) { throw "Missing or duplicate 22$id" }
        # The catalog date describes the published capture, not a new scan.
        $label = $match[0].Measurement -replace ' \(\d{4}-\d{2}-\d{2}\)$', ''
        "22$id" + [char]9 + $label
    }
    $keys = @('224807','224205','224300') + @($ids | ForEach-Object { "22$_" })
    $utf8 = [Text.UTF8Encoding]::new($false)
    [IO.File]::WriteAllText("$data/dme18.tsv", ($fields -join [char]10), $utf8)
    [IO.File]::WriteAllText("$out/requests.inc", (($keys | ForEach-Object { "0x$_," }) -join [char]10) + [char]10, $utf8)
    $linuxInputs = wsl.exe -d $Distro --exec wslpath -a ($Inputs.Replace('\','/'))
    if ($LASTEXITCODE) { throw 'Cannot locate QNX inputs' }
    wsl.exe -d $Distro --cd $root --exec env "SUPRALINK_LOCAL_INPUTS=$linuxInputs" bash tools/build-scanner-native.sh --dme18
    if ($LASTEXITCODE) { throw 'MOST helper build failed' }

    Set-Location installer
    if ((& $Go env GOARCH) -ne 'amd64' -or (& $Go env GOOS) -ne 'windows') { throw 'Use Windows x64 Go' }
    & $Go test -count=1 -tags dme18 ./cmd/scanner
    if ($LASTEXITCODE) { throw 'DME tests failed' }
    & $Go vet -tags dme18 ./cmd/scanner
    if ($LASTEXITCODE) { throw 'DME vet failed' }
    $exe = Join-Path $package "$name.exe"
    & $Go build -tags dme18 -trimpath -buildvcs=false -o $exe ./cmd/scanner
    if ($LASTEXITCODE) { throw 'DME build failed' }
    $files = @($exe)
    foreach ($file in 'Run-DME18.cmd','Run-DME18.ps1') {
        Copy-Item -LiteralPath "$PSScriptRoot/$file" -Destination $package
        $files += Join-Path $package $file
    }
    & "$package/Run-DME18.ps1" -Demo -OutputRoot "$out/smoke"
    if ($LASTEXITCODE) { throw 'Offline demonstration failed' }
    $entries = @(Get-ChildItem -LiteralPath $package -Force)
    if ($entries.Count -ne $files.Count) { throw "Unexpected files in $package" }
    Compress-Archive -LiteralPath $package -DestinationPath "$out/$name.zip" -Force
    Get-FileHash -Algorithm SHA256 -LiteralPath "$out/$name.zip"
} finally {
    Pop-Location
}
