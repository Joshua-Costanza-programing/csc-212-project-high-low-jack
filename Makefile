CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Werror
TARGET   := main
SRCS     := main.cpp PersistentState.cpp gameState.cpp GameEngine.cpp

.PHONY: all bench run clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

bench: $(TARGET)
	./$(TARGET) --bench

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)