#ifndef SUPPLIES_DATA_MODULE_HPP
#define SUPPLIES_DATA_MODULE_HPP

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <csignal>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ctime>
#include <netinet/in.h>
#include <sys/file.h>
#include <sys/msg.h>
#include <arpa/inet.h>
#include <sstream>
#include "nlohmann/json.hpp"
#include <rocksdb/db.h>

#define LOG_ERROR_MSG "Error al abrir el archivo de registro.\n"
#define BUFFER_SIZE 1024

/**
 * @brief Estructura que representa una alerta.
 */
struct alert_struct {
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

void update_supplies(int client_sock, rocksdb::DB* db, rocksdb::Status status);
#endif // SUPPLIES_DATA_MODULE_HPP
