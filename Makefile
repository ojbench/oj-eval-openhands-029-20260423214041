
CXX = g++-13
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic -g
LDFLAGS = 
SOURCES = code.cpp
TARGET = code

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
