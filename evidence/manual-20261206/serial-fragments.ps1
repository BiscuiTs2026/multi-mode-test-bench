param([string]$PortName = "COM11")

$ErrorActionPreference = "Stop"
$port = [System.IO.Ports.SerialPort]::new($PortName, 115200, "None", 8, "One")
$port.ReadTimeout = 100
$port.WriteTimeout = 1000
$port.DtrEnable = $false
$port.RtsEnable = $false
function Read-For([int]$milliseconds) {
    $until = [DateTime]::UtcNow.AddMilliseconds($milliseconds)
    while ([DateTime]::UtcNow -lt $until) {
        try {
            $text = $script:port.ReadExisting()
            if ($text) { [Console]::Write($text) }
        } catch [TimeoutException] {
        }
        Start-Sleep -Milliseconds 5
    }
}
try {
    $port.Open()
    $port.DiscardInBuffer()
    "### MODE 2 without CRLF; must not execute"
    $port.Write("MODE 2")
    Read-For 700
    "### fragmented MODE 3: MOD, delay, E 3 + CRLF"
    $port.Write("MOD")
    Read-For 120
    $port.Write("E 3`r`n")
    Read-For 1000
    "### PING after fragmented command"
    $port.Write("PING`r`n")
    Read-For 700
    $port.Write("MODE 0`r`n")
    Read-For 700
    "### fragment test end"
} finally {
    if ($port.IsOpen) {
        try { $port.Write("MODE 0`r`n") } catch {}
        $port.Close()
    }
    $port.Dispose()
}
