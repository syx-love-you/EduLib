CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2 -g
BUILD := build
PYTHON ?= python3
TEST_BIN := $(BUILD)/test_all

CORE_SRC := \
	src/my_string.cpp \
	src/textbook.cpp \
	src/hash_table.cpp \
	src/trie.cpp \
	src/avl_tree.cpp \
	src/heap_topn.cpp \
	src/circular_queue.cpp \
	src/linked_list.cpp \
	src/op_stack.cpp

CORE_OBJ := $(patsubst src/%.cpp,$(BUILD)/%.o,$(CORE_SRC))

.PHONY: all test plot asan clean convert

all: $(TEST_BIN)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_BIN): $(CORE_OBJ) tests/test_all.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc $(CORE_OBJ) tests/test_all.cpp -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

plot:
	$(PYTHON) tools/plot_svg.py

convert:
	$(PYTHON) tools/convert_bibliography.py

asan:
	mkdir -p build-asan
	$(CXX) -std=c++17 -Wall -Wextra -g -O1 \
		-fsanitize=address,undefined -fno-omit-frame-pointer -Isrc \
		$(CORE_SRC) tests/test_all.cpp -o build-asan/test_all
	./build-asan/test_all

clean:
	rm -rf $(BUILD) build-asan
