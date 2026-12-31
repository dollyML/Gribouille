# Fabrique le paquet du Microsoft Store à partir de build/store/app. Demande Windows et son SDK.
#   pwsh store/empaqueter.ps1
$ErrorActionPreference = 'Stop'
$store = "$PSScriptRoot/../build/store"
$sdk = Get-ChildItem 'C:/Program Files (x86)/Windows Kits/10/bin/10.*/x64' | Where-Object { Test-Path "$_/makepri.exe" } | Sort-Object { [version]$_.Parent.Name } | Select-Object -Last 1
function Run($tool, [Parameter(ValueFromRemainingArguments)]$rest) {
    $said = & "$sdk/$tool" @rest 2>&1
    if ($LASTEXITCODE) { $said; throw "$tool a échoué" }
}
# L'index des images : il dit à Windows laquelle prendre selon la taille de l'écran.
Run makepri.exe createconfig /cf "$store/pri.xml" /dq fr /pv 10.0.0 /o
Run makepri.exe new /pr "$store/app" /cf "$store/pri.xml" /mn "$store/app/AppxManifest.xml" /of "$store/app/resources.pri" /o
Run makeappx.exe pack /d "$store/app" /p "$store/Gribouille.msix" /o
Get-Item "$store/Gribouille.msix" | Select-Object Name, Length
