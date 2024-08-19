/**
 * @file server.hpp
 * @brief Declaración de funciones y estructuras para el servidor.
 * 
 * Este archivo contiene las declaraciones de funciones y estructuras necesarias para
 * configurar y manejar el servidor, incluyendo la gestión de conexiones de clientes, 
 * procesamiento de alertas y emergencias, y manejo del servidor HTTP.
 */

#ifndef SERVER_HPP
#define SERVER_HPP
#include "cppSocket.hpp"
#include "alert_module.hpp"
//#include "emergency_module.hpp"
#include "supplies_module.hpp"
#include <sys/ipc.h>
#include <sys/stat.h>
#include <sys/msg.h>
#include <iostream>
#include <fcntl.h>
#include <thread>
#include <iomanip>
#include <rocksdb/db.h>
#include <condition_variable>
#include <mutex>
#include <fstream>
#include <functional>
#include <string>
#include <cstring>
#include <vector>
#include <algorithm>
#include <unistd.h>
#include <csignal>
#include <httplib.h>
#include <atomic>
// #include "rocksDbWrapper.hpp"
#define DB_PATH "../tmp/refuge_db"
#define USER_PREFIX "user_"

const std::string USER_PREFIX_STR(USER_PREFIX);

// Declaraciones de constantes
constexpr int PORTA = 8080;
constexpr int PORTB = 9090;


std::vector<int> client_sockets;
std::mutex sockets_mutex;

std::size_t hash_password(const std::string& password);
bool check_credentials(rocksdb::DB* db, const std::string& username, const std::string& password);

/** 
 * @enum AddressFamily
 * @brief Enum para representar familias de direcciones IP.
 * 
 * Define las constantes para las familias de direcciones IPv4 e IPv6.
 */
enum class AddressFamily {
    IPV4,  ///< Dirección IPv4
    IPV6   ///< Dirección IPv6
};

/** 
 * @struct infected_data
 * @brief Estructura para almacenar datos de alerta.
 * 
 * Contiene información relacionada con alertas, como el tipo de mensaje,
 * el texto del mensaje y el estado de alerta.
 */

/**
 * @brief Imprime los sockets de cliente actuales.
 */
void print_client_sockets();

/**
 * @brief Agrega un socket de cliente al vector de sockets.
 * 
 * @param socket El socket del cliente a agregar.
 */
void add_client_socket(int socket);

/**
 * @brief Elimina un socket de cliente del vector de sockets.
 * 
 * @param socket El socket del cliente a eliminar.
 */
void remove_client_socket(int socket);

/**
 * @brief Maneja la conexión de un cliente.
 * 
 * Recibe datos del cliente, envía una respuesta y cierra el socket.
 * 
 * @param client_socket El socket del cliente a manejar.
 */
void handle_client(int client_socket);

/**
 * @brief Crea y configura un socket de servidor.
 * 
 * @param family La familia de direcciones (AF_INET para IPv4, AF_INET6 para IPv6).
 * @param port El puerto en el que el servidor escuchará las conexiones.
 * @return El descriptor del socket del servidor.
 */
int create_server_socket(int family, int port);

/**
 * @brief Procesa las conexiones del servidor.
 * 
 * Acepta conexiones de clientes y crea hilos para manejarlas.
 * 
 * @param server_socket El socket del servidor para aceptar conexiones.
 * @param address_family La familia de direcciones del servidor (IPv4 o IPv6).
 */
void processServer(int server_socket, AddressFamily address_family);

/**
 * @brief Procesa alertas.
 * 
 * Llama al módulo de alertas y maneja los datos compartidos de alertas.
 * 
 * @param shared_infected_data Datos de alerta compartidos.
 * @param mtx Mutex para sincronización.
 * @param cv Variable de condición para la sincronización.
 * @param data_ready Indicador de que los datos están listos.
 */
void processAlerts(infected_data* shared_infected_data, std::mutex* mtx, std::condition_variable* cv, bool* data_ready);

/**
 * @brief Procesa emergencias.
 * 
 * Llama al módulo de emergencias y maneja los datos compartidos de emergencias.
 * 
 * @param shared_emergency_data Datos de emergencia compartidos.
 * @param mtx Mutex para sincronización.
 * @param cv Variable de condición para la sincronización.
 * @param emergency_ready Indicador de que los datos de emergencia están listos.
 */
void processEmergencies(emergency_data* shared_emergency_data, std::mutex* mtx, std::condition_variable* cv, bool* emergency_ready);

/**
 * @brief Procesa el servidor HTTP.
 * 
 * Configura y maneja un servidor HTTP simple utilizando la biblioteca httplib.
 * 
 * @param db Puntero a la base de datos RocksDB.
 */
void processHTTPServer(rocksdb::DB* db, rocksdb::Status status);

/**
 * @brief Maneja una alerta de invasión.
 * 
 * Actualiza los datos de alerta en la base de datos RocksDB.
 * 
 * @param data Datos de alerta.
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos.
 */
void handle_invasion(const infected_data& data, rocksdb::DB* db, rocksdb::Status& status);

/**
 * @brief Maneja una emergencia.
 * 
 * Actualiza los datos de emergencia en la base de datos RocksDB.
 * 
 * @param data Datos de emergencia.
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos.
 */
void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status);

#endif // SERVER_HPP
