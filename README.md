# YouTube Player con VLC

Aplicación de escritorio profesional para buscar, reproducir y descargar contenido de YouTube, construida con C++ y FLTK (Fast Light Toolkit). La aplicación utiliza `yt-dlp` para las operaciones backend y VLC para reproducción de video.

![Uso de YouTube Payer con VLC.](images/demo.gif)

## Autor
- Matías Ezequiel Hernández Rodríguez
- Email: matiasehernandez@gmail.com

## Características

- **Búsqueda de videos**: Busca videos directamente desde la interfaz de la aplicación.
- **Reproducción en streaming**: Reproduce videos directamente usando VLC con soporte de aceleración por hardware.
- **Descarga de videos**: Descarga videos en formato MP4 con selección de calidad.
- **Extracción de audio**: Extrae y descarga audio como archivos MP3.
- **Vista previa de miniaturas**: Muestra miniaturas de videos en los resultados de búsqueda.
- **Paginación**: Navega por los resultados con botones "Continuar" y "Retroceder".
- **Operaciones en segundo plano**: Las descargas continúan ejecutándose en segundo plano.
- **Gestión de procesos**: Limpieza automática de procesos hijos y archivos temporales.

## Arquitectura

La aplicación sigue un diseño modular con los siguientes componentes:

- **Frontend**: Interfaz gráfica basada en FLTK.
- **Motor backend**: `yt-dlp` para extracción de metadatos y resolución de URLs de streaming.
- **Reproductor multimedia**: VLC para reproducción de video/audio.
- **Procesamiento de imágenes**: Librería de imágenes de FLTK para renderizado de miniaturas.

## Requisitos previos

### Dependencias del sistema

| Dependencia | Propósito | Versión mínima |
|-------------|-----------|----------------|
| FLTK | Framework GUI | 1.3.0 |
| yt-dlp | Backend de YouTube | 2023.01.01 |
| VLC | Reproducción multimedia | 3.0.0 |
| libcurl | Descarga de miniaturas | 7.68.0 |
| GCC/G++ | Compilador | 9.0.0 |

### Sistemas operativos soportados

- **Linux** (Ubuntu 20.04+, Debian 11+, Fedora 35+, Arch Linux).
- **BSD** (experimental, requiere configuración manual).

## Instalación

### Compilación desde el código fuente

```bash
# Compilar la aplicación
make

# Ejecutar la aplicación
./youtube-player
```

### Instalación de dependencias

#### Debian/Ubuntu

```bash
sudo apt update
sudo apt install -y libfltk1.3-dev libfltk1.3-compat-headers \
    libcurl4-openssl-dev yt-dlp vlc g++ make curl
```

#### Fedora/RHEL

```bash
sudo dnf install fltk-devel curl-devel yt-dlp vlc gcc-c++ make
```

#### Arch Linux

```bash
sudo pacman -S fltk curl yt-dlp vlc gcc make
```

### Configuración en un solo comando

```bash
make install-deps && make
```

## Guía de uso

### Operaciones básicas

1. **Buscar videos**
   - Ingresa los términos de búsqueda en el campo de texto.
   - Presiona "Buscar" o la tecla Enter.
   - Los resultados se muestran con miniaturas, títulos y duraciones.

2. **Reproducir un video**
   - Haz clic en cualquier miniatura de resultado.
   - O pega una URL de YouTube directamente y haz clic en "Reproducir".
   - VLC se iniciará automáticamente.

3. **Descargar contenido**
   - **MP4**: Haz clic en "Bajar MP4" para descargar el video.
   - **MP3**: Haz clic en "Bajar MP3" para extraer el audio.
   - Las descargas se guardan en `~/Descargas/`.

4. **Controles de navegación**
   - **Continuar**: Carga la siguiente página de resultados.
   - **Retroceder**: Regresa a la página anterior de resultados.
   - **Parar**: Detiene la reproducción actual.

### Características avanzadas

#### Argumentos de línea de comandos

```bash
./youtube-player
```

La aplicación configura automáticamente la variable de entorno DISPLAY si no está presente.

#### Archivos temporales

La aplicación crea archivos temporales en `/tmp/`:

- `youtube_search.sh` - Scripts de búsqueda.
- `youtube_download.sh` - Scripts de descarga.
- `thumbnail_*.jpg` - Caché de miniaturas.
- `youtube_player.log` - Registros de reproducción.

Todos los archivos temporales se limpian automáticamente al salir o durante `make clean`.

## Configuración

### Directorio de descargas personalizado

Para cambiar la ubicación de descarga, modifica el método `download_video()`:

```cpp
// Cambia esta línea en youtube-player.cpp:
script_content += "cd \"$HOME/Videos\"\n";  // Cambia a tu directorio preferido
```

### Configuración de calidad de video

Ajusta la calidad de streaming modificando el selector de formato:

