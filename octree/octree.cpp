#include <iostream>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdio>

using namespace std;

struct Point
{
    double x, y, z;
    Point(double a = 0, double b = 0, double c = 0) : x(a), y(b), z(c) {}
};

int CAP = 3;

class Octree
{
private:
    Octree* hijos[8];
    vector<Point> puntos;
    Point esquinaInferior;
    double h;

    bool esHoja() const { return hijos[0] == nullptr; }

    bool contiene(const Point& p) const
    {
        return p.x >= esquinaInferior.x && p.x <= esquinaInferior.x + h &&
            p.y >= esquinaInferior.y && p.y <= esquinaInferior.y + h &&
            p.z >= esquinaInferior.z && p.z <= esquinaInferior.z + h;
    }

    int obtenerOctante(const Point& p) const
    {
        double centroX = esquinaInferior.x + h / 2.0;
        double centroY = esquinaInferior.y + h / 2.0;
        double centroZ = esquinaInferior.z + h / 2.0;
        int indice = 0;
        if (p.x >= centroX) indice |= 1;
        if (p.y >= centroY) indice |= 2;
        if (p.z >= centroZ) indice |= 4;
        return indice;
    }

    void subdividir()
    {
        double mitad = h / 2.0;
        for (int i = 0; i < 8; i++)
        {
            double ox = esquinaInferior.x + ((i & 1) ? mitad : 0);
            double oy = esquinaInferior.y + ((i & 2) ? mitad : 0);
            double oz = esquinaInferior.z + ((i & 4) ? mitad : 0);
            hijos[i] = new Octree(Point(ox, oy, oz), mitad);
        }
        for (const auto& p : puntos) hijos[obtenerOctante(p)]->insert(p);
        puntos.clear();
    }

    double distanciaMinimaACaja(const Point& p) const
    {
        double dx = max(esquinaInferior.x - (double)p.x, 0.0);
        dx = max(dx, (double)p.x - (esquinaInferior.x + h));
        double dy = max(esquinaInferior.y - (double)p.y, 0.0);
        dy = max(dy, (double)p.y - (esquinaInferior.y + h));
        double dz = max(esquinaInferior.z - (double)p.z, 0.0);
        dz = max(dz, (double)p.z - (esquinaInferior.z + h));
        return sqrt(dx * dx + dy * dy + dz * dz);
    }

    void auxMasCercano(const Point& consulta, double radio, Point& mejor, double& mejorDistancia, bool& encontrado) const
    {
        if (distanciaMinimaACaja(consulta) > radio || distanciaMinimaACaja(consulta) > mejorDistancia) return;
        if (esHoja())
        {
            for (const auto& p : puntos)
            {
                double dx = p.x - consulta.x, dy = p.y - consulta.y, dz = p.z - consulta.z;
                double d = sqrt(dx * dx + dy * dy + dz * dz);
                if (d <= radio && d < mejorDistancia) { mejorDistancia = d; mejor = p; encontrado = true; }
            }
        }
        else
        {
            for (int i = 0; i < 8; i++)
                if (hijos[i]) hijos[i]->auxMasCercano(consulta, radio, mejor, mejorDistancia, encontrado);
        }
    }

public:
    Octree() : esquinaInferior(Point(0, 0, 0)), h(16) { for (int i = 0; i < 8; i++) hijos[i] = nullptr; }
    Octree(Point ei, double lado) : esquinaInferior(ei), h(lado) { for (int i = 0; i < 8; i++) hijos[i] = nullptr; }
    ~Octree() { for (int i = 0; i < 8; i++) delete hijos[i]; }

    bool exist(const Point& p)
    {
        if (!contiene(p)) return false;
        if (esHoja())
        {
            for (const auto& pt : puntos)
                if (pt.x == p.x && pt.y == p.y && pt.z == p.z) return true;
            return false;
        }
        return hijos[obtenerOctante(p)]->exist(p);
    }
    
