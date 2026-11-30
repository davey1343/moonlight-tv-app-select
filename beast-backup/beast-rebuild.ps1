<#
  beast-rebuild.ps1 - back up and restore BEAST's Home Assistant / game streaming setup

  WHAT IT COVERS
    - HASS.Agent: commands (sleep, shutdown, launch_steam_game, refresh_game_list, Whisper...),
      sensors, MQTT/HA settings, quick actions. Also the Satellite Service config if you use it.
    - Vibepollo: sunshine.conf, apps.json (all the game apps), web UI login, cover images, and the
      PAIRED TVs - so the TVs keep working without pairing again.
    - The Automations folder scripts (steam-games-to-ha.ps1 etc.) and their scheduled tasks.
    - Wake-on-LAN settings on the network card (so HA can wake BEAST from sleep/off).
    - A list of everything installed through winget, to reinstall in one go.
    Each backup is kept on E: AND copied as a .zip to Home Assistant's share folder
    (\\192.168.1.133\share\beast-backup), so it's also inside HA's Google Drive backups.
    The first time, it asks for the Samba share add-on's username/password and saves them in Windows
    Credential Manager (not in this file).

  USE
    Back up (do this now, and it can also run itself weekly):
        powershell -ExecutionPolicy Bypass -File beast-rebuild.ps1 -Backup
        powershell -ExecutionPolicy Bypass -File beast-rebuild.ps1 -InstallWeeklyBackup

    Restore after a reinstall/format (Windows signed in as you, internet on):
        powershell -ExecutionPolicy Bypass -File beast-rebuild.ps1 -Restore
        (uses the newest backup on E:, or if E: was wiped, the newest .zip on Home Assistant;
         or add -From "E:\...\BEAST-backup\2026-11-30_2000" or -From "\\192.168.1.133\share\beast-backup\xxx.zip")

  The backup holds your HA token and MQTT password (inside HASS.Agent's settings) and the Vibepollo
  login, so keep it private - don't put it anywhere public.
#>
[CmdletBinding()]
param(
    [switch]$Backup,
    [switch]$Restore,
    [switch]$InstallWeeklyBackup,
    [string]$BackupRoot = 'E:\Documents\Stuff\Automations\BEAST-backup',
    [string]$AutomationsDir = 'E:\Documents\Stuff\Automations',
    [string]$From = '',
    [switch]$SkipApps,
    [int]$Keep = 8,
    [switch]$NoPause,
    # Home Assistant's "share" folder (Samba share add-on). Each backup is also zipped here, so it ends up
    # in HA's own backups (and Google Drive). Set to '' to turn this off.
    [string]$HAShare = '\\192.168.1.133\share\beast-backup'
)

$ErrorActionPreference = 'Stop'
$Script = $MyInvocation.MyCommand.Path

# ---------- run as administrator (Program Files, services and the network card need it) ----------
$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$Script`"")
    foreach ($k in $PSBoundParameters.Keys) {
        $v = $PSBoundParameters[$k]
        if ($v -is [switch]) { if ($v) { $argList += "-$k" } } else { $argList += "-$k"; $argList += "`"$v`"" }
    }
    Start-Process powershell -Verb RunAs -ArgumentList $argList
    return
}

function Say($msg, $colour = 'Gray') { Write-Host $msg -ForegroundColor $colour }
function Ok($msg) { Say "  OK  $msg" 'Green' }
function Warn($msg) { Say "  !!  $msg" 'Yellow' }

