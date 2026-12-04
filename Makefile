CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
SRCS = $(wildcard src*/*.cpp) $(wildcard src/*/*.cpp)
HDRS = $(wildcard src/*.h $(wildcard src/*/*.h))

mcc: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS)

.PHONY: clean cmake run

configure:
	cmake -B build -G Ninja .

cmake: configure 
	cmake -B build -G Ninja .

run: configure
	ninja -C $(BUILD_DIR) build

clean:
	rm -f mcc
