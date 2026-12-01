param(
    [string]$PortName = "COM11",
    [int]$Baud = 115200,
    [Parameter(Mandatory = $true)][string]$CommandFile,
    [int]$WaitMs = 700
)

$sp = New-Object System.IO.Ports.SerialPort -ArgumentList @(
    $PortName, $Baud,
    [System.IO.Ports.Parity]::None, 8,
    [System.IO.Ports.StopBits]::One
)
$sp.ReadTimeout = 300
$sp.WriteTimeout = 1000
$sp.NewLine = "`r`n"
$sp.Open()
Start-Sleep -Milliseconds 300
[void]$sp.ReadExisting()

foreach ($cmd in (Get-Content -LiteralPath $CommandFile)) {
    if ($cmd.Trim().Length -eq 0) { continue }
    Write-Output "### CMD $cmd"
    $sp.WriteLine($cmd)
    Start-Sleep -Milliseconds $WaitMs
    Write-Output $sp.ReadExisting().Trim()
}

$sp.Close()
