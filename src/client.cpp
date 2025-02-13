#include "client.hpp"

void handle_server_messages(int client_socket)
{
    char input[MAX];
    while (true)
    {
        ssize_t n = recv(client_socket, input, sizeof(input) - 1, MSG_DONTWAIT);

        if (n < 0)
        {
            // Error en la recepción, ignorar temporalmente
            continue;
        }
        else if (n == 0)
        {
            // El servidor se desconectó
            std::cout << "\nServer Disconnected\n";
            close(client_socket);
            exit(EXIT_FAILURE);
        }

        input[n] = '\0'; // Asegura que el buffer esté terminado en nulo
        std::cout << "\n" << input << "\n";
        memset(input, 0, sizeof(input)); // Limpia el buffer
    }
}

std::string receive_message(int client_socket)
{
    char buffer[MAX] = {0};
    ssize_t valread = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

    // Verifica si la recepción fue exitosa
    if (valread > 0)
    {
        buffer[valread] = '\0'; // Asegura que el buffer esté terminado en nulo
        std::string message(buffer);

        // Imprime el mensaje de forma formateada
        std::cout << "\n========================== Refuge Server ==========================" << std::endl;
        std::cout << message << std::endl;
        std::cout << "===================================================================" << std::endl;
        std::cout.flush(); // Asegura que se imprima de inmediato

        return message; // Devuelve el mensaje recibido como std::string
    }
    else
    {
        std::cerr << "Error receiving message from server" << std::endl;
        return ""; // Devuelve una cadena vacía en caso de error
    }
}

std::string get_password()
{
    termios oldt, newt;
    std::string password;

    tcgetattr(STDIN_FILENO, &oldt); // Obtén los atributos actuales de la terminal
    newt = oldt;
    newt.c_lflag &= ~(ECHO);                 // Desactiva el eco de la entrada
    tcsetattr(STDIN_FILENO, TCSANOW, &newt); // Aplica los nuevos atributos

    std::getline(std::cin, password); // Lee la entrada del usuario

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt); // Restaura los atributos originales

    return password;
}

int logUser(int client_socket)
{
    std::string message;

    // Solicitar el nombre de usuario
    std::cout << "\nEnter Username (type 'fin' to quit): ";
    std::getline(std::cin, message);

    if (send(client_socket, message.c_str(), message.length(), 0) < 0)
    {
        std::cerr << "Error sending username" << std::endl;
        throw std::runtime_error("Send failed");
    }

    if (message == "fin")
    {
        std::cout << "Closing TCP connection as requested by user" << std::endl;
        close(client_socket);
        return -1;
    }

    // Recibir y mostrar respuesta del servidor para el nombre de usuario
    std::string username_response = receive_message(client_socket);

    // Solicitar la contraseña
    std::cout << "Enter Password (type 'fin' to quit): ";
    // std::getline(std::cin, message);
    std::string password = get_password(); // Usa get_password para ocultar la entrada

    if (send(client_socket, message.c_str(), message.length(), 0) < 0)
    {
        std::cerr << "Error sending password" << std::endl;
        throw std::runtime_error("Send failed");
    }

    if (message == "fin")
    {
        std::cout << "Closing TCP connection as requested by user" << std::endl;
        // close(client_socket);
        return -1;
    }

    // Recibir y mostrar respuesta del servidor para la contraseña
    std::string password_response = receive_message(client_socket);

    if (password_response == "Authentication failed")
    {
        // std::cerr << "Authentication failed. Closing TCP connection" << std::endl;
        // close(client_socket);
        return -1;
    }

    return 0;
}

