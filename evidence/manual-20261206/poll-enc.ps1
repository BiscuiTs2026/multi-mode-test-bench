param(
    [string]$PortName = "COM11",
    [int]$Seconds = 20
)

$ErrorActionPreference = "Stop"
$port = [System.IO.Ports.SerialPort]::new($PortName, 115200, "None", 8, "One")
$port.NewLine = "`r`n"
$port.ReadTimeout = 100
$port.WriteTimeout = 1000
$port.DtrEnable = $false
$port.RtsEnable = $false
try {
    $port.Open()
    $port.DiscardInBuffer()
    $port.DiscardOutBuffer()
    "### poll start; hold then release the encoder pushbutton"
    $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        $port.Write("ENC`r`n")
        $until = [DateTime]::UtcNow.AddMilliseconds(500)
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