# ---------- finding things ----------
function Find-HassAgentDir {
    # 1. the running app
    $p = Get-Process -Name 'HASS.Agent' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($p -and $p.Path) { return Split-Path $p.Path }
    # 2. usual install folders (old LAB02 version, new fork, per-user installs)
    $candidates = @(
        "$env:APPDATA\LAB02 Research\HASS.Agent",
        "$env:LOCALAPPDATA\HASS.Agent",
        "$env:LOCALAPPDATA\Programs\HASS.Agent",
        "$env:ProgramFiles\HASS.Agent",
        "${env:ProgramFiles(x86)}\HASS.Agent",
        "$env:APPDATA\HASS.Agent"
    )
    foreach ($c in $candidates) { if (Test-Path (Join-Path $c 'HASS.Agent.exe')) { return $c } }
    # 3. Start menu shortcut
    $lnk = Get-ChildItem "$env:APPDATA\Microsoft\Windows\Start Menu", "$env:ProgramData\Microsoft\Windows\Start Menu" `
        -Recurse -Filter 'HASS.Agent*.lnk' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($lnk) {
        $target = (New-Object -ComObject WScript.Shell).CreateShortcut($lnk.FullName).TargetPath
        if ($target -and (Test-Path $target)) { return Split-Path $target }
    }
    return $null
}

function Find-HassAgentConfigDir {
    $dir = Find-HassAgentDir
    if ($dir -and (Test-Path (Join-Path $dir 'config'))) { return (Join-Path $dir 'config') }
    foreach ($c in @("$env:APPDATA\LAB02 Research\HASS.Agent\config", "$env:LOCALAPPDATA\HASS.Agent\config")) {
        if (Test-Path (Join-Path $c 'commands.json')) { return $c }
    }
    return $null
}

function Find-ServiceDir($pattern) {
    $svc = Get-CimInstance Win32_Service | Where-Object { $_.Name -match $pattern -or $_.PathName -match $pattern } |
        Select-Object -First 1
    if (-not $svc) { return $null }
    $exe = $svc.PathName -replace '^"([^"]+)".*$', '$1' -replace '^(\S+\.exe).*$', '$1'
    return [pscustomobject]@{ Name = $svc.Name; Dir = (Split-Path $exe) }
}

function Find-Vibepollo {
    $s = Find-ServiceDir '(?i)apollo|vibepollo|sunshine'
    if ($s) {
        # The service exe sometimes lives in a tools subfolder; config is beside sunshine.exe
        $dir = $s.Dir
        while ($dir -and -not (Test-Path (Join-Path $dir 'config')) -and (Split-Path $dir)) { $dir = Split-Path $dir }
        if (Test-Path (Join-Path $dir 'config')) { return [pscustomobject]@{ Service = $s.Name; Dir = $dir } }
    }
    foreach ($c in @("$env:ProgramFiles\Apollo", "$env:ProgramFiles\Vibepollo", "$env:ProgramFiles\Sunshine")) {
        if (Test-Path (Join-Path $c 'config')) { return [pscustomobject]@{ Service = $null; Dir = $c } }
    }
    return $null
}

function Stop-HassAgent {
    Get-Process -Name 'HASS.Agent' -ErrorAction SilentlyContinue | Stop-Process -Force
    Start-Sleep 2
}

# ---------- Home Assistant share (Samba add-on) ----------
function Connect-HAShare([switch]$Quiet) {
    if (-not $HAShare) { return $false }
    if (Test-Path $HAShare) { return $true }
    $server = ($HAShare -replace '^\\\\([^\\]+).*$', '$1')
    $root = "\\$server\share"
    if (Test-Path $root) {
        New-Item -ItemType Directory -Force -Path $HAShare | Out-Null
        return $true
    }
    if ($Quiet) { return $false }
    Say "Home Assistant share $root needs the Samba add-on's username and password (saved in Windows, asked once)." 'Cyan'
    $cred = Get-Credential -UserName 'dave' -Message "Samba share add-on login for $server"
    if (-not $cred) { return $false }
    cmdkey /add:$server /user:$($cred.UserName) /pass:$($cred.GetNetworkCredential().Password) | Out-Null
    if (Test-Path $root) {
        New-Item -ItemType Directory -Force -Path $HAShare | Out-Null
        return $true
    }
    Warn "Still can't open $root - is the Samba share add-on started, with 'share' ticked?"
    return $false
}

# ======================================================================================
# BACKUP
# ======================================================================================
function Invoke-Backup {
    $stamp = Get-Date -Format 'yyyy-MM-dd_HHmm'
    $dest = Join-Path $BackupRoot $stamp
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    Say "Backing up to $dest" 'Cyan'
    $manifest = [ordered]@{ created = (Get-Date).ToString('s'); computer = $env:COMPUTERNAME; user = $env:USERNAME }

    # HASS.Agent
    $haDir = Find-HassAgentDir
    $haCfg = Find-HassAgentConfigDir
    if ($haCfg) {
        Copy-Item $haCfg (Join-Path $dest 'hass-agent-config') -Recurse -Force
        $manifest.hass_agent_dir = $haDir
        $manifest.hass_agent_config = $haCfg
        if ($haDir -and (Test-Path (Join-Path $haDir 'HASS.Agent.exe'))) {
            $manifest.hass_agent_version = (Get-Item (Join-Path $haDir 'HASS.Agent.exe')).VersionInfo.ProductVersion
        }
        $n = 0; try { $n = @((Get-Content (Join-Path $haCfg 'commands.json') -Raw | ConvertFrom-Json)).Count } catch {}
        Ok "HASS.Agent settings ($n commands) from $haCfg"
    } else { Warn 'HASS.Agent config folder not found - is HASS.Agent installed and has it been run?' }

    $sat = Find-ServiceDir '(?i)hass\.?agent.*satellite|satellite.*hass'
    if ($sat -and (Test-Path (Join-Path $sat.Dir 'config'))) {
        Copy-Item (Join-Path $sat.Dir 'config') (Join-Path $dest 'hass-agent-satellite-config') -Recurse -Force
        $manifest.satellite_service = $sat.Name; $manifest.satellite_dir = $sat.Dir
        Ok "HASS.Agent Satellite Service settings"
    }

    # Vibepollo (config folder = settings, apps, login, paired clients, covers)
    $vp = Find-Vibepollo
    if ($vp) {
        Copy-Item (Join-Path $vp.Dir 'config') (Join-Path $dest 'vibepollo-config') -Recurse -Force
        $manifest.vibepollo_dir = $vp.Dir; $manifest.vibepollo_service = $vp.Service
        $exe = Get-ChildItem $vp.Dir -Filter 'sunshine.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($exe) { $manifest.vibepollo_version = $exe.VersionInfo.ProductVersion }
        Ok "Vibepollo settings, apps and paired TVs from $($vp.Dir)\config"
    } else { Warn 'Vibepollo not found' }

    # Automations folder (scripts only; skip logs, caches and old backups)
    if (Test-Path $AutomationsDir) {
        $autoDest = Join-Path $dest 'automations'
        New-Item -ItemType Directory -Force -Path $autoDest | Out-Null
        Get-ChildItem $AutomationsDir -File | Where-Object { $_.Extension -in '.ps1', '.json', '.txt', '.bat', '.cmd', '.vbs' -and $_.Name -notlike '*.log' } |
            Copy-Item -Destination $autoDest -Force
        Ok "Automations scripts from $AutomationsDir"
    }

    # Scheduled tasks that run things from the Automations folder (games list, touchpad, this backup)
    $taskDest = Join-Path $dest 'scheduled-tasks'
    New-Item -ItemType Directory -Force -Path $taskDest | Out-Null
    $tasks = Get-ScheduledTask | Where-Object {
        $_.TaskPath -notlike '\Microsoft\*' -and ($_.Actions | Where-Object { "$($_.Execute) $($_.Arguments)" -like "*$AutomationsDir*" })
    }
    foreach ($t in $tasks) {
        $safe = ($t.TaskName -replace '[\\/:*?"<>|]', '_')
        Export-ScheduledTask -TaskName $t.TaskName -TaskPath $t.TaskPath | Out-File (Join-Path $taskDest "$safe.xml") -Encoding Unicode
    }
    Ok "$(@($tasks).Count) scheduled task(s)"

    # Installed apps (winget) - used by -Restore to reinstall
    if (Get-Command winget -ErrorAction SilentlyContinue) {
        winget export -o (Join-Path $dest 'winget-apps.json') --accept-source-agreements --include-versions 2>$null | Out-Null
        if (Test-Path (Join-Path $dest 'winget-apps.json')) { Ok 'List of installed apps (winget)' }
    }

    # Network card wake settings, for reference
    try {
        Get-NetAdapter -Physical | Where-Object Status -eq 'Up' | ForEach-Object {
            Get-NetAdapterAdvancedProperty -Name $_.Name -ErrorAction SilentlyContinue |
                Where-Object DisplayName -match 'Wake|WOL|Energy|Green|Power' |
                Select-Object Name, DisplayName, DisplayValue
        } | Format-Table -AutoSize | Out-String | Set-Content (Join-Path $dest 'network-wake-settings.txt')
    } catch {}

    $manifest | ConvertTo-Json | Set-Content (Join-Path $dest 'manifest.json') -Encoding UTF8

    # keep the newest $Keep backups
    Get-ChildItem $BackupRoot -Directory | Sort-Object Name -Descending | Select-Object -Skip $Keep |
        Remove-Item -Recurse -Force -ErrorAction SilentlyContinue

    # copy a zip to Home Assistant (ends up in HA's backups / Google Drive too)
    if ($HAShare) {
        if (Connect-HAShare -Quiet:$NoPause) {
            $zip = Join-Path $env:TEMP "BEAST-backup_$stamp.zip"
            Compress-Archive -Path "$dest\*" -DestinationPath $zip -Force
            Copy-Item $zip (Join-Path $HAShare "BEAST-backup_$stamp.zip") -Force
            Remove-Item $zip -Force
            Get-ChildItem $HAShare -Filter 'BEAST-backup_*.zip' | Sort-Object Name -Descending | Select-Object -Skip $Keep |
                Remove-Item -Force -ErrorAction SilentlyContinue
            Ok "Copied to Home Assistant: $HAShare\BEAST-backup_$stamp.zip"
        } else {
            Warn "Couldn't reach Home Assistant's share - this backup is only on E: for now"
        }
    }
    Say "Done." 'Cyan'
}

# ======================================================================================
# RESTORE
# ======================================================================================
function Install-FromGitHub($repo, $assetPattern, $label) {
    try {
        $rel = Invoke-RestMethod "https://api.github.com/repos/$repo/releases/latest" -Headers @{ 'User-Agent' = 'beast-rebuild' }
        $asset = $rel.assets | Where-Object { $_.name -match $assetPattern } | Select-Object -First 1
        if (-not $asset) { throw "no installer matching $assetPattern in $($rel.tag_name)" }
        $file = Join-Path $env:TEMP $asset.name
        Say "  Downloading $label $($rel.tag_name) ($($asset.name))..."
        Invoke-WebRequest $asset.browser_download_url -OutFile $file -UseBasicParsing
        if ($file -like '*.msi') { Start-Process msiexec -ArgumentList "/i `"$file`" /passive" -Wait }
        else { Start-Process $file -Wait }   # interactive installer - click through it
        Ok "$label installed"
        return $true
    } catch {
        Warn "$label : couldn't install automatically ($($_.Exception.Message)). Opening the download page - install it, then press Enter."
        Start-Process "https://github.com/$repo/releases/latest"
        Read-Host | Out-Null
        return $false
    }
}

