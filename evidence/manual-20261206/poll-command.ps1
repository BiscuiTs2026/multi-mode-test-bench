param(
    [string]$PortName = "COM11",
    [string]$Command = "AHT",
    [int]$Seconds = 25,
    [int]$PeriodMs = 500
)

$ErrorActionPreference = "Stop"
$port = [System.IO.Ports.SerialPort]::new($PortName, 115200, "None", 8, "One")
$port.ReadTimeout = 100
$port.WriteTimeout = 1000
$port.DtrEnable = $false
$port.RtsEnable = $false
try {
    $port.Open()
    $port.DiscardInBuffer()
    $port.DiscardOutBuffer()
    "### poll $Command start"
    $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        $port.Write("$Command`r`n")
        $until = [DateTime]::UtcNow.AddMilliseconds($PeriodMs)
        while ([DateTime]::UtcNow -lt $until) {
            try {
                $text = $port.ReadExisting()
                if ($text) { [Console]::Write($text) }
            } catch [TimeoutException] {
            }
            Start-Sleep -Milliseconds 10
        }
    }
    "### poll end"
} finally {
    if ($port.IsOpen) { $port.Close() }
    $port.Dispose()
}
