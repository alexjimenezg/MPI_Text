# Script para compilar y probar las versiones actualizadas
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Compilando y Probando Versiones" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

# Compilar versión serial
Write-Host "`n[1/4] Compilando serial_version.cpp..." -ForegroundColor Yellow
C:\msys64\ucrt64\bin\g++.exe -std=c++17 serial_version.cpp -o serial_version.exe
if ($LASTEXITCODE -eq 0) {
    Write-Host "[OK] Compilacion serial exitosa" -ForegroundColor Green
} else {
    Write-Host "[ERROR] Error en compilacion serial" -ForegroundColor Red
    exit 1
}

# Compilar versión MPI
Write-Host "`n[2/4] Compilando MPI_version.cpp..." -ForegroundColor Yellow
C:\msys64\ucrt64\bin\g++.exe -std=c++17 MPI_version.cpp -I"$env:MSMPI_INC" -L"$env:MSMPI_LIB64" -lmsmpi -o MPI_version.exe
if ($LASTEXITCODE -eq 0) {
    Write-Host "[OK] Compilacion MPI exitosa" -ForegroundColor Green
} else {
    Write-Host "[ERROR] Error en compilacion MPI" -ForegroundColor Red
    exit 1
}

# Ejecutar versión serial
Write-Host "`n[3/4] Ejecutando version serial..." -ForegroundColor Yellow
.\serial_version.exe
if ($LASTEXITCODE -eq 0) {
    Write-Host "[OK] Ejecucion serial exitosa" -ForegroundColor Green
} else {
    Write-Host "[ERROR] Error en ejecucion serial" -ForegroundColor Red
}

# Ejecutar versión MPI
Write-Host "`n[4/4] Ejecutando version MPI..." -ForegroundColor Yellow
mpiexec -n 6 .\MPI_version.exe
if ($LASTEXITCODE -eq 0) {
    Write-Host "[OK] Ejecucion MPI exitosa" -ForegroundColor Green
} else {
    Write-Host "[ERROR] Error en ejecucion MPI" -ForegroundColor Red
}

Write-Host "`n========================================" -ForegroundColor Cyan
Write-Host "Verificando archivos generados..." -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

$archivos = @(
    "results/bow_serial.csv",
    "results/bow_mpi.csv"
)

foreach ($archivo in $archivos) {
    if (Test-Path $archivo) {
        $lineas = (Get-Content $archivo | Measure-Object -Line).Lines
        Write-Host "+ $archivo ($lineas lineas)" -ForegroundColor Green
    } else {
        Write-Host "- $archivo no encontrado" -ForegroundColor Red
    }
}

Write-Host "`n[OK] Proceso completado. Ahora puedes ejecutar el notebook de analisis." -ForegroundColor Green
