# Nombre del ejecutable
TARGET = game_damas

# Compilador
CXX = clang++

# Flags de compilación
CXXFLAGS = -I/opt/homebrew/include -DGL_SILENCE_DEPRECATION

# Librerías
LDFLAGS = -L/opt/homebrew/lib -lglfw -framework OpenGL

# Archivos fuente
SRC = graficos.cpp glad.c

# Regla principal
all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(SRC) $(CXXFLAGS) $(LDFLAGS) -o $(TARGET)

# Limpiar archivos generados
clean:
	rm -f $(TARGET)