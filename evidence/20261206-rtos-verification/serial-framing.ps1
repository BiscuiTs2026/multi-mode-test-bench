param([string]$PortName = 'COM11')

$p = [System.IO.Ports.SerialPort]::new($PortName, 115200, 'None', 8, 'One')
$p.ReadTimeout = 100
$p.DtrEnable = $false
$p.RtsEnable = $false

function Read-For([int]$Ms = 350) {
    $sw = [Diagnostics.Stopwatch]::StartNew()
    while ($sw.ElapsedMilliseconds -lt $Ms) {
        Start-Sleep -Milliseconds 10
        $s = $p.ReadExisting()
        if ($s) { Write-Output $s -NoEnumerate }
    }
}

try {
    $p.Open()
    Read-For 400
    '### baseline MODE 0 + PING'
    $p.Write("MODE 0`r`nPING`r`n")
    Read-For

    '### fragments MOD + 50 ms + E 1'
    $p.Write('MOD')
    Start-Sleep -Milliseconds 50
    $p.Write("E 1`r`n")
    Read-For
    $p.Write("MODE 0`r`n")
    Read-For

    '### fragments P + 20 ms + I + 20 ms + NG'
    $p.Write('P')
    Start-Sleep -Milliseconds 20
    $p.Write('I')
    Start-Sleep -Milliseconds 20
    $p.Write("NG`r`n")
    Read-For

    '### two commands in one write'
    $p.Write("PING`r`nPING`r`n")
    Read-For

    '### overlong line then recovery'
    $p.Write(('A' * 200) + "`r`n")
    Read-For
    $p.Write("PING`r`n")
    Read-For

    '### no newline; 100 ms idle executes'
    $p.Write('MODE 2')
    Read-For 400
    $p.Write("MODE 0`r`nPING`r`n")
    Read-For
}
finally {
    if ($p.IsOpen) { $p.Close() }
    $p.Dispose()
}
