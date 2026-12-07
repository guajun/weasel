[CmdletBinding(SupportsShouldProcess)]
param(
    [string[]]$Executable = @('controlresonant.exe'),
    [switch]$Disable
)
$ErrorActionPreference = 'Stop'
$key = 'HKCU:\Software\Rime\Weasel\KeyboardBypass'
foreach ($name in $Executable) {
    if ($name -notmatch '^[^\\/:*?"<>|]+\.exe$') { throw 'Specify executable basenames, not paths or wildcard rules.' }
    if (!$PSCmdlet.ShouldProcess($name, $(if ($Disable) { 'Disable keyboard bypass' } else { 'Enable passive keyboard bypass' }))) { continue }
    if ($Disable) {
        if (Test-Path -LiteralPath $key) { Remove-ItemProperty -LiteralPath $key -Name $name -ErrorAction SilentlyContinue }
    } else {
        New-Item -Path $key -Force | Out-Null
        New-ItemProperty -LiteralPath $key -Name $name -Value 1 -PropertyType DWord -Force | Out-Null
    }
}
Write-Output 'This requires the patched frontend. Exit/reopen only the affected game to reload the policy; other apps can stay running.'
