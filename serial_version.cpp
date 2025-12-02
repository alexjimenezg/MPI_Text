/**
 * ============================================================================
 * PROYECTO: Bolsa de Palabras - Versión Serial
 * CURSO: Cómputo Paralelo y en la Nube
 * DESCRIPCIÓN: Implementación serial de Bag-of-Words (BoW) para análisis de
 *              texto. Genera una matriz palabra-documento a partir de archivos
 *              de texto, donde cada celda representa la frecuencia de una
 *              palabra en un documento específico.
 * AUTOR: Luis Alejandro Jimenez Guerrero
 * FECHA: Diciembre 2025
 * COMPILACIÓN: g++ -std=c++17 serial_version.cpp -o serial_version.exe
 * EJECUCIÓN: ./serial_version.exe
 * ============================================================================
 */

#include <iostream>         // cout, cerr - entrada/salida estándar
#include <fstream>          // ifstream, ofstream - manejo de archivos
#include <sstream>          // istringstream, ostringstream - streams de strings
#include <string>           // string - cadenas de texto
#include <vector>           // vector - contenedor dinámico
#include <unordered_map>    // unordered_map - tabla hash para conteos
#include <set>              // set - conjunto ordenado para vocabulario
#include <algorithm>        // sort - algoritmos de ordenamiento
#include <cctype>           // tolower, isalnum - manipulación de caracteres
#include <chrono>           // steady_clock - medición de tiempo
#include <iomanip>          // setprecision - formato de salida
#include <filesystem>       // filesystem - operaciones con directorios

using namespace std;

// ============================================================================
// ESTRUCTURAS DE DATOS
// ============================================================================

/**
 * @brief Estructura para almacenar información de un documento
 * 
 * Contiene la ruta completa y el nombre del archivo para facilitar
 * su procesamiento y referencia en la matriz final.
 */
struct DocInfo {
    string path; // Ruta completa del archivo (ej: data/shakespeare_hamlet.txt)
    string name; // Solo el nombre del archivo (ej: shakespeare_hamlet.txt)
};

/**
 * @brief Lista todos los archivos .txt en el directorio 'data/'
 * 
 * Utiliza std::filesystem para iterar sobre el directorio 'data' y
 * recolectar todos los archivos con extensión .txt. Los archivos se
 * ordenan alfabéticamente por nombre para garantizar un orden consistente
 * en el procesamiento.
 * 
 * @return vector<DocInfo> Vector con información de todos los archivos .txt
 *                         encontrados, ordenados alfabéticamente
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
 * @brief Normaliza una línea de texto para tokenización
 * 
 * Realiza las siguientes transformaciones:
 * 1. Convierte todos los caracteres a minúsculas
 * 2. Mantiene solo caracteres alfanuméricos (letras y números)
 * 3. Reemplaza caracteres no alfanuméricos con espacios
 * 
 * Esto facilita la tokenización posterior y asegura que palabras como
 * "Hello", "hello" y "HELLO" se traten como la misma palabra.
 * 
 * @param line Línea de texto original a normalizar
 * @return string Línea normalizada (minúsculas, solo alfanuméricos)
 */
