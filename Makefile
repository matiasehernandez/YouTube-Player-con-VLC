# Makefile para YouTube Player con VLC

CXX = g++
CXXFLAGS = -std=c++11 -Wall -O2
LIBS = -lfltk -lfltk_images -lX11 -lcurl
TARGET = youtube-player
SOURCE = youtube-player.cpp

# Regla principal
$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE) $(LIBS)

# Instalar dependencias en Debian/Ubuntu
install-deps:
	sudo apt update
	sudo apt install -y libfltk1.3-dev libfltk1.3-compat-headers \
		libcurl4-openssl-dev yt-dlp vlc g++ make curl

# Instalar dependencias en Arch Linux
install-deps-arch:
	sudo pacman -S fltk curl yt-dlp vlc gcc make

# Instalar dependencias en Fedora/RHEL
install-deps-fedora:
	sudo dnf install fltk-devel curl-devel yt-dlp vlc gcc-c++ make

# Limpiar archivos compilados
clean:
	rm -f $(TARGET)
	rm -f /tmp/thumb_*.jpg
	rm -f /tmp/youtube_*.sh
	rm -f /tmp/youtube_*.log
	rm -f /tmp/thumbnail_*.jpg

# Ejecutar la aplicación
run: $(TARGET)
	./$(TARGET)

# Crear un paquete simple
package: $(TARGET)
	mkdir -p youtube-player-dist
	cp $(TARGET) youtube-player-dist/
	cp README.txt youtube-player-dist/ 2>/dev/null || echo "README.txt no encontrado"
	echo "YouTube Player con VLC" > youtube-player-dist/README.txt
	echo "Dependencias: fltk, curl, yt-dlp, vlc" >> youtube-player-dist/README.txt
	tar -czf youtube-player-vlc.tar.gz youtube-player-dist/
	rm -rf youtube-player-dist/
	@echo "Paquete creado: youtube-player-vlc.tar.gz"

# Ayuda
help:
	@echo "Comandos disponibles:"
	@echo "  make                   - Compilar la aplicación"
	@echo "  make install-deps      - Instalar dependencias en Debian/Ubuntu"
	@echo "  make install-deps-arch - Instalar dependencias en Arch Linux"
	@echo "  make install-deps-fedora - Instalar dependencias en Fedora/RHEL"
	@echo "  make clean             - Limpiar archivos compilados y temporales"
	@echo "  make run               - Compilar y ejecutar"
	@echo "  make package           - Crear paquete tar.gz"
	@echo ""
	@echo "Nota: Este reproductor usa VLC en lugar de mplayer"

.PHONY: install-deps install-deps-arch install-deps-fedora clean run package help
