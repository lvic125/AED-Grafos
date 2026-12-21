// Comparación de BFS, Dijkstra y A* sobre redes de carreteras (OpenStreetMap)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <string>
#include <vector>
using namespace std;

const double INF = numeric_limits<double>::infinity();

struct Arco { int destino; double segundos, metros; };
struct Nodo { double lat, lon; };
struct Resultado {
    double segundos = INF, metros = 0, ms = 0;
    int visitados = 0;
    vector<int> camino;
};

// Distancia en metros entre dos puntos de la tierra (haversine)
double distancia(const Nodo& a, const Nodo& b) {
    const double R = 6371000, RAD = acos(-1.0) / 180;
    double dLat = (b.lat - a.lat) * RAD, dLon = (b.lon - a.lon) * RAD;
    double h = pow(sin(dLat / 2), 2) +
               cos(a.lat * RAD) * cos(b.lat * RAD) * pow(sin(dLon / 2), 2);
    return 2 * R * asin(sqrt(h));
}

class Grafo {
    vector<Nodo> nodos;
    vector<vector<Arco>> ady;   // listas de adyacencia
    double velMax = 0;          // m/s en linea recta

    // Reconstruye el camino y suma su tiempo y longitud
    void reconstruir(int o, int d, const vector<int>& previo,
                     const vector<Arco>& llegada, Resultado& r) const {
        if (o != d && previo[d] == -1) return;   // no hay camino
        r.segundos = 0;
        for (int v = d; v != o; v = previo[v]) {
            r.camino.push_back(v);
            r.segundos += llegada[v].segundos;
            r.metros += llegada[v].metros;
        }
        r.camino.push_back(o);
        reverse(r.camino.begin(), r.camino.end());
    }

public:
    bool cargar(const string& fichero) {
        ifstream f(fichero);
        int n, m;
        if (!(f >> n >> m)) return false;
        nodos.resize(n);
        ady.resize(n);
        for (auto& x : nodos) f >> x.lat >> x.lon;
        for (int i = 0; i < m; i++) {
            int u;
            Arco a;
            f >> u >> a.destino >> a.segundos >> a.metros;
            ady[u].push_back(a);
            if (a.segundos > 0)
                velMax = max(velMax, distancia(nodos[u], nodos[a.destino]) / a.segundos);
        }
        return bool(f);
    }

    int tam() const { return nodos.size(); }
    Nodo nodo(int i) const { return nodos[i]; }

    // Recorrido en anchura: minimiza el numero de tramos, ignora los pesos
    Resultado bfs(int o, int d) const {
        Resultado r;
        vector<int> previo(tam(), -1);
        vector<Arco> llegada(tam());
        vector<bool> visto(tam(), false);
        queue<int> cola;
        cola.push(o);
        visto[o] = true;
        while (!cola.empty()) {
            int u = cola.front();
            cola.pop();
            r.visitados++;
            if (u == d) break;
            for (const Arco& a : ady[u])
                if (!visto[a.destino]) {
                    visto[a.destino] = true;
                    previo[a.destino] = u;
                    llegada[a.destino] = a;
                    cola.push(a.destino);
                }
        }
        reconstruir(o, d, previo, llegada, r);
        return r;
    }

    // Camino de menor tiempo. Sin heurística es Dijkstra; con ella, A*
    Resultado caminoMinimo(int o, int d, bool heuristica) const {
        Resultado r;
        vector<double> coste(tam(), INF);
        vector<int> previo(tam(), -1);
        vector<Arco> llegada(tam());
        vector<bool> cerrado(tam(), false);
        // h(v): tiempo mínimo posible hasta d (nunca sobreestima)
        auto h = [&](int v) {
            return heuristica ? distancia(nodos[v], nodos[d]) / velMax : 0.0;
        };
        typedef pair<double, int> Par;   // (prioridad, nodo)
        priority_queue<Par, vector<Par>, greater<Par>> cola;
        coste[o] = 0;
        cola.push({h(o), o});
        while (!cola.empty()) {
            int u = cola.top().second;
            cola.pop();
            if (cerrado[u]) continue;    // entrada obsoleta
            cerrado[u] = true;
            r.visitados++;
            if (u == d) break;
            for (const Arco& a : ady[u]) {
                double nuevo = coste[u] + a.segundos;
                if (nuevo < coste[a.destino]) {
                    coste[a.destino] = nuevo;
                    previo[a.destino] = u;
                    llegada[a.destino] = a;
                    cola.push({nuevo + h(a.destino), a.destino});
                }
            }
        }
        reconstruir(o, d, previo, llegada, r);
        return r;
    }
};

Resultado medir(const function<Resultado()>& algoritmo) {
    auto t0 = chrono::steady_clock::now();
    Resultado r = algoritmo();
    r.ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    return r;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cerr << "Uso: " << argv[0] << " mapa.graph nombre [pares=200] [semilla=1]\n";
        return 1;
    }
    Grafo g;
    if (!g.cargar(argv[1]) || g.tam() == 0) {
        cerr << "No se puede leer " << argv[1] << "\n";
        return 1;
    }
    string nombre = argv[2];
    int pares = argc > 3 ? stoi(argv[3]) : 200;
    mt19937 azar(argc > 4 ? stoi(argv[4]) : 1);   // semilla fija: reproducible

    ofstream csv("resultados/" + nombre + ".csv");
    csv << "par,algoritmo,nodos_grafo,visitados,ms,segundos,metros\n";
    for (int i = 0; i < pares; i++) {
        int o = azar() % g.tam();
        int d = azar() % g.tam();
        Resultado res[3] = {
            medir([&] { return g.bfs(o, d); }),
            medir([&] { return g.caminoMinimo(o, d, false); }),
            medir([&] { return g.caminoMinimo(o, d, true); })};
        const char* alg[3] = {"BFS", "Dijkstra", "A*"};
        for (int k = 0; k < 3; k++)
            csv << i << ',' << alg[k] << ',' << g.tam() << ',' << res[k].visitados << ','
                << res[k].ms << ',' << res[k].segundos << ',' << res[k].metros << '\n';
        // Comprobación: A* debe dar el mismo tiempo que Dijkstra
        if (res[1].segundos != INF && fabs(res[1].segundos - res[2].segundos) > 1e-6)
            cerr << "AVISO: A* y Dijkstra difieren en el par " << i << "\n";
        // Guarda las rutas del primer par para dibujarlas
        if (i == 0) {
            ofstream ruta("resultados/" + nombre + "_ruta.csv");
            ruta << "algoritmo,lat,lon\n";
            for (int k = 0; k < 2; k++)
                for (int v : res[k].camino)
                    ruta << (k ? "Dijkstra" : "BFS") << ',' << g.nodo(v).lat << ','
                         << g.nodo(v).lon << '\n';
        }
    }
    cout << nombre << ": " << g.tam() << " nodos, " << pares << " pares probados\n";
}
