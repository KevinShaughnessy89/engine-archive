# Fix-PrecompiledHeader.ps1
# Ensures #include "PrecompiledHeader.hpp" appears at the top of all .cpp and .hpp files.
# - If #pragma once is present: include goes on line 2 (right after it)
# - Otherwise: include goes on line 1
# - Any existing #include "PrecompiledHeader.hpp" elsewhere is removed first
# Run from your project root directory.

param(
    [string]$Path = ".\src",
    [switch]$DryRun
)

$include = '#include "PrecompiledHeader.hpp"'
$extensions = @("*.cpp", "*.hpp")
$files = $extensions | ForEach-Object { Get-ChildItem -Path $Path -Filter $_ -Recurse } | Where-Object { $_.FullName -notlike "*\QuickHull\*" } | Sort-Object FullName

$changed = 0
$skipped = 0

foreach ($file in $files) {
    $lines = Get-Content $file.FullName

    # Remove any existing instances of the include (trim to handle whitespace variants)
    $cleaned = $lines | Where-Object { $_.Trim() -ne $include }

    # Determine insertion point
    if ($cleaned.Count -gt 0 -and $cleaned[0].Trim() -eq "#pragma once") {
        # Insert after #pragma once
        $newLines = @($cleaned[0], $include) + ($cleaned | Select-Object -Skip 1)
    } else {
        # Insert at top
        $newLines = @($include) + $cleaned
    }

    # Check if anything actually changed
    $originalText = $lines -join "`n"
    $newText = $newLines -join "`n"

    if ($originalText -eq $newText) {
        $skipped++
        continue
    }

    if ($DryRun) {
        Write-Host "[DRY RUN] Would update: $($file.FullName)"
    } else {
        # Write with UTF-8 no BOM to avoid MSVC issues
        [System.IO.File]::WriteAllLines($file.FullName, $newLines, [System.Text.UTF8Encoding]::new($false))
        Write-Host "Updated: $($file.FullName)"
    }
    $changed++
}

Write-Host ""
Write-Host "Done. $changed file(s) $(if ($DryRun) { 'would be' } else { 'were' }) updated, $skipped already correct."