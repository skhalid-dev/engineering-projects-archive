# G3 PSCAD -> Excel Auto Export (PSCAD 5.0.1)
# Requires desktop Microsoft Excel for Windows. No third-party Python modules.
param([string]$ProjectRoot = $PSScriptRoot)
$ErrorActionPreference = 'Stop'
# CMD's %~dp0 ends in a backslash. Quoted command-line arguments with a
# trailing backslash may arrive with a literal double-quote in the argument.
# Always resolve a clean full path before constructing the Excel destination.
$ProjectRoot = [string]$ProjectRoot
$ProjectRoot = $ProjectRoot.Trim().Trim('"').TrimEnd([char]'\', [char]'/')
if (-not $ProjectRoot -or -not (Test-Path -LiteralPath $ProjectRoot -PathType Container)) {
    throw "Invalid project output folder: <$ProjectRoot>"
}
$ProjectRoot = (Resolve-Path -LiteralPath $ProjectRoot).ProviderPath
Write-Host "Resolved export folder: [$ProjectRoot]"
Write-Host "Case matching: Present_BasePF / Future_BasePF / Future_PFC (all project-layout suffixes)"

# Match stable case prefixes, not the layout suffix. Supports both
# G3_501_*_Vertical_DT_* and the earlier G3_501_*_LV_Cable(s) files.
$cases = @(
    @{ Key='G3_501_Present_BasePF'; Sheet='Present Base' },
    @{ Key='G3_501_Future_BasePF'; Sheet='Future Base' },
    @{ Key='G3_501_Future_PFC'; Sheet='Future PFC' }
)
function Read-NumericLines([string]$file) {
    $res = New-Object 'System.Collections.Generic.List[object]'
    foreach ($line in [System.IO.File]::ReadLines($file)) {
        $s = $line.Trim()
        if (-not $s -or $s.StartsWith('#')) { continue }
        $tokens = [regex]::Split($s,'\s+|,') | Where-Object { $_ -ne '' }
        if ($tokens.Count -lt 2) { continue }
        $row = New-Object 'System.Collections.Generic.List[double]'
        $isNumeric = $true
        foreach ($token in $tokens) {
            $number = 0.0
            $val = $token.Replace('D','E').Replace('d','e')
            if (-not [double]::TryParse($val,[System.Globalization.NumberStyles]::Float,[System.Globalization.CultureInfo]::InvariantCulture,[ref]$number)) {$isNumeric=$false;break}
            $row.Add($number)
        }
        if ($isNumeric) {$res.Add($row.ToArray())}
    }
    return ,$res.ToArray()
}
function Find-Run([string]$key) {
    # PSCAD places legacy outputs inside a temporary build folder, often case.gf??.
    $projectPaths = Get-ChildItem -LiteralPath $ProjectRoot -Recurse -Filter '*.inf' -File -ErrorAction SilentlyContinue |
        Where-Object { $_.BaseName -like "$key*" -or $_.DirectoryName -like "*$key*" } |
        Sort-Object LastWriteTime -Descending
    Write-Host "Searching case [$key]: $(@($projectPaths).Count) matching INF file(s)"
    foreach ($inf in $projectPaths) {
        $outs = @(Get-ChildItem -LiteralPath $inf.DirectoryName -Filter '*.out' -File |
            Where-Object { $_.BaseName -eq $inf.BaseName -or $_.BaseName -like "$($inf.BaseName)_*" } |
            Sort-Object Name)
        if ($outs.Count -gt 0) {
            Write-Host "FOUND [$key]: $($inf.FullName) and $($outs.Count) OUT file(s)"
            return @{Inf=$inf;Outs=$outs}
        }
    }
    Write-Warning "No matching INF/OUT pair found for [$key]"
    return $null
}
function Parse-Info([string]$path) {
    $result=@{}
    $content=[System.IO.File]::ReadAllText($path)
    $matches=[regex]::Matches($content,'PGB\(\s*(\d+)\s*\).*?(?=PGB\(|$)',[System.Text.RegularExpressions.RegexOptions]::Singleline)
    foreach($m in $matches) {
        $num=[int]$m.Groups[1].Value
        $descMatch=[regex]::Match($m.Value,'Desc\s*=\s*"([^"]*)"')
        $unitMatch=[regex]::Match($m.Value,'Units\s*=\s*"([^"]*)"')
        $desc=if($descMatch.Success){$descMatch.Groups[1].Value}else{"Channel $num"}
        $unit=if($unitMatch.Success){$unitMatch.Groups[1].Value}else{''}
        $result[$num]=@{Name=$desc;Unit=$unit}
    }
    return $result
}
function Set-DataRange($sheet,[object[,]]$data,[int]$rows,[int]$cols) {
    $range=$sheet.Range($sheet.Cells(1,1),$sheet.Cells($rows,$cols))
    $range.Value2=$data
    $sheet.Rows(1).Font.Bold=$true
    $sheet.Rows(1).Interior.Color=0xC8D6E5
    $sheet.Rows(1).AutoFilter() | Out-Null
    $sheet.Columns('A:A').ColumnWidth=15
    for($j=2;$j -le $cols;$j++) {$sheet.Columns($j).ColumnWidth=19}
    $sheet.Activate() | Out-Null
    $sheet.Range('B2').Select() | Out-Null
    $sheet.Application.ActiveWindow.FreezePanes=$true
}
function New-TimeChart($sheet,[int]$n,[int]$last,[string]$type,[string]$title,[int]$top) {
    if ($last -lt 3 -or $n -lt 2) {return}
    $chartObj=$sheet.ChartObjects().Add(55,$top,720,280)
    $chart=$chartObj.Chart
    $chart.ChartType=4  # xlLine
    $chart.HasTitle=$true
    $chart.ChartTitle.Text=$title
    $count=0
    for($j=2;$j -le $n -and $count -lt 6;$j++) {
        $label=[string]$sheet.Cells(1,$j).Value2
        $search=$label.ToLowerInvariant()
        $isMatch= switch ($type) {
            'Voltage' { $search -match '(volt|_v\b|bus|rmu)' }
            'Current' { $search -match '(curr|_i\b|amp)' }
            'Power'   { $search -match '(power|_p\b|_q\b|kw|mvar|kvar|mw)' }
        }
        if (-not $isMatch) {continue}
        $s=$chart.SeriesCollection().NewSeries()
        $s.Name=$label
        $s.XValues=$sheet.Range($sheet.Cells(2,1),$sheet.Cells($last,1))
        $s.Values=$sheet.Range($sheet.Cells(2,$j),$sheet.Cells($last,$j))
        $count++
    }
    if ($count -eq 0) {$chartObj.Delete();return}
    $chart.HasLegend=$true
}
$excel=$null
try {
    $excel=New-Object -ComObject Excel.Application
    $excel.Visible=$false
    $excel.DisplayAlerts=$false
    $book=$excel.Workbooks.Add()
    while ($book.Worksheets.Count -gt 1) {$book.Worksheets.Item($book.Worksheets.Count).Delete()}
    $summary=$book.Worksheets.Item(1)
    $summary.Name='Case Summary'
    $summary.Cells(1,1).Value2='PSCAD G3 | Automatically exported operating cases'
    $summary.Cells(2,1).Value2='Measured data; mean over final 20% of time samples; no fabricated readings'
    $summary.Cells(4,1).Value2='Case'
    $summary.Cells(4,2).Value2='Signal'
    $summary.Cells(4,3).Value2='Units (PSCAD)'
    $summary.Cells(4,4).Value2='Steady-state mean'
    $summary.Cells(4,5).Value2='Last sample'
    $summary.Cells(4,6).Value2='Source output folder'
    $sumRow=5
    foreach ($case in $cases) {
        $run=Find-Run $case.Key
        if ($null -eq $run) {
            $summary.Cells($sumRow,1).Value2=$case.Sheet
            $summary.Cells($sumRow,2).Value2='No .inf/.out found; run this case in PSCAD first'
            $sumRow++
            continue
        }
        $channelMap=Parse-Info $run.Inf.FullName
        $all = @()
        foreach ($o in $run.Outs) {$all+= ,(Read-NumericLines $o.FullName)}
        if($all.Count -eq 0 -or $all[0].Count -eq 0) {continue}
        # Align PSCAD split output files by row. First column in each file is simulation time.
        $nrows=($all | ForEach-Object {$_.Count} | Measure-Object -Minimum).Minimum
        if (-not $nrows) {continue}
        $channels=0
        foreach($block in $all){$channels+=$block[0].Count-1}
        $maxExcelRows=[Math]::Min([int]$nrows,20000)
        $step=[Math]::Max(1,[int][Math]::Ceiling($nrows/$maxExcelRows))
        $dataRows=[int][Math]::Floor(($nrows-1)/$step)+1
        $data=New-Object 'object[,]' ($dataRows+1),($channels+1)
        $data[0,0]='Time (s)'
        for($ch=1;$ch -le $channels;$ch++) {
            $label=if($channelMap.ContainsKey($ch)){$channelMap[$ch].Name}else{"Output $ch"}
            $unit=if($channelMap.ContainsKey($ch)){$channelMap[$ch].Unit}else{''}
            $data[0,$ch]=if($unit){"$label ($unit)"}else{$label}
        }
        $blocks=@($all)
        $outRow=1
        for($ix=0;$ix -lt $nrows;$ix+=$step) {
            $data[$outRow,0]=$blocks[0][$ix][0]
            $col=1
            foreach($block in $blocks) {
                $r=$block[$ix]
                for($z=1;$z -lt $r.Count;$z++) {$data[$outRow,$col]=[double]$r[$z];$col++}
            }
            $outRow++
        }
        $sheet=$book.Worksheets.Add()
        $sheet.Name=$case.Sheet
        Set-DataRange $sheet $data ($dataRows+1) ($channels+1)
        New-TimeChart $sheet ($channels+1) ($dataRows+1) 'Voltage' "$($case.Sheet): Voltages" 20
        New-TimeChart $sheet ($channels+1) ($dataRows+1) 'Current' "$($case.Sheet): Currents" 320
        New-TimeChart $sheet ($channels+1) ($dataRows+1) 'Power' "$($case.Sheet): Powers" 620
        $start=[int][Math]::Floor($nrows*0.8)
        for($ch=1;$ch -le $channels;$ch++) {
            $blockNum=[int][Math]::Floor(($ch-1)/10)
            $blockCh=(($ch-1)%10)+1
            if($blockNum -ge $blocks.Count) {continue}
            $values=New-Object 'System.Collections.Generic.List[double]'
            for($ix=$start;$ix -lt $nrows;$ix++) {$values.Add($blocks[$blockNum][$ix][$blockCh])}
            if($values.Count -eq 0){continue}
            $avg=($values | Measure-Object -Average).Average
            $summary.Cells($sumRow,1).Value2=$case.Sheet
            $summary.Cells($sumRow,2).Value2=[string]$data[0,$ch]
            $summary.Cells($sumRow,3).Value2=if($channelMap.ContainsKey($ch)){$channelMap[$ch].Unit}else{''}
            $summary.Cells($sumRow,4).Value2=[double]$avg
            $summary.Cells($sumRow,5).Value2=[double]$values[$values.Count-1]
            $summary.Cells($sumRow,6).Value2=$run.Inf.DirectoryName
            $sumRow++
        }
    }
    $summary.Rows(4).Font.Bold=$true
    $summary.Rows(4).Interior.Color=0xC8D6E5
    foreach($col in @('A','B','C','D','E')){$summary.Columns("$($col):$($col)").AutoFit() | Out-Null}
    $summary.Columns('B:B').ColumnWidth=38
    $summary.Columns('F:F').ColumnWidth=48
    # Excel COM SaveAs is sensitive to long paths, open/locked target files,
    # and Windows permissions. Save into the local TEMP folder first.
    $tempRoot=[System.IO.Path]::GetTempPath()
    $tempXlsx=Join-Path $tempRoot ('G3_PSCAD_'+[guid]::NewGuid().ToString('N')+'.xlsx')
    Write-Host "Saving temporary Excel workbook: $tempXlsx"
    try {
        $book.SaveAs([string]$tempXlsx, [int]51)
    } catch {
        Write-Host 'Excel SaveAs failed even in the Windows TEMP folder.'
        Write-Host 'Try creating and saving a blank .xlsx manually in Excel first.'
        throw
    }
    $book.Close($false)
    if (-not (Test-Path -LiteralPath $tempXlsx)) {throw "Excel reported no error, but did not create: $tempXlsx"}
    $path=[System.IO.Path]::Combine($ProjectRoot, 'G3_PSCAD_Automatic_Results.xlsx')
    Write-Host "Copying workbook to: [$path]"
    # If the workbook is open or locked, never try to overwrite it.
    try {
        Copy-Item -LiteralPath $tempXlsx -Destination $path -Force -ErrorAction Stop
    } catch {
        $timestamp=Get-Date -Format 'yyyyMMdd_HHmmss'
        $path=[System.IO.Path]::Combine($ProjectRoot, "G3_PSCAD_Automatic_Results_$timestamp.xlsx")
        Write-Host "Retrying copy to: [$path]"
        Copy-Item -LiteralPath $tempXlsx -Destination $path -ErrorAction Stop
        Write-Warning 'Existing workbook was open/locked; saved using a timestamped filename.'
    }
    Remove-Item -LiteralPath $tempXlsx -Force -ErrorAction SilentlyContinue
    Write-Host "SUCCESS: Excel workbook saved to: $path"
} finally {
    if ($excel) {
        try {$excel.Quit()} catch {}
        [System.Runtime.Interopservices.Marshal]::FinalReleaseComObject($excel) | Out-Null
    }
}
