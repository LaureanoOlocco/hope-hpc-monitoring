#include "alert_module.hpp"
#include "emergency_module.hpp"
#include <sys/ipc.h>
#include <sys/stat.h>
#include <sys/msg.h>
#include <mqueue.h>
#include <iostream>
#include <fcntl.h>
#include <thread>
#include <iomanip>
#include <rocksdb/db.h>
#include <condition_variable>
#include <mutex>
#include <csignal>
#define DB_PATH "../tmp/refuge_db"


void printInfectedData(const infected_data& data) {
    std::cout << "===== Información de Alerta =====" << std::endl;
    std::cout << std::left << std::setw(15) << "Mensaje Tipo:" << data.mesg_type << std::endl;
    std::cout << std::left << std::setw(15) << "Texto:" << data.mesg_text << std::endl;
    std::cout << std::left << std::setw(15) << "Entrada:" << data.entry << std::endl;
    std::cout << "=================================" << std::endl;
}

void processAlerts(infected_data* shared_infected_data, std::mutex* mtx, std::condition_variable* cv, bool* data_ready) {
    // Imprimir el ID del thread y un mensaje indicando que se están procesando alertas
    std::cout << "[*] Procesando Alertas, thread: " << std::this_thread::get_id() << std::endl;
    
    // Llamar al módulo de alertas
    AlertModule(*shared_infected_data, *mtx, *cv, *data_ready);
}

// void processEmergencies(emergency_data& data, std::mutex& mtx, std::condition_variable& cv, bool& emergency_ready) {
//     // Imprimir el ID del thread y un mensaje indicando que se están procesando emergencias
//     std::cout << "[*] Procesando Emergencias, thread: " << std::this_thread::get_id() << std::endl;
    
//     // Llamar al módulo de emergencias
//     EmergencyModule(data, mtx, cv, emergency_ready);
// }
void processEmergencies(emergency_data* shared_emergency_data, std::mutex* mtx, std::condition_variable* cv, bool* emergency_ready) {
    // Imprimir el ID del thread y un mensaje indicando que se están procesando emergencias
    std::cout << "[*] Procesando Emergencias, thread: " << std::this_thread::get_id() << std::endl;
    
    // Llamar al módulo de emergencias
    EmergencyModule(*shared_emergency_data, *mtx, *cv, *emergency_ready);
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
    std::cerr << "Updated alerts with entry: " << data.entry << std::endl;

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
    std::cerr << "Updated emergencies with timestamp: " << data.timestamp << " and message: " << data.message << std::endl;
}

int main() {
    // Inicializar recursos compartidos
    emergency_data shared_emergency_data;
    infected_data shared_infected_data;

    std::mutex mtx;
    std::condition_variable cv;
    bool data_ready = false;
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

    // Iniciar el hilo para procesar alertas
    std::thread alertModuleThread(processAlerts, &shared_infected_data, &mtx, &cv, &data_ready);
    alertModuleThread.detach(); // Hilo en segundo plano

    std::thread emergencyThread(processEmergencies, &shared_emergency_data, &mtx, &cv, &emergency_ready);
    emergencyThread.detach(); // Hilo en segundo plano


    // Bucle principal para manejar alertas
    // while (true) {
    //     std::unique_lock<std::mutex> lock(mtx);
    //     cv.wait(lock, [&data_ready] { return data_ready; }); // Esperar a que haya datos listos

    //     // Procesar la alerta
    //     handle_invasion(shared_infected_data, db, status);
    //     data_ready = false; // Preparar para nuevas alertas
    //     // Mostrar el resumen del estado
    //     std::string state_summary = show_state_summary(db, status);
    //     if (!state_summary.empty()) {
    //         std::cout << "State Summary:\n" << state_summary << std::endl;
    //     } else {
    //         std::cerr << "Failed to retrieve state summary." << std::endl;
    //     }
    // }

        while (true) {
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
        std::string state_summary = show_state_summary(db, status);
        if (!state_summary.empty()) {
            std::cout << "State Summary:\n" << state_summary << std::endl;
        } else {
            std::cerr << "Failed to retrieve state summary." << std::endl;
        }
    }


    // Cerrar la base de datos al finalizar
    delete db;

    return 0;
}
