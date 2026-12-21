# BFS, Dijkstra y A* en redes de carreteras

Requisitos: g++, make y Python 3 (Linux, macOS o WSL).

    python3 -m venv .venv && source .venv/bin/activate
    pip install -r requirements.txt
    make descargar      # crea data/*.graph (necesita Internet)
    make experimentos   # crea resultados/

Guardar y entregar `data/`: OpenStreetMap cambia y así se pueden repetir los resultados
(salvo los tiempos en ms, que dependen del ordenador).