function Invoke-Restore {
    $src = $From
    if (-not $src) {
        $src = Get-ChildItem $BackupRoot -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending |
            Select-Object -First 1 -ExpandProperty FullName
    }
    if (-not $src -and (Connect-HAShare)) {
        $src = Get-ChildItem $HAShare -Filter 'BEAST-backup_*.zip' -ErrorAction SilentlyContinue | Sort-Object Name -Descending |
            Select-Object -First 1 -ExpandProperty FullName
        if ($src) { Say "No backup on E:, using the newest one on Home Assistant" 'Cyan' }
    }
    if ($src -and $src -like '*.zip') {
        $unzipped = Join-Path $env:TEMP ([IO.Path]::GetFileNameWithoutExtension($src))
        if (Test-Path $unzipped) { Remove-Item $unzipped -Recurse -Force }
        Expand-Archive -Path $src -DestinationPath $unzipped -Force
        $src = $unzipped
    }
    if (-not $src -or -not (Test-Path $src)) { throw "No backup found on E: or Home Assistant (use -From to point at one)" }
    Say "Restoring from $src" 'Cyan'
    $m = @{}
    if (Test-Path (Join-Path $src 'manifest.json')) { $m = Get-Content (Join-Path $src 'manifest.json') -Raw | ConvertFrom-Json }

    # 1. Apps
    if (-not $SkipApps) {
        $wg = Join-Path $src 'winget-apps.json'
        if ((Get-Command winget -ErrorAction SilentlyContinue) -and (Test-Path $wg)) {
            Say 'Reinstalling apps from the winget list (Steam, Epic, Chrome, etc.)... this can take a while.'
            winget import -i $wg --accept-package-agreements --accept-source-agreements --ignore-unavailable --ignore-versions
        }
        if (-not (Find-HassAgentDir)) { Install-FromGitHub 'hass-agent/HASS.Agent' '(?i)installer.*\.exe$|setup.*\.exe$|\.msi$' 'HASS.Agent' | Out-Null }
        if (-not (Find-Vibepollo)) {
            Say '  Vibepollo: use the signed STABLE release (nightlies get blocked by Smart App Control).'
            Install-FromGitHub 'Nonary/Vibepollo' '(?i)(setup|installer).*\.(exe|msi)$|\.msi$' 'Vibepollo' | Out-Null
        }
    }

    # 2. HASS.Agent settings
    $haBackup = Join-Path $src 'hass-agent-config'
    if (Test-Path $haBackup) {
        $haDir = Find-HassAgentDir
        if (-not $haDir) {
            Warn 'HASS.Agent is not installed yet - install it, start it once and close it, then run -Restore again (add -SkipApps).'
        } else {
            Stop-HassAgent
            $cfg = Join-Path $haDir 'config'
            if (Test-Path $cfg) { Rename-Item $cfg ("config.before-restore-" + (Get-Date -Format 'yyyyMMddHHmm')) }
            Copy-Item $haBackup $cfg -Recurse -Force
            # The old LAB02 version also reads from %APPDATA%\LAB02 Research\HASS.Agent\config
            $legacy = "$env:APPDATA\LAB02 Research\HASS.Agent"
            if ($haDir -ne $legacy -and (Test-Path $legacy)) { Copy-Item $haBackup (Join-Path $legacy 'config') -Recurse -Force }
            Ok "HASS.Agent settings restored to $cfg"
            Start-Process (Join-Path $haDir 'HASS.Agent.exe')
            Ok 'HASS.Agent started - its buttons and sensors come back in HA under the same names (e.g. button.beast_sleep)'
        }
    }
    $satBackup = Join-Path $src 'hass-agent-satellite-config'
    if (Test-Path $satBackup) {
        $sat = Find-ServiceDir '(?i)hass\.?agent.*satellite|satellite.*hass'
        if ($sat) {
            Stop-Service $sat.Name -Force -ErrorAction SilentlyContinue
            Copy-Item "$satBackup\*" (Join-Path $sat.Dir 'config') -Recurse -Force
            Start-Service $sat.Name -ErrorAction SilentlyContinue
            Ok 'Satellite Service settings restored'
        } else { Warn 'Satellite Service not installed - install it from HASS.Agent (Configuration > Satellite Service) and run -Restore -SkipApps again' }
    }

    # 3. Vibepollo settings, apps and paired TVs
    $vpBackup = Join-Path $src 'vibepollo-config'
    if (Test-Path $vpBackup) {
        $vp = Find-Vibepollo
        if (-not $vp) {
            Warn 'Vibepollo is not installed yet - install it, then run -Restore -SkipApps again.'
        } else {
            if ($vp.Service) { Stop-Service $vp.Service -Force -ErrorAction SilentlyContinue }
            Get-Process sunshine -ErrorAction SilentlyContinue | Stop-Process -Force
            Start-Sleep 2
            $cfg = Join-Path $vp.Dir 'config'
            Copy-Item $cfg ("$cfg.before-restore-" + (Get-Date -Format 'yyyyMMddHHmm')) -Recurse -Force
            Copy-Item "$vpBackup\*" $cfg -Recurse -Force
            if ($vp.Service) { Start-Service $vp.Service -ErrorAction SilentlyContinue }
            Ok 'Vibepollo restored - game apps, web login and paired TVs (no re-pairing needed)'
        }
    }

    # 4. Automations scripts + scheduled tasks
    $autoBackup = Join-Path $src 'automations'
    if (Test-Path $autoBackup) {
        New-Item -ItemType Directory -Force -Path $AutomationsDir | Out-Null
        Get-ChildItem $autoBackup -File | ForEach-Object {
            $target = Join-Path $AutomationsDir $_.Name
            if (-not (Test-Path $target)) { Copy-Item $_.FullName $target; Ok "Restored $($_.Name)" }
        }
    }
    $taskBackup = Join-Path $src 'scheduled-tasks'
    if (Test-Path $taskBackup) {
        foreach ($x in Get-ChildItem $taskBackup -Filter *.xml) {
            $name = [IO.Path]::GetFileNameWithoutExtension($x.Name)
            try {
                # Tasks run as you, so Windows asks for your password for ones that run when logged off
                Register-ScheduledTask -TaskName $name -Xml (Get-Content $x.FullName -Raw) -User "$env:USERDOMAIN\$env:USERNAME" -Force | Out-Null
                Ok "Scheduled task '$name'"
            } catch { Warn "Scheduled task '$name': $($_.Exception.Message)" }
        }
    }

    # 5. Wake-on-LAN, so Home Assistant can wake BEAST from sleep and off
    Set-WakeOnLan

    Say ''
    Say 'Nearly done. Things only you can do:' 'Cyan'
    Say '  - Windows Security > App & browser control: if Smart App Control blocks Vibepollo, use the signed stable build.'
    Say '  - Sign in to Steam / Epic / Xbox app and reinstall games (HA picks them up on the next game-list refresh).'
    Say '  - Chrome Remote Desktop: set up remote access again and choose a PIN.'
    Say '  - If the PC got a new network card: update the Wake-on-LAN MAC in HA (button.office_pc_beast) and the router lease.'
    Say '  - BIOS: make sure Wake on LAN / Power On By PCI-E is enabled.'
}

