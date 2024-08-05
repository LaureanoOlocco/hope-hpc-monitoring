#ifndef EMERGENCY_MODULE_HPP
#define EMERGENCY_MODULE_HPP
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
/**
 * This function updates the alerts item in the state summary
 * The funcion recieves a char* string paramether with the alerts to update
 * and a char* current_state with the current state of the refuge summary
 * This current_state is the one that is going to be modified
 *
 * @brief Update the alerts
 * @param entry The string with the alerts to update
 * @param db The database object
 * @return The updated state of the refuge summary
 */
void modify_alerts(rocksdb::DB* db, const std::string& entry);

void modify_emergencies(rocksdb::DB* db, const std::string& timestamp, const std::string& emergencyMessage);

void create_state_summary(rocksdb::DB* db);

std::string show_state_summary(rocksdb::DB* db, rocksdb::Status status);
#endif // EMERGENCY_MODULE_HPP