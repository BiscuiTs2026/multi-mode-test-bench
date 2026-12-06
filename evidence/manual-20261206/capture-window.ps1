param(
    [string]$PortName = "COM11",
    [int]$Seconds = 20
)

$sp = New-Object System.IO.Ports.SerialPort -ArgumentList @(
    $PortName, 115200,
    [System.IO.Ports.Parity]::None, 8,
    [System.IO.Ports.StopBits]::One
)
$sp.ReadTimeout = 100
$sp.NewLine = "`r`n"
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.Open()
[void]$sp.ReadExisting()
Write-Output "### capture start; perform the requested physical action now"
$sw = [Diagnostics.Stopwatch]::StartNew()
while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
    Start-Sleep -Milliseconds 100
    $s = $sp.ReadExisting()
    if ($s.Length -gt 0) {
        Write-Output ("[{0,8}ms] {1}" -f $sw.ElapsedMilliseconds, $s.Trim())
    }
}
$sp.Close()
Write-Output "### capture end"
