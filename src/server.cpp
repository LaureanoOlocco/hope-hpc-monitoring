#include "server.hpp"

// Función para manejar la conexión del cliente
void handle_client(int client_socket) {
    char buffer[1024];
    ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';  // Asegurar que la cadena esté terminada
        std::cout << "Received data: " << buffer << std::endl;

        // Enviar una respuesta al cliente (ejemplo)
        std::string response = "Data received";
        send(client_socket, response.c_str(), response.size(), 0);
    }

    // Cerrar el socket cuando se termine de manejar el cliente
    close(client_socket);

    // Eliminar el socket del vector después de cerrar la conexión
    {
        std::lock_guard<std::mutex> lock(sockets_mutex);
        auto it = std::remove(client_sockets.begin(), client_sockets.end(), client_socket);
        if (it != client_sockets.end()) {
            client_sockets.erase(it, client_sockets.end());
        }
    }
}

void processServer(int server_socket, AddressFamily address_family) {
    std::cout << std::endl << "[*] Procesando Server (";
    if (address_family == AddressFamily::IPV4) {
        std::cout << "IPv4)";
    } else {
        std::cout << "IPv6)";
    }
    std::cout.flush();
    
    while (true) {
        struct sockaddr_storage client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);
        if (client_socket < 0) {
            std::cerr << "Accept failed: " << strerror(errno) << std::endl;
            continue;
        }
        std::cout << "Client connected." << std::endl;
        std::cout.flush();

        // Agregar el socket del cliente al vector
        {
            std::lock_guard<std::mutex> lock(sockets_mutex);
            client_sockets.push_back(client_socket);
        }

        // Crear un nuevo hilo para manejar la conexión del cliente
        std::thread client_thread(handle_client, client_socket);
        client_thread.detach();  // Desprender el hilo para que continúe en segundo plano
    }
}

void processAlerts(infected_data* shared_infected_data, std::mutex* mtx, std::condition_variable* cv, bool* data_ready) {
    // Imprimir el ID del thread y un mensaje indicando que se están procesando alertas
    
    std::cout<< std::endl << "[*] Procesando Alertas" ;
    std::cout.flush();
    
    // Llamar al módulo de alertas
    AlertModule(*shared_infected_data, *mtx, *cv, *data_ready);
}

void processEmergencies(emergency_data* shared_emergency_data, std::mutex* mtx, std::condition_variable* cv, bool* emergency_ready) {
    // Imprimir el ID del thread y un mensaje indicando que se están procesando emergencias

    std::cout<< std::endl << "[*] Procesando Emergencias";
    std::cout.flush();
    
    // Llamar al módulo de emergencias
    EmergencyModule(*shared_emergency_data, *mtx, *cv, *emergency_ready);
}

void processHTTPServer(rocksdb::DB* db){

    std::cout<< std::endl << "[*] Procesando Server HTTP" ;
    std::cout.flush();

    using namespace httplib;
    Server svr;

    // Serve a simple text message at the root path
    svr.Get("/", [](const Request& req, Response& res) {
        res.set_content("Welcome to the simple HTTP server!", "text/plain");
    });

    // Serve the HTML interface at the /hello path
    svr.Get("/hello", [](const Request& req, Response& res) {
        std::string html = "<html><body><h1>Hello, world!</h1></body></html>";
        res.set_content(html, "text/html");
    });

    // Serve a simple text message at the /status path
    svr.Get("/status", [](const Request& req, Response& res) {
        res.set_content("Server is running!", "text/plain");
    });

    svr.listen("localhost", 8083);
}

void handle_invasion(const infected_data& data, rocksdb::DB* db, rocksdb::Status& status) {
    // Comprobar el estado de la base de datos antes de realizar operaciones
    if (!status.ok()) {
        std::cerr << "Database status error: " << status.ToString() << std::endl;
        return;
    }

    // Llamar a modify_alerts pasando data.entry
    modify_alerts(db, data.entry);

    // Imprimir la entrada actualizada
    //std::cerr << "Updated alerts with entry: " << data.entry << std::endl;

}

