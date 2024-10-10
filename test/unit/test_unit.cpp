#include <gtest/gtest.h>
#include <rocksdb/db.h>
#include <fstream>
#include <iostream>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

// Include the header file for the function you want to test
#include "supplies_module.hpp"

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

TEST_F(SuppliesTest, GetSuppliesTest) {
    create_state_summary(db);

    std::string supplies = get_supplies(db, rocksdb::Status::OK());
    ASSERT_FALSE(supplies.empty());

    nlohmann::json json_supplies = nlohmann::json::parse(supplies);
    ASSERT_EQ(json_supplies["food"]["meat"], 1);
}

TEST_F(SuppliesTest, ModifySuppliesTest) {
    create_state_summary(db);

    modify_supplies(db, "meat,50");
    std::string supplies = get_supplies(db, rocksdb::Status::OK());
    nlohmann::json json_supplies = nlohmann::json::parse(supplies);
    ASSERT_EQ(json_supplies["food"]["meat"], 50);
}

class ModifyAlertsTest : public SuppliesTest {};

TEST_F(ModifyAlertsTest, ModifyNorthEntryAlert) {
    create_state_summary(db);

    char test_buffer[100];
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    ASSERT_TRUE(s.ok());
    nlohmann::json summary = nlohmann::json::parse(value);
    summary["alerts"]["north_entry"] = 0;
    std::string new_summary = summary.dump();
    rocksdb::Status s2 = db->Put(rocksdb::WriteOptions(), "state_summary", new_summary);
    ASSERT_TRUE(s2.ok());

    sprintf(test_buffer, "\"north\"");
    std::string test_buffer_str = std::string(test_buffer);
    modify_alerts(db, test_buffer_str.c_str());

    std::string updated_value;
    rocksdb::Status s3 = db->Get(rocksdb::ReadOptions(), "state_summary", &updated_value);
    ASSERT_TRUE(s3.ok());
    nlohmann::json updated_summary = nlohmann::json::parse(updated_value);
    ASSERT_EQ(updated_summary["alerts"]["north_entry"], 1);
}

TEST_F(ModifyAlertsTest, ModifySouthEntryAlert) {
    create_state_summary(db);

    char test_buffer[100];
    std::string value;
    rocksdb::Status s = db->Get(rocksdb::ReadOptions(), "state_summary", &value);
    ASSERT_TRUE(s.ok());
    nlohmann::json summary = nlohmann::json::parse(value);
    summary["alerts"]["south_entry"] = 0;
    std::string new_summary = summary.dump();
    rocksdb::Status s2 = db->Put(rocksdb::WriteOptions(), "state_summary", new_summary);
    ASSERT_TRUE(s2.ok());

    sprintf(test_buffer, "\"south\"");
    std::string test_buffer_str = std::string(test_buffer);
    modify_alerts(db, test_buffer_str.c_str());

    std::string updated_value;
    rocksdb::Status s3 = db->Get(rocksdb::ReadOptions(), "state_summary", &updated_value);
    ASSERT_TRUE(s3.ok());
    nlohmann::json updated_summary = nlohmann::json::parse(updated_value);
    ASSERT_EQ(updated_summary["alerts"]["south_entry"], 1);
}


int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}