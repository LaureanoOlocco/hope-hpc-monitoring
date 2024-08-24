#include "supplies_module.hpp"

using json = nlohmann::json;

void create_state_summary(rocksdb::DB* db) {
    json state_summary;
    state_summary["alerts"]["north_entry"] = 0;
    state_summary["alerts"]["east_entry"] = 0;
    state_summary["alerts"]["west_entry"] = 0;
    state_summary["alerts"]["south_entry"] = 0;

    state_summary["supplies"]["food"] = {
        {"meat", 1},
        {"vegetables", 1},
        {"fruits", 1},
        {"water", 1}
    };

    state_summary["supplies"]["medicine"] = {
        {"antibiotics", 1},
        {"analgesics", 1},
        {"bandages", 1}
    };

    state_summary["emergency"]["last_keepalived"] = "NONE";
    state_summary["emergency"]["last_event"] = "NONE";

    std::string state_summary_str = state_summary.dump(4);

    rocksdb::Status s = db->Put(rocksdb::WriteOptions(), "state_summary", state_summary_str);
    if (!s.ok()) {
        std::cerr << "Error creating state summary in database: " << s.ToString() << std::endl;
    }
    return;
}

std::string show_state_summary(rocksdb::DB* db, rocksdb::Status status) {
    //rocksdb::Status status = rocksdb::DB::Open(options, "/path/to/your/database", &db);
    if (!status.ok()) {
        std::cerr << "Error opening database: " << status.ToString() << std::endl;
        return "";
    }

    // Define the keys used to retrieve data from the database

    json result;

    std::string supplieString;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &supplieString);
    if(!s.ok())
    {
        std::cerr << "Error retrieving value for key state_summary: " << s.ToString() << std::endl;
        return "";
    }
    result = json::parse(supplieString);

    return result.dump(4);
}

void modify_alerts(rocksdb::DB* db, const std::string& entry) {

        // Imprimir el valor de 'entry' para depuración
    //std::cout << "Received entry: " << entry[0] << std::endl;
    // Obtener el estado actual de la base de datos
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    if (!s.ok()) {
        std::cerr << "Error retrieving value for 'state_summary': " << s.ToString() << std::endl;
        return;
    }

    // Parsear el valor JSON
    json summary = json::parse(value);
    json& alerts = summary["alerts"];

    // Mapeo de la entrada a un nombre específico
    std::string entry_key;
    switch (entry[0]) {
        case 'n': entry_key = "north_entry"; break;
        case 's': entry_key = "south_entry"; break;
        case 'e': entry_key = "east_entry"; break;
        case 'w': entry_key = "west_entry"; break;
        default:
            std::cerr << "Unknown entry type: " << entry[0] << std::endl;
            return;
    }

    // Verificar y actualizar el valor de la alerta
    if (alerts.contains(entry_key) && !alerts[entry_key].is_null()) {
        int current_value = alerts[entry_key].get<int>();
        //std::cout << "Current alert value for " << entry_key << ": " << current_value << std::endl;
        alerts[entry_key] = current_value + 1;
    } else {
        std::cerr << "Alert value for " << entry_key << " is null or not present" << std::endl;
        return;
    }

    // Actualizar el resumen en la base de datos
    summary["alerts"] = alerts;
    std::string new_summary = summary.dump(4);
    rocksdb::Status s2 = db->Put(rocksdb::WriteOptions(), "state_summary", new_summary);
    if (!s2.ok()) {
        std::cerr << "Error updating state summary: " << s2.ToString() << std::endl;
    }
}

void modify_emergencies(rocksdb::DB* db, const std::string& timestamp, const std::string& emergencyMessage) {
    std::cout << "Updating emergencies..." << std::endl;

    // Obtener el estado actual de la base de datos
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    if (!s.ok()) {
        std::cerr << "Error retrieving value for 'state_summary': " << s.ToString() << std::endl;
        return;
    }

    // Parsear el JSON
    json summary = json::parse(value);
    json& emergencies = summary["emergency"];

    // Actualizar los campos de emergencia
    emergencies["last_keepalived"] = emergencyMessage;
    emergencies["last_event"] = timestamp;

    // Guardar el JSON actualizado en la base de datos
    summary["emergency"] = emergencies;
    std::string new_summary = summary.dump(4);

    rocksdb::Status s2 = db->Put(rocksdb::WriteOptions(), "state_summary", new_summary);
    if (!s2.ok()) {
        std::cerr << "Error updating state summary: " << s2.ToString() << std::endl;
    }
}

