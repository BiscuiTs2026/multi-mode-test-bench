param(
    [string]$PortName = 'COM11',
    [int]$DurationSec = 300,
    [string]$OutFile = 'evidence/20261206-rtos-verification/soak.log'
)

$p = [System.IO.Ports.SerialPort]::new($PortName, 115200, 'None', 8, 'One')
$p.ReadTimeout = 50
$p.DtrEnable = $false
$p.RtsEnable = $false
$writer = [IO.StreamWriter]::new((Resolve-Path (Split-Path $OutFile)).Path + '\' + (Split-Path $OutFile -Leaf), $false, [Text.UTF8Encoding]::new($false))
$writer.AutoFlush = $true
$counts = @{ Pong = 0; Help = 0; Overflow = 0; Error = 0; I2cFault = 0 }
$maxOledMs = 0

function Emit([string]$Text) {
    [Console]::Write($Text)
    $writer.Write($Text)
}
function Send([string]$Text) {
    $p.Write($Text + "`r`n")
}
function Read-Now {
    $s = $p.ReadExisting()
    if ($s) {
        Emit $s
        $counts.Pong += ([regex]::Matches($s, 'PONG')).Count
        $counts.Help += ([regex]::Matches($s, 'HELP=list commands')).Count
        $counts.Overflow += ([regex]::Matches($s, 'CMD drop=overflow')).Count
        $counts.Error += ([regex]::Matches($s, '(?m)^\S.* err=')).Count
        $counts.I2cFault += ([regex]::Matches($s, 'af=[1-9]|berr=[1-9]|to=[1-9]')).Count
        foreach ($m in [regex]::Matches($s, 'OLED (?:live )?ok ms=(\d+)')) {
            $v = [int]$m.Groups[1].Value
            if ($v -gt $script:maxOledMs) { $script:maxOledMs = $v }
        }
    }
}

$sw = [Diagnostics.Stopwatch]::StartNew()
$nextStatus = 0
$nextBurst = 0
$nextCycle = 10000
try {
    $p.Open()
    Emit ("### soak start " + [DateTime]::Now.ToString('yyyy-MM-dd HH:mm:ss.fff') + " duration=$DurationSec`r`n")
    Send 'MODE 0'
    Send 'SET temp 300'
    while ($sw.Elapsed.TotalSeconds -lt $DurationSec) {
        Read-Now
        $ms = $sw.ElapsedMilliseconds
        if ($ms -ge $nextStatus) {
            Emit "### status t_ms=$ms`r`n"
            Send 'PING'
            Send 'STAT'
            Send 'I2C'
            $nextStatus = $ms + 5000
        }
        if ($ms -ge $nextBurst) {
            Emit "### HELP burst t_ms=$ms`r`n"
            1..4 | ForEach-Object { Send 'HELP' }
            $nextBurst = $ms + 30000
        }
        if ($ms -ge $nextCycle) {
            Emit "### mode cycle t_ms=$ms`r`n"
            foreach ($mode in 1..4) {
                Send "MODE $mode"
                Start-Sleep -Milliseconds 150
                Read-Now
            }
            Send 'MODE 0'
            $nextCycle = $ms + 60000
        }
        Start-Sleep -Milliseconds 10
    }
    Read-Now
    Emit "### safe restore`r`n"
    Send 'SET temp 300'
    Send 'MODE 0'
    Send 'RGB 0 0 100'
    Send 'RELAY OFF'
    Send 'PWM buz off'
    Start-Sleep -Milliseconds 500
    Send 'PING'
    Send 'STAT'
    Send 'I2C'
    $end = $sw.ElapsedMilliseconds + 1000
    while ($sw.ElapsedMilliseconds -lt $end) {
        Read-Now
        Start-Sleep -Milliseconds 10
    }
    Emit ("### soak end elapsed_ms=" + $sw.ElapsedMilliseconds + " pong=" + $counts.Pong + " help=" + $counts.Help + " overflow=" + $counts.Overflow + " errors=" + $counts.Error + " i2c_fault_matches=" + $counts.I2cFault + " max_oled_ms=" + $maxOledMs + "`r`n")
}
finally {
    if ($p.IsOpen) { $p.Close() }
    $p.Dispose()
    $writer.Dispose()
}
