#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <stdexcept>
#include <thread>
#include <termios.h>
#include <limits>
#include <poll.h>
#include <fstream>
#include <string_view>
#include <cstring>
#include <vector>
#include <zlib.h>

#define MAX 1024


constexpr int PORT = 8080; // Same port as defined in the server
constexpr size_t BUFFER_SIZE = 4096;
const std::string COMPRESSED_RECV = "../tmp/receivedClient.zip";
const std::string RECEIVED_IMAGE =  "../tmp/receivedImage.jpg";

/**
 * @brief Recibe un mensaje del servidor a través del socket.
 * 
 * @param client_socket El descriptor del socket del cliente.
 * @return std::string El mensaje recibido del servidor.
 */
std::string receive_message(int client_socket);

/**
 * @brief Solicita y oculta la entrada de la contraseña del usuario.
 * 
 * @return std::string La contraseña ingresada por el usuario.
 */
std::string get_password();

/**
 * @brief Maneja el proceso de autenticación del usuario con el servidor.
 * 
 * Solicita al usuario su nombre de usuario y contraseña, los envía al servidor y maneja la respuesta del servidor.
 * 
 * @param client_socket El descriptor del socket del cliente.
 * @return int Código de estado: 0 si la autenticación es exitosa, -1 si falla.
 */
int logUser(int client_socket);

/**
 * @brief Envía suministros al servidor.
 * 
 * Solicita nuevos suministros al usuario y los envía al servidor. Luego, recibe y muestra la respuesta del servidor.
 * 
 * @param client_socket El descriptor del socket del cliente.
 */
void send_supplies(int client_socket);

bool decompress_file(const std::string& input_path_zip, const std::string& output_path_jpg);
bool receive_compressed_file(int client_socket);

/**
 * @brief Muestra el menú al usuario y maneja sus opciones.
 * 
 * Permite al usuario seleccionar opciones del menú y realiza las acciones correspondientes, como enviar suministros o cerrar la conexión.
 * 
 * @param client_socket El descriptor del socket del cliente.
 * @param menu_str El texto del menú recibido del servidor.
 */
void menu(int client_socket, const std::string& menu_str);

#endif // CLIENT_HPP