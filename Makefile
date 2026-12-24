CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2 -g
ifneq (,$(findstring mingw,$(shell $(CXX) -dumpmachine)))
LDFLAGS += -static
endif
BUILD := build
TARGET := textbook_system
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
	src/op_stack.cpp \
	src/catalog.cpp \
	src/benchmark.cpp \
	src/report.cpp \
	src/book_csv.cpp \
	src/session.cpp

CORE_OBJ := $(patsubst src/%.cpp,$(BUILD)/%.o,$(CORE_SRC))

.PHONY: all run test bench plot asan clean convert

all: $(TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TARGET): $(CORE_OBJ) $(BUILD)/main.o
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

$(TEST_BIN): $(CORE_OBJ) tests/test_all.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -Isrc $(CORE_OBJ) tests/test_all.cpp $(LDFLAGS) -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_BIN)
	./$(TEST_BIN)

bench: $(TARGET)
	./$(TARGET) --bench

plot: $(TARGET)
	./$(TARGET) --plot

convert:
	python3 tools/convert_bibliography.py

asan:
	mkdir -p build-asan
	$(CXX) -std=c++17 -Wall -Wextra -g -O1 \
		-fsanitize=address,undefined -fno-omit-frame-pointer -Isrc \
		$(CORE_SRC) tests/test_all.cpp -o build-asan/test_all
	$(CXX) -std=c++17 -Wall -Wextra -g -O1 \
		-fsanitize=address,undefined -fno-omit-frame-pointer -Isrc \
		$(CORE_SRC) src/main.cpp -o build-asan/textbook_system
	./build-asan/test_all

clean:
	rm -rf $(BUILD) build-asan $(TARGET)

-include $(CORE_OBJ:.o=.d) $(BUILD)/main.d
