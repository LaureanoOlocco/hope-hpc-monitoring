#ifndef ALERT_MODULE_HPP
#define ALERT_MODULE_HPP

#include <string>
#include <iostream>
#include <cstdlib>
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

// Constantes
/// La temperatura mínima generada aleatoriamente.
constexpr float MIN_TEMPERATURE = 35.0f;
/// La temperatura máxima generada aleatoriamente.
constexpr float MAX_TEMPERATURE = 40.1f;
/// La temperatura por encima de la cual se considera una alerta.
constexpr float NONPERMIT_TEMPERATURE = 38.0f;
/// El tamaño máximo del mensaje de registro.
constexpr int CHECKIN_SIZE = 256;

// Estructura de datos infectados
/**
 * @struct infected_data
 * @brief Estructura para almacenar datos de infección.
 * 
 * Esta estructura se utiliza para enviar mensajes a través de colas de mensajes.
 */
struct infected_data {
    long mesg_type; ///< Tipo de mensaje.
    char mesg_text[CHECKIN_SIZE]; ///< Texto del mensaje, incluye timestamp, dirección y temperatura.
    char entry[CHECKIN_SIZE]; ///< Entrada transformada con "_entry" añadido al final.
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
int AlertModule(int msgid);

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

#endif // ALERT_MODULE_HPP
