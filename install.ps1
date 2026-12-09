$ErrorActionPreference = 'Stop'
$dllName = 'kawaii-desk-pet_1.1.0_9000002.dll'
$dllSrc = 'C:\Users\KiraiEEE\Desktop\kawaii\build\' + $dllName
$srcSrc = 'C:\Users\KiraiEEE\Desktop\kawaii\kawaii-desk-pet.wh.cpp'

New-Item -ItemType Directory -Force -Path 'C:\ProgramData\Windhawk\Engine\Mods\64' | Out-Null
New-Item -ItemType Directory -Force -Path 'C:\ProgramData\Windhawk\ModsSource' | Out-Null
Copy-Item $dllSrc ("C:\ProgramData\Windhawk\Engine\Mods\64\" + $dllName) -Force
Copy-Item $srcSrc 'C:\ProgramData\Windhawk\ModsSource\kawaii-desk-pet.wh.cpp' -Force

$key = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk-pet'
New-Item -Path $key -Force | Out-Null
New-ItemProperty -Path $key -Name LibraryFileName -Value $dllName -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Disabled -Value 0 -PropertyType DWord -Force | Out-Null
New-ItemProperty -Path $key -Name Include -Value 'explorer.exe' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Exclude -Value '' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Architecture -Value 'x86-64' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $key -Name Version -Value '1.1.0' -PropertyType String -Force | Out-Null
$now = [int64]([double](Get-Date -UFormat '%s'))
New-ItemProperty -Path $key -Name SettingsChangeTime -Value ([int]$now) -PropertyType DWord -Force | Out-Null

$settings = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk-pet\Settings'
New-Item -Path $settings -Force | Out-Null
$dwords = @{
    SizePercent = 100; OpacityPercent = 100; AlwaysOnTop = 1; KeepOnScreen = 1
    FloatEnabled = 1; FloatAmplitude = 9; FloatSpeed = 50; AutoSwitch = 1
    SwitchSeconds = 15; TransparentOnly = 1; NsfwEnabled = 0
    FadeInEffect = 1; WobbleEffect = 1; BreathEffect = 0
    ShadowEffect = 1; HeartsEffect = 1
}
foreach ($name in $dwords.Keys) {
    New-ItemProperty -Path $settings -Name $name -Value ([int]$dwords[$name]) -PropertyType DWord -Force | Out-Null
}
New-ItemProperty -Path $settings -Name PreferredTags -Value '' -PropertyType String -Force | Out-Null
New-ItemProperty -Path $settings -Name NegativeTags -Value '' -PropertyType String -Force | Out-Null

$up = 'C:\ProgramData\Windhawk\userprofile.json'
$json = Get-Content $up -Raw | ConvertFrom-Json
if ($json.mods.PSObject.Properties['floating-catgirl']) {
    $json.mods.PSObject.Properties.Remove('floating-catgirl')
}
if (-not $json.mods.PSObject.Properties['kawaii-desk-pet']) {
    $json.mods | Add-Member -NotePropertyName 'kawaii-desk-pet' -NotePropertyValue ([pscustomobject]@{ latestVersion = '1.1.0'; version = '1.1.0' })
} else {
    $json.mods.'kawaii-desk-pet'.latestVersion = '1.1.0'
    $json.mods.'kawaii-desk-pet'.version = '1.1.0'
}
$text = $json | ConvertTo-Json -Depth 10
[System.IO.File]::WriteAllText($up, $text, (New-Object System.Text.UTF8Encoding($false)))

$oldKey = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\floating-catgirl'
if (Test-Path $oldKey) { Remove-Item -Path $oldKey -Recurse -Force }
Get-ChildItem 'C:\ProgramData\Windhawk\Engine\Mods\64\floating-catgirl_*.dll' -ErrorAction SilentlyContinue | Remove-Item -Force
Remove-Item 'C:\ProgramData\Windhawk\ModsSource\floating-catgirl.wh.cpp' -Force -ErrorAction SilentlyContinue

Write-Output 'INSTALL_OK'