string normalize_line(const string &line) {
    string result;
    result.reserve(line.size()); // Pre-reservar memoria para eficiencia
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
 * @brief Lee un archivo y lo tokeniza en palabras
 * 
 * Proceso:
 * 1. Abre el archivo especificado
 * 2. Lee línea por línea
 * 3. Normaliza cada línea (minúsculas, sin puntuación)
 * 4. Tokeniza usando espacios como separadores
 * 5. Filtra tokens vacíos
 * 
 * @param filepath Ruta completa al archivo de texto
 * @return vector<string> Vector con todas las palabras (tokens) del archivo
 */
vector<string> read_and_tokenize_file(const string &filepath) {
    ifstream in(filepath);
    if (!in.is_open()) {
        cerr << "Error al abrir archivo: " << filepath << endl;
        return {}; // Retorna vector vacío en caso de error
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
 * @brief Construye un mapa de frecuencias de palabras
 * 
 * Cuenta cuántas veces aparece cada palabra en el vector de tokens.
 * Utiliza unordered_map para búsquedas e inserciones en O(1) promedio.
 * 
 * @param tokens Vector de palabras a contar
 * @return unordered_map<string, int> Mapa palabra->frecuencia
 */
unordered_map<string, int> build_local_counts(const vector<string> &tokens) {
    unordered_map<string, int> counts;
    for (const auto &w : tokens) {
        ++counts[w]; // Incrementa el contador para esta palabra
    }
    return counts;
}

// ============================================================================
// EXPORTACIÓN DE RESULTADOS
// ============================================================================

/**
 * @brief Escribe la matriz de Bag-of-Words en formato CSV
 * 
 * Formato del CSV:
 * - Primera fila: "document,palabra1,palabra2,...,palabraN"
 * - Filas siguientes: "doc1,freq1,freq2,...,freqN"
 * 
 * Donde cada fila representa un documento y cada columna
 * (después de la primera) representa una palabra del vocabulario.
 * 
 * @param output_name Nombre del archivo CSV a generar
 * @param vocab Vector de palabras ordenadas alfabéticamente
 * @param docNames Vector con nombres de los documentos
 * @param matrix Matriz V×D donde matrix[i][j] = frecuencia de palabra i en doc j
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

    // Escribir encabezado: document,palabra1,palabra2,...
    out << "document";
    for (const auto &palabra : vocab) {
        out << "," << palabra;
    }
    out << "\n";

    // Escribir cada documento como fila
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
// FUNCIÓN PRINCIPAL
// ============================================================================

/**
 * @brief Función principal - Implementación serial de Bag-of-Words
 * 
 * Algoritmo:
 * 1. Descubrir archivos .txt en directorio 'data/'
 * 2. Leer y tokenizar cada documento
 * 3. Contar frecuencias de palabras por documento
 * 4. Construir vocabulario global (todas las palabras únicas)
 * 5. Crear matriz palabra-documento (V × D)
 * 6. Exportar a CSV
 * 7. Reportar tiempo de ejecución
 * 
 * Complejidad temporal: O(N + V*D) donde:
 * - N = número total de palabras en todos los documentos
 * - V = tamaño del vocabulario (palabras únicas)
 * - D = número de documentos
 */
int main(int argc, char *argv[]) {
    (void)argc;  // Argumentos no utilizados en versión serial
    (void)argv;  // Los archivos se descubren automáticamente en 'data/'

    // ========================================================================
    // PASO 1: Descubrimiento de archivos
    // ========================================================================
    auto docs = list_txt_files_in_data();
    if (docs.empty()) {
        cerr << "No se encontraron archivos .txt en la carpeta 'data'.\n";
        return 1;
    }

    int num_docs = static_cast<int>(docs.size());
    vector<string> docNames;
    docNames.reserve(num_docs);
    for (const auto &d : docs) {
        docNames.push_back(d.name);
    }

    // ========================================================================
    // MEDICIÓN DE TIEMPO - INICIO
    // ========================================================================
    auto t_start = chrono::steady_clock::now();

    // ========================================================================
    // PASO 2: Lectura y tokenización de documentos
    // ========================================================================
    // Cada documento tendrá su propio mapa de frecuencias
    vector<unordered_map<string, int>> docWordCounts(num_docs);
    // Set para recolectar todas las palabras únicas del corpus
    set<string> vocabSet;

    // Procesar cada documento secuencialmente
    for (int d = 0; d < num_docs; ++d) {
        vector<string> tokens = read_and_tokenize_file(docs[d].path);
        auto local_counts = build_local_counts(tokens);

        for (const auto &kv : local_counts) {
            docWordCounts[d][kv.first] = kv.second;
            vocabSet.insert(kv.first);
        }
    }

    // ========================================================================
    // PASO 3: Construcción del vocabulario global
    // ========================================================================
    // Convertir set a vector para tener acceso indexado
    vector<string> vocab(vocabSet.begin(), vocabSet.end());
    // Ordenar alfabéticamente (importante para reproducibilidad)
    sort(vocab.begin(), vocab.end());

    // Crear índice inverso: palabra -> posición en vocabulario
    // Esto permite búsquedas rápidas O(1) al construir la matriz
    unordered_map<string, int> wordIndex;
    wordIndex.reserve(vocab.size());
    for (size_t i = 0; i < vocab.size(); ++i) {
        wordIndex[vocab[i]] = static_cast<int>(i);
    }

    // ========================================================================
    // PASO 4: Construcción de la matriz Bag-of-Words (V × D)
    // ========================================================================
    // Nota: Internamente mantenemos V×D, pero en CSV exportamos como D×V
    // (filas=documentos, columnas=palabras)
    size_t V = vocab.size();  // Número de palabras únicas
    size_t D = static_cast<size_t>(num_docs);  // Número de documentos
    // Inicializar matriz con ceros
    vector<vector<int>> matrix(V, vector<int>(D, 0));

    // Llenar la matriz con las frecuencias calculadas
    for (int d = 0; d < num_docs; ++d) {
        for (const auto &kv : docWordCounts[d]) {
            const string &w = kv.first;      // Palabra
            int count = kv.second;            // Frecuencia en documento d
            int idx = wordIndex[w];           // Índice de la palabra en vocabulario
            matrix[idx][d] = count;           // Asignar frecuencia a matriz[fila][columna]
        }
    }

    // ========================================================================
    // PASO 5: Exportación a CSV
    // ========================================================================
    string output_name = "results/bow_serial.csv";
    write_csv(output_name, vocab, docNames, matrix);

    // ========================================================================
    // MEDICIÓN DE TIEMPO - FIN
    // ========================================================================
    auto t_end = chrono::steady_clock::now();
    chrono::duration<double> elapsed = t_end - t_start;

    // ========================================================================
    // REPORTE DE RESULTADOS
    // ========================================================================
    cout << fixed << setprecision(6);
    cout << "Tiempo serial (segundos): " << elapsed.count() << endl;
    cout << "Salida escrita en: " << output_name << endl;

    return 0;
}
