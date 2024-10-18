#include "server.hpp"

std::string generate_session_token()
{
    std::stringstream ss;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);

    for (int i = 0; i < 32; i++)
    {
        ss << std::hex << dis(gen);
    }
    return ss.str();
}

void store_session_token(const std::string& username, const std::string& token)
{
    session_tokens[token] = username;
}

bool validate_session_token(const std::string& token)
{
    auto it = session_tokens.find(token);
    if (it != session_tokens.end())
    {
        return true;
    }
    else
    {
        std::cout << "Token no encontrado: " << token << std::endl;
        return false;
    }
}

bool check_credentials(rocksdb::DB* db, const std::string& username, const std::string& password)
{
    // Crear la clave de usuario en la base de datos
    std::string key = USER_PREFIX_STR + username;

    // Leer el valor de la base de datos
    std::string stored_hashed_password;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), key, &stored_hashed_password);

    // Verificar si la clave existe
    if (!s.ok())
    {
        std::cerr << "Error retrieving user: " << s.ToString() << std::endl;
        return false;
    }

    // Comparar la contraseña proporcionada con la almacenada en la base de datos usando bcrypt_checkpw
    int result = bcrypt_checkpw(password.c_str(), stored_hashed_password.c_str());
    if (result == -1)
    {
        std::cerr << "Error checking password" << std::endl;
        return false;
    }

    return result == 0;
}

std::string read_html_file(const std::string& filename)
{
    std::ifstream file(filename);
    if (file)
    {
        return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }
    else
    {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return "";
    }
}

void processAlerts(infected_data* shared_infected_data, std::mutex* mtx, std::condition_variable* cv, bool* data_ready)
{
    // Imprimir el ID del thread y un mensaje indicando que se están procesando alertas

    std::this_thread::sleep_for(std::chrono::seconds(3));

    std::cout << std::endl << "[*] Procesando Alertas";
    std::cout.flush();

    // Llamar al módulo de alertas
    AlertModule(*shared_infected_data, *mtx, *cv, *data_ready);
}

void processEmergencies(emergency_data* shared_emergency_data, std::mutex* mtx, std::condition_variable* cv,
                        bool* emergency_ready)
{
    // Imprimir el ID del thread y un mensaje indicando que se están procesando emergencias

    std::this_thread::sleep_for(std::chrono::seconds(1));

    std::cout << std::endl << "[*] Procesando Emergencias";
    std::cout.flush();

    // Llamar al módulo de emergencias
    EmergencyModule(*shared_emergency_data, *mtx, *cv, *emergency_ready);
}

