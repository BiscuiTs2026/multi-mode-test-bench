param(
    [string]$PortName = "COM11",
    [int]$Baud = 115200
)

$sp = New-Object System.IO.Ports.SerialPort -ArgumentList @(
    $PortName,
    $Baud,
    [System.IO.Ports.Parity]::None,
    8,
    [System.IO.Ports.StopBits]::One
)
if ($null -eq $sp) {
    throw "SerialPort object was not created"
}
$sp.ReadTimeout = 300
$sp.WriteTimeout = 1000
$sp.NewLine = "`r`n"

function Read-Available {
    param($p, [int]$WaitMs)
    $sb = New-Object System.Text.StringBuilder
    $deadline = (Get-Date).AddMilliseconds($WaitMs)
    while ((Get-Date) -lt $deadline) {
        try {
            $s = $p.ReadExisting()
            if ($s.Length -gt 0) {
                [void]$sb.Append($s)
            }
        } catch {
        }
        Start-Sleep -Milliseconds 30
    }
    return $sb.ToString()
}

$out = New-Object System.Text.StringBuilder
$sp.Open()
Start-Sleep -Milliseconds 500

# Let the banner and first telemetry frames arrive, then flush.
[void]$out.Append((Read-Available $sp 2500))

$commands = @(
    "HELP",
    "ADC",
    "RGB 100 0 0",
    "RGB stat",
    "RGB off",
    "PWM buz 1000 20",
    "PWM stat",
    "PWM buz off",
    "DIST",
    "TRACK",
    "RELAY stat",
    "RELAY on",
    "RELAY stat",
    "RELAY off",
    "TEL"
)

foreach ($cmd in $commands) {
    [void]$out.Append("`r`n### CMD $cmd`r`n")
    $sp.WriteLine($cmd)
    [void]$out.Append((Read-Available $sp 900))
}

$sp.Close()
$out.ToString()
