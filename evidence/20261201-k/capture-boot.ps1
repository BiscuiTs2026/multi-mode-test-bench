param(
    [string]$PortName = "COM11",
    [string]$Cli = "C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe"
)
$sp = New-Object System.IO.Ports.SerialPort -ArgumentList @(
    $PortName, 115200, [System.IO.Ports.Parity]::None, 8,
    [System.IO.Ports.StopBits]::One
)
$sp.ReadTimeout = 200
$sp.NewLine = "`r`n"
$sp.Open()
Start-Sleep -Milliseconds 100
[void]$sp.ReadExisting()
& $Cli -c port=SWD -rst 2>&1 | Out-Null
for ($i = 0; $i -lt 12; $i++) {
    Start-Sleep -Milliseconds 250
    $sp.WriteLine("OLED dump")
    Start-Sleep -Milliseconds 80
    Write-Output "### t=$([math]::Round(($i + 1) * 0.33, 1))s"
    Write-Output $sp.ReadExisting().Trim()
}
$sp.Close()
