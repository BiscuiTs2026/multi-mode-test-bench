param(
    [string]$PortName = "COM11",
    [int]$Baud = 115200,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Commands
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
[void]$sp.ReadExisting()   # flush banner/telemetry

foreach ($cmd in $Commands) {
    Write-Output "### CMD $cmd"
    $sp.WriteLine($cmd)
    Start-Sleep -Milliseconds 600
    Write-Output $sp.ReadExisting().Trim()
}

$sp.Close()
