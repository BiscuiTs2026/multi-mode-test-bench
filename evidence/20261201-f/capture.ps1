$ErrorActionPreference = 'Continue'
$root = 'D:\All the work\TRAEwork\AI-STM32F1-2'
$ev   = Join-Path $root 'evidence\20261201-f'
$ocd  = 'C:\Users\CHforeve\Tools\xpack-openocd-0.12.0-7\bin\openocd.exe'

$sp = New-Object System.IO.Ports.SerialPort 'COM11',115200,([System.IO.Ports.Parity]::None),8,([System.IO.Ports.StopBits]::One)
$sp.ReadTimeout = 200
$sp.Open()
Start-Sleep -Milliseconds 300

# Reset the target while the port is already open, so the boot banner is captured.
& $ocd -f interface/stlink.cfg -f target/stm32f1x.cfg -f (Join-Path $ev 'reset.cfg') *> $null

$out = New-Object System.Text.StringBuilder
$deadline = (Get-Date).AddSeconds(3)
while ((Get-Date) -lt $deadline) {
    [void]$out.Append($sp.ReadExisting())
    Start-Sleep -Milliseconds 100
}

$cmds = @('TIME','TEL','STAT','MODE','GET','SET tel 500','GET tel','SET mode 1','MODE','EVENT 1 7','TEL','ADC','AHT','HELP')
foreach ($c in $cmds) {
    $sp.Write($c + "`r`n")
    Start-Sleep -Milliseconds 450
    [void]$out.Append($sp.ReadExisting())
}

$sp.Close()
$out.ToString() | Set-Content -Path (Join-Path $ev 'serial.log') -Encoding UTF8
Write-Output ('captured ' + $out.Length + ' chars')
