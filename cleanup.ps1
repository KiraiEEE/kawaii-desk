Remove-Item 'C:\ProgramData\Windhawk\Engine\Mods\64\kawaii-desk_*.dll' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\Engine\Mods\64\kawaii-desk-pet_*.dll' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\Engine\Mods\64\floating-catgirl_*.dll' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\ModsSource\kawaii-desk.wh.cpp' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\ModsSource\kawaii-desk-pet.wh.cpp' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\ProgramData\Windhawk\ModsSource\floating-catgirl.wh.cpp' -Force -ErrorAction SilentlyContinue
Remove-Item 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk' -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\kawaii-desk-pet' -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\floating-catgirl' -Recurse -Force -ErrorAction SilentlyContinue
Write-Output 'CLEANUP_OK'
