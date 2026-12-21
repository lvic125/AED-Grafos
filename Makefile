CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

rutas: src/main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

descargar:
	mkdir -p data
	python3 scripts/descargar.py

experimentos: rutas
	mkdir -p resultados
	for c in murcia cartagena lorca; do ./rutas data/$$c.graph $$c; done
	python3 scripts/graficas.py
