/**
 * ============================================================================
 * PROYECTO: Bolsa de Palabras - Versión Paralela (MPI)
 * CURSO: Cómputo Paralelo y en la Nube
 * DESCRIPCIÓN: Implementación paralela de Bag-of-Words usando MPI.
 *              Distribuye el procesamiento de documentos entre múltiples
 *              procesos, donde cada proceso lee y tokeniza UN documento.
 *              El proceso maestro (rank 0) recolecta resultados y genera
 *              la matriz final.
 * 
 * ESTRATEGIA DE PARALELIZACIÓN:
 *   - Cada proceso MPI procesa exactamente un documento
 *   - Número de procesos DEBE ser igual al número de archivos .txt
 *   - Comunicación: Workers -> Master (punto a punto)
 *   - Sincronización: Barrera inicial para medición precisa de tiempo
 * 
 * AUTOR: Luis Alejandro Jimenez Guerrero
 * FECHA: Diciembre 2025
 * COMPILACIÓN: g++ -std=c++17 MPI_version.cpp -I"$MSMPI_INC" -L"$MSMPI_LIB64" -lmsmpi -o MPI_version.exe
 * EJECUCIÓN: mpiexec -n 6 ./MPI_version.exe
 * ============================================================================
 */

#include <mpi.h>            // MPI - Message Passing Interface
#include <iostream>         // cout, cerr - entrada/salida estándar
#include <fstream>          // ifstream, ofstream - manejo de archivos
#include <sstream>          // istringstream, ostringstream - streams de strings
#include <string>           // string - cadenas de texto
#include <vector>           // vector - contenedor dinámico
#include <unordered_map>    // unordered_map - tabla hash para conteos
#include <set>              // set - conjunto ordenado para vocabulario
#include <algorithm>        // sort - algoritmos de ordenamiento
#include <cctype>           // tolower, isalnum - manipulación de caracteres
#include <iomanip>          // setprecision - formato de salida
#include <filesystem>       // filesystem - operaciones con directorios

using namespace std;

// ============================================================================
// ESTRUCTURAS DE DATOS
// ============================================================================

/**
 * @brief Estructura para almacenar información de un documento
 */
struct DocInfo {
    string path; // Ruta completa del archivo
    string name; // Solo el nombre del archivo
};

/**
 * @brief Lista todos los archivos .txt en el directorio 'data/'
 * 
 * IMPORTANTE: Esta función se ejecuta en TODOS los procesos MPI para
 * garantizar que todos tengan la misma lista de archivos en el mismo orden.
 * Esto es crucial para que cada proceso sepa qué documento debe procesar
 * según su rank.
 * 
 * @return vector<DocInfo> Vector con información de archivos ordenados alfabéticamente
 */
vector<DocInfo> list_txt_files_in_data() {
    namespace fs = std::filesystem;
    vector<DocInfo> docs;
    fs::path dataDir("data");

    if (!fs::exists(dataDir) || !fs::is_directory(dataDir)) {
        cerr << "Error: no existe el directorio 'data' o no es un directorio.\n";
        return docs;
    }

    for (const auto &entry : fs::directory_iterator(dataDir)) {
        if (entry.is_regular_file()) {
            fs::path p = entry.path();
            if (p.extension() == ".txt") {
                DocInfo d;
                d.path = p.string();
                d.name = p.filename().string();
                docs.push_back(d);
            }
        }
    }

    sort(docs.begin(), docs.end(),
         [](const DocInfo &a, const DocInfo &b) { return a.name < b.name; });

    return docs;
}

// ============================================================================
// PROCESAMIENTO DE TEXTO
// ============================================================================

/**
 * @brief Normaliza una línea de texto (minúsculas, solo alfanuméricos)
 */
string normalize_line(const string &line) {
    string result;
    result.reserve(line.size());
    for (unsigned char ch : line) {
        unsigned char c = static_cast<unsigned char>(tolower(ch));
        if (isalnum(c)) {
            result.push_back(static_cast<char>(c));
        } else {
            result.push_back(' ');
        }
    }
    return result;
}

/**
 * @brief Lee y tokeniza un archivo completo
 * 
 * Esta función se ejecuta en cada proceso MPI para procesar su documento asignado.
 */
vector<string> read_and_tokenize_file(const string &filepath) {
    ifstream in(filepath);
    if (!in.is_open()) {
        cerr << "Error al abrir archivo: " << filepath << endl;
        return {};
    }

    vector<string> tokens;
    string line;
    while (getline(in, line)) {
        string norm = normalize_line(line);
        istringstream iss(norm);
        string word;
        while (iss >> word) {
            if (!word.empty()) {
                tokens.push_back(word);
            }
        }
    }
    return tokens;
}

/**
 * @brief Construye mapa de frecuencias de palabras para un documento
 * 
 * Cada proceso MPI llama a esta función para su documento local.
 */
unordered_map<string, int> build_local_counts(const vector<string> &tokens) {
    unordered_map<string, int> counts;
    for (const auto &w : tokens) {
        ++counts[w];
    }
    return counts;
}

