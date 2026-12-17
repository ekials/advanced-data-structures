#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <chrono>
using namespace std;


struct Punto{
	vector<double> coord;
	bool visitado = false;
	int cluster = -1;
};

vector<Punto> datos;
int dim = 0;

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

vector<int> buscarVecinos(int q, double eps){
	vector<int> vecinos;
	for (int i = 0; i < (int)datos.size(); i++)
		if (distanciaEuclidiana(datos[q], datos[i]) <= eps)
			vecinos.push_back(i);
	return vecinos;
}

void expandirCluster(int P, vector<int> vecinos, int C, double eps, int minPts){
	datos[P].cluster = C;

	for (int i = 0; i < (int)vecinos.size(); i++) {
		int Pp = vecinos[i];

		if (!datos[Pp].visitado) {
			datos[Pp].visitado = true;
			vector<int> vecinosPp = buscarVecinos(Pp, eps);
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

	for (int P = 0; P < n; P++) {
		if (datos[P].visitado) continue;
		datos[P].visitado = true;

		vector<int> vecinos = buscarVecinos(P, eps);
		if ((int)vecinos.size() < minPts) continue;

		C++;
		expandirCluster(P, vecinos, C, eps, minPts);
	}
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
		}
	}
}

int main()
{
	ofstream tiempos("tiempos_clasico.csv");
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
