param([switch]$BlockOutbound)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$mode=if($BlockOutbound){"blocked"}else{"normal"}
$work="$root\.local\audit-$mode"
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item "$root\dist\Mochi\*" $work -Recurse -Force
Copy-Item "$root\build\desktop_check.exe","$root\build\checks.exe","$root\.local\bin\Qt6Test.dll" $work -Force
Copy-Item "$root\.local\plugins\platforms\qoffscreen.dll" "$work\platforms" -Force
$env:QT_PLUGIN_PATH=$null
$env:QT_QPA_FONTDIR="$env:WINDIR\Fonts"
$env:Path="$env:SystemRoot\System32;$env:SystemRoot"
$env:QT_FORCE_STDERR_LOGGING=1
$rules=@()
$summary="$work\endpoints.txt"
"mode=$mode" | Set-Content $summary
try{
    if($BlockOutbound){
        foreach($app in 'checks.exe','desktop_check.exe','Mochi.exe'){
            $name="Mochi-QA-"+[guid]::NewGuid().ToString("N")
            $new=New-NetFirewallRule -Name $name -DisplayName $name -Direction Outbound -Action Block -Program "$work\$app" -Profile Any
            $rules+=$name
            $active=Get-NetFirewallRule -PolicyStore ActiveStore -Name $name
            if($active.Action -ne 'Block' -or $active.Enabled -ne 'True'){throw '阻止规则未生效'}
            "outbound_block=$app" | Add-Content $summary
        }
    }
    $smoke=Start-Process "$work\Mochi.exe" -ArgumentList '--check' -WorkingDirectory $work -WindowStyle Hidden -PassThru
    if(!$smoke.WaitForExit(10000) -or $smoke.ExitCode -ne 0){throw '启动失败'}
    $check=Start-Process "$work\checks.exe" -ArgumentList '-platform offscreen' -WorkingDirectory $work -WindowStyle Hidden -PassThru -RedirectStandardError "$work\behavior.log"
    if(!$check.WaitForExit(15000) -or $check.ExitCode -ne 0){throw "行为测试失败，详见 $work\behavior.log"}
    'startup=PASS behavior=PASS' | Add-Content $summary
    $p=Start-Process "$work\desktop_check.exe" -WorkingDirectory $work -WindowStyle Hidden -PassThru
    $samples=0;$tcp=0;$udp=0
    while(!$p.HasExited){
        $tcp+=@(Get-NetTCPConnection | Where-Object OwningProcess -eq $p.Id).Count
        $udp+=@(Get-NetUDPEndpoint | Where-Object OwningProcess -eq $p.Id).Count
        ++$samples
        Start-Sleep -Milliseconds 120
    }
    "process=desktop_check samples=$samples tcp=$tcp udp=$udp exit=$($p.ExitCode)" | Add-Content $summary
    if($samples -eq 0 -or $tcp -or $udp){throw '端点审计需要复核'}
}finally{
    foreach($rule in $rules){Remove-NetFirewallRule -Name $rule}
    if($rules.Count){
        $remaining=@(Get-NetFirewallRule | Where-Object Name -In $rules).Count
        "remaining_test_rules=$remaining" | Add-Content $summary
    }
    Get-Content $summary
    if(Test-Path "$work\desktop-check.txt"){Get-Content "$work\desktop-check.txt"}
}
if($p.ExitCode -ne 0){throw '桌面测试失败'}