```cpp
// Actual: máximo 720p
"STREAM_URL=$(yt-dlp -g -f 'best[height<=720]' \"$URL\" 2>/dev/null | head -1)\n"

// Para 1080p:
"STREAM_URL=$(yt-dlp -g -f 'best[height<=1080]' \"$URL\" 2>/dev/null | head -1)\n"

// Para la mejor calidad disponible:
"STREAM_URL=$(yt-dlp -g -f 'best' \"$URL\" 2>/dev/null | head -1)\n"
```

## Solución de problemas

### Problemas comunes

| Problema | Solución |
|----------|----------|
| `yt-dlp no encontrado` | Ejecuta `sudo wget https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp -O /usr/local/bin/yt-dlp && sudo chmod a+rx /usr/local/bin/yt-dlp` |
| `VLC no encontrado` | Instala VLC: `sudo apt install vlc` (Ubuntu) o `sudo pacman -S vlc` (Arch) |
| No se muestran miniaturas | Instala curl: `sudo apt install curl` |
| La reproducción falla | Actualiza yt-dlp: `yt-dlp -U` |
| Errores de compilación | Asegúrate de tener todas las librerías de desarrollo instaladas |

### Modo de depuración

Para habilitar registros verbosos:

```bash
# Verificar versión de VLC
vlc --version

# Probar yt-dlp directamente
yt-dlp "https://www.youtube.com/watch?v=dQw4w9WgXcQ" -g

# Ver registros de la aplicación
tail -f /tmp/youtube_player.log
```

## Consideraciones de rendimiento

- **Uso de memoria**: Aproximadamente 50-100 MB de RAM durante operación normal.
- **Uso de CPU**: Mínimo en reposo; picos durante operaciones de búsqueda.
- **Red**: La descarga de miniaturas consume ~50 KB por resultado.
- **Disco**: Sin uso permanente de disco; archivos temporales limpiados automáticamente.

## Seguridad

La aplicación implementa varias medidas de seguridad:

- Validación de entrada para URLs.
- Aislamiento de procesos para procesos hijos.
- Limpieza automática de archivos temporales.
- Sin almacenamiento persistente de datos del usuario.
- Escape de comandos de shell (se recomienda implementar el parche proporcionado).

### Mejores prácticas de seguridad para usuarios

1. Mantén siempre actualizado `yt-dlp`: `yt-dlp -U`.
2. Descarga solo de fuentes confiables.
3. Revisa los archivos descargados antes de ejecutarlos.
4. Ejecuta la aplicación como usuario estándar (no root).

## Desarrollo

### Estructura del proyecto

```
youtube-player-vlc/
├── youtube-player.cpp    # Código fuente principal
├── Makefile             # Configuración de compilación
├── README.md            # Esta documentación
└── LICENSE              # Licencia MIT
```

### Compilación para producción

```bash
# Compilación optimizada
make CXXFLAGS="-std=c++11 -Wall -O3 -DNDEBUG"

# Crear paquete de distribución
make package
```

### Estilo de código

El proyecto sigue:
- Estándar C++11.
- Indentación de 4 espacios.
- CamelCase para métodos de clase.
- snake_case para variables locales.
- Manejo exhaustivo de errores.

### Extendiendo la aplicación

#### Agregar soporte para otras plataformas

Para agregar soporte a una nueva plataforma de video, modifica el método `is_url()`:

```cpp
bool is_url(const std::string& input) {
    return input.find("http://") == 0 || 
           input.find("https://") == 0 ||
           input.find("youtube.com") != std::string::npos ||
           input.find("youtu.be") != std::string::npos ||
           input.find("vimeo.com") != std::string::npos;  // Agregar nueva plataforma
}
```

#### Formatos de salida personalizados

Extiende el método `download_video()`:

```cpp
if (format == "webm") {
    script_content += "yt-dlp -f 'bestvideo[ext=webm]+bestaudio[ext=webm]/best[ext=webm]' -o '%(title)s.%(ext)s' \"$URL\" 2>&1\n";
}
```

## Licencia

Este proyecto está licenciado bajo la Licencia MIT - consulta el archivo [LICENSE](LICENSE) para más detalles.

## Agradecimientos

- [yt-dlp](https://github.com/yt-dlp/yt-dlp) - Backend de descarga de YouTube
- [VLC](https://www.videolan.org/vlc/) - Motor de reproducción multimedia
- [FLTK](https://www.fltk.org/) - Toolkit GUI ligero
- [libcurl](https://curl.se/libcurl/) - Cliente HTTP para miniaturas

## Aviso legal

Este software es solo para fines educativos. Los usuarios son responsables de cumplir con los Términos de Servicio de YouTube y las leyes de derechos de autor aplicables. Los desarrolladores no asumen responsabilidad por el uso indebido de esta aplicación.