void send_supplies(int client_socket)
{
    std::string supplies;
    const int SEND_ERROR = -1;

    while (true) {
        std::cout << "\nEnter the new supplies (type 'fin' to quit): ";
        std::getline(std::cin, supplies);

        if (supplies == "fin")
        {
            std::cout << "Exiting supplies input..." << std::endl;
            return;
        }

        try {
            // Encontrar la posición de la coma
            size_t comma_pos = supplies.find(',');
            if (comma_pos == std::string::npos) {
                std::cout << "Error: Invalid format. Please use format 'item,quantity' (e.g., meat,50)" << std::endl;
                continue;
            }

            // Separar el string en item y cantidad
            std::string item = supplies.substr(0, comma_pos);
            std::string quantity_str = supplies.substr(comma_pos + 1);

            // Convertir la cantidad a número
            int quantity = std::stoi(quantity_str);
            
            // Verificar si es negativo
            if (quantity < 0) {
                std::cout << "Error: Quantity cannot be negative. Please try again." << std::endl;
                continue;
            }

            break;

        } catch (const std::invalid_argument& e) {
            std::cout << "Error: Invalid quantity. Please enter a valid number." << std::endl;
            continue;
        } catch (const std::out_of_range& e) {
            std::cout << "Error: Quantity is too large. Please enter a smaller number." << std::endl;
            continue;
        }
    }

    if (send(client_socket, supplies.c_str(), supplies.length(), 0) == SEND_ERROR)
    {
        std::cerr << "Error sending supplies" << std::endl;
        throw std::runtime_error("Send failed");
    }

    std::string supplies_response = receive_message(client_socket);
}

bool receive_compressed_file(int client_socket)
{
    std::ofstream zipFile(COMPRESSED_RECV, std::ios::binary);
    if (!zipFile.is_open())
    {
        std::cerr << "Error opening zip file for writing" << std::endl;
        return false;
    }

    std::vector<char> buffer(BUFFER_SIZE);
    ssize_t bytesRead;
    size_t totalBytesReceived = 0;
    const std::string_view eofSignal = "EOF";

    try
    {
        while ((bytesRead = recv(client_socket, buffer.data(), buffer.size(), 0)) > 0)
        {
            if (bytesRead >= 3 && std::string_view(buffer.data() + bytesRead - 3, 3) == eofSignal)
            {
                std::cout << "Received end of file signal" << std::endl;
                zipFile.write(buffer.data(), bytesRead - 3);
                totalBytesReceived += (bytesRead - 3);
                break;
            }

            zipFile.write(buffer.data(), bytesRead);
            if (!zipFile)
            {
                throw std::ios_base::failure("Error writing to zip file");
            }
            totalBytesReceived += bytesRead;
        }

        if (bytesRead < 0)
        {
            std::cerr << "Error in recv" << std::endl;
            return false;
        }

        std::cout << "Received " << totalBytesReceived << " bytes" << std::endl;
    }
    catch (const std::ios_base::failure& e)
    {
        std::cerr << "File I/O error: " << e.what() << std::endl;
        return false;
    }

    zipFile.close();

    // Descomprimir archivo después de recibir
    return decompress_file(COMPRESSED_RECV, RECEIVED_IMAGE);
}

bool decompress_file(const std::string& input_path_zip, const std::string& output_path_jpg)
{
    gzFile zipFile = gzopen(input_path_zip.c_str(), "rb");
    if (zipFile == nullptr)
    {
        std::cerr << "Error opening zip file for reading: " << input_path_zip << std::endl;
        return false;
    }

    std::ofstream jpgFile(output_path_jpg, std::ios::binary);
    if (!jpgFile.is_open())
    {
        std::cerr << "Error opening jpg file for writing: " << output_path_jpg << std::endl;
        gzclose(zipFile);
        return false;
    }

    std::vector<char> buffer(BUFFER_SIZE);
    int bytesRead = 0;

    try
    {
        while ((bytesRead = gzread(zipFile, buffer.data(), buffer.size())) > 0)
        {
            if (!jpgFile.write(buffer.data(), bytesRead))
            {
                throw std::ios_base::failure("Error writing to jpg file");
            }
        }

        if (bytesRead < 0)
        {
            std::cerr << "Error reading from zip file" << std::endl;
            gzclose(zipFile);
            return false;
        }
    }
    catch (const std::ios_base::failure& e)
    {
        std::cerr << "File I/O error: " << e.what() << std::endl;
        gzclose(zipFile);
        jpgFile.close();
        return false;
    }

    gzclose(zipFile);
    jpgFile.close();

    std::cout << "Decompressed file to " << output_path_jpg << std::endl;

    return true;
}

