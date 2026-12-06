param([string]$PortName = "COM11")

$ErrorActionPreference = "Stop"
$port = [System.IO.Ports.SerialPort]::new($PortName, 115200, "None", 8, "One")
$port.ReadTimeout = 100
$port.WriteTimeout = 1000
$port.DtrEnable = $false
$port.RtsEnable = $false

function Send-Command([string]$command) {
    "### CMD $command"
    $script:port.Write("$command`r`n")
}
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
    $port.DiscardOutBuffer()
    Send-Command "MODE 1"
    Read-For 500
    Send-Command "SET temp 300"
    Read-For 500
    "### trigger alarm; clear after 500 ms"
    Send-Command "SET temp 15"
    Send-Command "TEL"
    Read-For 500
    Send-Command "SET temp 300"
    Send-Command "MODE 0"
    Read-For 1000
    Send-Command "RELAY stat"
    Send-Command "PWM stat"
    Send-Command "RGB stat"
    Read-For 1000
    "### alarm window end"
} finally {
    if ($port.IsOpen) {
        try {
            $port.Write("SET temp 300`r`nMODE 0`r`n")
            Start-Sleep -Milliseconds 100
        } catch {
        }
        $port.Close()
    }
    $port.Dispose()
}
