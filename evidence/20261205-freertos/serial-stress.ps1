param(
    [string]$PortName = "COM11",
    [Parameter(Mandatory = $true)][string]$CommandFile
)

$sp = New-Object System.IO.Ports.SerialPort -ArgumentList @(
    $PortName, 115200,
    [System.IO.Ports.Parity]::None, 8,
    [System.IO.Ports.StopBits]::One
)
$sp.ReadTimeout = 200
$sp.WriteTimeout = 1000
$sp.NewLine = "`r`n"
$sp.Open()
Start-Sleep -Milliseconds 200
[void]$sp.ReadExisting()

foreach ($cmd in (Get-Content -LiteralPath $CommandFile)) {
    if ($cmd.Trim().Length -eq 0) { continue }
    Write-Output "### TX $cmd"
    $sp.WriteLine($cmd)
}

$deadline = [DateTime]::UtcNow.AddSeconds(6)
while ([DateTime]::UtcNow -lt $deadline) {
    Start-Sleep -Milliseconds 100
    $text = $sp.ReadExisting()
    if ($text.Length -gt 0) { Write-Output $text.Trim() }
}
$sp.Close()
