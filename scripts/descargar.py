"""Descarga redes de carreteras de OpenStreetMap y las guarda para el programa C++."""
import osmnx as ox

CIUDADES = {n: f"{n.capitalize()}, Región de Murcia, España"
            for n in ("murcia", "cartagena", "lorca")}

for nombre, lugar in CIUDADES.items():
    G = ox.graph_from_place(lugar, network_type="drive")
    # Solo la mayor componente fuertemente conexa: siempre hay camino
    G = ox.truncate.largest_component(G, strongly=True)
    G = ox.routing.add_edge_travel_times(ox.routing.add_edge_speeds(G))
    indice = {v: i for i, v in enumerate(G.nodes)}
    with open(f"data/{nombre}.graph", "w") as f:
        f.write(f"{G.number_of_nodes()} {G.number_of_edges()}\n")
        for _, d in G.nodes(data=True):
            f.write(f"{d['y']} {d['x']}\n")
        for u, v, d in G.edges(data=True):
            f.write(f"{indice[u]} {indice[v]} {d['travel_time']} {d['length']}\n")
    print(nombre, G.number_of_nodes(), "nodos", G.number_of_edges(), "arcos")
