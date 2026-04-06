#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Box.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Shared_Image.H>
#include <FL/Fl_JPEG_Image.H>
#include <FL/Fl_PNG_Image.H>
#include <cstdlib>
#include <string>
#include <iostream>
#include <ctime>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <fstream>
#include <vector>
#include <regex>
#include <sstream>
#include <cstring>

struct VideoResult {
    std::string title;
    std::string url;
    std::string channel;
    std::string duration;
    std::string video_id;
};

class YouTubePlayer {
private:
    Fl_Window* window;
    Fl_Input* url_input;
    Fl_Button* search_button;
    Fl_Button* play_button;
    Fl_Button* stop_button;
    Fl_Button* download_mp4_button;
    Fl_Button* download_mp3_button;
    Fl_Button* continue_button;
    Fl_Button* back_button;
    Fl_Text_Display* status_display;
    Fl_Text_Buffer* status_buffer;
    Fl_Box* title_box;
    
    // Elementos para resultados de búsqueda
    std::vector<Fl_Box*> thumbnail_boxes;
    std::vector<Fl_Button*> overlay_buttons;
    std::vector<Fl_Box*> title_labels;
    std::vector<VideoResult> current_results;
    std::string last_search_query;
    
    bool is_playing;
    pid_t vlc_pid;
    bool search_mode;
    int search_offset;
    std::vector<int> search_history;
    
public:
    YouTubePlayer() : is_playing(false), vlc_pid(-1), search_mode(false), search_offset(0) {
        window = new Fl_Window(800, 450, "YouTube Player con Búsqueda (VLC)");
        window->color(FL_BACKGROUND_COLOR);
        
        title_box = new Fl_Box(10, 10, 780, 25, "YouTube Player - Ingresa URL o términos de búsqueda");
        title_box->labelfont(FL_BOLD);
        title_box->labelsize(12);
        title_box->align(FL_ALIGN_CENTER);
        
        url_input = new Fl_Input(10, 40, 480, 25, "URL/Búsqueda:");
        url_input->align(FL_ALIGN_TOP_LEFT);
        url_input->value("Música relajante");
        url_input->callback(enter_callback, this);
        url_input->when(FL_WHEN_ENTER_KEY);
        
        search_button = new Fl_Button(500, 40, 80, 25, "Buscar");
        search_button->callback(search_callback, this);
        
        play_button = new Fl_Button(590, 40, 90, 25, "Reproducir");
        play_button->callback(play_callback, this);
        
        stop_button = new Fl_Button(690, 40, 90, 25, "Parar");
        stop_button->callback(stop_callback, this);
        stop_button->deactivate();
        
        download_mp4_button = new Fl_Button(590, 70, 90, 25, "Bajar MP4");
        download_mp4_button->callback(download_mp4_callback, this);
        
        download_mp3_button = new Fl_Button(690, 70, 90, 25, "Bajar MP3");
        download_mp3_button->callback(download_mp3_callback, this);
        
        continue_button = new Fl_Button(120 + 200, 70, 100, 25, "Continuar >");
        continue_button->callback(continue_callback, this);
        continue_button->hide();
        
        back_button = new Fl_Button(10 + 200, 70, 100, 25, "< Retroceder");
        back_button->callback(back_callback, this);
        back_button->hide();
        back_button->deactivate();
        
        init_search_elements();
        
        status_buffer = new Fl_Text_Buffer();
        status_display = new Fl_Text_Display(10, 350, 780, 90);
        status_display->buffer(status_buffer);
        status_display->textfont(FL_COURIER);
        status_display->textsize(10);
        
        add_status("Aplicación iniciada. Ingresa una URL de YouTube o términos de búsqueda.");
        add_status("Para buscar, escribe términos y presiona 'Buscar' o Enter.");
        add_status("Usando VLC como reproductor multimedia.");
        
        window->end();
        window->callback(window_callback, this);
        
        fl_register_images();
    }
    
