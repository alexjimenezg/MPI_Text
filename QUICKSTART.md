# 🚀 Guía Rápida de Inicio

## Compilar y Probar

```powershell
# Compilar y ejecutar ambas versiones automáticamente
.\compile_and_test.ps1
```

## Medir Rendimiento

```powershell
# Ejecutar benchmark (100 iteraciones por defecto)
.\measure_speedup.ps1

# O personalizar
.\measure_speedup.ps1 -Iteraciones 50 -NumProcesos 6
```

## Analizar Resultados

```bash
# Abrir notebook de análisis
jupyter notebook notebooks/analisis_rendimiento.ipynb
```

El notebook genera automáticamente:
- 📈 Gráficos de tiempos de ejecución
- 📊 Estadísticas de rendimiento  
- 🚀 Métricas de speedup y eficiencia
- 🔥 Heatmaps de frecuencias
- 🔍 Comparación con matriz de referencia (opcional)

## Archivos Generados

Todos los resultados se guardan en `results/`:
- `bow_serial.csv` - Matriz serial
- `bow_mpi.csv` - Matriz paralela
- `resultados_speedup.csv` - Resumen de métricas
- `tiempos_detallados.csv` - Datos por iteración
- `*.png` - Gráficos de análisis

## Comparar con Referencia

Si tienes una matriz de referencia:
1. Colócala en `results/matriz_bolsa_palabras.csv`
2. Ejecuta el notebook
3. Verás análisis comparativo automático

¡Listo! 🎉