function Set-WakeOnLan {
    try {
        $nics = Get-NetAdapter -Physical | Where-Object { $_.Status -eq 'Up' -and $_.MediaType -eq '802.3' }
        foreach ($n in $nics) {
            Get-NetAdapterAdvancedProperty -Name $n.Name -ErrorAction SilentlyContinue |
                Where-Object { $_.DisplayName -match '(?i)wake on magic packet|wake on lan|shutdown wake' } |
                ForEach-Object {
                    $on = $_.ValidDisplayValues | Where-Object { $_ -match '(?i)^enabled$|^on$' } | Select-Object -First 1
                    if ($on) { Set-NetAdapterAdvancedProperty -Name $n.Name -DisplayName $_.DisplayName -DisplayValue $on -ErrorAction SilentlyContinue }
                }
            Get-NetAdapterAdvancedProperty -Name $n.Name -ErrorAction SilentlyContinue |
                Where-Object { $_.DisplayName -match '(?i)energy.efficient|green ethernet|power saving mode' } |
                ForEach-Object {
                    $off = $_.ValidDisplayValues | Where-Object { $_ -match '(?i)^disabled$|^off$' } | Select-Object -First 1
                    if ($off) { Set-NetAdapterAdvancedProperty -Name $n.Name -DisplayName $_.DisplayName -DisplayValue $off -ErrorAction SilentlyContinue }
                }
            Set-NetAdapterPowerManagement -Name $n.Name -WakeOnMagicPacket Enabled -ErrorAction SilentlyContinue
            powercfg /deviceenablewake "$($n.InterfaceDescription)" 2>$null | Out-Null
            Ok "Wake-on-LAN on for $($n.Name) ($($n.MacAddress))"
        }
    } catch { Warn "Wake-on-LAN: $($_.Exception.Message)" }
}

function Install-WeeklyBackup {
    $action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$Script`" -Backup -NoPause"
    $trigger = New-ScheduledTaskTrigger -Weekly -DaysOfWeek Sunday -At 3pm
    $settings = New-ScheduledTaskSettingsSet -StartWhenAvailable -AllowStartIfOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 15)
    $principal = New-ScheduledTaskPrincipal -UserId "$env:USERDOMAIN\$env:USERNAME" -RunLevel Highest -LogonType Interactive
    Register-ScheduledTask -TaskName 'BEAST - weekly setup backup' -Action $action -Trigger $trigger -Settings $settings -Principal $principal -Force | Out-Null
    Ok "Weekly backup scheduled (Sundays 3pm, or next time BEAST is on). Keeps the last $Keep in $BackupRoot"
}

if ($Backup) { Invoke-Backup }
elseif ($Restore) { Invoke-Restore }
elseif ($InstallWeeklyBackup) { Install-WeeklyBackup; Invoke-Backup }
else {
    Say 'Use -Backup, -Restore or -InstallWeeklyBackup (see the top of this file).' 'Yellow'
}
# Keep the (elevated) window open so you can read the result; the weekly task passes -NoPause
if (-not $NoPause) { Read-Host 'Press Enter to close' | Out-Null }
