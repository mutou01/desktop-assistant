param([string]$Folder="$PSScriptRoot\..\dist\Mochi")
$ErrorActionPreference='Stop'
$version=(Get-Item -LiteralPath "$Folder\Mochi.exe").VersionInfo.ProductVersion
if($version -notmatch '^\d+\.\d+\.\d+$'){throw '程序缺少完整的产品版本号'}
if((Get-Content -LiteralPath "$Folder\Guide.txt" -Encoding UTF8 -TotalCount 1).Split(' ') -notcontains $version){
    throw "使用说明与运行版本 $version 不一致"
}
foreach($name in @("Mochi.exe","Qt6Core.dll","Qt6Gui.dll","Qt6Widgets.dll","platforms\qwindows.dll","imageformats\qico.dll","imageformats\qjpeg.dll","licenses\lgpl-3.0.txt","licenses\Visnip-NOTICE.txt","Guide.txt")){
    if(-not (Test-Path -LiteralPath (Join-Path $Folder $name) -PathType Leaf)){throw "缺少 $name"}
}
$bad=Get-ChildItem $Folder -Recurse -File | Where-Object Name -Match 'Qt6Network|ocr|translate|onnx|gguf|profile.json|Qt6Test|^mochi-.*png$'
if($bad){throw "运行包混入不必要文件 $bad"}
$env:Path="$env:SystemRoot\System32;$env:SystemRoot"
$env:QT_PLUGIN_PATH=$null
$env:QT_QPA_PLATFORM_PLUGIN_PATH=$null
$proc=Start-Process -FilePath "$Folder\Mochi.exe" -WorkingDirectory $Folder -ArgumentList '--check' -PassThru -WindowStyle Hidden
if(-not $proc.WaitForExit(12000) -or $proc.ExitCode -ne 0){throw "独立启动测试失败 $($proc.ExitCode)"}
'PASS portable startup / no developer PATH / no model files'
