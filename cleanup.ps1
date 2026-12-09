Remove-Item 'C:\ProgramData\Windhawk\Engine\Mods\64\floating-catgirl_*.dll' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\ModsSource\floating-catgirl.wh.cpp' -Force -ErrorAction SilentlyContinue
Write-Output 'CLEAN_OK'
