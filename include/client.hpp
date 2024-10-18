/**
 * @file client.hpp
 * @brief Implementación del cliente para el sistema de gestión de refugios
 */

#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <netinet/in.h>
#include <poll.h>
#include <stdexcept>
#include <string_view>
#include <sys/socket.h>
#include <termios.h>
#include <thread>
#include <unistd.h>
#include <vector>
#include <zlib.h>

/**
 * @brief Tamaño máximo del buffer para operaciones de red
 */
#define MAX 1024

/**
 * @brief Puerto de conexión al servidor
 */
constexpr int PORT = 8080;

/**
 * @brief Tamaño del buffer para transferencia de datos
 */
constexpr size_t BUFFER_SIZE = 4096;

/**
 * @brief Ruta del archivo comprimido recibido
 */
const std::string COMPRESSED_RECV = "../tmp/receivedClient.zip";

/**
 * @brief Ruta de la imagen recibida
 */
const std::string RECEIVED_IMAGE = "../tmp/receivedImage.jpg";

// Funciones ya documentadas anteriormente
std::string receive_message(int client_socket);
std::string get_password();
int logUser(int client_socket);
void send_supplies(int client_socket);

/**
 * @brief Descomprime un archivo ZIP a formato JPG
 * 
 * @param input_path_zip Ruta del archivo ZIP de entrada
 * @param output_path_jpg Ruta del archivo JPG de salida
 * @return bool true si la descompresión fue exitosa, false en caso contrario
 */
bool decompress_file(const std::string& input_path_zip, const std::string& output_path_jpg);

/**
 * @brief Recibe un archivo comprimido desde el servidor
 * 
 * @param client_socket El descriptor del socket del cliente
 * @return bool true si la recepción fue exitosa, false en caso contrario
 */
bool receive_compressed_file(int client_socket);

/**
 * @brief Gestiona la interacción del usuario con el menú
 * 
 * @param client_socket El descriptor del socket del cliente
 * @param menu_str Cadena que contiene las opciones del menú
 */
void menu(int client_socket, const std::string& menu_str);

#endif // CLIENT_HPP
