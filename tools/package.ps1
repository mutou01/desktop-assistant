param([string]$QtRoot="$PSScriptRoot\..\.local",[string]$CompilerBin="$PSScriptRoot\..\.local\Tools\mingw1310_64\bin")
$ErrorActionPreference="Stop"
$root=(Resolve-Path "$PSScriptRoot\..").Path
$out=Join-Path $root "dist\Mochi"
foreach($part in @("platforms","imageformats","licenses")){
    New-Item -Path "$out\$part" -ItemType Directory -Force | Out-Null
}
Copy-Item "$root\build\Mochi.exe" $out
$version=(Get-Item -LiteralPath "$out\Mochi.exe").VersionInfo.ProductVersion
foreach($dll in @("Qt6Core.dll","Qt6Gui.dll","Qt6Widgets.dll")){
    Copy-Item -LiteralPath "$QtRoot\bin\$dll" -Destination $out
}
Copy-Item "$QtRoot\plugins\platforms\qwindows.dll" "$out\platforms"
Copy-Item "$QtRoot\plugins\imageformats\qico.dll","$QtRoot\plugins\imageformats\qjpeg.dll" "$out\imageformats"
foreach($dll in @("libstdc++-6.dll","libgcc_s_seh-1.dll","libwinpthread-1.dll")){
    Copy-Item -LiteralPath "$CompilerBin\$dll" -Destination $out
}
Copy-Item "$root\licenses\*.txt" "$out\licenses"
Copy-Item "$root\vendor\visnip\NOTICE" "$out\licenses\Visnip-NOTICE.txt"
Copy-Item "$root\vendor\visnip\LICENSE" "$out\licenses\Apache-2.0.txt"
$guide=Get-Content -LiteralPath "$root\Guide.txt" -Raw -Encoding utf8
$guide.Replace('糯米桌面助手  ·', "糯米桌面助手  $version  ·") | Set-Content -LiteralPath "$out\Guide.txt" -Encoding utf8 -NoNewline
Copy-Item "$root\THIRD_PARTY_NOTICES.md" "$out\licenses"
& "$root\tests\package.ps1" -Folder $out
$archive="$root\dist\Mochi-$version-win-x64.zip"
Compress-Archive -Path $out -DestinationPath $archive -Force
$hash=(Get-FileHash $archive -Algorithm SHA256).Hash
"$hash  $(Split-Path -Leaf $archive)" | Set-Content "$archive.sha256" -Encoding ascii
Get-Item $archive | Format-Table Name,Length
