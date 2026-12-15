param(
    [Parameter(Mandatory=$true)][string]$Executable,
    [Parameter(Mandatory=$true)][string]$Iwad
)
$ErrorActionPreference = 'Stop'
$assembly = [Reflection.Assembly]::LoadFile((Resolve-Path -LiteralPath $Executable).Path)
$data = $assembly.GetType('Data', $true)
$flags = [Reflection.BindingFlags]'Static,NonPublic'
function Invoke-Data([string]$Name, [object[]]$Arguments) {
    $data.GetMethod($Name, $flags).Invoke($null, $Arguments)
}
function Assert([bool]$Condition, [string]$Message) {
    if (!$Condition) { throw $Message }
    Write-Output "PASS $Message"
}
$logoStream=$assembly.GetManifestResourceStream('tuin-engine-logo.png')
Assert ($null -ne $logoStream) 'Tuin Engine logo embedded'
Add-Type -AssemblyName System.Drawing
$logo=[System.Drawing.Image]::FromStream($logoStream)
Assert ($logo.Width -gt $logo.Height*2) 'wide pixel logo proportions preserved'
$logo.Dispose();$logoStream.Dispose()
$main = Invoke-Data 'BundledResource' @('FluidWeapons.pk3')
$sounds = Invoke-Data 'BundledResource' @('FluidWeapons-SFX.pk3')
$monsters = Invoke-Data 'BundledResource' @('FluidMonsters.pk3')
Assert ((Invoke-Data 'FluidPack' @($main)) -eq 1) 'embedded weapon pack recognized'
foreach ($pack in @($main, $sounds, $monsters)) {
    Assert ($null -eq (Invoke-Data 'Pk3Issue' @($pack))) 'embedded native pack accepted'
}
foreach ($selection in @(@(), @($main), @($main, $sounds, $monsters))) {
    $arguments = Invoke-Data 'BundledArguments' @($Iwad, [string[]]$selection)
    Assert ($arguments.Contains('-fluidweapons ')) 'bundled launch reaches native weapon loader'
    Assert (([regex]::Matches($arguments, '-fluidweapons ')).Count -eq 1) 'saved selections do not duplicate bundled weapons'
    Assert (!$arguments.Contains(' -file ')) 'bundled packs excluded from generic PK3 loader'
}
Write-Output 'Bundled launcher checks passed'