    void init_search_elements() {
        for (int i = 0; i < 3; i++) {
            int y = 100 + (i * 80);
            
            // Crear box para la miniatura
            Fl_Box* thumb_box = new Fl_Box(10, y, 120, 70);
            thumb_box->box(FL_FLAT_BOX);
            thumb_box->color(FL_LIGHT2);
            thumb_box->hide();
            thumbnail_boxes.push_back(thumb_box);
            
            // Crear botón transparente sobre la imagen
            Fl_Button* overlay_btn = new Fl_Button(10, y, 120, 70);
            overlay_btn->box(FL_NO_BOX);
            overlay_btn->callback(thumbnail_callback, this);
            overlay_btn->hide();
            overlay_buttons.push_back(overlay_btn);
            
            Fl_Box* title_lbl = new Fl_Box(140, y, 640, 70, "");
            title_lbl->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
            title_lbl->labelfont(FL_HELVETICA);
            title_lbl->labelsize(11);
            title_lbl->hide();
            title_labels.push_back(title_lbl);
        }
    }
    
    ~YouTubePlayer() {
        stop_playback();
        // Limpiar imágenes
        for (auto box : thumbnail_boxes) {
            if (box->image()) {
                delete box->image();
            }
        }
        delete status_buffer;
        delete window;
    }
    
    void show() {
        window->show();
    }
    
    static void window_callback(Fl_Widget*, void* data) {
        YouTubePlayer* player = (YouTubePlayer*)data;
        player->stop_playback();
        exit(0);
    }
    
    static void enter_callback(Fl_Widget*, void* data) {
        YouTubePlayer* player = (YouTubePlayer*)data;
        std::string input = player->url_input->value();
        if (player->is_url(input)) {
            player->play_video();
        } else {
            player->search_videos();
        }
    }
    
