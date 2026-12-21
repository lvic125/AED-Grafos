"""Genera la tabla resumen y las gráficas a partir de resultados/*.csv"""
import glob
import matplotlib.pyplot as plt
import pandas as pd

ficheros = [f for f in glob.glob("resultados/*.csv")
            if not f.endswith(("_ruta.csv", "resumen.csv"))]
datos = pd.concat([pd.read_csv(f).assign(ciudad=f.split("/")[-1][:-4]) for f in ficheros])

resumen = datos.groupby(["ciudad", "algoritmo"])[["visitados", "ms", "segundos", "metros"]].mean()
resumen.to_csv("resultados/resumen.csv")
print(resumen.round(2))

for columna, titulo in [("visitados", "Nodos visitados (media)"),
                        ("ms", "Tiempo de ejecución (ms)"),
                        ("segundos", "Duración de la ruta (s)")]:
    resumen[columna].unstack().plot.bar(title=titulo, rot=0)
    plt.tight_layout()
    plt.savefig(f"resultados/{columna}.png", dpi=150)
    plt.close()

for f in glob.glob("resultados/*_ruta.csv"):
    for alg, ruta in pd.read_csv(f).groupby("algoritmo"):
        plt.plot(ruta.lon, ruta.lat, label=alg)
    plt.legend()
    plt.axis("equal")
    plt.title("Ruta con menos tramos (BFS) y más rápida (Dijkstra)")
    plt.savefig(f.replace(".csv", ".png"), dpi=150)
    plt.close()
