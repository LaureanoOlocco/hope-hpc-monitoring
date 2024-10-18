#ifndef ALERT_MODULE_HPP
#define ALERT_MODULE_HPP

#include <string>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/msg.h>
#include <ctime>
#include <fstream>
#include <cctype>
#include <random>
#include <thread>
#include <chrono>
#include <cerrno>
#include <iomanip>
#include <atomic>
#include <sstream> 
#include <condition_variable>
#include <mutex>


/**
 * @brief Temperatura mínima permitida para el monitoreo
 * @details Define el límite inferior del rango de temperaturas generadas aleatoriamente
 */
constexpr float MIN_TEMPERATURE = 35.0f;

/**
 * @brief Temperatura máxima permitida para el monitoreo
 * @details Define el límite superior del rango de temperaturas generadas aleatoriamente
 */
constexpr float MAX_TEMPERATURE = 40.1f;

/**
 * @brief Umbral de temperatura para generar alertas
 * @details Temperaturas por encima de este valor activarán el sistema de alertas
 */
constexpr float NONPERMIT_TEMPERATURE = 38.0f;

/**
 * @brief Tamaño máximo del buffer para mensajes de registro
 * @details Limita la longitud de los mensajes en el sistema de logging
 */
constexpr int CHECKIN_SIZE = 256;


/**
 * @struct infected_data
 * @brief Estructura para almacenar datos de infección.
 * 
 * Esta estructura se utiliza para enviar mensajes a través de colas de mensajes.
 */
struct infected_data {
    //long mesg_type;      ///< Tipo de mensaje.
    std::string mesg_text; ///< Texto del mensaje, incluye timestamp, dirección y temperatura.
    std::string entry;     ///< Entrada transformada con "_entry" añadido al final.
    bool alert_generated;
};


// Funciones
/**
 * @brief Módulo de alerta principal.
 * 
 * Esta función ejecuta un bucle infinito que genera temperaturas aleatorias,
 * registra las temperaturas en un archivo y envía un mensaje a través de una
 * cola de mensajes si la temperatura supera un umbral no permitido.
 * 
 * @param msgid ID de la cola de mensajes.
 * @return 0 si se ejecuta correctamente, 1 si hay un error al abrir el archivo.
 */
void AlertModule(infected_data& infected, std::mutex& mtx, std::condition_variable& cv, bool& data_ready);

/**
 * @brief Obtiene la marca de tiempo actual.
 * 
 * @return Una cadena de texto con la marca de tiempo actual en formato "YYYY-MM-DD HH:MM:SS".
 */
std::string getTimestamp();

/**
 * @brief Transforma una cadena a minúsculas y agrega "_entry" al final.
 * 
 * @param entrada La cadena de texto a transformar.
 * @return La cadena de texto transformada.
 */
std::string getEntry(const std::string& entrada);

/**
 * @brief Devuelve un texto de entrada aleatorio.
 * 
 * @return Una de las siguientes cadenas de texto: "SOUTH", "EAST", "WEST", "NORTH".
 */
std::string random_entry_text();

/**
 * @brief Genera un número aleatorio en el rango [0, 3].
 * 
 * Esta función utiliza un generador de números aleatorios con una distribución 
 * uniforme para devolver un número entero en el rango de 0 a 3, inclusive.
 * La función usa una semilla obtenida del hardware para garantizar que las secuencias 
 * de números aleatorios sean únicas entre ejecuciones.
 * 
 * @return int Un número entero aleatorio en el rango [0, 3].
 * 
 * @note
 * - La función usa variables estáticas para asegurar que el generador de números 
 *   aleatorios y la distribución se inicialicen una sola vez, lo que hace que las 
 *   llamadas posteriores a la función sean eficientes.
 * - `std::random_device` se utiliza para obtener una semilla aleatoria del hardware, 
 *   y `std::mt19937` es el motor de números aleatorios basado en el Mersenne Twister.
 * 
 * @example
 * int num = random_entry_number();
 * // num contendrá un valor aleatorio entre 0 y 3.
 */
int random_entry_number();
#endif // ALERT_MODULE_HPP