// ============================================================================
// COMUNICACIÓN MPI - SERIALIZACIÓN Y PARSING
// ============================================================================

/**
 * @brief Serializa un diccionario de frecuencias a string
 * 
 * Convierte el mapa palabra->frecuencia a formato de texto para enviarlo
 * por MPI. Formato: "palabra1 frecuencia1\npalabra2 frecuencia2\n..."
 * 
 * @param dict Mapa de frecuencias a serializar
 * @return string Representación en texto del diccionario
 */
string serialize_dict(const unordered_map<string, int> &dict) {
    ostringstream oss;
    for (const auto &kv : dict) {
        oss << kv.first << " " << kv.second << "\n";
    }
    return oss.str();
}

/**
 * @brief Parsea datos recibidos y los integra en las estructuras globales
 * 
 * El proceso maestro usa esta función para procesar los datos recibidos
 * de cada worker. Extrae las frecuencias y actualiza el vocabulario global.
 * 
 * @param data String serializado con formato "palabra frecuencia\n..."
 * @param docIndex Índice del documento al que corresponden estos datos
 * @param docWordCounts Vector de mapas de frecuencias (uno por documento)
 * @param vocabSet Conjunto global de palabras únicas
 */
void parse_and_merge(const string &data,
                     int docIndex,
                     vector<unordered_map<string, int>> &docWordCounts,
                     set<string> &vocabSet) {
    if (docIndex < 0 || docIndex >= (int)docWordCounts.size()) return;

    istringstream iss(data);
    string word;
    int count;
    while (iss >> word >> count) {
        docWordCounts[docIndex][word] = count;
        vocabSet.insert(word);
    }
}

// ============================================================================
// EXPORTACIÓN DE RESULTADOS
// ============================================================================

/**
 * @brief Escribe la matriz Bag-of-Words en formato CSV
 * 
 * Formato: Filas = documentos, Columnas = palabras
 * Solo el proceso maestro (rank 0) llama a esta función.
 */
void write_csv(const string &output_name,
               const vector<string> &vocab,
               const vector<string> &docNames,
               const vector<vector<int>> &matrix) {
    ofstream out(output_name);
    if (!out.is_open()) {
        cerr << "No se pudo abrir archivo de salida: " << output_name << endl;
        return;
    }

    // Encabezado: document,palabra1,palabra2,...
    out << "document";
    for (const auto &palabra : vocab) {
        out << "," << palabra;
    }
    out << "\n";

    // Cada fila = un documento
    size_t V = vocab.size();
    size_t D = docNames.size();
    for (size_t j = 0; j < D; ++j) {
        out << docNames[j];
        for (size_t i = 0; i < V; ++i) {
            out << "," << matrix[i][j];
        }
        out << "\n";
    }
}

// ============================================================================
// FUNCIÓN PRINCIPAL - IMPLEMENTACIÓN PARALELA MPI
// ============================================================================

/**
 * @brief Implementación paralela de Bag-of-Words usando MPI
 * 
 * ARQUITECTURA:
 *   - Modelo Maestro-Worker
 *   - Cada worker procesa 1 documento completo
 *   - Maestro recolecta y ensambla resultados finales
 * 
 * FLUJO DE EJECUCIÓN:
 *   1. Inicializar MPI y obtener rank/size
 *   2. Todos los procesos listan archivos (para consistencia)
 *   3. Validar que #procesos == #archivos
 *   4. Sincronización con barrera
 *   5. Cada proceso lee SU documento (docs[rank])
 *   6. Workers envían resultados a Maestro
 *   7. Maestro construye matriz global y exporta CSV
 *   8. Finalizar MPI
 */
