#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
#include <algorithm>
using namespace std;


struct Punto{
	vector<double> coord;
	bool visitado = false;
	int cluster = -1;
};

struct Nodo{
	int id;
	Nodo* izq;
	Nodo* der;
};

vector<Punto> datos;
int dim = 0;
int ejeActual = 0;

void leerCSV(const string& nombreCSV) {
	ifstream csv(nombreCSV);

	if(!csv.is_open()){
		cout << "error al abrir el archivo" << endl; return;}
	string linea;
	while (getline(csv, linea)) {
		if (linea.empty()) continue;

		stringstream ss(linea);
		string celda;
		Punto p;

		while (getline(ss, celda, ',')) {
			try { p.coord.push_back(stod(celda)); }
			catch (...) { }
		}

		if (p.coord.empty()) continue;
		if (dim == 0) dim = p.coord.size();
		if ((int)p.coord.size() == dim) datos.push_back(p);
	}
}

double distanciaEuclidiana(const Punto& a, const Punto& b) {
	double suma = 0;
	for (int i = 0; i < dim; i++)
		suma += (a.coord[i] - b.coord[i]) * (a.coord[i] - b.coord[i]);
	return sqrt(suma);
}

bool compararPorEje(int a, int b){
	return datos[a].coord[ejeActual] < datos[b].coord[ejeActual];
}

Nodo* construirArbol(vector<int> indices, int prof){
	if (indices.empty()) return nullptr;

	ejeActual = prof % dim;
	sort(indices.begin(), indices.end(), compararPorEje);

	int mid = indices.size() / 2;

	Nodo* nodo = new Nodo;
	nodo->id = indices[mid];

	vector<int> izquierda(indices.begin(), indices.begin() + mid);
	vector<int> derecha(indices.begin() + mid + 1, indices.end());

	nodo->izq = construirArbol(izquierda, prof + 1);
	nodo->der = construirArbol(derecha, prof + 1);
	return nodo;
}

void buscarEnRadio(Nodo* nodo, const Punto& q, double eps, int prof, vector<int>& vecinos){
	if (nodo == nullptr) return;

	if (distanciaEuclidiana(q, datos[nodo->id]) <= eps)
		vecinos.push_back(nodo->id);

	int eje = prof % dim;
	double diff = q.coord[eje] - datos[nodo->id].coord[eje];

	if (diff < 0) {
		buscarEnRadio(nodo->izq, q, eps, prof + 1, vecinos);
		if (fabs(diff) <= eps)
			buscarEnRadio(nodo->der, q, eps, prof + 1, vecinos);
	} else {
		buscarEnRadio(nodo->der, q, eps, prof + 1, vecinos);
		if (fabs(diff) <= eps)
			buscarEnRadio(nodo->izq, q, eps, prof + 1, vecinos);
	}
}

vector<int> buscarVecinos(Nodo* raiz, int q, double eps){
	vector<int> vecinos;
	buscarEnRadio(raiz, datos[q], eps, 0, vecinos);
	return vecinos;
}

void liberarArbol(Nodo* nodo){
	if (nodo == nullptr) return;
	liberarArbol(nodo->izq);
	liberarArbol(nodo->der);
	delete nodo;
}

void expandirCluster(Nodo* raiz, int P, vector<int> vecinos, int C, double eps, int minPts){
	datos[P].cluster = C;

	for (int i = 0; i < (int)vecinos.size(); i++) {
		int Pp = vecinos[i];

		if (!datos[Pp].visitado) {
			datos[Pp].visitado = true;
			vector<int> vecinosPp = buscarVecinos(raiz, Pp, eps);
			if ((int)vecinosPp.size() >= minPts)
				for (int w : vecinosPp) vecinos.push_back(w);
		}

		if (datos[Pp].cluster == -1)
			datos[Pp].cluster = C;
	}
}

void dbscan(double eps, int minPts){
	int n = datos.size();
	int C = 0;

	for (int P = 0; P < n; P++) {
		datos[P].visitado = false;
		datos[P].cluster = -1;
	}

	vector<int> indices(n);
	for (int i = 0; i < n; i++) indices[i] = i;
	Nodo* raiz = construirArbol(indices, 0);

	for (int P = 0; P < n; P++) {
		if (datos[P].visitado) continue;
		datos[P].visitado = true;

		vector<int> vecinos = buscarVecinos(raiz, P, eps);
		if ((int)vecinos.size() < minPts) continue;

		C++;
		expandirCluster(raiz, P, vecinos, C, eps, minPts);
	}

	liberarArbol(raiz);
}

int contarOutliers(){
	int total = 0;
	for (Punto p : datos)
		if (p.cluster == -1) total++;
	return total;
}

int contarClusters(){
	int maximo = 0;
	for (Punto p : datos)
		if (p.cluster > maximo) maximo = p.cluster;
	return maximo;
}

void probar(string archivo, vector<double> valoresEps, vector<int> valoresMinPts, ofstream& tiempos){
	datos.clear();
	dim = 0;
	leerCSV(archivo);

	vector<vector<int>> etiquetas;
	vector<string> nombres;

	for (double eps : valoresEps) {
		for (int minPts : valoresMinPts) {
			auto inicio = chrono::steady_clock::now();
			dbscan(eps, minPts);
			auto fin = chrono::steady_clock::now();
			double ms = chrono::duration<double, milli>(fin - inicio).count();

			cout << archivo << " | eps = " << eps << " | minPts = " << minPts
			     << " | clusters = " << contarClusters() << " | outliers = " << contarOutliers()
			     << " | " << ms << " ms" << endl;
			tiempos << archivo << "," << eps << "," << minPts << "," << contarClusters() << ","
			        << contarOutliers() << "," << ms << "\n";

			vector<int> columna;
			for (Punto p : datos) columna.push_back(p.cluster);
			etiquetas.push_back(columna);

			stringstream nombre;
			nombre << "eps=" << eps << " minPts=" << minPts;
			nombres.push_back(nombre.str());
		}
	}

	ofstream salida("clusters_" + archivo);
	for (int j = 0; j < dim; j++) salida << "x" << j + 1 << ",";
	for (int k = 0; k < (int)nombres.size(); k++) {
		if (k > 0) salida << ",";
		salida << nombres[k];
	}
	salida << "\n";

	for (int i = 0; i < (int)datos.size(); i++) {
		for (int j = 0; j < dim; j++) salida << datos[i].coord[j] << ",";
		for (int k = 0; k < (int)etiquetas.size(); k++) {
			if (k > 0) salida << ",";
			salida << etiquetas[k][i];
		}
		salida << "\n";
	}
}

int main()
{
	ofstream tiempos("tiempos_kdtree.csv");
	tiempos << "dataset,eps,minPts,clusters,outliers,ms\n";

	// Dataset 2D
	vector<double> eps2D = {5, 8, 12};
	vector<int> minPts2D = {5, 10, 20};
	probar("cluto2d.csv", eps2D, minPts2D, tiempos);

	// Dataset 16D
	vector<double> eps16D = {3, 3.5, 4.5};
	vector<int> minPts16D = {10, 20, 32};
	probar("letter16d.csv", eps16D, minPts16D, tiempos);

	return 0;
}
