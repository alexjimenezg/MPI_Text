# Bolsa de Palabras (Bag-of-Words) - Serial vs Paralelo MPI

Proyecto de Cómputo Paralelo y en la Nube que implementa el algoritmo de **Bag-of-Words** para análisis de texto en dos versiones: serial y paralela (MPI).

## 📋 Descripción del Proyecto

El proyecto construye una matriz palabra-documento a partir de archivos de texto, donde:
- **Filas**: Representan documentos
- **Columnas**: Representan palabras únicas del vocabulario (ordenadas alfabéticamente)
- **Valores**: Frecuencia de cada palabra en cada documento

### Características

- ✅ Tokenización y normalización de texto (minúsculas, sin puntuación)
- ✅ Construcción de vocabulario global
- ✅ Generación de matriz de frecuencias
- ✅ Exportación en formato CSV
- ✅ Medición precisa de tiempos de ejecución
- ✅ Análisis de speedup y eficiencia

## 🏗️ Estructura del Proyecto

```
ProyCPClausura2025/
├── data/                           # Archivos de texto a procesar
│   ├── dickens_a_christmas_carol.txt
│   ├── dickens_a_tale_of_two_cities.txt
│   ├── dickens_oliver_twist.txt
│   ├── shakespeare_hamlet.txt
│   ├── shakespeare_romeo_juliet.txt
│   └── shakespeare_the_merchant_of_venice.txt
├── results/                        # Resultados generados
│   ├── bow_serial.csv             # Matriz BoW versión serial
│   ├── bow_mpi.csv                # Matriz BoW versión paralela
│   ├── resultados_speedup.csv     # Resumen de métricas de rendimiento
│   ├── tiempos_detallados.csv     # Tiempos por iteración
│   └── *.png                      # Gráficos generados
├── notebooks/                      # Análisis y visualizaciones
│   └── analisis_rendimiento.ipynb # Notebook de análisis completo
├── serial_version.cpp              # Implementación serial
├── MPI_version.cpp                 # Implementación paralela (MPI)
├── measure_speedup.ps1             # Script para medición de rendimiento
├── run_serial.ps1                  # Script para ejecutar versión serial
├── run_mpi.ps1                     # Script para ejecutar versión MPI
└── README.md                       # Este archivo
```

## 🔧 Requisitos

### Software Necesario

- **Compilador C++17**: MinGW-w64 (GCC 15.2.0 o superior)
- **MPI**: Microsoft MPI (MS-MPI) para versión paralela
- **Sistema Operativo**: Windows 10/11
- **PowerShell**: Para scripts de automatización

### Instalación de Dependencias

1. **MinGW-w64 (MSYS2)**:
   ```bash
   # Descargar desde: https://www.msys2.org/
   # Instalar en: C:\msys64
   ```

2. **Microsoft MPI**:
   ```bash
   # Descargar MS-MPI SDK y Runtime desde:
   # https://docs.microsoft.com/en-us/message-passing-interface/microsoft-mpi
   ```

## 🚀 Compilación

### Versión Serial

```bash
g++ -std=c++17 serial_version.cpp -o serial_version.exe
```

### Versión Paralela (MPI)

```bash
g++ -std=c++17 MPI_version.cpp -I"$MSMPI_INC" -L"$MSMPI_LIB64" -lmsmpi -o MPI_version.exe
```

### Usando VS Code (Ctrl + Shift + B)

1. Abrir el archivo `.cpp` que deseas compilar
2. Presionar `Ctrl + Shift + B`
3. El ejecutable se generará automáticamente

## ▶️ Ejecución

### Configurar el Entorno

Antes de ejecutar, agregar MSYS2 al PATH:

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
```

### Versión Serial

```bash
# Forma 1: Directa
.\serial_version.exe

# Forma 2: Script
.\run_serial.ps1
```

### Versión Paralela

```bash
# Forma 1: Directa (6 procesos = 6 documentos)
mpiexec -n 6 .\MPI_version.exe

# Forma 2: Script
.\run_mpi.ps1 6
```

⚠️ **IMPORTANTE**: El número de procesos MPI DEBE ser igual al número de archivos `.txt` en `data/`

## 📊 Medición de Rendimiento

### Script Automático de Speedup

```powershell
# Ejecutar 100 iteraciones de ambas versiones
.\measure_speedup.ps1

# Personalizar número de iteraciones
.\measure_speedup.ps1 -Iteraciones 50