int main(int argc, char *argv[]) {
    // ========================================================================
    // INICIALIZACIÓN MPI
    // ========================================================================
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);  // Obtener ID de este proceso
    MPI_Comm_size(MPI_COMM_WORLD, &size);  // Obtener número total de procesos

    // ========================================================================
    // DESCUBRIMIENTO DE ARCHIVOS (todos los procesos)
    // ========================================================================
    // IMPORTANTE: Todos los procesos ejecutan esto para tener la misma lista
    auto docs = list_txt_files_in_data();
    int num_docs = (int)docs.size();

    if (num_docs == 0) {
        if (rank == 0) {
            cerr << "No se encontraron archivos .txt en 'data'.\n";
        }
        MPI_Finalize();
        return 1;
    }

    // ========================================================================
    // VALIDACIÓN: #Procesos DEBE ser igual a #Documentos
    // ========================================================================
    // Estrategia: 1 proceso = 1 documento
    bool ok = (size == num_docs);
    int ok_int = ok ? 1 : 0;
    // Broadcast para que todos los procesos sepan si la configuración es válida
    MPI_Bcast(&ok_int, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (!ok_int) {
        if (rank == 0) {
            cerr << "Error: el número de procesos MPI (" << size
                 << ") debe ser igual al número de archivos .txt en 'data' ("
                 << num_docs << ").\n";
            cerr << "Ejemplo: mpiexec -n " << num_docs << " ./MPI_version.exe\n";
        }
        MPI_Finalize();
        return 1;
    }

    // Preparar nombres de documentos para la matriz final
    vector<string> docNames;
    docNames.reserve(num_docs);
    for (const auto &d : docs) {
        docNames.push_back(d.name);
    }

    // ========================================================================
    // SINCRONIZACIÓN: Barrera antes de iniciar medición de tiempo
    // ========================================================================
    // Garantiza que todos los procesos inicien el procesamiento al mismo tiempo
    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();  // Tiempo MPI de alta precisión

    // ========================================================================
    // PROCESAMIENTO PARALELO: Cada proceso lee SU documento
    // ========================================================================
    // Asignación: proceso de rank R procesa docs[R]
    string localFilePath = docs[rank].path;
    vector<string> tokens = read_and_tokenize_file(localFilePath);
    auto local_counts = build_local_counts(tokens);

    // ========================================================================
    // DIVISIÓN DE TRABAJO: MAESTRO vs WORKERS
    // ========================================================================
    
    if (rank == 0) {
        // ====================================================================
        // PROCESO MAESTRO (Rank 0)
        // ====================================================================
        // Responsabilidades:
        //   1. Procesar su propio documento (docs[0])
        //   2. Recibir resultados de todos los workers
        //   3. Construir vocabulario global
        //   4. Ensamblar matriz final
        //   5. Exportar CSV
        
        // Estructuras para almacenar datos globales
        vector<unordered_map<string, int>> docWordCounts(num_docs);
        set<string> vocabSet;

        // Procesar documento local del maestro (rank 0)
        for (const auto &kv : local_counts) {
            docWordCounts[0][kv.first] = kv.second;
            vocabSet.insert(kv.first);
        }

        // ================================================================
        // RECEPCIÓN DE DATOS DE WORKERS
        // ================================================================
        // Comunicación punto-a-punto: cada worker envía a maestro
        for (int src = 1; src < size; ++src) {
            // Recibir tamaño del mensaje
            int len = 0;
            MPI_Recv(&len, 1, MPI_INT, src, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            
            // Recibir datos serializados
            string buffer;
            buffer.resize(len);
            if (len > 0) {
                MPI_Recv(&buffer[0], len, MPI_CHAR, src, 1, MPI_COMM_WORLD,
                         MPI_STATUS_IGNORE);
            }
            
            // Parsear e integrar en estructuras globales
            parse_and_merge(buffer, src, docWordCounts, vocabSet);
        }

        // ================================================================
        // CONSTRUCCIÓN DEL VOCABULARIO GLOBAL
        // ================================================================
        vector<string> vocab(vocabSet.begin(), vocabSet.end());
        sort(vocab.begin(), vocab.end());  // Orden alfabético

        // Crear índice inverso para búsquedas rápidas
        unordered_map<string, int> wordIndex;
        wordIndex.reserve(vocab.size());
        for (size_t i = 0; i < vocab.size(); ++i) {
            wordIndex[vocab[i]] = (int)i;
        }

        // ================================================================
        // ENSAMBLADO DE MATRIZ FINAL (V × D)
        // ================================================================
        // Nota: Internamente V×D, pero CSV se exporta como D×V
        // (filas=documentos, columnas=palabras)
        size_t V = vocab.size();
        size_t D = (size_t)num_docs;
        vector<vector<int>> matrix(V, vector<int>(D, 0));

        // Llenar matriz con frecuencias de todos los documentos
        for (int d = 0; d < num_docs; ++d) {
            for (const auto &kv : docWordCounts[d]) {
                const string &w = kv.first;
                int count = kv.second;
                int idx = wordIndex[w];
                matrix[idx][d] = count;
            }
        }

        // ================================================================
        // EXPORTACIÓN A CSV
        // ================================================================
        string output_name = "results/bow_mpi.csv";
        write_csv(output_name, vocab, docNames, matrix);

        // ================================================================
        // REPORTE DE TIEMPO
        // ================================================================
        double t_end = MPI_Wtime();
        double elapsed = t_end - t_start;

        cout << fixed << setprecision(6);
        cout << "Tiempo paralelo (segundos): " << elapsed << endl;
        cout << "Salida escrita en: " << output_name << endl;
        
    } else {
        // ====================================================================
        // PROCESOS WORKER (Rank 1, 2, 3, ..., N-1)
        // ====================================================================
        // Responsabilidad: Enviar sus resultados locales al maestro
        
        // Serializar el diccionario de frecuencias local
        string serialized = serialize_dict(local_counts);
        int len = (int)serialized.size();
        
        // Envío punto-a-punto al maestro (rank 0)
        // Protocolo de 2 mensajes:
        //   1. Enviar tamaño del mensaje
        MPI_Send(&len, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
        //   2. Enviar datos serializados
        if (len > 0) {
            MPI_Send(serialized.data(), len, MPI_CHAR, 0, 1, MPI_COMM_WORLD);
        }
    }

    // ========================================================================
    // FINALIZACIÓN MPI
    // ========================================================================
    MPI_Finalize();
    return 0;
}
