#include <gtest/gtest.h>
#include <rocksdb/db.h>
#include <fstream>
#include <random>
#include <regex>
#include <string>
#include <array>
#include <chrono>
#include <iostream>
#include "nlohmann/json.hpp"
#include "supplies_module.hpp" // Include the header file for the function you want to test
#include "alert_module.hpp" // Include the header file for the function you want to test



using json = nlohmann::json;

rocksdb::DB* open_test_db(const std::string& db_path) {
    rocksdb::DB* db;
    rocksdb::Options options;
    options.create_if_missing = true;
    rocksdb::Status status = rocksdb::DB::Open(options, db_path, &db);
    if (!status.ok()) {
        std::cerr << "Error opening RocksDB: " << status.ToString() << std::endl;
        return nullptr;
    }
    return db;
}

// Test fixture class for setting up and tearing down the test environment
class SuppliesTest : public ::testing::Test {
protected:
    rocksdb::DB* db;
    std::string db_path = "testdb";

    void SetUp() override {
        db = open_test_db(db_path);
        ASSERT_NE(db, nullptr);
    }

    void TearDown() override {
        delete db;
        rocksdb::DestroyDB(db_path, rocksdb::Options());
    }
};

// Test cases
TEST_F(SuppliesTest, CreateStateSummaryTest) {
    create_state_summary(db);

    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    ASSERT_TRUE(s.ok());

    nlohmann::json summary = nlohmann::json::parse(value);
    ASSERT_EQ(summary["alerts"]["north_entry"], 0);
    ASSERT_EQ(summary["supplies"]["food"]["meat"], 1);
}

TEST_F(SuppliesTest, ShowStateSummaryTest) {
    create_state_summary(db);

    std::string summary = show_state_summary(db, rocksdb::Status::OK());
    ASSERT_FALSE(summary.empty());

    nlohmann::json json_summary = nlohmann::json::parse(summary);
    ASSERT_EQ(json_summary["alerts"]["north_entry"], 0);
}

TEST(GetEntryTest, ConvertsToLowerAndAppends) {
    // Caso de prueba 1: Entrada en mayúsculas
    std::string entrada1 = "ALERTA";
    std::string resultado1 = getEntry(entrada1);
    EXPECT_EQ(resultado1, "alerta_entry");

    // Caso de prueba 2: Entrada mixta
    std::string entrada2 = "AlErTa";
    std::string resultado2 = getEntry(entrada2);
    EXPECT_EQ(resultado2, "alerta_entry");

    // Caso de prueba 3: Entrada ya en minúsculas
    std::string entrada3 = "alerta";
    std::string resultado3 = getEntry(entrada3);
    EXPECT_EQ(resultado3, "alerta_entry");

    // Caso de prueba 4: Entrada vacía
    std::string entrada4 = "";
    std::string resultado4 = getEntry(entrada4);
    EXPECT_EQ(resultado4, "_entry");
}

// Test para verificar que el número aleatorio esté en el rango esperado [0, 3]
TEST(RandomEntryNumberTest, ReturnsValueInRange) {
    for (int i = 0; i < 100; ++i) { // Realiza 100 pruebas para obtener más certeza
        int result = random_entry_number();
        EXPECT_GE(result, 0); // Verifica que el resultado sea mayor o igual a 0
        EXPECT_LE(result, 3); // Verifica que el resultado sea menor o igual a 3
    }
}

//Test adicional para verificar la distribución (opcional)
TEST(RandomEntryNumberTest, DistributionTest) {
    std::array<int, 4> counts = {0, 0, 0, 0}; // Contadores para cada resultado
    const int num_samples = 10000; // Número de muestras

    for (int i = 0; i < num_samples; ++i) {
        int result = random_entry_number();
        EXPECT_GE(result, 0);
        EXPECT_LE(result, 3);
        counts[result]++; // Incrementar el contador correspondiente
    }

    // Verificar que cada número se generó al menos algunas veces
    for (int count : counts) {
        EXPECT_GT(count, 0); // Esperamos que todos los números se generen al menos una vez
    }
}


TEST(TimestampTest, FormatTest) {
    std::string timestamp = getTimestamp();
    std::regex timestamp_regex("\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}");
    EXPECT_TRUE(std::regex_match(timestamp, timestamp_regex)) 
        << "Timestamp '" << timestamp << "' no coincide con el formato esperado YYYY-MM-DD HH:MM:SS";
}

TEST(TimestampTest, ValueTest) {
    std::string timestamp = getTimestamp();
    std::tm tm = {};
    std::istringstream ss(timestamp);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    EXPECT_FALSE(ss.fail()) << "No se pudo parsear el timestamp '" << timestamp << "'";

    auto now = std::chrono::system_clock::now();
    auto test_time = std::chrono::system_clock::from_time_t(std::mktime(&tm));

    auto diff = std::chrono::duration_cast<std::chrono::seconds>(now - test_time);
    EXPECT_LT(std::abs(diff.count()), 5) 
        << "La diferencia entre el timestamp y la hora actual es mayor a 5 segundos";
}

// Este test verifica que llamadas consecutivas a getTimestamp() 
// devuelvan valores diferentes o iguales según el tiempo transcurrido
TEST(TimestampTest, ConsecutiveCallsTest) {
    std::string timestamp1 = getTimestamp();
    std::this_thread::sleep_for(std::chrono::milliseconds(1100)); // Espera 1.1 segundos
    std::string timestamp2 = getTimestamp();

    if (timestamp1 == timestamp2) {
        std::cout << "Advertencia: Las llamadas consecutivas devolvieron el mismo timestamp. "
                  << "Esto es posible pero poco probable." << std::endl;
    }

    EXPECT_NE(timestamp1, timestamp2) 
        << "Se esperaba que las llamadas consecutivas devolvieran timestamps diferentes";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv); // Inicializa Google Test
    return RUN_ALL_TESTS(); // Ejecuta todas las pruebas
}