void processHTTPServer(rocksdb::DB* db, rocksdb::Status status)
{

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::cout << std::endl << "[*] Procesando Server HTTP";
    std::cout.flush();

    using namespace httplib;
    Server svr;

    // Serve a simple text message at the root path
    svr.Get("/", [](const Request& req, Response& res) {
        std::string html = read_html_file("../html/root.html");
        res.set_content(html, "text/html");
    });

    // std::string state_summary = show_state_summary(db, status);

    // Serve the HTML interface at the /hello path
    svr.Get("/supplies", [db, &status](const Request& req, Response& res) {
        // Handle the /supplies request...
        std::string state_summary = show_state_summary(db, status);
        // std::string suppliesString = get_supplies(db, status);
        res.set_content(state_summary, "text/plain");
    });

    svr.Get("/modify_supply", [db, status](const Request& req, Response& res) {
        std::string html = read_html_file("../html/login.html");
        res.set_content(html, "text/html");
    });

    svr.Post("/login", [&](const Request& req, Response& res) {
        // Obtener el nombre de usuario y la contraseña de los parámetros de la solicitud
        auto username = req.get_param_value("username");
        auto password = req.get_param_value("password");

        // Verificar las credenciales del usuario
        if (check_credentials(db, username, password))
        {
            // Generar un token de sesión
            std::string token = generate_session_token();

            // Almacenar el token en el std::unordered_map con el nombre de usuario
            store_session_token(username, token);

            // Establecer una cookie con el token de sesión
            res.set_header("Set-Cookie", "session_token=" + token + "; Path=/; HttpOnly");

            // Redirigir al usuario a la página de modificación
            res.set_redirect("/modify_form");
        }
        else
        {
            // Credenciales incorrectas
            std::cout << "Intento de inicio de sesión fallido para el usuario: " << username << std::endl;
            res.set_content("Invalid username or password", "text/plain");
            res.status = 401;
        }
    });

    svr.Get("/modify_form", [](const Request& req, Response& res) {
        std::string html = read_html_file("../html/test.html");
        res.set_content(html, "text/html");
    });

    svr.Post("/modify", [db](const Request& req, Response& res) {
        std::cout << "Solicitud POST recibida en /modify_form" << std::endl;

        // Obtener el token de sesión desde la cabecera 'Cookie'
        auto cookie_header = req.get_header_value("Cookie");

        // Extraer el token de la cookie
        std::string token;
        std::string prefix = "session_token=";
        std::size_t start = cookie_header.find(prefix);
        if (start != std::string::npos)
        {
            start += prefix.length();
            std::size_t end = cookie_header.find(';', start);
            if (end == std::string::npos)
            {
                end = cookie_header.length();
            }
            token = cookie_header.substr(start, end - start);
        }

        // Valida el token de sesión
        if (!validate_session_token(token))
        {
            res.set_content("You are not authorized to modify the supplies.", "text/plain");
            res.status = 401;
            return;
        }

        // Obtén los parámetros de la solicitud
        auto supply_key = req.get_param_value("supply_key");
        auto new_value = req.get_param_value("new_value");
        std::string combined = supply_key + "," + new_value;

        // Aquí deberías implementar la lógica real para modificar los suministros
        modify_supplies(db, combined);

        // Redirige a /modify_form
        res.set_redirect("/modify_form");
    });
    // Serve a simple text message at the /status path
    svr.Get("/status", [](const Request& req, Response& res) { res.set_content("Server is running!", "text/plain"); });

    svr.listen("localhost", 8083);
}

void handle_invasion(const infected_data& data, rocksdb::DB* db, rocksdb::Status& status)
{
    // Comprobar el estado de la base de datos antes de realizar operaciones
    if (!status.ok())
    {
        std::cerr << "Database status error: " << status.ToString() << std::endl;
        return;
    }

    // Llamar a modify_alerts pasando data.entry
    modify_alerts(db, data.entry);

    // Imprimir la entrada actualizada
    // std::cerr << "Updated alerts with entry: " << data.entry << std::endl;
}

void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status,
                      std::vector<int>& clients_socket, int server_socket)
{
    // Comprobar el estado de la base de datos antes de realizar operaciones
    if (!status.ok())
    {
        std::cerr << "Database status error: " << status.ToString() << std::endl;
        return;
    }

    log_emergency();

    // Llamar a modify_emergencies pasando el timestamp y el mensaje de emergencia
    modify_emergencies(db, data.timestamp, data.message);

    // Imprimir la entrada actualizada
    // std::cerr << "EMERGENCY ALERT: " << data.timestamp << " and message: " << data.message << std::endl;
    std::string emergency_message = "EMERGENCY ALERT: " + data.message + " at " + data.timestamp;

    // Intentar enviar el mensaje a todos los sockets de los clientes
    for (int client_socket : clients_socket)
    {
        if (send(client_socket, emergency_message.c_str(), emergency_message.size(), 0) == -1)
        {
            std::cerr << "Error sending emergency message to client socket " << client_socket << std::endl;
        }
    }

    // Cerrar todos los sockets de los clientes
    for (int client_socket : clients_socket)
    {
        close(client_socket);
    }

    clients_socket.clear(); // Limpiar el vector de sockets

    // Cerrar el socket del servidor
    close(server_socket);

    return;
}