    void insert(const Point& p)
    {
        if (!contiene(p)) return;
        if (esHoja())
        {
            if ((int)puntos.size() < CAP || h < 1e-9) puntos.push_back(p);
            else { subdividir(); hijos[obtenerOctante(p)]->insert(p); }
            return;
        }
        hijos[obtenerOctante(p)]->insert(p);
    }
    /*
    void insert(const Point& p)
    {
        if (!contiene(p)) return;
       
        if (esHoja())
        {
            if ((int)puntos.size() < CAP && h <= 1.0) puntos.push_back(p);
            else {subdividir();hijos[obtenerOctante(p)]->insert(p);}
            return;
        }
        hijos[obtenerOctante(p)]->insert(p);
    }
    */

    Point find_closest(const Point& consulta, int radio)
    {
        Point mejor;
        double mejorDistancia = 1e18;
        bool encontrado = false;
        auxMasCercano(consulta, radio, mejor, mejorDistancia, encontrado);
        if (!encontrado) return Point(-1, -1, -1);
        return mejor;
    }

    double hOfNodeContaining(const Point& p) const
    {
        if (!contiene(p)) return -1;
        if (esHoja()) return h;
        return hijos[obtenerOctante(p)]->hOfNodeContaining(p);
    }

    double getH() const { return h; }
    Point getBottomLeft() const { return esquinaInferior; }

    bool nodoDe(const Point& p, Point& ei, double& lado) const
    {
        if (!contiene(p)) return false;
        if (esHoja()) { ei = esquinaInferior; lado = h; return true; }
        return hijos[obtenerOctante(p)]->nodoDe(p, ei, lado);
    }

    void imprimirArbol(int profundidad = 0) const
    {
        for (int i = 0; i < profundidad; i++) cout << " ";
        cout << "Nodo [h=" << h << ", coordenada (bottomLeft)=(" << esquinaInferior.x << "," << esquinaInferior.y << "," << esquinaInferior.z << ")]";
        if (esHoja()) cout << " -> " << puntos.size() << " puntos\n";
        else
        {
            cout << "\n";
            for (int i = 0; i < 8; i++)
                if (hijos[i]) hijos[i]->imprimirArbol(profundidad + 1);
        }
    }
    
    void exportarHojasOBJ(ofstream& out, long& offset) const
    {
        if (esHoja())
        {
            if (puntos.empty()) return;


            double x = esquinaInferior.x, y = esquinaInferior.y, z = esquinaInferior.z;
            double vx[] = { x, x + h, x + h, x,   x,   x + h, x + h, x };
            double vy[] = { y, y,   y + h, y + h, y,   y,   y + h, y + h };
            double vz[] = { z, z,   z,   z,   z + h, z + h, z + h, z + h };
            for (int i = 0; i < 8; i++)
                out << "v " << vx[i] << " " << vy[i] << " " << vz[i] << "\n";
            long i = offset;
            out << "f " << i + 1 << " " << i + 2 << " " << i + 3 << " " << i + 4 << "\n";
            out << "f " << i + 5 << " " << i + 8 << " " << i + 7 << " " << i + 6 << "\n";
            out << "f " << i + 1 << " " << i + 5 << " " << i + 6 << " " << i + 2 << "\n";
            out << "f " << i + 2 << " " << i + 6 << " " << i + 7 << " " << i + 3 << "\n";
            out << "f " << i + 3 << " " << i + 7 << " " << i + 8 << " " << i + 4 << "\n";
            out << "f " << i + 5 << " " << i + 1 << " " << i + 4 << " " << i + 8 << "\n";
            offset += 8;
        }
        else
        {
            for (int j = 0; j < 8; j++)
                if (hijos[j]) hijos[j]->exportarHojasOBJ(out, offset);
        }
    }
    

