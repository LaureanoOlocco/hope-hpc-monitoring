#include "alert_module.hpp"
#include <sys/ipc.h>
#include <sys/msg.h>
#include <iostream>
#include <thread>

// Función que se ejecutará en el thread
void processAlerts(int msgid) {
    // Imprimir el ID del thread y un mensaje indicando que se están procesando alertas
    std::cout << "[*] Procesando Alertas, thread: " << std::this_thread::get_id() << std::endl;
    
    // Llamar al módulo de alertas
    AlertModule(msgid);
}

int main() {
    // Generar una clave única para la cola de mensajes
    key_t key = ftok("progfile", 65);

    // Crear la cola de mensajes con permisos de lectura y escritura
    int msgid = msgget(key, 0666 | IPC_CREAT);
    if (msgid == -1) {
        std::cerr << "Error al crear la cola de mensajes." << std::endl;
        return 1;
    }

    // Crear un thread para ejecutar la función processAlerts
    std::thread alertThread(processAlerts, msgid);

    // Esperar a que el thread termine su ejecución
    alertThread.join();

    // Eliminar la cola de mensajes después de que el thread termine
    msgctl(msgid, IPC_RMID, nullptr);

    return 0;
}
