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
#include <sstream>  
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

/**
 * @brief Receives a message from the server.
 *
 * This function reads a message from the server using the provided client socket and returns
 * it as a std::string. The message is printed in a formatted style before being returned.
 *
 * @param client_socket The client socket file descriptor.
 * @return std::string The message received from the server. Returns an empty string if an error occurs.
 *
 */
std::string receive_message(int client_socket);

/**
 * @brief Reads a password from the user input without echoing it to the console.
 *
 * This function disables input echoing to allow secure password input. It restores
 * the original terminal settings after the password is entered.
 *
 * @return std::string The password entered by the user.
 */

std::string get_password();

/**
 * @brief Logs a user into the system by sending a username and password to the server.
 *
 * The function prompts the user for their username and password, sends them to the server, and
 * receives responses. If the login is successful, the function returns 0. If the user types 'fin'
 * or the login fails, the function returns -1.
 *
 * @param client_socket The client socket file descriptor used for communication with the server.
 * @return int 0 on success, -1 on failure or when the user types 'fin'.
 */
int logUser(int client_socket);

/**
 * @brief Sends new supplies data to the server.
 *
 * This function prompts the user for supplies information, which is then sent to the server.
 * It also receives and displays the server's response. If the user types 'fin', the function
 * will exit without sending any data.
 *
 * @param client_socket The client socket file descriptor used for communication with the server.
 */
void send_supplies(int client_socket);

/**
 * @brief Handles incoming messages from the server.
 *
 * This function continuously listens for messages from the server on the given client socket.
 * If a message is received, it is printed to the console. If the server disconnects, the client
 * will also close the socket and exit.
 *
 * @param client_socket The client socket file descriptor used for communication with the server.
 */
void handle_server_messages(int client_socket);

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