void processServer(int server_socket, AddressFamily address_family, rocksdb::DB* db, rocksdb::Status status)
{
    std::cout << "[*] Processing Server (";
    if (address_family == AddressFamily::IPV4)
    {
        std::cout << "IPv4)";
    }
    else
    {
        std::cout << "IPv6)" << std::endl;
    }
    std::cout.flush();

    while (true)
    {
        struct sockaddr_storage client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);
        if (client_socket < 0)
        {
            std::cerr << "Accept failed: " << strerror(errno) << std::endl;
            continue;
        }

        std::cout << "[*] Client accepted." << std::endl;
        std::cout.flush();

        // Crear un nuevo hilo para manejar la conexión del cliente
        std::thread client_thread(handle_client, client_socket, db, status);
        client_thread.detach(); // Desprender el hilo para que continúe en segundo plano
    }
}

void add_client_socket(int socket)
{
    std::lock_guard<std::mutex> lock(sockets_mutex);
    client_sockets.push_back(socket);
}

void handle_client(int client_socket, rocksdb::DB* db, rocksdb::Status status)
{

    struct sockaddr_storage client_addr;
    socklen_t addr_len = sizeof(client_addr);
    getpeername(client_socket, (struct sockaddr*)&client_addr, &addr_len);

    log_events(client_addr, "Connection from new client ");

    ClientGuard guard(client_socket); // RAII para manejar recursos

    add_client_socket(client_socket);

    char buffer[BUFFER_SIZE];
    int choice;
    const std::string menu =
        "\n1. Consultar estado del refugio\n2. Actualizar estado del refugio\n3. Obtener imagen satelital\n4. Salir\n";

    std::cout << "[*] TCP connection established" << std::endl;

    if (send(client_socket, menu.c_str(), menu.size(), 0) < 0)
    {
        std::cerr << "Error sending menu to client" << std::endl;
        return; // La limpieza se maneja automáticamente
    }

    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(client_socket, &read_fds);

    while (true)
    {

        ssize_t bytes_received = recv(client_socket, &choice, sizeof(choice), 0);
        if (bytes_received <= 0)
        {
            std::cerr << "[*] Error receiving choice or client disconnected" << std::endl;
            break;
        }

        switch (choice)
        {
        case 1: {
            log_events(client_addr, "Request of state from client");
            std::string summary = show_state_summary(db, status);
            if (send(client_socket, summary.c_str(), summary.size(), 0) < 0)
            {
                std::cerr << "Error sending summary to client" << std::endl;
                return; // La limpieza se maneja automáticamente
            }
            break;
        }
        case 2: {
            if (authenticate_client(client_socket, db) != 0)
            {
                log_events(client_addr, "Update of supplies from client ( Denied ) - ");
                std::cerr << "Client authentication failed" << std::endl;
                return; // La limpieza se maneja automáticamente
            }
            else
            {
                log_events(client_addr, "Update of supplies from client ( Authorized ) - ");
                update_supplies(client_socket, db, status);
            }
            break;
        }
        case 3: {

            log_events(client_addr, " Satellite image requested from client: ");
            handle_images(client_socket);
            break; // La limpieza se maneja automáticamente
        }
        case 4: {
            log_events(client_addr, "Connection close from client ( Authorized )");
            std::cout << "[*] Client requested to close connection" << std::endl;
            return; // La limpieza se maneja automáticamente
        }
        default:
            std::cerr << "Invalid choice received" << std::endl;
            break;
        }
    }
}

