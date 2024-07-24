#include "alert_module.hpp"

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
int AlertModule(int msgid) {
    std::ofstream archivo("temperatura.log", std::ios::app);
    if (!archivo.is_open()) {
        std::cerr << "Error al abrir el archivo." << std::endl;
        return 1;
    }

    infected_data infected;
    infected.mesg_type = 1;

    while (true) {
        float measureTemp = generateRandomTemperature();
        std::string direction = random_entry_text();
        char checkin[CHECKIN_SIZE] = {0};

        snprintf(checkin, sizeof(checkin), "%s, %s ENTRY, %.1f\n", getTimestamp().c_str(), direction.c_str(), measureTemp);
        archivo << checkin << std::flush;
        std::cout << "Escribiendo en el archivo: " << checkin; // Mensaje de depuración
        std::this_thread::sleep_for(std::chrono::seconds(16));

        if (measureTemp >= NONPERMIT_TEMPERATURE) {
            std::string entry = getEntry(direction);
            strcpy(infected.mesg_text, checkin);
            strcpy(infected.entry, entry.c_str());
            msgsnd(msgid, &infected, sizeof(infected) - sizeof(long), 0);
        }
    }

    archivo.close(); // Asegurarse de cerrar el archivo
    return 0;
}