    static void search_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->search_videos();
    }
    
    static void play_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->play_video();
    }
    
    static void stop_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->stop_playback();
    }
    
    static void download_mp4_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->download_video("mp4");
    }
    
    static void download_mp3_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->download_video("mp3");
    }
    
    static void continue_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->continue_search();
    }
    
    static void back_callback(Fl_Widget*, void* data) {
        ((YouTubePlayer*)data)->go_back();
    }
    
    static void thumbnail_callback(Fl_Widget* widget, void* data) {
        YouTubePlayer* player = (YouTubePlayer*)data;
        
        for (std::size_t i = 0; i < player->overlay_buttons.size(); i++) {
            if (widget == player->overlay_buttons[i]) {
                if (i < player->current_results.size()) {
                    player->url_input->value(player->current_results[i].url.c_str());
                    player->add_status("Seleccionado: " + player->current_results[i].title);
                    player->play_video();
                }
                break;
            }
        }
    }
    
    bool is_url(const std::string& input) {
        return input.find("http://") == 0 || input.find("https://") == 0 ||
               input.find("youtube.com") != std::string::npos ||
               input.find("youtu.be") != std::string::npos;
    }
    
    std::string extract_video_id(const std::string& url) {
        // Extraer ID de video de URLs de YouTube
        std::regex youtube_regex("(?:youtube\\.com\\/(?:[^\\/]+\\/.+\\/|(?:v|e(?:mbed)?)\\/|.*[?&]v=)|youtu\\.be\\/)([^\"&?\\/\\s]{11})");
        std::smatch match;
        
        if (std::regex_search(url, match, youtube_regex) && match.size() > 1) {
            return match[1].str();
        }
        return "";
    }
    
    std::string extract_json_field(const std::string& json, const std::string& field) {
        std::string pattern = "\"" + field + "\":\\s*\"([^\"]+)\"";
        std::regex field_regex(pattern);
        std::smatch match;
        
        if (std::regex_search(json, match, field_regex) && match.size() > 1) {
            return match[1].str();
        }
        return "";
    }
    
    void search_videos() {
        std::string query = url_input->value();
        if (query.empty()) {
            add_status("ERROR: Búsqueda vacía");
            return;
        }
        
        if (query != last_search_query) {
            search_offset = 0;
            last_search_query = query;
            search_history.clear();
            back_button->deactivate();
        }
        
        if (!search_history.empty() && search_history.back() != search_offset) {
            search_history.push_back(search_offset);
        } else if (search_history.empty()) {
            search_history.push_back(search_offset);
        }
        
        add_status("Buscando: " + query + " (desde resultado " + std::to_string(search_offset + 1) + ")");
        
        // Usar el formato original que funcionaba
        std::string script_content = "#!/bin/bash\n";
        script_content += "QUERY=\"" + query + "\"\n";
        script_content += "OFFSET=" + std::to_string(search_offset) + "\n";
        script_content += "yt-dlp --flat-playlist --print \"%(title)s|%(webpage_url)s|%(uploader)s|%(duration_string)s\" \"ytsearch" + std::to_string(search_offset + 3) + ":$QUERY\" 2>/dev/null | tail -3\n";
        
        std::string script_path = "/tmp/youtube_search.sh";
        std::ofstream script_file(script_path);
        script_file << script_content;
        script_file.close();
        chmod(script_path.c_str(), 0755);
        
        FILE* pipe = popen(("bash " + script_path).c_str(), "r");
        if (!pipe) {
            add_status("ERROR: No se pudo ejecutar búsqueda");
            return;
        }
        
        current_results.clear();
        char buffer[1024];
        
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            std::string line = buffer;
            line.erase(line.find_last_not_of(" \n\r\t") + 1);
            
            // Parsear línea del formato: título|url|canal|duración
            std::istringstream ss(line);
            std::string item;
            VideoResult result;
            
            int field = 0;
            while (std::getline(ss, item, '|')) {
                switch (field) {
                    case 0: result.title = item; break;
                    case 1: result.url = item; break;
                    case 2: result.channel = item; break;
                    case 3: result.duration = item; break;
                }
                field++;
            }
            
            // Extraer ID de video de la URL
            result.video_id = extract_video_id(result.url);
            
            if (!result.title.empty() && !result.url.empty()) {
                current_results.push_back(result);
                add_status("Encontrado: " + result.title);
            }
        }
        pclose(pipe);
        
        if (current_results.empty()) {
            add_status("No se encontraron resultados. Probando método alternativo...");
            search_videos_alternative();
            return;
        }
        
        // Descargar y cargar miniaturas
        load_thumbnails();
        
        display_search_results();
    }
    
    void search_videos_alternative() {
        // Método alternativo usando yt-dlp con formato diferente
        std::string query = url_input->value();
        
        std::string script_content = "#!/bin/bash\n";
        script_content += "QUERY=\"" + query + "\"\n";
        script_content += "yt-dlp --flat-playlist -s --get-title --get-id --get-duration --get-uploader \"ytsearch3:$QUERY\" 2>/dev/null\n";
        
        std::string script_path = "/tmp/youtube_search_alt.sh";
        std::ofstream script_file(script_path);
        script_file << script_content;
        script_file.close();
        chmod(script_path.c_str(), 0755);
        
        FILE* pipe = popen(("bash " + script_path).c_str(), "r");
        if (!pipe) {
            add_status("ERROR: No se pudo ejecutar búsqueda alternativa");
            return;
        }
        
        current_results.clear();
        std::vector<std::string> lines;
        char buffer[1024];
        
        while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            std::string line = buffer;
            line.erase(line.find_last_not_of(" \n\r\t") + 1);
            if (!line.empty()) {
                lines.push_back(line);
            }
        }
        pclose(pipe);
        
        // Parsear resultados (formato: título, ID, duración, uploader)
        for (size_t i = 0; i + 3 < lines.size(); i += 4) {
            VideoResult result;
            result.title = lines[i];
            result.video_id = lines[i + 1];
            result.duration = lines[i + 2];
            result.channel = lines[i + 3];
            result.url = "https://www.youtube.com/watch?v=" + result.video_id;
            
            if (!result.title.empty() && !result.video_id.empty()) {
                current_results.push_back(result);
                add_status("Encontrado (alt): " + result.title);
            }
        }
        
        if (current_results.empty()) {
            add_status("ERROR: No se pudieron encontrar videos. Verifica que yt-dlp esté actualizado.");
            add_status("Ejecuta: yt-dlp -U para actualizar");
            return;
        }
        
        // Descargar y cargar miniaturas
        load_thumbnails();
        
        display_search_results();
    }
    
    void load_thumbnails() {
        // Limpiar miniaturas anteriores
        for (auto box : thumbnail_boxes) {
            if (box->image()) {
                delete box->image();
                box->image(nullptr);
            }
            box->label("Cargando...");
        }
        
        // Cargar miniaturas usando el formato estándar de YouTube
        for (int i = 0; i < std::min(3, (int)current_results.size()); i++) {
            const VideoResult& result = current_results[i];
            
            if (!result.video_id.empty()) {
                // URL estándar de miniaturas de YouTube
                std::string thumbnail_url = "https://i.ytimg.com/vi/" + result.video_id + "/mqdefault.jpg";
                std::string thumbnail_path = "/tmp/thumbnail_" + result.video_id + "_" + std::to_string(time(nullptr)) + ".jpg";
                
                // Descargar miniatura
                std::string download_cmd = "curl -s -L --max-time 10 -o \"" + thumbnail_path + "\" \"" + thumbnail_url + "\" 2>/dev/null";
                int result_code = system(download_cmd.c_str());
                
                if (result_code == 0 && access(thumbnail_path.c_str(), F_OK) != -1) {
                    // Verificar si el archivo tiene contenido
                    std::ifstream file(thumbnail_path, std::ios::binary | std::ios::ate);
                    if (file.tellg() > 1024) { // Archivo tiene más de 1KB
                        // Cargar imagen
                        Fl_JPEG_Image* image = new Fl_JPEG_Image(thumbnail_path.c_str());
                        if (image && image->w() > 0) {
                            thumbnail_boxes[i]->image(image->copy(120, 70));
                            thumbnail_boxes[i]->label("");
                            add_status("Miniatura cargada: " + result.title);
                        } else {
                            thumbnail_boxes[i]->label("Error imagen");
                        }
                    } else {
                        thumbnail_boxes[i]->label("Sin miniatura");
                    }
                    // Limpiar archivo temporal
                    unlink(thumbnail_path.c_str());
                } else {
                    thumbnail_boxes[i]->label("Sin miniatura");
                }
            } else {
                thumbnail_boxes[i]->label("Sin ID");
            }
        }
    }
    
    void display_search_results() {
        hide_search_results();
        
        if (current_results.empty()) {
            add_status("No se encontraron resultados");
            return;
        }
        
        add_status("Encontrados " + std::to_string(current_results.size()) + " resultados");
        search_mode = true;
        
        continue_button->show();
        back_button->show();
        
        if (search_history.size() > 1) {
            back_button->activate();
        } else {
            back_button->deactivate();
        }
        
        for (int i = 0; i < std::min(3, (int)current_results.size()); i++) {
            const VideoResult& result = current_results[i];
            
            thumbnail_boxes[i]->show();
            overlay_buttons[i]->show();
            
            // Mostrar título y canal en la misma línea
            std::string title_text = result.title;
            if (!result.channel.empty()) {
                title_text += " | " + result.channel;
            }
            if (!result.duration.empty()) {
                title_text += "\nDuración: " + result.duration;
            }
            
            title_labels[i]->copy_label(title_text.c_str());
            title_labels[i]->show();
        }
        
        window->redraw();
    }
    
    void hide_search_results() {
        for (auto box : thumbnail_boxes) {
            box->hide();
        }
        for (auto btn : overlay_buttons) {
            btn->hide();
        }
        for (auto lbl : title_labels) {
            lbl->hide();
            lbl->label("");
        }
        continue_button->hide();
        back_button->hide();
        search_mode = false;
    }
    
    void continue_search() {
        search_offset += 3;
        search_videos();
    }
    
    void go_back() {
        if (search_history.size() > 1) {
            search_history.pop_back();
            search_offset = search_history.back();
            search_history.pop_back();
            search_videos();
        } else {
            add_status("No hay páginas anteriores para retroceder");
            back_button->deactivate();
        }
    }
    
    void add_status(const std::string& message) {
        std::string timestamped = "[" + get_timestamp() + "] " + message + "\n";
        status_buffer->append(timestamped.c_str());
        status_display->scroll(status_buffer->count_lines(0, status_buffer->length()), 0);
        Fl::check();
    }
    
    std::string get_timestamp() {
        time_t rawtime;
        struct tm * timeinfo;
        char buffer[80];
        
        time(&rawtime);
        timeinfo = localtime(&rawtime);
        
        strftime(buffer, sizeof(buffer), "%H:%M:%S", timeinfo);
        return std::string(buffer);
    }
    
    bool validate_url(const std::string& url) {
        if (url.empty()) {
            add_status("ERROR: URL vacía");
            return false;
        }
        
        if (url.find("youtube.com") == std::string::npos && 
            url.find("youtu.be") == std::string::npos) {
            add_status("ADVERTENCIA: La URL no parece ser de YouTube");
        }
        
        return true;
    }
    
    void download_video(const std::string& format) {
        std::string url = url_input->value();
        if (!validate_url(url)) {
            return;
        }
        
        add_status("Iniciando descarga " + format + " de: " + url);
        
        std::string script_content = "#!/bin/bash\n";
        script_content += "URL=\"" + url + "\"\n";
        script_content += "cd \"$HOME/Descargas\"\n";
        
        if (format == "mp4") {
            script_content += "echo \"Descargando video MP4...\" >&2\n";
            script_content += "yt-dlp -f 'bestvideo[ext=mp4]+bestaudio[ext=m4a]/best[ext=mp4]/best' --merge-output-format mp4 -o '%(title)s.%(ext)s' \"$URL\" 2>&1\n";
        } else if (format == "mp3") {
            script_content += "echo \"Descargando audio MP3...\" >&2\n";
            script_content += "yt-dlp -x --audio-format mp3 --audio-quality 0 -o '%(title)s.%(ext)s' \"$URL\" 2>&1\n";
        }
        
        script_content += "if [ $? -eq 0 ]; then\n";
        script_content += "    echo \"Descarga completada exitosamente\" >&2\n";
        script_content += "    exit 0\n";
        script_content += "else\n";
        script_content += "    echo \"Error en la descarga\" >&2\n";
        script_content += "    exit 1\n";
        script_content += "fi\n";
        
        std::string script_path = "/tmp/youtube_download.sh";
        std::ofstream script_file(script_path);
        if (!script_file) {
            add_status("ERROR: No se pudo crear script de descarga");
            return;
        }
        script_file << script_content;
        script_file.close();
        
        chmod(script_path.c_str(), 0755);
        
        pid_t pid = fork();
        if (pid == 0) {
            setsid();
            
            int log_fd = open("/tmp/youtube_download.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (log_fd != -1) {
                dup2(log_fd, STDERR_FILENO);
                dup2(log_fd, STDOUT_FILENO);
                close(log_fd);
            }
            
            int null_fd = open("/dev/null", O_RDONLY);
            dup2(null_fd, STDIN_FILENO);
            close(null_fd);
            
            execl("/bin/bash", "bash", script_path.c_str(), (char*)NULL);
            exit(1);
        } else if (pid > 0) {
            add_status("Descarga " + format + " iniciada en segundo plano. PID: " + std::to_string(pid));
        } else {
            add_status("ERROR: No se pudo iniciar descarga");
        }
    }
    
    void play_video() {
        if (is_playing) {
            add_status("Parando video actual...");
            stop_playback();
            sleep(1);
        }
        
        std::string url = url_input->value();
        if (!validate_url(url)) {
            return;
        }
        
        if (search_mode) {
            hide_search_results();
        }
        
        add_status("Obteniendo URL del stream para: " + url);
        
        play_button->deactivate();
        stop_button->activate();
        is_playing = true;
        
        // Script que obtiene la URL real con yt-dlp y luego la reproduce con VLC
        std::string script_content = "#!/bin/bash\n";
        script_content += "URL=\"" + url + "\"\n";
        script_content += "echo \"Obteniendo URL de video...\" >&2\n";
        script_content += "# yt-dlp obtiene la URL directa del stream\n";
        script_content += "STREAM_URL=$(yt-dlp -g -f 'best[height<=720]' \"$URL\" 2>/dev/null | head -1)\n";
        script_content += "if [ -z \"$STREAM_URL\" ]; then\n";
        script_content += "    echo \"ERROR: No se pudo obtener la URL del video\" >&2\n";
        script_content += "    exit 1\n";
        script_content += "fi\n";
        script_content += "echo \"URL obtenida, iniciando VLC...\" >&2\n";
        script_content += "# Reproducir la URL con VLC\n";
        script_content += "vlc \"$STREAM_URL\" --play-and-exit --no-video-title-show --network-caching=3000 2>&1\n";
        script_content += "exit 0\n";
        
        std::string script_path = "/tmp/youtube_player_vlc.sh";
        std::ofstream script_file(script_path);
        if (!script_file) {
            add_status("ERROR: No se pudo crear script temporal");
            cleanup_playback();
            return;
        }
        script_file << script_content;
        script_file.close();
        
        chmod(script_path.c_str(), 0755);
        
        add_status("Ejecutando script para reproducir con VLC...");
        
        pid_t pid = fork();
        if (pid == 0) {
            // Proceso hijo
            setsid();
            
            // Redirigir salidas a archivo de log
            int log_fd = open("/tmp/youtube_player.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (log_fd != -1) {
                dup2(log_fd, STDERR_FILENO);
                dup2(log_fd, STDOUT_FILENO);
                close(log_fd);
            }
            
            int null_fd = open("/dev/null", O_RDONLY);
            dup2(null_fd, STDIN_FILENO);
            close(null_fd);
            
            execl("/bin/bash", "bash", script_path.c_str(), (char*)NULL);
            exit(1);
        } else if (pid > 0) {
            vlc_pid = pid;
            add_status("Reproducción iniciada. PID: " + std::to_string(pid));
        } else {
            add_status("ERROR: No se pudo iniciar la reproducción");
            cleanup_playback();
        }
    }
    
    void stop_playback() {
        if (!is_playing) return;
        
        add_status("Deteniendo reproducción...");
        
        if (vlc_pid > 0) {
            // Enviar señal al grupo de procesos
            kill(-vlc_pid, SIGTERM);
            sleep(1);
            kill(-vlc_pid, SIGKILL);
            waitpid(vlc_pid, nullptr, WNOHANG);
        }
        
        // Asegurar que todos los procesos VLC se cierren
        system("pkill -f vlc 2>/dev/null");
        system("pkill -f yt-dlp 2>/dev/null");
        
        cleanup_playback();
    }
    
    void cleanup_playback() {
        is_playing = false;
        vlc_pid = -1;
        
        play_button->activate();
        stop_button->deactivate();
        
        add_status("Listo para nueva reproducción");
    }
    
    void check_child_process() {
        if (is_playing && vlc_pid > 0) {
            int status;
            pid_t result = waitpid(vlc_pid, &status, WNOHANG);
            if (result == vlc_pid) {
                int exit_code = WEXITSTATUS(status);
                if (exit_code == 0) {
                    add_status("Reproducción finalizada correctamente");
                } else {
                    add_status("Reproducción finalizada con código: " + std::to_string(exit_code));
                }
                
                // Mostrar log de VLC si existe
                std::ifstream log_file("/tmp/youtube_player_vlc.log");
                if (log_file) {
                    std::string line;
                    int line_count = 0;
                    while (std::getline(log_file, line) && line_count < 10) {
                        if (!line.empty() && line.find("VLC") != std::string::npos) {
                            add_status("VLC: " + line.substr(0, 100));
                            line_count++;
                        }
                    }
                }
                
                cleanup_playback();
            } else if (result == -1) {
                add_status("Proceso VLC ya terminado");
                cleanup_playback();
            }
        }
    }
    
    int run() {
        Fl::add_timeout(1.0, check_process_callback, this);
        return Fl::run();
    }
    
    static void check_process_callback(void* data) {
        YouTubePlayer* player = (YouTubePlayer*)data;
        player->check_child_process();
        Fl::repeat_timeout(1.0, check_process_callback, data);
    }
};

int main(int argc, char** argv) {
    if (!getenv("DISPLAY")) {
        setenv("DISPLAY", ":0", 0);
    }
    
    if (system("which yt-dlp > /dev/null 2>&1") != 0) {
        fl_alert("Error: yt-dlp no está instalado.\nInstala con: sudo wget https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp -O /usr/local/bin/yt-dlp && sudo chmod a+rx /usr/local/bin/yt-dlp");
        return 1;
    }
    
    if (system("which vlc > /dev/null 2>&1") != 0) {
        fl_alert("Error: VLC no está instalado.\nInstala con: sudo apt install vlc");
        return 1;
    }
    
    // Verificar si curl está instalado para las miniaturas
    if (system("which curl > /dev/null 2>&1") != 0) {
        fl_alert("Advertencia: curl no está instalado. Las miniaturas no funcionarán.\nInstala con: sudo apt install curl");
    }
    
    // Mostrar versión de VLC (sin usar add_status)
    std::cout << "Verificando soporte de YouTube en VLC..." << std::endl;
    system("vlc --version 2>&1 | head -1");
    
    YouTubePlayer player;
    player.show();
    
    return player.run();
}
