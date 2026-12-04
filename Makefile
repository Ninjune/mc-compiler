CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
SRCS = $(wildcard src*/*.cpp) $(wildcard src/*/*.cpp)
HDRS = $(wildcard src/*.h $(wildcard src/*/*.h))
BUILD_DIR = build

mcc: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -o $@ $(SRCS)

.PHONY: configure cmake format tidy tidy-check format-check lint run clean

configure:
	cmake -B $(BUILD_DIR) -G Ninja .

format:
	clang-format -i $(SRCS) $(HDRS)

tidy:
	run-clang-tidy-21 -clang-tidy-binary clang-tidy-21 -clang-apply-replacements-binary clang-apply-replacements-21 \
		-p $(BUILD_DIR) -quiet -fix $(SRCS)

tidy-check:
	run-clang-tidy -p $(BUILD_DIR) -quiet $(SRCS)

format-check:
	clang-format --dry-run --Werror $(SRCS) $(HDRS)

lint: format-check tidy-check

run: configure
	ninja -C $(BUILD_DIR) build

clean:
	rm -f mcc build