void handle_images(int client_socket)
{
    const std::string zip_file_path = "../tmp/compressed.zip";
    std::ifstream zip_file(zip_file_path, std::ios::binary);

    if (!zip_file)
    {
        std::cerr << "Error opening file: " << zip_file_path << std::endl;
        return;
    }

    // Obtener el tamaño total del archivo para mostrar el progreso
    zip_file.seekg(0, std::ios::end);
    size_t total_file_size = zip_file.tellg();
    zip_file.seekg(0, std::ios::beg);

    std::vector<char> buffer(MAX_MESSAGE_LENGTH);
    size_t total_bytes_sent = 0;
    size_t last_progress = 0;

    try
    {
        while (zip_file.read(buffer.data(), buffer.size()) || zip_file.gcount() > 0)
        {
            ssize_t bytes_read = zip_file.gcount();

            ssize_t bytes_written = send(client_socket, buffer.data(), bytes_read, 0);
            if (bytes_written < 0)
            {
                std::cerr << "ERROR writing to socket" << std::endl;
                close(client_socket);
                return;
            }

            total_bytes_sent += bytes_written;

            // Mostrar progreso cada 10% o cada 1 MB enviado
            size_t current_progress = (total_bytes_sent * 100) / total_file_size;
            if (current_progress >= last_progress + 10 || total_bytes_sent - last_progress >= 1024 * 1024)
            {
                std::cout << "     Sent " << total_bytes_sent << " bytes (" << current_progress << "%) to client "
                          << client_socket << std::endl;
                last_progress = current_progress;
            }
        }

        std::cout << "[*] Image was sent successfully" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception occurred while sending image: " << e.what() << std::endl;
    }

    zip_file.close();

    const std::string endOfFileMsg = "EOF";
    ssize_t n = send(client_socket, endOfFileMsg.c_str(), endOfFileMsg.size(), 0);
    if (n < 0)
    {
        std::cerr << "ERROR writing EOF to socket" << std::endl;
    }

    return;
}

int authenticate_client(int client_socket, rocksdb::DB* db)
{
    char buffer[BUFFER_SIZE];
    ssize_t bytes_received;

    // Recibir usuario del cliente
    bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
    if (bytes_received < 0)
    {
        perror("recv");
        close(client_socket);
        return 1;
    }
    buffer[bytes_received] = '\0'; // Asegurar que el buffer sea una cadena válida
    std::string username(buffer);

    send(client_socket, "Username received", strlen("Username received"), 0);

    // Recibir contraseña del cliente
    bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
    if (bytes_received < 0)
    {
        perror("recv");
        close(client_socket);
        return 1;
    }
    buffer[bytes_received] = '\0'; // Asegurar que el buffer sea una cadena válida
    std::string password(buffer);

    if (check_credentials(db, username, password))
    {
        send(client_socket, "Authentication OK\n", strlen("Authentication OK"), 0);
        return 0; // Autenticación exitosa
    }
    else
    {
        send(client_socket, "Authentication failed", strlen("Authentication failed"), 0);
        close(client_socket);
        return 1; // Autenticación fallida
    }
}

void image_processing()
{
    const std::string separator = std::string(78, '=');

    std::cout << "\n" << separator << std::endl;
    std::cout << "======================== Canny edge detection started ========================" << std::endl;
    std::cout << separator << std::endl;

    // Processing first image (commented out for now)
    std::cout << "=========================== Processing first image ============================" << std::endl;
    std::cout << separator << std::endl;
    // EdgeDetection edgeDetection(40.0, 80.0, 1.0);
    // edgeDetection.cannyEdgeDetection(IMAGE2_PATH, "output.jpg");
    // compressImage(IMAGE2_OUT, COMPRESSED2);

    // Processing second image
    std::cout << "========================== Processing second image ============================" << std::endl;
    std::cout << separator << std::endl;

    EdgeDetection edgeDetection2(40.0, 80.0, 1.0);
    edgeDetection2.cannyEdgeDetection(IMAGE1_PATH, IMAGE1_OUT);
    compressImage(IMAGE1_OUT, COMPRESSED1);

    std::cout << separator << std::endl;
    std::cout << "========================= Canny edge detection ended =========================" << std::endl;
    std::cout << separator << "\n" << std::endl;
}