void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status) {
    // Comprobar el estado de la base de datos antes de realizar operaciones
    if (!status.ok()) {
        std::cerr << "Database status error: " << status.ToString() << std::endl;
        return;
    }

    // Llamar a modify_emergencies pasando el timestamp y el mensaje de emergencia
    modify_emergencies(db, data.timestamp, data.message);

    // Imprimir la entrada actualizada
   // std::cerr << "Updated emergencies with timestamp: " << data.timestamp << " and message: " << data.message << std::endl;
}

int create_server_socket(int family, int port) {
    int server_socket = socket(family, SOCK_STREAM, 0);
    if (server_socket < 0) {
        std::cerr << "Cannot create socket\n";
        exit(EXIT_FAILURE);
    }

    struct sockaddr_storage addr;
    memset(&addr, 0, sizeof(addr));
    if (family == AF_INET) {
        struct sockaddr_in* ipv4_addr = (struct sockaddr_in*)&addr;
        ipv4_addr->sin_family = AF_INET;
        ipv4_addr->sin_port = htons(port);
        ipv4_addr->sin_addr.s_addr = INADDR_ANY;
    } else {
        struct sockaddr_in6* ipv6_addr = (struct sockaddr_in6*)&addr;
        ipv6_addr->sin6_family = AF_INET6;
        ipv6_addr->sin6_port = htons(port);
        ipv6_addr->sin6_addr = in6addr_any;
    }

    if (bind(server_socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Bind failed\n";
        exit(EXIT_FAILURE);
    }

    if (listen(server_socket, 10) < 0) {
        std::cerr << "Listen failed\n";
        exit(EXIT_FAILURE);
    }

    return server_socket;
}

int main() {

    // Inicializar recursos compartidos
    emergency_data shared_emergency_data;
    infected_data shared_infected_data;

    int server_socket_ipv4 = create_server_socket(AF_INET, PORTA);
    int server_socket_ipv6 = create_server_socket(AF_INET6, PORTB);

    std::mutex mtx;
    std::condition_variable cv;
    bool data_ready      = false;
    bool emergency_ready = false;

    // Configurar la base de datos RocksDB
    rocksdb::Options options;
    options.create_if_missing = true; // Crear la base de datos si no existe
    rocksdb::DB* db = nullptr;
    rocksdb::Status status = rocksdb::DB::Open(options, DB_PATH, &db);
    if (!status.ok()) {
        std::cerr << "Error opening database: " << status.ToString() << std::endl;
        return 1; // Terminar si hay error al abrir la base de datos
    }

    // Verificar y crear el estado inicial si no existe
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    if (!s.ok()) {
        // La clave "state_summary" no existe; inicializar con valores predeterminados
        create_state_summary(db);
    }

    std::thread httpsFunctionsThread(processHTTPServer, db);
    httpsFunctionsThread.detach();

    // Iniciar el hilo para procesar alertas
    std::thread alertModuleThread(processAlerts, &shared_infected_data, &mtx, &cv, &data_ready);
    alertModuleThread.detach(); // Hilo en segundo plano

    std::thread emergencyThread(processEmergencies, &shared_emergency_data, &mtx, &cv, &emergency_ready);
    emergencyThread.detach(); // Hilo en segundo plano



    std::thread serverThreadIPv4(processServer, server_socket_ipv4, AddressFamily::IPV4);
    std::thread serverThreadIPv6(processServer, server_socket_ipv6, AddressFamily::IPV6);
    serverThreadIPv4.detach();
    serverThreadIPv6.detach();
    

    while (true){
        
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&data_ready, &emergency_ready] { return data_ready || emergency_ready; });

        if (emergency_ready) {
            // Procesar la emergencia
            handle_emergency(shared_emergency_data, db, status);
            emergency_ready = false; // Preparar para nuevas emergencias
        } else if (data_ready) {
            // Procesar la alerta
            handle_invasion(shared_infected_data, db, status);
            data_ready = false; // Preparar para nuevas alertas
        }

        // Mostrar el resumen del estado
        // std::string state_summary = show_state_summary(db, status);
        // if (!state_summary.empty()) {
        //     std::cout << "State Summary:\n" << state_summary << std::endl;
        // } else {
        //     std::cerr << "Failed to retrieve state summary." << std::endl;
        // }
    }

  

    // Cerrar la base de datos al finalizar
    delete db;

    return 0;
}
