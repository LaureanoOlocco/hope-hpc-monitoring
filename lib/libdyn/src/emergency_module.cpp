#include "emergency_module.hpp"

std::string getTimestamp() {
    time_t now = time(nullptr);
    char buf[80];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return buf;
}

void get_ip(const struct sockaddr_storage& clientAddr, char* ipstr){
    if (clientAddr.ss_family == AF_INET)
    {
        struct sockaddr_in* s = (struct sockaddr_in*)&clientAddr;
        inet_ntop(AF_INET, &s->sin_addr, ipstr, INET_ADDRSTRLEN);
    }
    else
    {
        struct sockaddr_in6* s = (struct sockaddr_in6*)&clientAddr;
        inet_ntop(AF_INET6, &s->sin6_addr, ipstr, INET6_ADDRSTRLEN);
    }
}

void log_events(const struct sockaddr_storage& clientAddr, const std::string& eventType) {

    std::lock_guard<std::mutex> lock(log_mutex);  // Bloquear el mutex

    std::ofstream logfile("refuge.log", std::ios_base::app);
    if (!logfile.is_open()) {
        std::cerr << "Error opening log file." << std::endl;
        return;
    }

    // Obtener el timestamp actual utilizando la función getTimestamp
    std::string timestamp = getTimestamp();

    // Obtener la dirección IP del cliente
    char ipstr[INET6_ADDRSTRLEN];
    get_ip(clientAddr, ipstr);

    // Escribir en el archivo de log
    logfile << timestamp << ", " << eventType << " from client (" << ipstr << ")";
    logfile << std::endl;

    // Cerrar el archivo de log
    logfile.close();
}

void log_alert(const std::string& entry) {
<<<<<<< HEAD
    
=======
>>>>>>> e5714c9eee83cc83fcf9e1052e76373c66c4573e
    std::lock_guard<std::mutex> lock(log_mutex);  // Bloquear el mutex

    std::ofstream logfile("refuge.log", std::ios_base::app);
    if (!logfile.is_open()) {
        std::cerr << "Error opening log file." << std::endl;
        return;
    }

    // Obtener el timestamp actual
    std::string timestamp = getTimestamp();

    // Encontrar la posición del guion bajo
    std::size_t underscore_pos = entry.find('_');
    std::string base_entry;

    if (underscore_pos != std::string::npos) {
        // Extraer la parte antes del guion bajo
        base_entry = entry.substr(0, underscore_pos);
    } else {
        // Si no hay guion bajo, usar la entrada completa
        base_entry = entry;
    }

    // Convertir la entrada base a mayúsculas
    std::transform(base_entry.begin(), base_entry.end(), base_entry.begin(), [](unsigned char c) { return std::toupper(c); });

    // Escribir en el archivo de log
    logfile << timestamp << ", Alert of possible infection in " << base_entry;
    logfile << std::endl;

    logfile.close();  // Cerrar el archivo de log
}


void log_emergency() {
    std::lock_guard<std::mutex> lock(log_mutex);  // Bloquear el mutex

    std::ofstream logfile("refuge.log", std::ios_base::app);
    if (!logfile.is_open()) {
        std::cerr << "Error opening log file." << std::endl;
        return;
    }

    // Obtener el timestamp actual
    std::string timestamp = getTimestamp();

    // Escribir en el archivo de log para eventos de emergencia del servidor
    logfile << timestamp << ", Server failure. Emergency notification sent to all connected clients." << std::endl;

    logfile.close();  // Cerrar el archivo de log
}

void EmergencyModule(emergency_data& data, std::mutex& mtx, std::condition_variable& cv, bool& emergency_ready) {
    std::string emergency_message = "Server failure/Server shutdown";

    // Inicializa el generador de números aleatorios
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(25, 35); // Distribución para el rango de tiempo

    while (true) {
        int sleepTime = dis(gen); // Genera un tiempo de espera aleatorio entre 45 y 120 segundos
        std::this_thread::sleep_for(std::chrono::seconds(sleepTime));

        // Obtener el timestamp actual y establecer el mensaje de emergencia
        {
            std::lock_guard<std::mutex> lock(mtx);
            data.timestamp = getTimestamp();
            data.message = emergency_message;
            emergency_ready = true; // Indica que hay una emergencia lista
        }

        cv.notify_one(); // Notifica al hilo principal
    }
}