# Personalizar iteraciones y procesos
.\measure_speedup.ps1 -Iteraciones 100 -NumProcesos 6
```

### Salida del Script

El script genera automáticamente:
- **Consola**: Estadísticas en tiempo real (promedio, mínimo, máximo, speedup, eficiencia)
- **results/resultados_speedup.csv**: Resumen de métricas con timestamp
- **results/tiempos_detallados.csv**: Tiempos de cada iteración individual
- **results/bow_serial.csv**: Matriz Bag-of-Words de la versión serial
- **results/bow_mpi.csv**: Matriz Bag-of-Words de la versión paralela

### Métricas Calculadas

- **Speed-up**: `Tiempo_Serial / Tiempo_Paralelo`
- **Eficiencia**: `(Speed-up / Número_Procesos) × 100%`

## 📊 Análisis y Visualización de Resultados

### Notebook Jupyter Interactivo

El proyecto incluye un notebook completo para análisis de rendimiento y comparación de resultados:

```bash
# Abrir el notebook
jupyter notebook notebooks/analisis_rendimiento.ipynb
```

#### Visualizaciones Incluidas

El notebook `analisis_rendimiento.ipynb` genera automáticamente:

1. **📈 Tiempos de Ejecución por Iteración**
   - Gráfico comparativo serial vs paralelo
   - Evolución del speed-up en cada iteración
   - Guardado en: `results/tiempos_iteracion.png`

2. **📦 Distribución de Tiempos**
   - Boxplots comparativos
   - Estadísticas descriptivas (media, mediana, cuartiles)
   - Guardado en: `results/distribucion_tiempos.png`

3. **🚀 Métricas de Rendimiento**
   - Comparación de tiempos promedio
   - Speed-up obtenido vs ideal
   - Eficiencia paralela
   - Guardado en: `results/metricas_rendimiento.png`

4. **🔍 Comparación de Vocabularios**
   - Análisis de diferencias entre algoritmo y referencia
   - Palabras únicas en cada implementación
   - Porcentaje de coincidencia
   - Guardado en: `results/comparacion_vocabularios.png`

5. **📚 Análisis de Frecuencias**
   - Top 20 palabras más frecuentes
   - Distribución de frecuencias
   - Guardado en: `results/analisis_vocabulario.png`

6. **🔥 Heatmap Palabra-Documento**
   - Visualización de frecuencias para top 30 palabras
   - Patrones por documento
   - Guardado en: `results/heatmap_frecuencias.png`

### Ejecución del Análisis

```python
# El notebook se ejecuta automáticamente cargando:
# 1. Tiempos detallados desde results/tiempos_detallados.csv
# 2. Matrices BoW desde results/bow_serial.csv y results/bow_mpi.csv
# 3. Matriz de referencia (opcional) desde results/matriz_bolsa_palabras.csv
```

#### Comparación con Matriz de Referencia

Si tienes una matriz de referencia para comparar:
1. Colócala en `results/matriz_bolsa_palabras.csv`
2. El notebook detectará automáticamente el archivo
3. Generará análisis comparativo de vocabularios
4. Mostrará diferencias y similitudes

## 📈 Resultados Esperados

Con 6 documentos y 6 procesos MPI:

| Métrica | Valor Típico |
|---------|--------------|
| Tiempo Serial | ~0.45 segundos |
| Tiempo Paralelo | ~0.29 segundos |
| Speed-up | ~1.6x |
| Eficiencia | ~26% |

## 🔍 Detalles de Implementación

### Versión Serial

**Estrategia**: Procesamiento secuencial de todos los documentos

**Flujo**:
1. Descubrir archivos en `data/`
2. Leer y tokenizar cada documento secuencialmente
3. Construir vocabulario global
4. Crear matriz V×D (V=vocabulario, D=documentos)
5. Exportar a `bow_serial.csv`

**Complejidad**: O(N + V·D) donde N = total de palabras

### Versión Paralela (MPI)

**Estrategia**: Un proceso por documento (paralelismo de datos)

**Arquitectura**: Maestro-Worker
- **Maestro (rank 0)**: Recolecta resultados y genera matriz final
- **Workers (rank 1-N)**: Procesan un documento cada uno

**Flujo**:
1. Todos los procesos listan archivos (consistencia)
2. Validación: #procesos == #documentos
3. Barrera de sincronización
4. Cada proceso lee docs[rank]
5. Workers envían frecuencias al maestro
6. Maestro ensambla matriz global
7. Maestro exporta a `bow_mpi.csv`

**Comunicación**: Punto a punto (MPI_Send/MPI_Recv)

## 📁 Archivos de Salida

### Matrices CSV

Ambas versiones generan matrices en formato CSV en el directorio `results/`:

**Serial**: `results/bow_serial.csv`  
**Paralelo**: `results/bow_mpi.csv`

**Formato del CSV**: Filas=documentos, Columnas=palabras

Formato:
```csv
document,abandoned,abbey,abilities,...
dickens_a_christmas_carol.txt,0,0,1,...
dickens_a_tale_of_two_cities.txt,2,0,0,...
...
```

### Archivos de Análisis

- `results/resultados_speedup.csv`: Resumen de métricas de rendimiento
- `results/tiempos_detallados.csv`: Tiempos individuales por iteración
- `results/*.png`: Gráficos generados por el notebook de análisis

## 🐛 Solución de Problemas

### Error: "El término '.\serial_version.exe' no se reconoce"

**Causa**: Faltan DLLs de MSYS2 en el PATH

**Solución**:
```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
```

### Error: "El número de procesos MPI debe ser igual al número de archivos"

**Causa**: Desbalance entre procesos y documentos

**Solución**: Ajustar `-n` en mpiexec al número de archivos:
```bash
# Si tienes 6 archivos .txt
mpiexec -n 6 .\MPI_version.exe
```

### Error de Compilación con filesystem

**Causa**: Versión antigua de GCC

**Solución**: Usar GCC 8.0+ (MSYS2 con GCC 15.2.0 recomendado)

## 📚 Referencias

- [MPI Tutorial](https://mpitutorial.com/)
- [Bag-of-Words Model](https://en.wikipedia.org/wiki/Bag-of-words_model)
- [C++17 Filesystem](https://en.cppreference.com/w/cpp/filesystem)

## 👤 Autor

Luis Alejandro Jimenez Guerrero 
Curso: Cómputo Paralelo y en la Nube ITAM
Fecha: Diciembre 2025

## 📄 Licencia

Este proyecto es de carácter académico.
