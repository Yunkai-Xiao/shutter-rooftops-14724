[CmdletBinding()]
param(
    [ValidateSet('Test','Play','Demo','Starter','Build','Gallery','Controls','Sound','All')]
    [string]$Action='Test',
    [string]$Engine=$env:UE_ROOT,
    [switch]$NoBuild,
    [switch]$NegativeControl
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if (!$Engine) {
    $reg=Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' -ErrorAction SilentlyContinue
    foreach ($candidate in @($reg.InstalledDirectory,"$env:ProgramFiles\Epic Games\UE_5.9",'D:\Epic Games\UE_5.9')) {
        if ($candidate -and (Test-Path "$candidate\Engine\Build\Build.version")) { $Engine=$candidate;break }
    }
}
if (!$Engine) {throw 'Set UE_ROOT or pass -Engine with the folder containing Engine.'}
$v=Get-Content "$Engine\Engine\Build\Build.version" -Raw | ConvertFrom-Json
if ("$($v.MajorVersion).$($v.MinorVersion).$($v.PatchVersion)" -ne '5.9.0') {throw 'Use Unreal Engine 5.9.0.'}
$build="$Engine\Engine\Build\BatchFiles\Build.bat"
$exe="$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$common=@('-game','-nosplash','-NoP4','-NoLiveCoding','-NoAnalytics','-NoSteam','-NoLogTimes','-NoScreenMessages')
$screen=@('-windowed','-ResX=1280','-ResY=720','-ForceRes','-d3d11')
function Test-FilmPictures([string]$folder,[string[]]$images,[int]$width,[int]$height) {
    Add-Type -AssemblyName System.Drawing
    $seen=@{}
    $minColors=65536
    foreach($name in $images) {
        $file=Join-Path $folder $name
        $bitmap=[Drawing.Bitmap]::new($file)
        try {
            if ($bitmap.Width -ne $width -or $bitmap.Height -ne $height) {throw "Wrong size $file"}
            $colors=@{}
            $samples=[Collections.Generic.List[int]]::new()
            for ($y=3;$y -lt $height;$y+=7) {
                for ($x=3;$x -lt $width;$x+=7) {
                    $value=$bitmap.GetPixel($x,$y).ToArgb()
                    $colors[$value]=1
                    $samples.Add($value)
                }
            }
            if ($colors.Count -lt 32) {throw "Blank or low-color capture $file"}
            $minColors=[Math]::Min($colors.Count,$minColors)
            $pixels=$samples -join ','
            if ($seen.ContainsKey($pixels)) {throw "Duplicate captures $name and $($seen[$pixels])"}
            $seen[$pixels]=$name
        } finally {$bitmap.Dispose()}
    }
    "NF pictures $($width)x$height count=$($images.Count) unique=$($seen.Count) minColors=$minColors PASS"
}
function Invoke-FilmCheck([string]$name,[string]$marker,[string[]]$options,[string[]]$pictures=@()) {
    $log=Join-Path $save ("NightFilm-{0}-{1}.log" -f $name,[Guid]::NewGuid().ToString('N'))
    $before=[datetime]::UtcNow
    $params=@($project)+$common+@('-unattended',"-AbsLog=$log",'-stdout')+$options
    if ($name -ne 'sound') {$params+='-nosound'}
    & $exe @params | Out-Null
    $code=$LASTEXITCODE
    $lines=@(Select-String -LiteralPath $log -Pattern 'LogTemp: Display: (NF |NIGHTFILM )' | ForEach-Object {$_.Line -replace '^.*LogTemp: Display: ',''})
    $lines | ForEach-Object {Write-Host $_}
    if ($code -ne 0 -or $lines -notcontains $marker -or ($lines -match ' FAIL$')) {
        Write-Host "Failed $name (exit $code), see $log"
        exit 2
    }
    foreach ($file in $pictures) {
        $item=Get-Item (Join-Path $save $file)
        if ($item.Length -lt 100 -or $item.LastWriteTimeUtc -lt $before) {throw "Missing or stale output $file"}
    }
    Set-Content -Encoding ASCII -LiteralPath "$save\$name.txt" -Value $lines
}
if ($NegativeControl -and $Action -ne 'Test') {throw 'NegativeControl requires -Action Test'}
$targets=if ($Action -in 'All','Build','Gallery') {@('starter','reference')} elseif ($Action -eq 'Starter') {'starter'} else {'reference'}
foreach ($target in $targets) {
    $project=Join-Path $root "$target\NightFilm.uproject"
    $save=Join-Path $root "$target\Saved"
    New-Item -ItemType Directory -Force -Path $save | Out-Null
    Write-Host "NightFilm | UE 5.9.0 CL $($v.Changelist) | $target | $Action"
    if (!$NoBuild) {
        & $build NightFilmEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=5 -NoUBA -NoUBALocal
        if ($LASTEXITCODE -ne 0) {exit 1}
    }
    if ($Action -in 'Play','Demo','Starter') {
        $argsGame=@($project)+$common+$screen
        if ($Action -eq 'Demo') {$argsGame+='-FilmDemo'}
        & $exe @argsGame | Out-Null
        exit $LASTEXITCODE
    }
    if ($Action -in 'Test','All') {
        $flags=@('-FilmTest','-nullrhi')
        if ($NegativeControl) {$flags+='-NegativeControl'}
        if ($target -eq 'starter') {Invoke-FilmCheck 'smoke' 'NIGHTFILM STARTER PASS' $flags}
        else {
            Invoke-FilmCheck 'regression' 'NIGHTFILM TEST PASS' $flags @('Trace.csv','Timing.csv')
            if ((Import-Csv "$save\Timing.csv").Count -ne 470) { throw 'Incomplete timing report' }
            if ((Import-Csv "$save\Trace.csv").Count -ne 3660) { throw 'Incomplete trace' }
        }
    }
    if ($Action -in 'Controls','All' -and $target -eq 'reference') {
        Invoke-FilmCheck 'controls' 'NIGHTFILM INPUT PASS' ($screen+@('-RenderOffscreen','-InputTest'))
    }
    if ($Action -eq 'Sound') {
        $wave='BouncedWavFiles\NightFilm.wav'
        Invoke-FilmCheck 'sound' 'NIGHTFILM INPUT PASS' ($screen+@('-RenderOffscreen','-InputTest','-AudioProof','-NonRealtimeAudio','-UseFixedTimeStep','-FPS=60')) @($wave)
        $pcm=[IO.File]::ReadAllBytes((Join-Path $save $wave))
        $nonzero=0
        for ($j=4096;$j -lt $pcm.Length;$j+=101) {if ($pcm[$j]) {$nonzero++}}
        if ($pcm.Length -lt 96000 -or $nonzero -lt 32) {throw 'Silent audio output'}
        Write-Host "Mixer recording $save\$wave"
    }
    if ($Action -in 'Gallery','All') {
        $shots=if ($target -eq 'starter') {'starter.png'} else {
            @('title.png','hint.png','flash.png','land.png','miss.png','drift.png','relay.png','finish.png','pause.png','last.png','early.png','slow.png','ride.png','walkoff.png','late.png')
        }
        $classic=Join-Path $save 'Classic'
        New-Item -ItemType Directory -Force -Path $classic | Out-Null
        $small=@('-windowed','-ResX=1024','-ResY=768','-ForceRes','-d3d11')
        Invoke-FilmCheck 'gallery43' 'NIGHTFILM GALLERY PASS' ($small+@('-RenderOffscreen','-Gallery')) $shots
        $result=@(Test-FilmPictures $save $shots 1024 768)
        foreach($pic in $shots){Copy-Item -LiteralPath (Join-Path $save $pic) -Destination $classic -Force}
        Invoke-FilmCheck 'gallery' 'NIGHTFILM GALLERY PASS' ($screen+@('-RenderOffscreen','-Gallery')) $shots
        $result+=Test-FilmPictures $save $shots 1280 720
        $result | ForEach-Object {Write-Host $_}
        Set-Content -Encoding ASCII -LiteralPath "$save\pictures.txt" -Value $result
    }
}
Write-Host "NightFilm $Action OK"
exit 0
