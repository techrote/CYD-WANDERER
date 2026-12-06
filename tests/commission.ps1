param([ValidatePattern('^COM[1-9][0-9]*$')][string]$Port='COM14')
$ErrorActionPreference='Stop'
if($Port -eq 'COM13'){throw 'COM13 is reserved for the VISI0NS comparison board.'}
$serial=[IO.Ports.SerialPort]::new($Port,115200,'None',8,'One')
$serial.DtrEnable=$false; $serial.RtsEnable=$false
function Exchange([string]$InputChar,[string]$Expected,[int]$Seconds){
    $serial.Write($InputChar)
    $until=[DateTime]::UtcNow.AddSeconds($Seconds)
    $received=''
    do {
        Start-Sleep -Milliseconds 80
        $received+=$serial.ReadExisting()
        if($received -match $Expected){Write-Output $received.Trim();return}
    } while([DateTime]::UtcNow -lt $until)
    throw "Expected [$Expected] after [$InputChar], received: $received"
}
try {
    $serial.Open()
    Start-Sleep -Milliseconds 900
    $serial.ReadExisting() | Write-Output
    Exchange '?' 'scene=0 switches=0 arrivals=0.*touch=1.*frames=[1-9]' 5
    Exchange 'w' 'accepted=0' 2
    Exchange 'o' 'arrived ' 7
    Exchange 'c' 'arrived ' 7
    Exchange 'l' 'no-reset scene switch=1 generation=1' 8
    Exchange '?' 'scene=1 switches=1 arrivals=3.*touch=1.*frames=[1-9]' 3
    Exchange 'l' 'no-reset scene switch=0 generation=2' 14
    Exchange '?' 'scene=0 switches=2 arrivals=4.*touch=1.*frames=[1-9]' 3
} finally {
    if($serial.IsOpen){$serial.Close()}
    $serial.Dispose()
}

