CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -Wpedantic
.PHONY: test bench demo
build/swarm: src/swarm.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
test: build/swarm
	./build/swarm test
bench: build/swarm
	./build/swarm bench
demo: build/swarm
	./build/swarm > build/frames.txt
	python3 tools/render.py build/frames.txt build/swarm.gif
