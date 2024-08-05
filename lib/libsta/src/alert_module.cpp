#include "alert_module.hpp"

std::string formatTemperature(float temperature, int precision) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << temperature;
    return oss.str();
}

// Genera un número aleatorio entre 0 y 3
int random_entry_number() {
    static std::random_device rd; // Obtiene una semilla aleatoria del hardware
    static std::mt19937 gen(rd()); // Inicializa el generador con la semilla
    static std::uniform_int_distribution<> dis(0, 3); // Distribución uniforme en el rango [0, 3]

    return dis(gen);
}

// Devuelve un texto de entrada aleatorio
std::string random_entry_text() {
    const std::string entries[] = {"SOUTH", "EAST", "WEST", "NORTH"};
    int index = random_entry_number();
    return entries[index];
}

// Genera una temperatura aleatoria
float generateRandomTemperature() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(MIN_TEMPERATURE, MAX_TEMPERATURE);

    return dis(gen);
}

// Transforma la palabra a minúsculas y le agrega "_entry" al final
std::string getEntry(const std::string& entrada) {
    std::string result = entrada;
    for (char& ch : result) {
        ch = std::tolower(ch);
    }
    result += "_entry";
    return result;
}

// Devuelve la marca de tiempo actual en formato de cadena
std::string getTimestamp() {
    time_t now = time(nullptr);
    char buf[80];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return buf;
}

// Módulo de alerta
void AlertModule(infected_data& infected, std::mutex& mtx, std::condition_variable& cv, bool& data_ready) {
    std::ofstream archivo("temperatura.log", std::ios::app);
    if (!archivo.is_open()) {
        std::cerr << "Error al abrir el archivo." << std::endl;
        return;
    }

    std::ofstream alertaArchivo("alertas_temperatura.log", std::ios::app);
    if (!alertaArchivo.is_open()) {
        std::cerr << "Error al abrir el archivo de alertas." << std::endl;
        return;
    }

    infected.mesg_type = 1;

    while (true) {
        float measureTemp = generateRandomTemperature();
        std::string direction = random_entry_text();
        std::string timestamp = getTimestamp();
        std::string checkin = timestamp + ", " + direction + " ENTRY, " + formatTemperature(measureTemp, 1) + "\n";

        archivo << checkin << std::flush;

        if (measureTemp >= NONPERMIT_TEMPERATURE) {
            std::string entry = getEntry(direction);

            {
                // std::lock_guard<std::mutex> lock(mtx);
                // std::memcpy(infected.mesg_text, checkin.c_str(), std::min(checkin.size() + 1, sizeof(infected.mesg_text)));
                // std::memcpy(infected.entry, entry.c_str(), std::min(entry.size() + 1, sizeof(infected.entry)));
                // infected.alert_generated = true;
                // data_ready = true; // Indica que hay datos listos
                std::lock_guard<std::mutex> lock(mtx);
                // Asignar directamente las cadenas a los miembros de la estructura
                infected.mesg_text = checkin;
                infected.entry = entry;
                infected.alert_generated = true;
                data_ready = true; // Indica que hay datos listos
            }

            cv.notify_one(); // Notifica al hilo principal

            alertaArchivo << checkin << std::flush;
        } else {
            {
                std::lock_guard<std::mutex> lock(mtx);
                infected.alert_generated = false;
                data_ready = false;
            }
            cv.notify_one(); // Notifica al hilo principal si no hay datos listos
        }

        std::this_thread::sleep_for(std::chrono::seconds(3));
    }

    archivo.close();
    alertaArchivo.close();
}
void EmergencyModule(emergency_data& data, std::mutex& mtx, std::condition_variable& cv, bool& emergency_ready) {
    std::string emergency_message = "Server failure/Server shutdown";

    // Inicializa el generador de números aleatorios
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(10, 15); // Distribución para el rango de tiempo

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

