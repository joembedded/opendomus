# KiCad 10 / OpenDomus 8 x 1-Wire
[CmdletBinding()]
param([string]$KiCad = 'C:\Program Files\KiCad\10.0\bin\kicad-cli.exe')
$ErrorActionPreference = 'Stop'
$base = Join-Path $PSScriptRoot 'od_xiao_samd21'
$raw = Join-Path $PSScriptRoot 'jlcpcb_entwurf'
$outDir = Join-Path $PSScriptRoot 'jlcpcb'
$plots = Join-Path $raw 'gerber'
New-Item -ItemType Directory -Force -Path $raw,$outDir,$plots | Out-Null
$rawBom = Join-Path $raw 'KiCad_BOM.csv'
$rawPos = Join-Path $raw 'KiCad_POS.csv'

& $KiCad sch erc --exit-code-violations -o "$raw/ERC.rpt" "$base.kicad_sch"
if ($LASTEXITCODE) {throw 'ERC failed. Check ERC.rpt.'}
& $KiCad pcb drc --refill-zones --all-track-errors --schematic-parity --exit-code-violations -o "$raw/DRC.rpt" "$base.kicad_pcb"
if ($LASTEXITCODE) {throw 'DRC or schematic parity check failed. Check DRC.rpt.'}

# Compare the saved schematic with the intended pinout, independently of PCB parity.
& $KiCad sch export netlist --format kicadxml -o "$raw/netlist.xml" "$base.kicad_sch"
if ($LASTEXITCODE) {throw 'Netlist export failed.'}
[xml]$schematic = Get-Content -Raw -Encoding UTF8 -LiteralPath "$raw/netlist.xml"
$pinNet = @{}
foreach ($net in $schematic.export.nets.net) {
    foreach ($node in $net.node) { $pinNet["$($node.ref).$($node.pin)"] = $net.name }
}
$pads = 2,3,4,5,11,10,9,6
for ($index=0; $index -lt 8; $index++) {
    $ow = "/OW$($index+1)"
    $j = "J$($index+4)"
    $r = "R$($index+8)"
    if ($pinNet["$j.1"] -ne 'GND' -or $pinNet["$j.2"] -ne $ow -or $pinNet["$j.3"] -ne '+3V3' -or
        $pinNet["$r.1"] -ne '+3V3' -or $pinNet["$r.2"] -ne $ow -or $pinNet["U1.$($pads[$index])"] -ne $ow -or
        @($pinNet.Values | Where-Object {$_ -eq $ow}).Count -ne 3) {throw "Unexpected wiring for $ow."}
}
& $KiCad sch export bom --fields 'Value,Reference,Footprint,LCSC,Spezifikation,MPN' --labels 'Value,Ref,Package,LCSC,Spec,MPN' --exclude-dnp -o $rawBom "$base.kicad_sch"
if ($LASTEXITCODE) {throw 'BOM export failed.'}
& $KiCad pcb export pos --format csv --units mm --smd-only --side front --exclude-dnp -o $rawPos "$base.kicad_pcb"
if ($LASTEXITCODE) {throw 'Placement export failed.'}
$parts = @(Import-Csv -LiteralPath $rawBom)
$positions = @(Import-Csv -LiteralPath $rawPos)
$expected = 'C1 C2 C3 C4 D1 D2 D3 Q1 Q2 Q3 R1 R2 R3 R4 R5 R6 R8 R9 R10 R11 R12 R13 R14 R15 U2'.Split(' ')
if ((Compare-Object $expected $parts.Ref) -or (Compare-Object $expected $positions.Ref)) {
    throw 'The BOM and placement file must both contain the expected 25 parts.'
}
foreach ($pos in $positions) {
    $part = $parts | Where-Object Ref -eq $pos.Ref
    if ($pos.Side -ne 'top' -or $part.Value -ne $pos.Val -or $part.Package.Split(':')[-1] -ne $pos.Package -or
        $part.LCSC -notmatch '^C[0-9]+$' -or !$part.MPN) {throw "Check part $($pos.Ref)."}
    if ($pos.Ref -match '^R([89]|1[0-5])$' -and ($part.Value -ne '1k5' -or $part.LCSC -ne 'C22843' -or
        $part.Spec -ne '0603 / 1%' -or $pos.Package -ne 'R_0603_1608Metric')) {throw "Check pull-up $($pos.Ref)."}
}
& $KiCad pcb export gerbers --check-zones --subtract-soldermask --layers 'F.Cu,B.Cu,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,F.Paste,Edge.Cuts' -o "$plots/" "$base.kicad_pcb"
if ($LASTEXITCODE) {throw 'Gerber export failed.'}
& $KiCad pcb export drill --format excellon --drill-origin absolute --excellon-units mm --excellon-separate-th --generate-report --report-path "$raw/drill.rpt" -o "$plots/" "$base.kicad_pcb"
if ($LASTEXITCODE) {throw 'Drill export failed.'}

$csvOptions = @{NoTypeInformation=$true; Encoding='UTF8'}
$parts | ForEach-Object {
    [PSCustomObject]@{
        Comment = (($_.Value + ' ' + $_.Spec).Trim())
        Designator = $_.Ref
        Footprint = $_.Package.Split(':')[-1]
        'LCSC Part #' = $_.LCSC
        MPN = $_.MPN
    }
} | Export-Csv @csvOptions -LiteralPath (Join-Path $outDir 'BOM.csv')
$positions | ForEach-Object {
    [PSCustomObject]@{
        Designator = $_.Ref
        'Mid X' = $_.PosX + 'mm'
        'Mid Y' = $_.PosY + 'mm'
        Layer = 'Top'
        Rotation = $_.Rot
    }
} | Export-Csv @csvOptions -LiteralPath (Join-Path $outDir 'CPL.csv')

# Include only the freshly generated fabrication layers, with no job file or subdirectory.
$files = foreach ($suffix in 'F_Cu.gtl','B_Cu.gbl','F_Mask.gts','B_Mask.gbs','F_Silkscreen.gto','B_Silkscreen.gbo','F_Paste.gtp','Edge_Cuts.gm1','PTH.drl','NPTH.drl') {
    $file = Get-Item -LiteralPath (Join-Path $plots "od_xiao_samd21-$suffix")
    if (!$file.Length) {throw "Empty file $suffix."}
    $file.FullName
}
Compress-Archive -LiteralPath $files -DestinationPath (Join-Path $outDir 'od_xiao_samd21_1wire-Gerber.zip') -Force
Write-Output "Exported $($parts.Count) top-side placements. Check polarity and rotation in the JLCPCB preview."
