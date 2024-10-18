#ifndef EMERGENCY_MODULE_HPP
#define EMERGENCY_MODULE_HPP

#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <cstring>
#include <mutex>
#include <condition_variable>
#include <random>
#include <thread>
#include <chrono>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <algorithm>


/**
 * @brief Mutex para sincronización de operaciones de registro
 * @details Protege el acceso concurrente a los archivos de registro
 */
std::mutex log_mutex;

/**
 * @brief Estructura para almacenar información de emergencias
 */
struct emergency_data {
    /** @brief Marca temporal del evento de emergencia */
    std::string timestamp;
    
    /** @brief Descripción detallada de la emergencia */
    std::string message;
};

/**
 * @brief Obtiene el timestamp actual en formato de cadena.
 * 
 * @return std::string Representación del timestamp actual en formato "YYYY-MM-DD HH:MM:SS".
 */
std::string getTimestamp();

/**
 * @brief Obtiene la dirección IP del cliente en formato de cadena.
 * 
 * @param clientAddr Estructura sockaddr_storage que contiene la dirección del cliente.
 * @param ipstr Buffer de caracteres donde se almacenará la dirección IP convertida a cadena.
 * 
 * Esta función soporta tanto direcciones IPv4 como IPv6.
 */
void get_ip(const struct sockaddr_storage& clientAddr, char* ipstr);

/**
 * @brief Registra eventos en un archivo de log.
 * 
 * @param clientAddr Estructura sockaddr_storage que contiene la dirección del cliente.
 * @param eventType Tipo de evento a registrar en el log (por ejemplo, "Conexión", "Error").
 * 
 * Esta función abre el archivo de log "refuge.log" en modo append y registra el timestamp, 
 * tipo de evento y la dirección IP del cliente.
 */
void log_events(const struct sockaddr_storage& clientAddr, const std::string& eventType);


/**
 * @brief Logs an alert related to a possible infection.
 *
 * This function logs an alert message indicating a possible infection in a specific entry.
 * The message includes the current timestamp and the entry. The entry string is transformed
 * to uppercase before being logged.
 *
 * @param entry A string representing the entry where the possible infection occurred.
 *              The entry string will be transformed to uppercase in the log.
 *
 * @note This function uses a mutex to ensure thread-safe access to the log file.
 */

void log_alert(const std::string& entry);

/**
 * @brief Logs an emergency event.
 *
 * This function logs a general emergency event message with the current timestamp.
 * It writes a predefined message indicating a server failure and that an emergency
 * notification was sent to all connected clients.
 *
 * @note This function uses a mutex to ensure thread-safe access to the log file.
 */
void log_emergency();

/**
 * @brief Módulo de manejo de emergencias que genera alertas aleatorias de emergencia.
 * 
 * @param data Estructura emergency_data que almacena el timestamp y mensaje de la emergencia.
 * @param mtx Mutex para proteger el acceso a los datos compartidos.
 * @param cv Condition variable para notificar al hilo principal sobre la emergencia.
 * @param emergency_ready Bandera que indica si hay una emergencia lista.
 * 
 * Esta función genera un mensaje de emergencia en intervalos de tiempo aleatorios, 
 * actualiza el timestamp y el mensaje de emergencia, y notifica al hilo principal 
 * que una emergencia está lista para ser manejada.
 */
void EmergencyModule(emergency_data& data, std::mutex& mtx, std::condition_variable& cv, bool& emergency_ready);

#endif // MY_FUNCTIONS_HPP

