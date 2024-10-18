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
#include "alert_module.hpp"
#include "cppSocket.hpp"
#include "emergency_module.hpp"
#include "supplies_module.hpp"
#include <algorithm>
#include <atomic>
#include <bcrypt.h>
#include <condition_variable>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <functional>
#include <httplib.h>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <rocksdb/db.h>
#include <string>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <vector>

#include "cannyEdgeFilter.hpp"
#include <zlib.h>

//#define IMAGE1_PATH      "../satelliteImages/test_img.tif"
#define IMAGE1_PATH "../satelliteImages/example.tif"
#define IMAGE1_OUT "../tmp/outImage1.jpg"
#define COMPRESSED1 "../tmp/compressed.zip"

// #include "rocksDbWrapper.hpp"
#define DB_PATH "../tmp/refuge_db"
#define USER_PREFIX "user_"

const std::string USER_PREFIX_STR(USER_PREFIX);

// Declaraciones de constantes
constexpr int PORTA = 8080;
constexpr int PORTB = 9090;

std::vector<int> client_sockets;
std::mutex sockets_mutex;
std::unordered_map<std::string, std::string> session_tokens;

void stop_server();

/**
 * @brief Genera un token de sesión aleatorio.
 *
 * Esta función genera un token de sesión de 32 caracteres en formato hexadecimal utilizando
 * un generador de números aleatorios. Cada carácter del token es un dígito hexadecimal (0-9, a-f).
 *
 * @return std::string El token de sesión generado.
 */
std::string generate_session_token();

/**
 * @brief Almacena un token de sesión asociado con un nombre de usuario.
 *
 * Esta función almacena un token de sesión en el mapa `session_tokens`, asociando el token
 * con el nombre de usuario proporcionado.
 *
 * @param username Nombre de usuario asociado con el token de sesión.
 * @param token Token de sesión a almacenar.
 */
void store_session_token(const std::string& username, const std::string& token);

/**
 * @brief Valida un token de sesión.
 *
 * Esta función verifica si un token de sesión proporcionado existe en el mapa `session_tokens`.
 * Si el token está presente, la función devuelve `true`. De lo contrario, devuelve `false`
 * y muestra un mensaje de error en la salida estándar.
 *
 * @param token Token de sesión a validar.
 * @return bool `true` si el token es válido, `false` en caso contrario.
 */
bool validate_session_token(const std::string& token);

/**
 * @brief Verifica las credenciales de un usuario.
 *
 * Esta función compara la contraseña proporcionada con la almacenada en la base de datos de RocksDB.
 * La contraseña almacenada se recupera de la base de datos utilizando el nombre de usuario proporcionado
 * como clave. La comparación se realiza utilizando el valor hash de la contraseña.
 *
 * @param db Puntero a la base de datos de RocksDB.
 * @param username Nombre de usuario cuya contraseña se verifica.
 * @param password Contraseña proporcionada para la verificación.
 * @return bool `true` si las credenciales son válidas, `false` en caso contrario.
 */
bool check_credentials(rocksdb::DB* db, const std::string& username, const std::string& password);

/**
 * @enum AddressFamily
 * @brief Enum para representar familias de direcciones IP.
 *
 * Define las constantes para las familias de direcciones IPv4 e IPv6.
 */
enum class AddressFamily
{
    IPV4, ///< Dirección IPv4
    IPV6  ///< Dirección IPv6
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
// void handle_client(int client_socket);
void handle_client(int client_socket, rocksdb::DB* db, rocksdb::Status status);
/**
 * @brief Procesa las conexiones del servidor.
 *
 * Acepta conexiones de clientes y crea hilos para manejarlas.
 *
 * @param server_socket El socket del servidor para aceptar conexiones.
 * @param address_family La familia de direcciones del servidor (IPv4 o IPv6).
 */
// void processServer(std::unique_ptr<IConnection>& connection, AddressFamily address_family, rocksdb::DB* db,
// rocksdb::Status status);
void processServer(int server_socket, AddressFamily address_family, rocksdb::DB* db, rocksdb::Status status);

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
void processEmergencies(emergency_data* shared_emergency_data, std::mutex* mtx, std::condition_variable* cv,
                        bool* emergency_ready);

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
// void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status, std::vector<int>&
// clients_socket) ;
void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status,
                      std::vector<int>& clients_socket, int server_socket);
/**
 * @brief Autentica al cliente basado en el nombre de usuario y la contraseña recibidos.
 *
 * Esta función recibe un nombre de usuario y una contraseña del cliente a través del socket, los valida usando una base
 * de datos RocksDB, y envía una respuesta al cliente indicando si la autenticación fue exitosa o no. Si la
 * autenticación falla, cierra el socket del cliente.
 *
 * @param client_socket El descriptor del socket del cliente desde el cual se reciben el nombre de usuario y la
 * contraseña.
 * @param db Puntero a la instancia de la base de datos RocksDB que se utiliza para verificar las credenciales del
 * cliente.
 *
 * @return int Código de retorno indicando el resultado de la autenticación:
 *         - 0 si la autenticación fue exitosa.
 *         - 1 si la autenticación falló o si hubo un error en la recepción de datos.
 *
 * @note La función asume que la función `check_credentials` se encarga de validar las credenciales del usuario. Los
 * mensajes de respuesta son enviados al cliente para confirmar la recepción de los datos y el resultado de la
 * autenticación.
 */
int authenticate_client(int client_socket, rocksdb::DB* db);

void image_processing();
void compressImage(const std::string& image_path, const std::string& output_path);
void handle_images(int client_socket);
/**
 * @class ClientGuard
 * @brief Clase de utilidad para manejar el cierre de un socket de cliente y la eliminación
 *        del socket del vector de sockets. Utiliza RAII para asegurar que los recursos
 *        se liberen correctamente.
 *
 * La clase `ClientGuard` se asegura de que, cuando un objeto de esta clase sale de su
 * alcance, el socket de cliente asociado se cierra y se elimina del vector de `client_sockets`.
 * Esto es útil para manejar situaciones donde el manejo de excepciones o retornos prematuros
 * podría resultar en fugas de recursos o dejar sockets abiertos.
 */
class ClientGuard
{
  private:
    int client_socket; ///< Descriptor de archivo del socket del cliente

  public:
    /**
     * @brief Constructor que inicializa el guardián con un socket de cliente.
     * @param socket Descriptor de archivo del socket del cliente a manejar.
     */
    ClientGuard(int socket) : client_socket(socket)
    {
    }

    /**
     * @brief Destructor que cierra el socket del cliente y lo elimina del vector.
     *
     * Este destructor asegura que el socket de cliente sea cerrado y eliminado
     * del vector `client_sockets` cuando el objeto `ClientGuard` sale de su alcance.
     */
    ~ClientGuard()
    {
        // Cerrar el socket del cliente
        if (client_socket != -1)
        {
            close(client_socket);
        }

        // Eliminar el socket del vector de sockets
        std::lock_guard<std::mutex> lock(sockets_mutex);
        auto it = std::remove(client_sockets.begin(), client_sockets.end(), client_socket);
        if (it != client_sockets.end())
        {
            client_sockets.erase(it, client_sockets.end());
        }
    }
};

#endif // SERVER_HPP
