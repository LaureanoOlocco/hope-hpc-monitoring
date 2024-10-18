#ifndef SUPPLIES_DATA_MODULE_HPP
#define SUPPLIES_DATA_MODULE_HPP

#include "nlohmann/json.hpp"
#include <arpa/inet.h>
#include <csignal>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <rocksdb/db.h>
#include <sstream>
#include <string>
#include <sys/file.h>
#include <sys/msg.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/**
 * @brief Mensaje de error estándar para fallos en el archivo de registro
 */
#define LOG_ERROR_MSG "Error al abrir el archivo de registro.\n"

/**
 * @brief Tamaño del buffer para operaciones de entrada/salida
 * @details Define el tamaño máximo del buffer utilizado para operaciones de lectura y escritura
 */
#define BUFFER_SIZE 1024

/**
 * @brief Estructura que representa una alerta.
 */
struct alert_struct
{
    long mesg_type;
    char mesg_text[BUFFER_SIZE];
    char entry[BUFFER_SIZE];
    char json_string[BUFFER_SIZE];
    char ip_addr[BUFFER_SIZE];
    int flag;
};

/**
 * @brief Actualiza los suministros en el resumen del estado del refugio.
 *
 * La función recibe un string que contiene los suministros a actualizar y
 * el estado actual del resumen del refugio, y modifica este estado.
 *
 * @param entry El string con los suministros a actualizar.
 * @param db El objeto de la base de datos.
 * @return El estado actualizado del resumen del refugio.
 */
void modify_supplies(rocksdb::DB* db, const std::string& entry);

/**
 * @brief Crea el resumen inicial del estado del refugio, incluyendo alertas, suministros y emergencias.
 *
 * @param db El objeto de la base de datos.
 */
void create_state_summary(rocksdb::DB* db);

/**
 * @brief Muestra el resumen actual del estado del refugio.
 *
 * @param db El objeto de la base de datos.
 * @param status El estado de la base de datos.
 * @return El resumen actual del estado del refugio en formato JSON.
 */
std::string show_state_summary(rocksdb::DB* db, rocksdb::Status status);

/**
 * @brief Modifica las alertas en la base de datos.
 *
 * Esta función actualiza la base de datos con la información de alerta proporcionada
 * en la entrada.
 *
 * @param db El objeto de la base de datos.
 * @param entry El string que contiene la información de alerta a modificar.
 */
void modify_alerts(rocksdb::DB* db, const std::string& entry);

/**
 * @brief Modifica las emergencias en la base de datos.
 *
 * Esta función actualiza la base de datos con la información de emergencia proporcionada,
 * incluyendo la marca de tiempo y el mensaje de emergencia.
 *
 * @param db El objeto de la base de datos.
 * @param timestamp La marca de tiempo de la emergencia.
 * @param emergencyMessage El mensaje de la emergencia.
 */
void modify_emergencies(rocksdb::DB* db, const std::string& timestamp, const std::string& emergencyMessage);

/**
 * @brief Actualiza los suministros en la base de datos y comunica el resultado al cliente.
 *
 * Esta función recibe un mensaje del cliente a través del socket, que contiene la información de los suministros.
 * Luego, actualiza la base de datos RocksDB con esta información y envía una respuesta al cliente indicando el éxito o
 * el fracaso de la operación.
 *
 * @param client_socket El descriptor del socket del cliente desde el cual se recibe el mensaje.
 * @param db Puntero a la instancia de la base de datos RocksDB que se utilizará para actualizar los suministros.
 * @param status El estado de la operación de la base de datos (en este contexto, este parámetro no se utiliza
 * directamente dentro de la función, pero puede ser útil para la implementación futura o para la validación).
 *
 * @throws std::exception Si ocurre un error al intentar actualizar los suministros en la base de datos, se captura la
 * excepción y se envía un mensaje de error al cliente.
 *
 * @note La función asume que la función `modify_supplies` se encarga de los detalles de la actualización en la base de
 * datos. El tamaño del buffer para recibir datos del cliente está determinado por `BUFFER_SIZE`.
 */
void update_supplies(int client_socket, rocksdb::DB* db, rocksdb::Status status);

#endif // SUPPLIES_DATA_MODULE_HPP