void modify_supplies(rocksdb::DB* db, const std::string& suppString){

    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    if (!s.ok()) {
        std::cerr << "Error retrieving value for 'state_summary'" << ": " << s.ToString() << std::endl;
    }
    json summary = json::parse(value);

    std::string clientKey = suppString.substr(0, suppString.find(","));
    std::string clientVal = suppString.substr(suppString.find(",") + 1);

    // Check if the requested supply exists
    if (summary.contains("supplies"))
    {
        // Check if the supply key exists within supplies
        bool supply_found = false;
        for (auto& category : {"food", "medicine"}) {
            if (summary["supplies"].contains(category) && summary["supplies"][category].contains(clientKey)) {
                // Convert new_value to int
                int value_int = std::stoi(clientVal);

                // Update the supply value
                summary["supplies"][category][clientKey] = value_int;

                std::string new_summary = summary.dump(4);
                rocksdb::Status s2 = db->Put(rocksdb::WriteOptions(), "state_summary", new_summary);
                if (!s2.ok())
                {
                    std::cerr << "Error updating state summary: " << s2.ToString() << std::endl;
                    return;
                }

                std::cout << "State summary supplies updated successfully." << std::endl;
                supply_found = true;
                break;  // Exit loop once supply is found and updated
            }
        }

        if (!supply_found) {
            std::cerr << "Error: Supply '" << clientKey << "' not found." << std::endl;
        }
    }
    else
    {
        std::cerr << "Error 'supplies' object not found in state summary." << std::endl;
    }
    return;
}

void update_supplies(int client_socket, rocksdb::DB* db, rocksdb::Status status) {
    char buffer[BUFFER_SIZE];
    ssize_t n;

    // // Enviar solicitud al cliente para nuevos suministros
    // std::string prompt = "Enter the new supplies:\n ";
    // if (send(client_socket, prompt.c_str(), prompt.size(), 0) < 0) {
    //     std::cerr << "Error sending prompt to client" << std::endl;
    //     return;
    // }

    // Recibir respuesta del cliente
    n = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    if (n <= 0) {
        std::cerr << "Error reading from client" << std::endl;
        return;
    }

    buffer[n] = '\0'; // Asegurarse de que el buffer esté terminado en nulo
    std::string supplies = std::string(buffer);

    // Actualizar los suministros en la base de datos usando RocksDB
    try {
        modify_supplies(db, supplies); // Aquí asumimos que modify_supplies maneja los detalles de la actualización
        std::string success_message = "Supplies updated.";
        send(client_socket, success_message.c_str(), success_message.size(), 0);
    } catch (const std::exception& e) {
        std::cerr << "Failed to update supplies: " << e.what() << std::endl;
        std::string error_message = "Error updating supplies.";
        send(client_socket, error_message.c_str(), error_message.size(), 0);
    }
}

// void update_supplies(int client_socket, rocksdb::DB* db, rocksdb::Status status) {
//     // update_supplies();
//     char buffer[BUFFER_SIZE];
//     ssize_t n;

//     send(client_socket, "Enter the new supplies: ", 17, 0);
//     n = recv(client_socket, buffer, BUFFER_SIZE, 0);
//     if (n <= 0)
//     {
//         std::cerr << "Error reading from client" << std::endl;
//         exit(EXIT_FAILURE);
//     }
//     buffer[n] = '\0';
//     std::string supplies = std::string(buffer);
//     // std::string cKey = supplies.substr(0, supplies.find(","));
//     // std::string cVal = supplies.substr(supplies.find(",") + 1);
//     modify_supplies(db, supplies);
//     send(client_socket, "Supplies updated.", 17, 0);
//     //refuge_state(client_sock, db, status);

//     return;
// }