$ErrorActionPreference = 'Stop'
$log = 'C:\Users\KiraiEEE\Desktop\kawaii\install.log'
"START $(Get-Date -Format o)" | Set-Content $log
try {
$dllName = 'kawaii-desk_1.2.0_9000007.dll'
$dllSrc = 'C:\Users\KiraiEEE\Desktop\kawaii\build\' + $dllName
$srcSrc = 'C:\Users\KiraiEEE\Desktop\kawaii\kawaii-desk.wh.cpp'

# Stop the shell first so the engine releases any loaded mod DLLs
Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2

New-Item -ItemType Directory -Force -Path 'C:\ProgramData\Windhawk\Engine\Mods\64' | Out-Null
New-Item -ItemType Directory -Force -Path 'C:\ProgramData\Windhawk\ModsSource' | Out-Null
Copy-Item $dllSrc ("C:\ProgramData\Windhawk\Engine\Mods\64\" + $dllName) -Force
Copy-Item $srcSrc 'C:\ProgramData\Windhawk\ModsSource\kawaii-desk.wh.cpp' -Force
'dll+source copied' | Add-Content $log

$key = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk'
New-Item -Path $key -Force | Out-Null
New-ItemProperty -Path $key -Name LibraryFileName -Value $dllName -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Disabled -Value 0 -PropertyType DWord -Force | Out-Null
New-ItemProperty -Path $key -Name Include -Value 'explorer.exe' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Exclude -Value '' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Architecture -Value 'x86-64' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Version -Value '1.2.0' -PropertyType String -Force | Out-Null
$now = [int64]([double](Get-Date -UFormat '%s'))
New-ItemProperty -Path $key -Name SettingsChangeTime -Value ([int]$now) -PropertyType DWord -Force | Out-Null

$settings = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk\Settings'
New-Item -Path $settings -Force | Out-Null
$dwords = @{
    SizePercent = 55; OpacityPercent = 100; AlwaysOnTop = 1; KeepOnScreen = 1
    FloatEnabled = 1; FloatAmplitude = 9; FloatSpeed = 50; AutoSwitch = 1
    SwitchSeconds = 15; TransparentOnly = 1
    FadeInEffect = 1; WobbleEffect = 1; BreathEffect = 0
    ShadowEffect = 1; HeartsEffect = 1
    PauseOnHover = 0; SnapDistance = 48; FadeMs = 300
    WobbleDegrees = 3; BreathPercent = 3; ShadowOpacity = 45
    HeartSize = 14; HeartSpawnMs = 600
}
foreach ($name in $dwords.Keys) {
    New-ItemProperty -Path $settings -Name $name -Value ([int]$dwords[$name]) -PropertyType DWord -Force | Out-Null
}
$strings = @{
    PreferredTags = ''; NegativeTags = ''
    CycleOrder = 'random'; HeartColor = '#FF5FA0'
    DefaultCorner = 'bottom-right'
}
foreach ($name in $strings.Keys) {
    New-ItemProperty -Path $settings -Name $name -Value ([string]$strings[$name]) -PropertyType String -Force | Out-Null
}

'registry done' | Add-Content $log
# Move mod storage from the old id and drop NSFW gifs for good
$oldStorage = 'C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\kawaii-desk-pet'
$newStorage = 'C:\ProgramData\Windhawk\Engine\ModsWritable\mod-storage\kawaii-desk'
if ((Test-Path $oldStorage) -and -not (Test-Path $newStorage)) {
    Move-Item $oldStorage $newStorage -Force
}
if (Test-Path $newStorage) {
    $manifestPath = Join-Path $newStorage 'gifs\gifs_manifest.json'
    if (Test-Path $manifestPath) {
        $manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
        $nsfwFiles = @($manifest.PSObject.Properties | Where-Object {
            ($_.Value.tags -split '[ ,]+') -contains 'nsfw'
        } | ForEach-Object { $_.Name })
        foreach ($f in $nsfwFiles) {
            Remove-Item (Join-Path $newStorage "gifs\$f") -Force -ErrorAction SilentlyContinue
            $manifest.PSObject.Properties.Remove($f)
        }
        if ($nsfwFiles.Count -gt 0) {
            $manifest | ConvertTo-Json -Depth 10 | Set-Content $manifestPath -Encoding UTF8
        }
        "NSFW removed: $($nsfwFiles.Count)"
    }
    Remove-Item (Join-Path $newStorage 'gifs\*nsfw*') -Force -ErrorAction SilentlyContinue
}

'storage done' | Add-Content $log
$up = 'C:\ProgramData\Windhawk\userprofile.json'
$json = Get-Content $up -Raw | ConvertFrom-Json
foreach ($old in @('floating-catgirl', 'kawaii-desk-pet')) {
    if ($json.mods.PSObject.Properties[$old]) {
        $json.mods.PSObject.Properties.Remove($old)
    }
}
if ($json.mods.PSObject.Properties['kawaii-desk']) {
    $json.mods.PSObject.Properties.Remove('kawaii-desk')
}
$json.mods | Add-Member -NotePropertyName 'kawaii-desk' -NotePropertyValue ([pscustomobject]@{ latestVersion = '1.2.0'; version = '1.2.0' })
$text = $json | ConvertTo-Json -Depth 10
[System.IO.File]::WriteAllText($up, $text, (New-Object System.Text.UTF8Encoding($false)))

'userprofile done' | Add-Content $log
foreach ($old in @('floating-catgirl', 'kawaii-desk-pet')) {
    $oldKey = "HKLM:\SOFTWARE\Windhawk\Engine\Mods\$old"
    if (Test-Path $oldKey) { Remove-Item -Path $oldKey -Recurse -Force }
    Remove-Item "C:\ProgramData\Windhawk\ModsSource\$old.wh.cpp" -Force -ErrorAction SilentlyContinue
}

# Registry now points at the new build: restart the shell once more so it
# loads the new DLL and the old DLLs unlock for removal
Stop-Process -Name explorer -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Get-ChildItem 'C:\ProgramData\Windhawk\Engine\Mods\64\floating-catgirl_*.dll' -ErrorAction SilentlyContinue | Remove-Item -Force
Get-ChildItem 'C:\ProgramData\Windhawk\Engine\Mods\64\kawaii-desk-pet_*.dll' -ErrorAction SilentlyContinue | Remove-Item -Force
Get-ChildItem 'C:\ProgramData\Windhawk\Engine\Mods\64\kawaii-desk_*.dll' | Where-Object { $_.Name -ne $dllName } | Remove-Item -Force -ErrorAction SilentlyContinue
if (-not (Get-Process -Name explorer -ErrorAction SilentlyContinue)) {
    Start-Process explorer.exe
    Start-Sleep -Seconds 2
}

Write-Output 'INSTALL_OK'
"DONE $(Get-Date -Format o)" | Add-Content $log
} catch {
    "FAIL: $($_.Exception.Message) at line $($_.InvocationInfo.ScriptLineNumber)" | Add-Content $log
    throw
}