    //ignorando hojas gradnes
    /*
    void exportarHojasOBJ(ofstream& out, long& offset, double max_h_permitido) const
    {
        if (esHoja())
        {
            if (puntos.empty()) return;

            if (h > max_h_permitido) return;

            double x = esquinaInferior.x, y = esquinaInferior.y, z = esquinaInferior.z;
            double vx[] = { x, x + h, x + h, x,   x,   x + h, x + h, x };
            double vy[] = { y, y,   y + h, y + h, y,   y,   y + h, y + h };
            double vz[] = { z, z,   z,   z,   z + h, z + h, z + h, z + h };
            for (int i = 0; i < 8; i++)
                out << "v " << vx[i] << " " << vy[i] << " " << vz[i] << "\n";
            long i = offset;
            out << "f " << i + 1 << " " << i + 2 << " " << i + 3 << " " << i + 4 << "\n";
            out << "f " << i + 5 << " " << i + 8 << " " << i + 7 << " " << i + 6 << "\n";
            out << "f " << i + 1 << " " << i + 5 << " " << i + 6 << " " << i + 2 << "\n";
            out << "f " << i + 2 << " " << i + 6 << " " << i + 7 << " " << i + 3 << "\n";
            out << "f " << i + 3 << " " << i + 7 << " " << i + 8 << " " << i + 4 << "\n";
            out << "f " << i + 5 << " " << i + 1 << " " << i + 4 << " " << i + 8 << "\n";
            offset += 8;
        }
        else
        {
            for (int j = 0; j < 8; j++)
                if (hijos[j]) hijos[j]->exportarHojasOBJ(out, offset, max_h_permitido);
        }
    }
    */
};


string fmt(double v)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%.9f", v);
    string s = buf;
    size_t punto = s.find('.');
    s = s.substr(0, punto + 4);
    s[punto] = ',';
    if (s == "-0,000") s = "0,000";
    return s;
}

string fmtP(const Point& p) { return "(" + fmt(p.x) + ";" + fmt(p.y) + ";" + fmt(p.z) + ")"; }

bool leerPuntos(const string& ruta, vector<Point>& pts)
{
    ifstream f(ruta);
    if (!f) return false;
    string linea;
    while (getline(f, linea))
    {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        if (linea.empty()) continue;
        replace(linea.begin(), linea.end(), ',', ' ');
        replace(linea.begin(), linea.end(), ';', ' ');
        stringstream ss(linea);
        double a, b, c;
        if (ss >> a >> b >> c) pts.push_back(Point(a, b, c));
    }
    return true;
}

void generarVisualizacion(const vector<Point>& pts, const Point& mn, double lado, int capacidad, const string& archivoSalida)
{
    CAP = capacidad;
    Octree arbol(mn, lado);
    for (const auto& p : pts) arbol.insert(p);

    ofstream out(archivoSalida);
    long offset = 0;
    arbol.exportarHojasOBJ(out, offset);
    //sin hojas grandesss
    //double max_h_permitido = lado / 8.0;
    //arbol.exportarHojasOBJ(out, offset, max_h_permitido);
    out.close();

    cout << "N=" << capacidad << " -> " << archivoSalida << " generado\n";
}

int main()
{
    vector<Point> pts;
    if (!leerPuntos("aguila.xyz", pts) || pts.empty())
    {
        cout << "eror\n";
        return 1;
    }

    Point mn = pts[0], mx = pts[0];
    for (const auto& p : pts)
    {
        mn.x = min(mn.x, p.x); mn.y = min(mn.y, p.y); mn.z = min(mn.z, p.z);
        mx.x = max(mx.x, p.x); mx.y = max(mx.y, p.y); mx.z = max(mx.z, p.z);
    }
    double lado = max(mx.x - mn.x, max(mx.y - mn.y, mx.z - mn.z));

    cout << "Puntos leidos: " << pts.size() << "\n";
    cout << "Raiz bottomLeft: " << fmtP(mn) << "\n";
    cout << "Raiz h: " << fmt(lado) << "\n\n";

    vector<int> valoresN = { 1, 4, 15, 100 };
    for (int n : valoresN)
        generarVisualizacion(pts, mn, lado, n, "leaves_N" + to_string(n) + ".obj");

    return 0;
}