void compressImage(const std::string& image_path, const std::string& output_path)
{
    std::cout << "-- COMPRESSING IMAGE..." << std::endl;

    // Abrir archivo de salida gz con un std::unique_ptr para gestionar el cierre automático.
    std::unique_ptr<gzFile_s, decltype(&gzclose)> zipFile(gzopen(output_path.c_str(), "wb"), gzclose);
    if (!zipFile)
    {
        std::cerr << "Error opening compressed file: " << output_path << std::endl;
        return;
    }

    // Abrir archivo de entrada usando ifstream.
    std::ifstream file(image_path, std::ios::binary);
    if (!file)
    {
        std::cerr << "Error opening image file: " << image_path << std::endl;
        return;
    }

    // Utilizar un búfer dinámico (std::vector) para almacenar los datos leídos.
    std::vector<char> buffer(1024);
    while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0)
    {
        // Escribir los datos comprimidos en el archivo gz.
        int bytesWritten = gzwrite(zipFile.get(), buffer.data(), static_cast<unsigned>(file.gcount()));
        if (bytesWritten == 0)
        {
            std::cerr << "Error writing to compressed file: " << output_path << std::endl;
            return;
        }
    }

    std::cout << "Image compressed successfully to: " << output_path << std::endl;
}

int main()
{

    ///======================================================
    // Image processing
    image_processing();
    //======================================================

    // Inicializar recursos compartidos
    emergency_data shared_emergency_data;
    infected_data shared_infected_data;

    // Create TCP connections for IPv4 and IPv6
    TCPv4Connection ipv4Connection("0.0.0.0", std::to_string(PORTA), true);
    TCPv6Connection ipv6Connection("::", std::to_string(PORTB), true);

    if (!ipv4Connection.bind())
    {
        std::cerr << "Failed to bind IPv4 connection" << std::endl;
        return EXIT_FAILURE;
    }

    if (!ipv6Connection.bind())
    {
        std::cerr << "Failed to bind IPv6 connection" << std::endl;
        return EXIT_FAILURE;
    }

    std::mutex mtx;
    std::condition_variable cv;
    bool data_ready = false;
    bool emergency_ready = false;

    // Configurar la base de datos RocksDB
    rocksdb::Options options;
    options.create_if_missing = true; // Crear la base de datos si no existe
    rocksdb::DB* db = nullptr;
    rocksdb::Status status = rocksdb::DB::Open(options, DB_PATH, &db);
    if (!status.ok())
    {
        std::cerr << "Error opening database: " << status.ToString() << std::endl;
        return 1; // Terminar si hay error al abrir la base de datos
    }

    // Verificar y crear el estado inicial si no existe
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    if (!s.ok())
    {
        // La clave "state_summary" no existe; inicializar con valores predeterminados
        create_state_summary(db);
    }

    std::thread httpsFunctionsThread(processHTTPServer, db, status);
    httpsFunctionsThread.detach();

    // Iniciar el hilo para generar alertas
    std::thread alertModuleThread(processAlerts, &shared_infected_data, &mtx, &cv, &data_ready);
    alertModuleThread.detach(); // Hilo en segundo plano

    std::thread emergencyThread(processEmergencies, &shared_emergency_data, &mtx, &cv, &emergency_ready);
    emergencyThread.detach(); // Hilo en segundo plano

    std::thread serverThreadIPv4(processServer, ipv4Connection.getSocket(), AddressFamily::IPV4, db, status);
    // std::thread serverThreadIPv4(processServer, std::ref(ipv4Connection), AddressFamily::IPV4, db, status);
    serverThreadIPv4.detach();

    // //std::thread serverThreadIPv6(processServer, ipv6Connection.getSocket(), AddressFamily::IPV6);
    // //serverThreadIPv6.detach();

    while (true)
    {

        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&data_ready, &emergency_ready] { return data_ready || emergency_ready; });

        if (emergency_ready)
        {
            // Procesar la emergencia
            handle_emergency(shared_emergency_data, db, status, client_sockets, ipv4Connection.getSocket());
            emergency_ready = false; // Preparar para nuevas emergencias
        }
        else if (data_ready)
        {
            // Procesar la alerta
            log_alert(shared_infected_data.entry);
            handle_invasion(shared_infected_data, db, status);
            data_ready = false; // Preparar para nuevas alertas
        }
    }

    // Cerrar la base de datos al finalizar
    delete db;

    return 0;
}
