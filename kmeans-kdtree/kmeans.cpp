#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int LIMITE_ITERACIONES = 300;
const unsigned SEMILLA = 25;
const int ITERACIONES_FIJAS = 20;
const string CARPETA = "resultados";

struct Punto 
{
    double x;
    double y;
};

struct Resultado 
{
    vector<Punto> centroides;
    vector<int> asignacion;
    int iteraciones;
    double inercia;
    double tiempoMs;
};

struct NodoKD 
{
    int indice;
    int izquierdo;
    int derecho;
    int eje;
};

double distanciaCuadrada(const Punto& a, const Punto& b) 
{
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

vector<Punto> leerPuntos(const string& archivo) 
{
    vector<Punto> puntos;
    ifstream entrada(archivo);
    string linea;
    getline(entrada, linea);
    while (getline(entrada, linea)) 
    {
        size_t coma = linea.find(',');
        if (coma == string::npos) continue;
        try 
        {
            double x = stod(linea.substr(0, coma));
            double y = stod(linea.substr(coma + 1));
            puntos.push_back({x, y});
        } catch (...) 
        {
            continue;
        }
    }
    return puntos;
}

class ArbolKD 
{
    private:
        const vector<Punto>& centroides;
        vector<NodoKD> nodos;
        int raiz;

        int construir(vector<int>& indices, int inicio, int fin, int eje) 
        {
            if (inicio >= fin) return -1;
            int medio = (inicio + fin) / 2;
            nth_element(indices.begin() + inicio, indices.begin() + medio, indices.begin() + fin, [&](int a, int b) 
            {
                return eje == 0 ? centroides[a].x < centroides[b].x : centroides[a].y < centroides[b].y;
            });

            int posicion = nodos.size();
            nodos.push_back({indices[medio], -1, -1, eje});
            int izquierdo = construir(indices, inicio, medio, 1 - eje);
            int derecho = construir(indices, medio + 1, fin, 1 - eje);
            nodos[posicion].izquierdo = izquierdo;
            nodos[posicion].derecho = derecho;
            return posicion;
        }

        void buscar(int posicion, const Punto& objetivo, int& mejor, double& mejorDistancia) const 
        {
            if (posicion == -1) return;
            const NodoKD& nodo = nodos[posicion];
            const Punto& centro = centroides[nodo.indice];
            double distancia = distanciaCuadrada(objetivo, centro);

            if (distancia < mejorDistancia || (distancia == mejorDistancia && nodo.indice < mejor)) 
            {
                mejorDistancia = distancia;
                mejor = nodo.indice;
            }

            double diferencia = nodo.eje == 0 ? objetivo.x - centro.x : objetivo.y - centro.y;
            int cercano = diferencia < 0 ? nodo.izquierdo : nodo.derecho;
            int lejano = diferencia < 0 ? nodo.derecho : nodo.izquierdo;
            buscar(cercano, objetivo, mejor, mejorDistancia);

            if (diferencia * diferencia <= mejorDistancia) 
            {
                buscar(lejano, objetivo, mejor, mejorDistancia);
            }
        }

    public:
        ArbolKD(const vector<Punto>& centros) : centroides(centros) 
        {
            vector<int> indices(centros.size());
            iota(indices.begin(), indices.end(), 0);
            nodos.reserve(centros.size());
            raiz = construir(indices, 0, indices.size(), 0);
        }

        int masCercano(const Punto& objetivo) const 
        {
            int mejor = -1;
            double mejorDistancia = numeric_limits<double>::max();
            buscar(raiz, objetivo, mejor, mejorDistancia);
            return mejor;
        }
};

Resultado ejecutarKMeans(const vector<Punto>& datos, int k, unsigned semilla, bool usarArbol, int iteracionesFijas = 0) 
{
    int n = datos.size();
    vector<int> indices(n);
    iota(indices.begin(), indices.end(), 0);
    mt19937 generador(semilla);
    shuffle(indices.begin(), indices.end(), generador);

    vector<Punto> centroides(k);
    for (int i = 0; i < k; i++) centroides[i] = datos[indices[i]];

    vector<int> asignacion(n, -1);
    int iteraciones = 0;

    auto inicio = chrono::steady_clock::now();
    int limite = iteracionesFijas > 0 ? iteracionesFijas : LIMITE_ITERACIONES;
    while (iteraciones < limite) 
    {
        int cambios = 0;
        if (usarArbol) 
        {
            ArbolKD arbol(centroides);
            for (int i = 0; i < n; i++) 
            {
                int cercano = arbol.masCercano(datos[i]);
                if (cercano != asignacion[i]) 
                {
                    asignacion[i] = cercano;
                    cambios++;
                }
            }
        } 
        else 
        {
            for (int i = 0; i < n; i++) 
            {
                int cercano = 0;
                double mejorDistancia = distanciaCuadrada(datos[i], centroides[0]);
                for (int j = 1; j < k; j++) 
                {
                    double distancia = distanciaCuadrada(datos[i], centroides[j]);
                    if (distancia < mejorDistancia) 
                    {
                        mejorDistancia = distancia;
                        cercano = j;
                    }
                }
                if (cercano != asignacion[i]) 
                {
                    asignacion[i] = cercano;
                    cambios++;
                }
            }
        }

        iteraciones++;
        if (cambios == 0 && iteracionesFijas == 0) break;

        vector<double> sumaX(k, 0.0), sumaY(k, 0.0);
        vector<int> cuenta(k, 0);
        
        for (int i = 0; i < n; i++) 
        {
            sumaX[asignacion[i]] += datos[i].x;
            sumaY[asignacion[i]] += datos[i].y;
            cuenta[asignacion[i]]++;
        }
        
        for (int j = 0; j < k; j++) 
        {
            if (cuenta[j] > 0) 
            {
                centroides[j].x = sumaX[j] / cuenta[j];
                centroides[j].y = sumaY[j] / cuenta[j];
            }
        }
    }
    auto fin = chrono::steady_clock::now();

    double inercia = 0.0;
    for (int i = 0; i < n; i++) inercia += distanciaCuadrada(datos[i], centroides[asignacion[i]]);

    Resultado resultado;
    resultado.centroides = centroides;
    resultado.asignacion = asignacion;
    resultado.iteraciones = iteraciones;
    resultado.inercia = inercia;
    resultado.tiempoMs = chrono::duration<double, milli>(fin - inicio).count();
    return resultado;
}

Resultado medir(const vector<Punto>& datos, int k, unsigned semilla, bool usarArbol, int repeticiones, int iteracionesFijas = 0) {
    Resultado resultado = ejecutarKMeans(datos, k, semilla, usarArbol, iteracionesFijas);
    double total = resultado.tiempoMs;
    for (int r = 1; r < repeticiones; r++) 
    {
        total += ejecutarKMeans(datos, k, semilla, usarArbol, iteracionesFijas).tiempoMs;
    }
    resultado.tiempoMs = total / repeticiones;
    return resultado;
}

double diferenciaMaximaCentroides(const vector<Punto>& a, const vector<Punto>& b) 
{
    double maxima = 0.0;
    for (size_t i = 0; i < a.size(); i++) 
    {
        maxima = max(maxima, sqrt(distanciaCuadrada(a[i], b[i])));
    }
    return maxima;
}

void graficarLineas(const string& archivo, const string& titulo, const string& etiquetaX, const vector<double>& xs, const vector<double>& bruta, const vector<double>& arbol) 
{
    const double ancho = 640, alto = 400, izquierda = 70, derecha = 20, arriba = 45, abajo = 55;
    double minX = xs.front(), maxX = xs.back();
    double maxY = 0.0;
    for (double v : bruta) maxY = max(maxY, v);
    for (double v : arbol) maxY = max(maxY, v);
    maxY *= 1.1;
    if (maxY <= 0) maxY = 1;

    auto px = [&](double x) { return izquierda + (x - minX) / (maxX - minX) * (ancho - izquierda - derecha); };
    auto py = [&](double y) { return alto - abajo - y / maxY * (alto - arriba - abajo); };

    ofstream salida(archivo);
    salida << fixed << setprecision(2);
    salida << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << ancho << "\" height=\"" << alto
           << "\" viewBox=\"0 0 " << ancho << " " << alto << "\" font-family=\"sans-serif\" font-size=\"12\">\n";
    salida << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";
    salida << "<text x=\"" << ancho / 2 << "\" y=\"25\" text-anchor=\"middle\" font-size=\"15\">" << titulo << "</text>\n";

    for (int i = 0; i <= 5; i++) 
    {
        double valorY = maxY * i / 5.0;
        double valorX = minX + (maxX - minX) * i / 5.0;
        salida << "<line x1=\"" << izquierda << "\" y1=\"" << py(valorY) << "\" x2=\"" << ancho - derecha
               << "\" y2=\"" << py(valorY) << "\" stroke=\"#dddddd\"/>\n";
        salida << "<text x=\"" << izquierda - 8 << "\" y=\"" << py(valorY) + 4 << "\" text-anchor=\"end\">"
               << setprecision(2) << valorY << "</text>\n";
        salida << "<line x1=\"" << px(valorX) << "\" y1=\"" << alto - abajo << "\" x2=\"" << px(valorX)
               << "\" y2=\"" << alto - abajo + 5 << "\" stroke=\"black\"/>\n";
        salida << "<text x=\"" << px(valorX) << "\" y=\"" << alto - abajo + 20 << "\" text-anchor=\"middle\">"
               << setprecision(0) << valorX << setprecision(2) << "</text>\n";
    }

    salida << "<line x1=\"" << izquierda << "\" y1=\"" << alto - abajo << "\" x2=\"" << ancho - derecha
           << "\" y2=\"" << alto - abajo << "\" stroke=\"black\"/>\n";
    salida << "<line x1=\"" << izquierda << "\" y1=\"" << arriba << "\" x2=\"" << izquierda << "\" y2=\""
           << alto - abajo << "\" stroke=\"black\"/>\n";

    auto linea = [&](const vector<double>& valores, const string& color) 
    {
        salida << "<polyline fill=\"none\" stroke=\"" << color << "\" stroke-width=\"2\" points=\"";
        for (size_t i = 0; i < xs.size(); i++) salida << px(xs[i]) << "," << py(valores[i]) << " ";
        salida << "\"/>\n";

        for (size_t i = 0; i < xs.size(); i++) 
        {
            salida << "<circle cx=\"" << px(xs[i]) << "\" cy=\"" << py(valores[i]) << "\" r=\"3\" fill=\"" << color << "\"/>\n";
        }
    };
    linea(bruta, "#1f77b4");
    linea(arbol, "#ff7f0e");

    salida << "<rect x=\"" << izquierda + 10 << "\" y=\"" << arriba + 5 << "\" width=\"115\" height=\"44\" fill=\"white\" stroke=\"#999999\"/>\n";
    salida << "<line x1=\"" << izquierda + 18 << "\" y1=\"" << arriba + 20 << "\" x2=\"" << izquierda + 42 << "\" y2=\"" << arriba + 20 << "\" stroke=\"#1f77b4\" stroke-width=\"2\"/>\n";
    salida << "<text x=\"" << izquierda + 48 << "\" y=\"" << arriba + 24 << "\">fuerza bruta</text>\n";
    salida << "<line x1=\"" << izquierda + 18 << "\" y1=\"" << arriba + 38 << "\" x2=\"" << izquierda + 42 << "\" y2=\"" << arriba + 38 << "\" stroke=\"#ff7f0e\" stroke-width=\"2\"/>\n";
    salida << "<text x=\"" << izquierda + 48 << "\" y=\"" << arriba + 42 << "\">KD-Tree</text>\n";

    salida << "<text x=\"" << (izquierda + ancho - derecha) / 2 << "\" y=\"" << alto - 12 << "\" text-anchor=\"middle\">" << etiquetaX << "</text>\n";
    salida << "<text x=\"18\" y=\"" << (arriba + alto - abajo) / 2 << "\" text-anchor=\"middle\" transform=\"rotate(-90 18 " << (arriba + alto - abajo) / 2 << ")\">tiempo de ejecucion (ms)</text>\n";
    salida << "</svg>\n";
}

void graficarClusters(const string& archivo, const string& titulo, const vector<Punto>& datos, const Resultado& resultado, int k) 
{
    const double tam = 620, margen = 40;
    double minX = datos[0].x, maxX = datos[0].x, minY = datos[0].y, maxY = datos[0].y;
    for (const Punto& p : datos) 
    {
        minX = min(minX, p.x);
        maxX = max(maxX, p.x);
        minY = min(minY, p.y);
        maxY = max(maxY, p.y);
    }
    auto px = [&](double x) { return margen + (x - minX) / (maxX - minX) * (tam - 2 * margen); };
    auto py = [&](double y) { return tam - margen - (y - minY) / (maxY - minY) * (tam - 2 * margen); };

    ofstream salida(archivo);
    salida << fixed << setprecision(2);
    salida << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << tam << "\" height=\"" << tam << "\" viewBox=\"0 0 " << tam << " " << tam << "\" font-family=\"sans-serif\" font-size=\"12\">\n";
    salida << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";
    salida << "<text x=\"" << tam / 2 << "\" y=\"24\" text-anchor=\"middle\" font-size=\"15\">" << titulo << "</text>\n";
    salida << "<rect x=\"" << margen << "\" y=\"" << margen << "\" width=\"" << tam - 2 * margen << "\" height=\"" << tam - 2 * margen << "\" fill=\"none\" stroke=\"#999999\"/>\n";

    for (size_t i = 0; i < datos.size(); i++) 
    {
        int hue = resultado.asignacion[i] * 360 / k;
        salida << "<circle cx=\"" << px(datos[i].x) << "\" cy=\"" << py(datos[i].y) << "\" r=\"2.5\" fill=\"hsl(" << hue << ",70%,45%)\" fill-opacity=\"0.75\"/>\n";
    }

    for (int j = 0; j < k; j++) 
    {
        int hue = j * 360 / k;
        salida << "<circle cx=\"" << px(resultado.centroides[j].x) << "\" cy=\"" << py(resultado.centroides[j].y) << "\" r=\"7\" fill=\"hsl(" << hue << ",70%,45%)\" stroke=\"black\" stroke-width=\"2\"/>\n";
        salida << "<line x1=\"" << px(resultado.centroides[j].x) - 4 << "\" y1=\"" << py(resultado.centroides[j].y) - 4  << "\" x2=\"" << px(resultado.centroides[j].x) + 4 << "\" y2=\"" << py(resultado.centroides[j].y) + 4 << "\" stroke=\"black\" stroke-width=\"2\"/>\n";
        salida << "<line x1=\"" << px(resultado.centroides[j].x) - 4 << "\" y1=\"" << py(resultado.centroides[j].y) + 4 << "\" x2=\"" << px(resultado.centroides[j].x) + 4 << "\" y2=\"" << py(resultado.centroides[j].y) - 4 << "\" stroke=\"black\" stroke-width=\"2\"/>\n";
    }
    salida << "</svg>\n";
}

void actividad1b(const vector<Punto>& datos) 
{
    const int k = 18;
    const int repeticiones = 20;
    cout << "\n=== Actividad 1b: k = " << k << ", n = " << datos.size() << ", 10 ejecuciones ===\n";
    cout << left << setw(9) << "corrida" << setw(8) << "iter" << setw(16) << "t_bruta(ms)" << setw(16) << "t_kdtree(ms)" << setw(12) << "aceleracion" << setw(16) << "inercia" << setw(18) << "dif_centroides" << "misma_asignacion\n";

    ofstream csvCentroides(CARPETA + "/b_centroides.csv");
    csvCentroides << "corrida,metodo,cluster,x,y\n";
    ofstream csvTiempos(CARPETA + "/b_tiempos.csv");
    csvTiempos << "corrida,iteraciones,tiempo_bruta_ms,tiempo_kdtree_ms,inercia_bruta,inercia_kdtree\n";

    double totalBruta = 0.0, totalArbol = 0.0;
    double mejorInercia = numeric_limits<double>::max();
    int mejorCorrida = 0;
    vector<Resultado> resultadosArbol;

    for (int corrida = 1; corrida <= 10; corrida++) 
    {
        Resultado bruta = medir(datos, k, corrida, false, repeticiones);
        Resultado arbol = medir(datos, k, corrida, true, repeticiones);
        double diferencia = diferenciaMaximaCentroides(bruta.centroides, arbol.centroides);
        bool igual = bruta.asignacion == arbol.asignacion;
        totalBruta += bruta.tiempoMs;
        totalArbol += arbol.tiempoMs;
        
        if (arbol.inercia < mejorInercia) 
        {
            mejorInercia = arbol.inercia;
            mejorCorrida = corrida;
        }

        cout << left << setw(9) << corrida << setw(8) << bruta.iteraciones << fixed << setprecision(4) << setw(16) << bruta.tiempoMs << setw(16) << arbol.tiempoMs << setprecision(2) << setw(12) << bruta.tiempoMs / arbol.tiempoMs << setprecision(1) << setw(16) << arbol.inercia << scientific << setprecision(2) << setw(18) << diferencia << (igual ? "si" : "no") << "\n";

        csvTiempos << fixed << setprecision(6) << corrida << "," << bruta.iteraciones << "," << bruta.tiempoMs << "," << arbol.tiempoMs << "," << bruta.inercia << "," << arbol.inercia << "\n";
        
        for (int j = 0; j < k; j++) 
        {
            csvCentroides << fixed << setprecision(6) << corrida << ",bruta," << j << "," << bruta.centroides[j].x << "," << bruta.centroides[j].y << "\n";
            csvCentroides << corrida << ",kdtree," << j << "," << arbol.centroides[j].x << "," << arbol.centroides[j].y << "\n";
        }
        resultadosArbol.push_back(arbol);
        if (corrida <= 3) 
        {
            graficarClusters(CARPETA + "/b_clusters_corrida_" + to_string(corrida) + ".svg",  "k-means k=18, corrida " + to_string(corrida), datos, arbol, k);
        }
    }
    graficarClusters(CARPETA + "/b_clusters_mejor_corrida_" + to_string(mejorCorrida) + ".svg", "k-means k=18, mejor corrida (" + to_string(mejorCorrida) + ")", datos, resultadosArbol[mejorCorrida - 1], k);

    double minimaInercia = numeric_limits<double>::max(), maximaInercia = 0.0;
    for (const Resultado& r : resultadosArbol) 
    {
        minimaInercia = min(minimaInercia, r.inercia);
        maximaInercia = max(maximaInercia, r.inercia);
    }

    cout << fixed << setprecision(4);
    cout << "\ntiempo promedio fuerza bruta: " << totalBruta / 10 << " ms\n";
    cout << "tiempo promedio kd-tree:      " << totalArbol / 10 << " ms\n";
    cout << setprecision(1) << "inercia minima: " << minimaInercia << "  maxima: " << maximaInercia << "  mejor corrida: " << mejorCorrida << "\n";
}

void actividad1c(const vector<Punto>& mezclados) 
{
    const vector<int> valoresK = {5, 15, 25, 50, 75};
    const vector<int> valoresN = {1000, 1150, 1300, 1450, 1600, 1750, 1900, 2050, 2200, 2400};
    const int repeticiones = 10;
    cout << "\n=== Actividad 1c: k fijo, n variable (semilla " << SEMILLA << ") ===\n";

    ofstream csv(CARPETA + "/c_tiempos.csv");
    csv << "k,n,tiempo_bruta_ms,tiempo_kdtree_ms,iteraciones\n";

    for (int k : valoresK) 
    {
        vector<double> xs, tiemposBruta, tiemposArbol;
        cout << "\nk = " << k << "\n";
        cout << left << setw(8) << "n" << setw(16) << "t_bruta(ms)" << setw(16) << "t_kdtree(ms)" << setw(8) << "iter"  << "aceleracion\n";

        for (int n : valoresN) 
        {
            vector<Punto> subconjunto(mezclados.begin(), mezclados.begin() + n);
            Resultado bruta = medir(subconjunto, k, SEMILLA, false, repeticiones, ITERACIONES_FIJAS);
            Resultado arbol = medir(subconjunto, k, SEMILLA, true, repeticiones, ITERACIONES_FIJAS);
            xs.push_back(n);
            tiemposBruta.push_back(bruta.tiempoMs);
            tiemposArbol.push_back(arbol.tiempoMs);
            csv << fixed << setprecision(6) << k << "," << n << "," << bruta.tiempoMs << "," << arbol.tiempoMs << "," << bruta.iteraciones << "\n";
            cout << left << setw(8) << n << fixed << setprecision(4) << setw(16) << bruta.tiempoMs << setw(16) << arbol.tiempoMs << setw(8) << bruta.iteraciones << setprecision(2) << bruta.tiempoMs / arbol.tiempoMs << "\n";
        }
        graficarLineas(CARPETA + "/c_tiempo_vs_n_k" + to_string(k) + ".svg", "k-means, k = " + to_string(k), "n (numero de puntos)", xs, tiemposBruta, tiemposArbol);
    }
}

void actividad1d(const vector<Punto>& mezclados) 
{
    const vector<int> valoresK = {5, 15, 25, 50, 75, 100, 125, 150, 200};
    const vector<int> valoresN = {1000, 1450, 1900, 2400};
    const int repeticiones = 10;
    cout << "\n=== Actividad 1d: n fijo, k variable (semilla " << SEMILLA << ") ===\n";

    ofstream csv(CARPETA + "/d_tiempos.csv");
    csv << "n,k,tiempo_bruta_ms,tiempo_kdtree_ms,iteraciones\n";

    for (int n : valoresN) 
    {
        vector<Punto> subconjunto(mezclados.begin(), mezclados.begin() + n);
        vector<double> xs, tiemposBruta, tiemposArbol;
        cout << "\nn = " << n << "\n";
        cout << left << setw(8) << "k" << setw(16) << "t_bruta(ms)" << setw(16) << "t_kdtree(ms)" << setw(8) << "iter"  << "aceleracion\n";
        for (int k : valoresK) 
        {
            Resultado bruta = medir(subconjunto, k, SEMILLA, false, repeticiones, ITERACIONES_FIJAS);
            Resultado arbol = medir(subconjunto, k, SEMILLA, true, repeticiones, ITERACIONES_FIJAS);
            xs.push_back(k);
            tiemposBruta.push_back(bruta.tiempoMs);
            tiemposArbol.push_back(arbol.tiempoMs);
            csv << fixed << setprecision(6) << n << "," << k << "," << bruta.tiempoMs << "," << arbol.tiempoMs << "," << bruta.iteraciones << "\n";
            cout << left << setw(8) << k << fixed << setprecision(4) << setw(16) << bruta.tiempoMs << setw(16) << arbol.tiempoMs << setw(8) << bruta.iteraciones << setprecision(2) << bruta.tiempoMs / arbol.tiempoMs << "\n";
        }
        graficarLineas(CARPETA + "/d_tiempo_vs_k_n" + to_string(n) + ".svg", "k-means, n = " + to_string(n), "k (numero de centroides)", xs, tiemposBruta, tiemposArbol);
    }
}

int main(int argc, char** argv) 
{
    string archivo = argc > 1 ? argv[1] : "data2k.csv";
    vector<Punto> datos = leerPuntos(archivo);
    if (datos.empty()) 
    {
        return 1;
    }
    cout << "puntos leidos: " << datos.size() << "\n";
    filesystem::create_directories(CARPETA);

    vector<Punto> mezclados = datos;
    mt19937 generador(SEMILLA);
    shuffle(mezclados.begin(), mezclados.end(), generador);

    actividad1b(datos);
    actividad1c(mezclados);
    actividad1d(mezclados);
    return 0;
}