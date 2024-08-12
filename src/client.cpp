#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

constexpr int PORT = 8080; // Same port as defined in the server

int main() {
    // Crear socket
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        std::cerr << "Error al crear el socket\n";
        return 1;
    }

    // Configurar la dirección del servidor
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Conectar al servidor
    if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Error al conectar con el servidor\n";
        close(client_socket);
        return 1;
    }

    // Enviar datos al servidor
    const char* message = "Hello, Server!";
    send(client_socket, message, strlen(message), 0);

    // Recibir respuesta del servidor
    char buffer[1024] = {0};
    ssize_t bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';  // Asegurar que la cadena esté terminada
        std::cout << "Server response: " << buffer << std::endl;
    } else {
        std::cerr << "Error al recibir datos del servidor\n";
    }

    for(;;){}

    // Cerrar el socket
    close(client_socket);

    return 0;
}