void menu(int client_socket, const std::string& menu_str)
{
    int choice;
    struct pollfd fds[2];

    fds[0].fd = STDIN_FILENO; // Entrada estándar
    fds[0].events = POLLIN;   // Eventos de lectura

    fds[1].fd = client_socket; // Socket del cliente
    fds[1].events = POLLIN;    // Eventos de lectura

    while (true)
    {
        int ret = poll(fds, 2, 250); // Espera hasta 1 segundo

        if (ret < 0)
        {
            std::cerr << "Error en poll()" << std::endl;
            break;
        }

        if (fds[1].revents & POLLIN)
        {
            // Datos disponibles en el socket del cliente
            handle_server_messages(client_socket);
        }

        if (fds[0].revents & POLLIN)
        {
            // Datos disponibles en la entrada estándar
            // std::cout << "Enter your choice: ";
            std::cin >> choice;

            // Manejar errores de entrada
            if (std::cin.fail())
            {
                std::cerr << "Invalid input. Please enter a valid number." << std::endl;
                std::cin.clear();                                                   // Limpiar el flag de error
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Descartar la entrada inválida
                continue;
            }

            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Consumir el carácter de nueva línea

            // Enviar la opción al servidor
            if (send(client_socket, &choice, sizeof(choice), 0) < 0)
            {
                std::cerr << "Error al enviar la opción al servidor" << std::endl;
                break;
            }

            switch (choice)
            {
            case 1:
                // Llamar a la función para recibir el mensaje del servidor
                receive_message(client_socket);
                std::cout << "\n========================== Refuge Server ==========================" << std::endl;
                std::cout << menu_str;
                std::cout << "===================================================================" << std::endl;
                break;

            case 2:
                // Llamar a la función de autenticación de usuario
                if (logUser(client_socket) == 0)
                {
                    // Si la autenticación es exitosa, permitir enviar suministros
                    send_supplies(client_socket);
                    std::cout << "\n========================== Refuge Server ==========================" << std::endl;
                    std::cout << menu_str;
                    std::cout << "===================================================================" << std::endl;
                    break;
                }
                else
                {
                    std::cout << "\n========================== Refuge Server ==========================" << std::endl;
                    std::cout << "Authentication failed. Please run the program again." << std::endl;
                    std::cout << "===================================================================" << std::endl;
                    std::exit(EXIT_SUCCESS);
                }

            case 3:

                if (receive_compressed_file(client_socket))
                {
                    std::cout << "Image received.\n";
                    std::cout << "\n========================== Refuge Server ==========================" << std::endl;
                    std::cout << menu_str;
                }
                else
                {
                    std::cerr << "Error receiving image.\n";
                }

                break;

            case 4:
                std::cout << "Closing TCP connection as requested by user" << std::endl;
                close(client_socket);
                std::exit(EXIT_SUCCESS);

            default:
                std::cout << "Invalid choice" << std::endl;
                break;
            }
        }
    }
}

int main()
{
    // Crear socket
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0)
    {
        std::cerr << "Error al crear el socket\n";
        return 1;
    }

    // fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);

    // Configurar la dirección del servidor
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Conectar al servidor
    if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)
    {
        std::cerr << "Error al conectar con el servidor\n";
        close(client_socket);
        return 1;
    }

    // Recibir el menú inicial del servidor
    std::string menu_str = receive_message(client_socket);

    // Ejecutar el menú en el hilo principal
    menu(client_socket, menu_str);

    // Unir el hilo del servidor antes de salir

    // while (true) {
    //     menu(client_socket, menu_str);
    //     //receive_message(client_socket);
    //     // Mostrar el menú nuevamente después de salir de la función menu
    //     //std::cout << menu_str;
    // }

    // Cerrar el socket antes de salir
    close(client_socket);

    return 0;
}
