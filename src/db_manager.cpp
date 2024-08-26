#include <rocksdb/db.h>
#include <rocksdb/options.h>
#include <iostream>
#include <string>
#include <bcrypt/BCrypt.hpp>
#include <functional> // Para std::hash

// Definir la ruta de la base de datos y el prefijo para usuarios
#define DB_PATH "../tmp/refuge_db"
#define USER_PREFIX "user_"

// Convertir USER_PREFIX a std::string
const std::string USER_PREFIX_STR(USER_PREFIX);

void clear_screen() {
    std::cout << "\033[2J\033[1;1H";  // Clear screen and move cursor to top-left
}

void print_header() {
    std::cout << "****************************************" << std::endl;
    std::cout << "*        Database Management System    *" << std::endl;
    std::cout << "****************************************" << std::endl;
    std::cout << std::endl;
}

void print_menu() {
    std::cout << "1. Add User" << std::endl;
    std::cout << "2. Delete User" << std::endl;
    std::cout << "3. Update Password" << std::endl;
    std::cout << "4. List Users" << std::endl;
    std::cout << "5. Exit" << std::endl;
    std::cout << std::endl;
    std::cout << "Enter your choice: ";
}

// Función para hashear la contraseña usando std::hash
// std::size_t hash_password(const std::string& password) {
//     return std::hash<std::string>{}(password);
// }

// Función para hashear la contraseña usando bcrypt
std::string hash_password(const std::string& password) {
    return BCrypt::generateHash(password);
}

// Función para verificar la contraseña usando bcrypt
bool verify_password(const std::string& password, const std::string& hashed_password) {
    return BCrypt::validatePassword(password, hashed_password);
}

// Función para agregar un usuario
void add_user(rocksdb::DB* db, const std::string& username, const std::string& password) {
    std::size_t hashed_password = hash_password(password);
    std::string key = USER_PREFIX_STR + username;
    rocksdb::Status s = db->Put(rocksdb::WriteOptions(), key, std::to_string(hashed_password));
    if (s.ok()) {
        std::cout << "User " << username << " added successfully." << std::endl;
    } else {
        std::cerr << "Error adding user: " << s.ToString() << std::endl;
    }
}

// Función para eliminar un usuario
void delete_user(rocksdb::DB* db, const std::string& username) {
    std::string key = USER_PREFIX_STR + username;
    rocksdb::Status s = db->Delete(rocksdb::WriteOptions(), key);
    if (s.ok()) {
        std::cout << "User " << username << " deleted successfully." << std::endl;
    } else {
        std::cerr << "Error deleting user: " << s.ToString() << std::endl;
    }
}

// Función para listar todos los usuarios
void list_users(rocksdb::DB* db) {
    std::unique_ptr<rocksdb::Iterator> it(db->NewIterator(rocksdb::ReadOptions()));
    for (it->SeekToFirst(); it->Valid(); it->Next()) {
        std::string key = it->key().ToString();
        if (key.find(USER_PREFIX_STR) == 0) { // Filtra claves con el prefijo de usuario
            std::cout << "Username: " << key.substr(USER_PREFIX_STR.size()) << std::endl;
        }
    }
    if (!it->status().ok()) {
        std::cerr << "An error occurred during listing users: " << it->status().ToString() << std::endl;
    }
}

// Función para actualizar la contraseña de un usuario
void update_password(rocksdb::DB* db, const std::string& username, const std::string& new_password) {
    std::size_t hashed_password = hash_password(new_password);
    std::string key = USER_PREFIX_STR + username;
    rocksdb::Status s = db->Put(rocksdb::WriteOptions(), key, std::to_string(hashed_password));
    if (s.ok()) {
        std::cout << "Password for user " << username << " updated successfully." << std::endl;
    } else {
        std::cerr << "Error updating password: " << s.ToString() << std::endl;
    }
}

int main() {
    // Utilizar la macro DB_PATH para abrir o crear la base de datos
    rocksdb::DB* db;
    rocksdb::Options options;
    options.create_if_missing = true;
    rocksdb::Status status = rocksdb::DB::Open(options, DB_PATH, &db);

    if (!status.ok()) {
        std::cerr << "Error opening database: " << status.ToString() << std::endl;
        return -1;
    }

    int choice;
    std::string username, password;

     while (true) {
        clear_screen();
        print_header();
        print_menu();

        std::cin >> choice;

        switch (choice) {
            case 1:
                std::cout << std::endl << "Enter username: ";
                std::cin >> username;
                std::cout << "Enter password: ";
                std::cin >> password;
                add_user(db, username, password);
                break;
            case 2:
                std::cout << std::endl << "Enter username: ";
                std::cin >> username;
                delete_user(db, username);
                break;
            case 3:
                std::cout << std::endl << "Enter username: ";
                std::cin >> username;
                std::cout << "Enter new password: ";
                std::cin >> password;
                update_password(db, username, password);
                break;
            case 4:
                std::cout << std::endl;
                list_users(db);
                break;
            case 5:
                delete db;
                return 0;
            default:
                std::cout << std::endl << "Invalid choice. Please try again." << std::endl;
                break;
        }

        std::cout << std::endl << "Press Enter to continue...";
        std::cin.ignore();
        std::cin.get();
    }

    delete db;
    return 0;
}
