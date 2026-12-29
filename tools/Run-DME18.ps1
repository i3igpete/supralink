[CmdletBinding()]
param(
    [switch]$Demo,
    [string]$OutputRoot = (Join-Path $env:USERPROFILE 'Documents\SupraLink Scans')
)
$ErrorActionPreference = 'Stop'
$exe = Join-Path $PSScriptRoot 'SupraLink-DME18-v0.1.0-Windows-x64.exe'
if (!(Test-Path -LiteralPath $exe)) { throw 'Extract the complete DME18 ZIP before running.' }
$session = Join-Path $OutputRoot ('DME18-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $session | Out-Null
Write-Host "Session folder: $session"

function Join-DmePasses($Most, $Hsfz, $Path) {
    $index = @{}
    foreach ($row in $Hsfz) { $index[$row.Request] = $row }
    $comparison = foreach ($row in $Most) {
        $other = $index[$row.Request]
        if (!$other -or !$row.'MOST result' -or !$other.'HSFZ result') {
            throw "Unmatched pass for request $($row.Request)"
        }
        $index.Remove($row.Request)
        [pscustomobject][ordered]@{
            Request = $row.Request
            'Suggested measurement' = $row.'Suggested measurement'
            'MOST result' = $row.'MOST result'
            'MOST ms' = $row.'MOST ms'
            'MOST hex' = $row.'MOST hex'
            'HSFZ result' = $other.'HSFZ result'
            'HSFZ ms' = $other.'HSFZ ms'
            'HSFZ hex' = $other.'HSFZ hex'
        }
    }
    if ($comparison.Count -ne 18 -or $Hsfz.Count -ne 18) { throw 'Incomplete comparison' }
    $comparison | Export-Csv -LiteralPath $Path -NoTypeInformation -Encoding UTF8 -NoClobber
    Write-Host "Comparison saved: $Path"
}

if ($Demo) {
    & $exe -mode demo -out $session
    if ($LASTEXITCODE) { throw 'Offline demo failed' }
    return
}

$passes = @{}
$attempt = 0
Write-Host 'Parked idle, cold or warm. Close gauges and other diagnostic apps.'
do {
    Write-Host "`n[1] Both (MOST then HSFZ)   [2] MOST only   [3] HSFZ only   [4] Offline demo   [Q] Quit"
    $choice = Read-Host 'Select [1]'
    if ($null -eq $choice -or $choice -eq 'Q') { break }
    if ($choice -eq '4') {
        & $exe -mode demo -out $session
        continue
    }
    if (!$choice) { $choice = '1' }
    if ($choice -notin '1','2','3') { continue }
    $routes = switch ($choice) { '1' { 'MOST'; 'HSFZ' } '2' { 'MOST' } '3' { 'HSFZ' } }
    foreach ($route in $routes) {
        if ($route -eq 'HSFZ' -and $choice -eq '1') {
            if ((Read-Host 'Check the ENET connection. Enter for HSFZ or S to skip') -ne '') { break }
        }
        $attempt++
        $dir = Join-Path $session "$attempt-$route"
        & $exe -mode $route.ToLowerInvariant() -out $dir
        $code = $LASTEXITCODE
        $file = Get-ChildItem -LiteralPath $dir -Filter '*.csv' -ErrorAction SilentlyContinue
        if ($code) { Write-Warning "$route stopped. Check any partial report before retrying." }
        if (!$file) { continue }
        # A valid partial export still contains every DID, with skipped reads
        # marked "Not queried". Never replace a usable pass with a torn file.
        try {
            $rows = @(Import-Csv -LiteralPath $file.FullName -Encoding UTF8)
            if ($rows.Count -ne 18 -or @($rows.Request | Sort-Object -Unique).Count -ne 18) {
                throw 'Expected 18 distinct requests'
            }
            foreach ($row in $rows) {
                $status = $row."$route result"
                $hex = $row."$route hex"
                if ($row.Request -cnotmatch '^22[0-9A-F]{4}$' -or !$status -or $null -eq $hex) {
                    throw 'Incomplete row'
                }
                if ($status -eq 'Raw only' -and $hex -cnotmatch ('^0x62' + $row.Request.Substring(2) + '([0-9A-F]{2})+$')) {
                    throw "Invalid reply for $($row.Request)"
                }
            }
            $next = $passes.Clone()
            $next[$route] = @{ rows = $rows; id = $attempt }
            if ($next.MOST -and $next.HSFZ) {
                $name = "Comparison-MOST$($next.MOST.id)-HSFZ$($next.HSFZ.id).csv"
                Join-DmePasses $next.MOST.rows $next.HSFZ.rows (Join-Path $session $name)
            }
            $passes = $next
        } catch {
            Write-Warning "Could not compare $route attempt $attempt. $_. Keep the journal and retry."
        }
    }
} while ($true)
