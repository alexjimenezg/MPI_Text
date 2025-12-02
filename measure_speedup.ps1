# Script para medir el speedup entre version serial y paralela
# Ejecuta ambas versiones multiples veces y calcula el promedio

param(
    [int]$Iteraciones = 100,
    [int]$NumProcesos = 6
)

# Agregar MSYS2 al PATH
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "MEDICION DE SPEEDUP - Bolsa de Palabras" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Iteraciones: $Iteraciones"
Write-Host "Procesos MPI: $NumProcesos"
Write-Host ""

# Arrays para almacenar tiempos
$tiempos_serial = @()
$tiempos_paralelo = @()

# Ejecutar versión SERIAL
Write-Host "Ejecutando version SERIAL..." -ForegroundColor Yellow
for ($i = 1; $i -le $Iteraciones; $i++) {
    Write-Progress -Activity "Ejecutando version SERIAL" -Status "Iteracion $i de $Iteraciones" -PercentComplete (($i / $Iteraciones) * 100)
    
    $output = .\serial_version.exe 2>&1 | Out-String
    
    # Extraer el tiempo de la salida
    if ($output -match 'Tiempo serial \(segundos\): ([0-9.]+)') {
        $tiempo = [double]$matches[1]
        $tiempos_serial += $tiempo
    } else {
        Write-Host "Advertencia: No se pudo extraer el tiempo en iteracion $i" -ForegroundColor Red
    }
}
Write-Progress -Activity "Ejecutando version SERIAL" -Completed

# Ejecutar versión PARALELA
Write-Host "Ejecutando version PARALELA (MPI)..." -ForegroundColor Yellow
for ($i = 1; $i -le $Iteraciones; $i++) {
    Write-Progress -Activity "Ejecutando version PARALELA" -Status "Iteracion $i de $Iteraciones" -PercentComplete (($i / $Iteraciones) * 100)
    
    $output = mpiexec -n $NumProcesos .\MPI_version.exe 2>&1 | Out-String
    
    # Extraer el tiempo de la salida
    if ($output -match 'Tiempo paralelo \(segundos\): ([0-9.]+)') {
        $tiempo = [double]$matches[1]
        $tiempos_paralelo += $tiempo
    } else {
        Write-Host "Advertencia: No se pudo extraer el tiempo en iteracion $i" -ForegroundColor Red
    }
}
Write-Progress -Activity "Ejecutando version PARALELA" -Completed

# Calcular estadísticas
$tiempo_serial_promedio = ($tiempos_serial | Measure-Object -Average).Average
$tiempo_serial_min = ($tiempos_serial | Measure-Object -Minimum).Minimum
$tiempo_serial_max = ($tiempos_serial | Measure-Object -Maximum).Maximum

$tiempo_paralelo_promedio = ($tiempos_paralelo | Measure-Object -Average).Average
$tiempo_paralelo_min = ($tiempos_paralelo | Measure-Object -Minimum).Minimum
$tiempo_paralelo_max = ($tiempos_paralelo | Measure-Object -Maximum).Maximum

$speedup = $tiempo_serial_promedio / $tiempo_paralelo_promedio
$eficiencia = ($speedup / $NumProcesos) * 100

# Mostrar resultados
Write-Host ""
Write-Host "========================================" -ForegroundColor Green
Write-Host "RESULTADOS" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host ""

Write-Host "VERSION SERIAL:" -ForegroundColor Cyan
Write-Host "  Tiempo promedio:  $([math]::Round($tiempo_serial_promedio, 6)) segundos"
Write-Host "  Tiempo minimo:    $([math]::Round($tiempo_serial_min, 6)) segundos"
Write-Host "  Tiempo maximo:    $([math]::Round($tiempo_serial_max, 6)) segundos"
Write-Host ""

Write-Host "VERSION PARALELA (MPI - $NumProcesos procesos):" -ForegroundColor Cyan
Write-Host "  Tiempo promedio:  $([math]::Round($tiempo_paralelo_promedio, 6)) segundos"
Write-Host "  Tiempo minimo:    $([math]::Round($tiempo_paralelo_min, 6)) segundos"
Write-Host "  Tiempo maximo:    $([math]::Round($tiempo_paralelo_max, 6)) segundos"
Write-Host ""

Write-Host "METRICAS DE RENDIMIENTO:" -ForegroundColor Cyan
Write-Host "  Speed-up:         $([math]::Round($speedup, 4))x"
Write-Host "  Eficiencia:       $([math]::Round($eficiencia, 2))%"
Write-Host ""

# Guardar resultados en CSV
$resultados = [PSCustomObject]@{
    Fecha = Get-Date -Format "yyyy-MM-dd HH:mm:ss"
    Iteraciones = $Iteraciones
    Procesos_MPI = $NumProcesos
    Tiempo_Serial_Promedio = [math]::Round($tiempo_serial_promedio, 6)
    Tiempo_Serial_Min = [math]::Round($tiempo_serial_min, 6)
    Tiempo_Serial_Max = [math]::Round($tiempo_serial_max, 6)
    Tiempo_Paralelo_Promedio = [math]::Round($tiempo_paralelo_promedio, 6)
    Tiempo_Paralelo_Min = [math]::Round($tiempo_paralelo_min, 6)
    Tiempo_Paralelo_Max = [math]::Round($tiempo_paralelo_max, 6)
    SpeedUp = [math]::Round($speedup, 4)
    Eficiencia_Porcentaje = [math]::Round($eficiencia, 2)
}

$archivo_resultados = "results/resultados_speedup.csv"
if (Test-Path $archivo_resultados) {
    $resultados | Export-Csv -Path $archivo_resultados -Append -NoTypeInformation -Encoding UTF8
} else {
    $resultados | Export-Csv -Path $archivo_resultados -NoTypeInformation -Encoding UTF8
}

# Guardar tambien tiempos detallados por iteracion para analisis
$detalles = @()
for ($i = 0; $i -lt $tiempos_serial.Count; $i++) {
    $detalles += [PSCustomObject]@{
        Iteracion = $i + 1
        Tiempo_Serial = [math]::Round($tiempos_serial[$i], 6)
        Tiempo_Paralelo = [math]::Round($tiempos_paralelo[$i], 6)
        SpeedUp_Individual = [math]::Round($tiempos_serial[$i] / $tiempos_paralelo[$i], 4)
    }
}
$detalles | Export-Csv -Path "results/tiempos_detallados.csv" -NoTypeInformation -Encoding UTF8

Write-Host "Resultados guardados en: $archivo_resultados" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
