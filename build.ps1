# Run from PowerShell 7. Native failures must terminate packaging.
param([switch]$Package)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Push-Location $PSScriptRoot
try {
    if (!$env:F4SE_SRC) { throw 'Set F4SE_SRC to the SDK src directory.' }
    xmake f -y -p windows -a x64 -m releasedbg --runtimes=MT
    xmake -y -j 8 IsolatedAwareness
    $stage = Join-Path $PSScriptRoot 'build/package'
    $plugins = Join-Path $stage 'F4SE/Plugins'
    $docs = Join-Path $stage 'Docs/NoSharedAwareness'
    New-Item -ItemType Directory -Force -Path $plugins,$docs,'Packages' | Out-Null
    Copy-Item 'dist/F4SE/Plugins/IsolatedAwareness.dll' $plugins
    # Sanitize the static library's diagnostic filename in the package only.
    # Match a complete NUL-terminated string, retaining its address and size.
    $dll = Join-Path $plugins 'IsolatedAwareness.dll'
    $bytes = [IO.File]::ReadAllBytes($dll)
    $text = [Text.Encoding]::Latin1.GetString($bytes)
    foreach ($sep in @('/', '\')) {
        $leaf = "F4SE${sep}Interfaces.h"
        $path = "$PSScriptRoot\vendor\commonlibf4\include\$leaf"
        $old = [Text.Encoding]::Latin1.GetString([Text.Encoding]::UTF8.GetBytes($path))
        $text = $text.Replace("$old`0", $leaf.PadRight($old.Length + 1, [char]0))
    }
    if ($text.Contains($PSScriptRoot)) { throw 'Unredacted build directory in package DLL' }
    [IO.File]::WriteAllBytes($dll, [Text.Encoding]::Latin1.GetBytes($text))
    Copy-Item 'vendor/commonlibf4/LICENSE','vendor/commonlibf4/EXCEPTIONS' $docs
    Copy-Item 'README.md' $docs
    Copy-Item 'vendor/commonlibf4/lib/commonlib-shared/LICENSE' "$docs/CommonLib-Shared-LICENSE"
    Copy-Item 'vendor/commonlibf4/lib/commonlib-shared/EXCEPTIONS' "$docs/CommonLib-Shared-EXCEPTIONS"
    python -B Source/make_v14_menu.py
    Copy-Item '_v14_test/F4SE/Plugins/*.ini' $plugins
    Copy-Item '_v14_test/MCM' $stage -Recurse -Force
    Copy-Item 'README.txt' $docs
    if (!$Package) { return }
    $archive = Join-Path $PSScriptRoot 'Packages/NoSharedAwareness-15.6-CommonLibF4-1.10.163.zip'
    Compress-Archive -Path "$stage/*" -DestinationPath $archive -Force
    Get-FileHash $archive
} finally { Pop-Location }
