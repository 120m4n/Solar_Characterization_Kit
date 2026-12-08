# Busca la placa del kit en la red local (Windows) e imprime su URL.
# Uso: .\tools\find_board.ps1                    prueba powermeter.local y, si no, barre tu red
#      .\tools\find_board.ps1 -Prefix 192.168.1  barre solo esa red
# Barre unicamente redes tuyas o donde tengas permiso. Vale para Windows PowerShell 5.1 y PowerShell 7.
# Asume redes /24. Sin acentos a proposito: PowerShell 5.1 los lee mal en archivos sin BOM.
param([string[]]$Prefix, [int]$Port = 80)

function Test-Board([string]$Address) {
    try {
        $r = Invoke-WebRequest -UseBasicParsing -TimeoutSec 4 -Uri "http://${Address}:$Port/api/diag"
        return ($r.Content -match '"fw"' -and $r.Content -match '"scan"')
    } catch { return $false }
}

function Show-Board([string]$Address) {
    $suffix = if ($Port -eq 80) { '' } else { ":$Port" }
    Write-Output "Placa encontrada: http://$Address$suffix/"
}

if (-not $Prefix) {
    try {
        $named = [System.Net.Dns]::GetHostAddresses('powermeter.local') |
            Where-Object { $_.AddressFamily -eq 'InterNetwork' } | Select-Object -First 1
        if ($named -and (Test-Board $named.IPAddressToString)) { Show-Board $named.IPAddressToString; exit 0 }
    } catch { }

    $Prefix = [System.Net.NetworkInformation.NetworkInterface]::GetAllNetworkInterfaces() |
        Where-Object { $_.OperationalStatus -eq 'Up' } |
        ForEach-Object { $_.GetIPProperties().UnicastAddresses } |
        Where-Object { $_.Address.AddressFamily -eq 'InterNetwork' } |
        ForEach-Object { $_.Address.ToString() } |
        Where-Object { $_ -notmatch '^(127\.|169\.254\.)' } |
        ForEach-Object { $_ -replace '\.\d+$', '' } |
        Sort-Object -Unique
    if (-not $Prefix) { Write-Output 'No hay ninguna red conectada.'; exit 1 }
}

$found = $false
foreach ($p in $Prefix) {
    Write-Host "Buscando en $p.1-254..."
    # 1) puerto abierto en paralelo  2) confirmar con /api/diag
    $tries = foreach ($i in 1..254) {
        $client = New-Object System.Net.Sockets.TcpClient
        [pscustomobject]@{ Address = "$p.$i"; Client = $client; Task = $client.ConnectAsync("$p.$i", $Port) }
    }
    Start-Sleep -Milliseconds 1500
    $open = @($tries | Where-Object { $_.Task.Status -eq 'RanToCompletion' } | ForEach-Object { $_.Address })
    $tries | ForEach-Object { $_.Client.Close() }
    foreach ($address in $open) {
        if (Test-Board $address) { Show-Board $address; $found = $true }
    }
    if ($found) { exit 0 }
}

Write-Output 'No se encontro la placa. Comprueba que este encendida, en la misma WiFi (2,4 GHz) y que PowerMeter-Setup no este activo.'
exit 1
