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
Assert ($null -eq (Invoke-Data 'GameIssue' @($Iwad))) 'base game passes startup checks'
Assert ((Invoke-Data 'GameIssue' @("$Iwad.not-present")) -match 'missing') 'missing IWAD reported'
Assert ((Invoke-Data 'ExitReason' @(12)) -match 'Incompatible') 'map mismatch reported'
Assert ((Invoke-Data 'ExitReason' @(13)) -match 'picker failed') 'picker failure reported'
$safeArgs=Invoke-Data 'DisplayArguments' @('profile folder\graphics.cfg',$true)
$playArgs=Invoke-Data 'DisplayArguments' @('profile folder\graphics.cfg',$false)
Assert ($safeArgs -eq ' -graphics "profile folder\graphics.cfg" -safemode') 'Safe Mode requests windowed software rendering'
Assert ($playArgs -eq ' -graphics "profile folder\graphics.cfg" -fullscreen') 'normal Play keeps the original display arguments'
$privateLog=[IO.Path]::GetTempFileName()
try {
    [IO.File]::WriteAllText($privateLog,"[launcher] Preparation failed: C:\Users\PrivateUser\missing.wad")
    $summary=Invoke-Data 'LastResult' @($privateLog)
    Assert ($summary -match 'preparation failed' -and $summary -notmatch 'PrivateUser') 'report omits private log paths'
    [IO.File]::WriteAllText($privateLog,"[err] Game selection cancelled.`n[launcher] Engine exit code: 0")
    Assert ((Invoke-Data 'LastResult' @($privateLog)) -match 'cancelled') 'picker cancellation distinguished from failure'
} finally { [IO.File]::Delete($privateLog) }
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
$notices=$assembly.GetManifestResourceStream('TUIN-NOTICES.zip')
Assert ($null -ne $notices) 'full original licences and credits embedded'
Add-Type -AssemblyName System.IO.Compression
$zip=[IO.Compression.ZipArchive]::new($notices,[IO.Compression.ZipArchiveMode]::Read,$false)
$reader=[IO.StreamReader]::new($zip.GetEntry('MANIFEST.json').Open())
$manifest=$reader.ReadToEnd() | ConvertFrom-Json
$reader.Dispose()
$sha=[Security.Cryptography.SHA256]::Create()
$count=0
foreach($property in $manifest.PSObject.Properties){
    $entry=$zip.GetEntry($property.Name)
    if(!$entry){throw "Missing original notice: $($property.Name)"}
    $stream=$entry.Open()
    $hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()
    $stream.Dispose()
    if($hash -ne $property.Value.sha256 -or $entry.Length -ne $property.Value.bytes){throw "Original notice differs: $($property.Name)"}
    $count++
}
$sha.Dispose();$zip.Dispose()
Assert ($count -ge 43) 'all original notice bytes match the embedded manifest'
Write-Output 'Bundled launcher checks passed'
