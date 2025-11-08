# ----------- Custom Shell Makefile -----------

CXX = g++
CXXFLAGS = -Wall -g -Iinclude
OBJ = main.o builtins.o execute.o
TARGET = myshell

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

run: $(TARGET)
	./$(TARGET)
