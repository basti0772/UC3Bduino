# SPDX-License-Identifier: MIT
#Requires -Version 5.1
param([Parameter(Mandatory=$true)][string]$Port,
      [Parameter(Mandatory=$true)][ValidateSet(8,12,16)][int]$MHz,
      [ValidateRange(0,10)][int]$Resets=0)
$ErrorActionPreference='Stop'
function Open-DetectionPort {
    $dev = [IO.Ports.SerialPort]::new($Port,115200)
    $dev.ReadTimeout=3000
    $dev.WriteTimeout=1000
    $dev.DtrEnable=$true
    try { $dev.Open(); return $dev } catch { $dev.Dispose(); throw }
}
function Read-DetectionBlock {
    $result=@()
    for ($i=0; $i -lt 32; $i++) {
        $line=$serial.ReadLine().Trim()
        if ($line -eq '=== END ===') { return $result }
        $result+=$line
    }
    throw 'Missing block terminator'
}
function Get-DetectionReply([string]$Command) {
    $serial.WriteLine($Command)
    return $serial.ReadLine().Trim()
}
$identity=$null
for ($cycle=0; $cycle -le $Resets; $cycle++) {
    $serial=Open-DetectionPort
    $resetAcknowledged=$false
    try {
        $banner=Read-DetectionBlock
        $banner | Where-Object { $_ -notlike 'Serial number:*' } | ForEach-Object { Write-Host $_ }
        if ($banner -notcontains 'Hardware detection: PASS') { throw 'Detection failed' }
        $serial.WriteLine('SYST:INFO?')
        if ((Read-DetectionBlock) -join '|' -ne ($banner -join '|')) { throw 'Report mismatch' }
        $serial.WriteLine('SYST:CLOCK?')
        if ((Read-DetectionBlock) -notcontains 'PLL status: LOCKED') { throw 'PLL unlocked' }
        foreach ($q in '*IDN?','SYST:MCU?','SYST:FLASH?','SYST:RAM?','SYST:CHIPID?','SYST:REVISION?',
                          'SYST:CLOCK:XTAL?','SYST:CLOCK:CPU?','SYST:CLOCK:USB?','SYST:CLOCK:PLL?','TEST:ALL?') {
            $r=Get-DetectionReply $q
            Write-Host "$q $r"
            if (!$r -or $r -in 'FAIL','ERROR','UNKNOWN') { throw "Invalid reply to $q" }
            if ($q -in 'SYST:CLOCK:CPU?','SYST:CLOCK:USB?' -and $r -ne '48000000') { throw 'Unexpected clock' }
            if ($q -eq 'SYST:CLOCK:XTAL?' -and [int]$r -ne 1000000*$MHz) { throw 'Wrong crystal' }
        }
        $uid=Get-DetectionReply 'SYST:SERIAL?'
        if ($uid -notmatch '^[A-F0-9]{30}$' -or ($identity -and $identity -ne $uid)) { throw 'Invalid or changing UID' }
        $identity=$uid
        $estimate=[int](Get-DetectionReply 'SYST:CLOCK:MEASURE?')
        Write-Host "Live estimate $estimate Hz"
        if ([math]::Abs($estimate-$MHz*1000000) -gt $MHz*100000) { throw 'Estimate outside window' }
        $begin=[long](Get-DetectionReply 'SYST:UPTIME?')
        $watch=[Diagnostics.Stopwatch]::StartNew()
        Start-Sleep -Milliseconds 5000
        $end=[long](Get-DetectionReply 'SYST:UPTIME?')
        $watch.Stop()
        Write-Host "cycle $cycle, board $($end-$begin) ms, host $($watch.ElapsedMilliseconds) ms"
        if ([math]::Abs($end-$begin-$watch.ElapsedMilliseconds) -gt 50) { throw 'Timebase mismatch' }
        if ($cycle -lt $Resets) {
            if ((Get-DetectionReply 'SYST:RESET') -ne 'RESET') { throw 'No reset acknowledgment' }
            $resetAcknowledged=$true
        }
    } finally {
        try { $serial.Dispose() } catch [IO.IOException] {
            # Windows may lose the handle between RESET and closing the port.
            # The next checks still require physical disappearance and return.
            if (!$resetAcknowledged) { throw }
        }
    }
    if ($cycle -lt $Resets) {
        $watch=[Diagnostics.Stopwatch]::StartNew()
        while ([IO.Ports.SerialPort]::GetPortNames() -contains $Port) {
            if ($watch.Elapsed.TotalSeconds -gt 8) { throw 'CDC never disappeared' }
            Start-Sleep -Milliseconds 40
        }
        while ([IO.Ports.SerialPort]::GetPortNames() -notcontains $Port) {
            if ($watch.Elapsed.TotalSeconds -gt 25) { throw 'CDC did not return' }
            Start-Sleep -Milliseconds 100
        }
        Start-Sleep -Milliseconds 400
    }
}
Write-Host 'PASS SCPI and timebase'
