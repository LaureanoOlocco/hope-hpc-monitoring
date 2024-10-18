/**
 * @file server.hpp
 * @brief Declaración de funciones y estructuras para el servidor.
 *
 * Este archivo contiene las declaraciones de funciones y estructuras necesarias para
 * configurar y manejar el servidor, incluyendo la gestión de conexiones de clientes,
 * procesamiento de alertas y emergencias, manejo del servidor HTTP, y procesamiento de imágenes.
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

/**
 * @brief Ruta al archivo de imagen satelital de ejemplo
 */
#define IMAGE1_PATH "../satelliteImages/example.tif"

/**
 * @brief Ruta de salida para la imagen procesada
 */
#define IMAGE1_OUT "../tmp/outImage1.jpg"

/**
 * @brief Ruta al archivo comprimido resultante
 */
#define COMPRESSED1 "../tmp/compressed.zip"

/**
 * @brief Ruta base a la base de datos
 */
#define DB_PATH "../tmp/refuge_db"

/**
 * @brief Prefijo para identificadores de usuario
 */
#define USER_PREFIX "user_"

/**
 * @brief Versión string del prefijo de usuario
 */
const std::string USER_PREFIX_STR(USER_PREFIX);

/**
 * @brief Puerto principal de escucha del servidor
 */
constexpr int PORTA = 8080;

/**
 * @brief Puerto secundario de escucha del servidor
 */
constexpr int PORTB = 9090;

/**
 * @brief Vector que almacena los sockets de clientes conectados
 */
std::vector<int> client_sockets;

/**
 * @brief Mutex para sincronización de acceso a client_sockets
 */
std::mutex sockets_mutex;

/**
 * @brief Mapa que almacena tokens de sesión de usuarios
 * @details Relaciona identificadores de usuario con sus tokens de sesión
 */
std::unordered_map<std::string, std::string> session_tokens;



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
 * @brief Imprime los sockets de cliente actuales.
 *
 * Esta función muestra en la salida estándar los descriptores de socket de los clientes conectados.
 */
void print_client_sockets();

/**
 * @brief Agrega un socket de cliente al vector de sockets.
 *
 * Esta función agrega el descriptor de socket del cliente al vector `client_sockets`
 * y sincroniza el acceso con un mutex.
 *
 * @param socket El socket del cliente a agregar.
 */
void add_client_socket(int socket);

/**
 * @brief Elimina un socket de cliente del vector de sockets.
 *
 * Esta función elimina el descriptor de socket del cliente del vector `client_sockets`
 * y sincroniza el acceso con un mutex.
 *
 * @param socket El socket del cliente a eliminar.
 */
void remove_client_socket(int socket);

/**
 * @brief Maneja la conexión de un cliente.
 *
 * Esta función recibe datos del cliente, los procesa, y envía una respuesta. Posteriormente, cierra el socket.
 * También actualiza la base de datos RocksDB según sea necesario.
 *
 * @param client_socket El socket del cliente a manejar.
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos RocksDB.
 */
void handle_client(int client_socket, rocksdb::DB* db, rocksdb::Status status);

/**
 * @brief Procesa las conexiones del servidor.
 *
 * Acepta conexiones de clientes y crea hilos para manejarlas. Define la familia de direcciones IPv4 o IPv6.
 *
 * @param server_socket El socket del servidor para aceptar conexiones.
 * @param address_family La familia de direcciones del servidor (IPv4 o IPv6).
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos RocksDB.
 */
void processServer(int server_socket, AddressFamily address_family, rocksdb::DB* db, rocksdb::Status status);

/**
 * @brief Procesa alertas.
 *
 * Esta función se encarga de manejar alertas utilizando los datos compartidos de alerta
 * entre hilos y sincroniza el acceso con un mutex y una variable de condición.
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
 * Maneja el procesamiento de emergencias de manera similar al procesamiento de alertas,
 * sincronizando el acceso a los datos compartidos.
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
 * Configura y maneja un servidor HTTP utilizando la biblioteca httplib, sirviendo varias rutas
 * para mostrar información sobre el estado del refugio y modificar suministros.
 *
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos RocksDB.
 */
void processHTTPServer(rocksdb::DB* db, rocksdb::Status status);

/**
 * @brief Maneja una alerta de invasión.
 *
 * Actualiza los datos de alerta en la base de datos RocksDB cuando ocurre una invasión.
 *
 * @param data Datos de alerta.
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos.
 */
void handle_invasion(const infected_data& data, rocksdb::DB* db, rocksdb::Status& status);

/**
 * @brief Maneja una emergencia.
 *
 * Actualiza los datos de emergencia en la base de datos RocksDB y notifica a los clientes conectados.
 *
 * @param data Datos de emergencia.
 * @param db Puntero a la base de datos RocksDB.
 * @param status Estado de la base de datos.
 * @param clients_socket Vector con los descriptores de socket de los clientes conectados.
 * @param server_socket Socket del servidor para enviar notificaciones.
 */
void handle_emergency(const emergency_data& data, rocksdb::DB* db, rocksdb::Status& status,
                      std::vector<int>& clients_socket, int server_socket);

/**
 * @brief Autentica al cliente basado en el nombre de usuario y la contraseña recibidos.
 *
 * Esta función recibe un nombre de usuario y una contraseña del cliente a través del socket, los valida usando una base
 * de datos RocksDB, y envía una respuesta al cliente indicando si la autenticación fue exitosa o no.
 *
 * @param client_socket El descriptor del socket del cliente desde el cual se reciben el nombre de usuario y la
 * contraseña.
 * @param db Puntero a la instancia de la base de datos RocksDB que se utiliza para verificar las credenciales del
 * cliente.
 * @return int Código de retorno indicando el resultado de la autenticación:
 *         - 0 si la autenticación fue exitosa.
 *         - 1 si la autenticación falló o si hubo un error en la recepción de datos.
 */
int authenticate_client(int client_socket, rocksdb::DB* db);

/**
 * @brief Realiza el procesamiento de imágenes.
 *
 * Esta función se encarga de realizar todas las tareas relacionadas con el procesamiento
 * de imágenes, como la lectura, modificación, y almacenamiento de imágenes.
 */
void image_processing();

/**
 * @brief Comprime una imagen y guarda el archivo comprimido en la ruta especificada.
 * 
 * Esta función toma una imagen desde la ruta dada y genera una versión comprimida de la misma
 * en la ruta de salida especificada.
 * 
 * @param image_path Ruta de la imagen que se va a comprimir.
 * @param output_path Ruta donde se guardará la imagen comprimida.
 */
void compressImage(const std::string& image_path, const std::string& output_path);

/**
 * @brief Maneja el envío y procesamiento de imágenes para un cliente conectado.
 *
 * Esta función recibe el socket de un cliente, realiza las tareas relacionadas con
 * el procesamiento de imágenes y se asegura de que las imágenes sean enviadas correctamente
 * de vuelta al cliente si es necesario.
 * 
 * @param client_socket El socket del cliente con el que se está trabajando.
 */
void handle_images(int client_socket);

/**
 * @class ClientGuard
 * @brief Clase de utilidad para manejar el cierre de un socket de cliente y la eliminación
 *        del socket del vector de sockets. Utiliza RAII para asegurar que los recursos
 *        se liberen correctamente.
 *
 * La clase ClientGuard se asegura de que, cuando un objeto de esta clase sale de su
 * alcance, el socket de cliente asociado se cierra y se elimina del vector de client_sockets.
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
     * del vector client_sockets cuando el objeto ClientGuard sale de su alcance.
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

