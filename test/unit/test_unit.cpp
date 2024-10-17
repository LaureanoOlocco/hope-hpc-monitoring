#include <gtest/gtest.h>
#include <rocksdb/db.h>
#include <fstream>
#include <random>
#include <iostream>
#include "nlohmann/json.hpp"
#include "supplies_module.hpp" // Include the header file for the function you want to test
#include "alert_module.hpp" // Include the header file for the function you want to test



// using json = nlohmann::json;

// rocksdb::DB* open_test_db(const std::string& db_path) {
//     rocksdb::DB* db;
//     rocksdb::Options options;
//     options.create_if_missing = true;
//     rocksdb::Status status = rocksdb::DB::Open(options, db_path, &db);
//     if (!status.ok()) {
//         std::cerr << "Error opening RocksDB: " << status.ToString() << std::endl;
//         return nullptr;
//     }
//     return db;
// }

// // Test fixture class for setting up and tearing down the test environment
// class SuppliesTest : public ::testing::Test {
// protected:
//     rocksdb::DB* db;
//     std::string db_path = "testdb";

//     void SetUp() override {
//         db = open_test_db(db_path);
//         ASSERT_NE(db, nullptr);
//     }

//     void TearDown() override {
//         delete db;
//         rocksdb::DestroyDB(db_path, rocksdb::Options());
//     }
// };

// // Test cases
// TEST_F(SuppliesTest, CreateStateSummaryTest) {
//     create_state_summary(db);

//     std::string value;
//     rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
//     ASSERT_TRUE(s.ok());

//     nlohmann::json summary = nlohmann::json::parse(value);
//     ASSERT_EQ(summary["alerts"]["north_entry"], 0);
//     ASSERT_EQ(summary["supplies"]["food"]["meat"], 1);
// }

// // Main function to run the tests
// int main(int argc, char** argv) {
//     ::testing::InitGoogleTest(&argc, argv);
//     return RUN_ALL_TESTS();
// }

// Test para verificar que el número aleatorio esté en el rango esperado [0, 3]
TEST(RandomEntryNumberTest, ReturnsValueInRange) {
    for (int i = 0; i < 100; ++i) { // Realiza 100 pruebas para obtener más certeza
        int result = random_entry_number();
        EXPECT_GE(result, 0); // Verifica que el resultado sea mayor o igual a 0
        EXPECT_LE(result, 3); // Verifica que el resultado sea menor o igual a 3
    }
}

// Test adicional para verificar la distribución (opcional)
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

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv); // Inicializa Google Test
    return RUN_ALL_TESTS(); // Ejecuta todas las pruebas
}