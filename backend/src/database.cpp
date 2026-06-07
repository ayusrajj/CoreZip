#include "database.h"
#include <mysql.h>
#include <iostream>
#include <sstream>
#include <mutex>

static MYSQL* conn = nullptr;
static std::mutex db_mutex;

static std::string EscapeString(const std::string& input) {
    if (!conn || input.empty()) return "";
    char* buffer = new char[input.length() * 2 + 1];
    mysql_real_escape_string(conn, buffer, input.c_str(), input.length());
    std::string result(buffer);
    delete[] buffer;
    return result;
}

void Database::Init() {
    std::lock_guard<std::mutex> lock(db_mutex);
    conn = mysql_init(nullptr);
    if (!conn) {
        std::cerr << "mysql_init failed\n";
        return;
    }
    
    // Connect to MySQL server
    if (!mysql_real_connect(conn, "127.0.0.1", "root", "Ayus@39829693", nullptr, 0, nullptr, 0)) {
        std::cerr << "mysql_real_connect failed: " << mysql_error(conn) << "\n";
        return;
    }
    
    // Create database if not exists
    if (mysql_query(conn, "CREATE DATABASE IF NOT EXISTS cloudzip")) {
        std::cerr << "CREATE DATABASE failed: " << mysql_error(conn) << "\n";
    }
    
    // Select the database
    if (mysql_query(conn, "USE cloudzip")) {
        std::cerr << "USE cloudzip failed: " << mysql_error(conn) << "\n";
        return;
    }
    
    const char* log_sql = "CREATE TABLE IF NOT EXISTS compression_logs ("
                          "id INT AUTO_INCREMENT PRIMARY KEY, "
                          "file_id VARCHAR(255) NOT NULL, "
                          "filename VARCHAR(255) NOT NULL, "
                          "owner_email VARCHAR(255) NOT NULL, "
                          "allowed_email VARCHAR(255), "
                          "file_password VARCHAR(255), "
                          "original_size_bytes BIGINT NOT NULL, "
                          "compressed_size_bytes BIGINT NOT NULL, "
                          "compression_ratio DOUBLE NOT NULL, "
                          "processing_time_ms INT NOT NULL, "
                          "operation_type VARCHAR(50) NOT NULL, "
                          "created_at DATETIME DEFAULT CURRENT_TIMESTAMP"
                          ");";
    if (mysql_query(conn, log_sql)) {
        std::cerr << "SQL error: " << mysql_error(conn) << "\n";
    }

    // Try adding file_password column if it doesn't exist (for existing tables)
    mysql_query(conn, "ALTER TABLE compression_logs ADD COLUMN file_password VARCHAR(255) AFTER allowed_email");

    const char* user_sql = "CREATE TABLE IF NOT EXISTS users ("
                           "email VARCHAR(255) PRIMARY KEY, "
                           "display_name VARCHAR(255), "
                           "photo_url VARCHAR(500), "
                           "password_hash VARCHAR(255), "
                           "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
                           "last_login DATETIME DEFAULT CURRENT_TIMESTAMP"
                           ");";
    if (mysql_query(conn, user_sql)) {
        std::cerr << "SQL error on users table: " << mysql_error(conn) << "\n";
    }
}

void Database::SaveUser(const std::string& email, const std::string& display_name, const std::string& photo_url) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return;
    std::string safe_email = EscapeString(email);
    std::string safe_name = EscapeString(display_name);
    std::string safe_photo = EscapeString(photo_url);
    
    std::stringstream ss;
    ss << "INSERT INTO users (email, display_name, photo_url, last_login) VALUES ('"
       << safe_email << "', '" << safe_name << "', '" << safe_photo << "', CURRENT_TIMESTAMP) "
       << "ON DUPLICATE KEY UPDATE display_name='" << safe_name << "', photo_url='" << safe_photo << "', last_login=CURRENT_TIMESTAMP;";
       
    if (mysql_query(conn, ss.str().c_str())) {
        std::cerr << "Failed to execute SaveUser statement: " << mysql_error(conn) << "\n";
    }
}

bool Database::RegisterUser(const std::string& email, const std::string& password_hash) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return false;
    std::string safe_email = EscapeString(email);
    std::string safe_hash = EscapeString(password_hash);
    
    std::stringstream ss;
    // Prevent overriding existing users if they already have an account
    ss << "INSERT INTO users (email, password_hash) VALUES ('" << safe_email << "', '" << safe_hash << "');";
    
    if (mysql_query(conn, ss.str().c_str())) {
        std::cerr << "Failed to execute RegisterUser statement: " << mysql_error(conn) << "\n";
        return false;
    }
    return true;
}

bool Database::AuthenticateUser(const std::string& email, const std::string& password_hash, std::string& out_display_name, std::string& out_photo_url) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return false;
    std::string safe_email = EscapeString(email);
    std::string safe_hash = EscapeString(password_hash);
    
    std::stringstream ss;
    ss << "SELECT display_name, photo_url FROM users WHERE email='" << safe_email << "' AND password_hash='" << safe_hash << "';";
    
    if (mysql_query(conn, ss.str().c_str())) {
        std::cerr << "Failed to execute AuthenticateUser statement: " << mysql_error(conn) << "\n";
        return false;
    }
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) return false;
    
    MYSQL_ROW row = mysql_fetch_row(result);
    bool found = false;
    if (row) {
        found = true;
        out_display_name = row[0] ? row[0] : "";
        out_photo_url = row[1] ? row[1] : "";
    }
    mysql_free_result(result);
    return found;
}

void Database::InsertLog(const std::string& file_id, const std::string& filename, const std::string& owner_email, const std::string& allowed_email, const std::string& password, long long original_size, long long compressed_size, double ratio, int time_ms, const std::string& op_type) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return;
    std::stringstream ss;
    ss << "INSERT INTO compression_logs (file_id, filename, owner_email, allowed_email, file_password, original_size_bytes, compressed_size_bytes, compression_ratio, processing_time_ms, operation_type) "
       << "VALUES ('" << EscapeString(file_id) << "', '" << EscapeString(filename) << "', '" << EscapeString(owner_email) << "', '" << EscapeString(allowed_email) << "', '" << EscapeString(password) << "', "
       << original_size << ", " << compressed_size << ", " << ratio << ", " << time_ms << ", '" << EscapeString(op_type) << "');";
       
    if (mysql_query(conn, ss.str().c_str())) {
        std::cerr << "InsertLog error: " << mysql_error(conn) << "\n";
    }
}

std::vector<CompressionLog> Database::GetHistory(const std::string& current_email) {
    std::lock_guard<std::mutex> lock(db_mutex);
    std::vector<CompressionLog> logs;
    if (!conn) return logs;
    
    std::string safe_email = EscapeString(current_email);
    std::stringstream ss;
    ss << "SELECT id, file_id, filename, owner_email, allowed_email, file_password, original_size_bytes, compressed_size_bytes, compression_ratio, processing_time_ms, operation_type, created_at "
       << "FROM compression_logs WHERE owner_email = '" << safe_email << "' OR allowed_email = '" << safe_email << "' ORDER BY id DESC;";
       
    if (mysql_query(conn, ss.str().c_str())) return logs;
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) return logs;
    
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        CompressionLog log;
        log.id = std::stoi(row[0]);
        log.file_id = row[1] ? row[1] : "";
        log.filename = row[2] ? row[2] : "";
        log.owner_email = row[3] ? row[3] : "";
        log.allowed_email = row[4] ? row[4] : "";
        log.has_password = (row[5] && std::string(row[5]) != "");
        log.original_size_bytes = std::stoll(row[6]);
        log.compressed_size_bytes = std::stoll(row[7]);
        log.compression_ratio = std::stod(row[8]);
        log.processing_time_ms = std::stoi(row[9]);
        log.operation_type = row[10] ? row[10] : "";
        log.created_at = row[11] ? row[11] : "";
        logs.push_back(log);
    }
    mysql_free_result(result);
    return logs;
}

bool Database::GetLog(const std::string& file_id, CompressionLog& out_log) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return false;
    
    std::stringstream ss;
    ss << "SELECT id, file_id, filename, owner_email, allowed_email, file_password, original_size_bytes, compressed_size_bytes, compression_ratio, processing_time_ms, operation_type, created_at "
       << "FROM compression_logs WHERE file_id = '" << EscapeString(file_id) << "';";
       
    if (mysql_query(conn, ss.str().c_str())) return false;
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) return false;
    
    bool found = false;
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        out_log.id = std::stoi(row[0]);
        out_log.file_id = row[1] ? row[1] : "";
        out_log.filename = row[2] ? row[2] : "";
        out_log.owner_email = row[3] ? row[3] : "";
        out_log.allowed_email = row[4] ? row[4] : "";
        out_log.has_password = (row[5] && std::string(row[5]) != "");
        out_log.file_password = row[5] ? row[5] : "";
        out_log.original_size_bytes = std::stoll(row[6]);
        out_log.compressed_size_bytes = std::stoll(row[7]);
        out_log.compression_ratio = std::stod(row[8]);
        out_log.processing_time_ms = std::stoi(row[9]);
        out_log.operation_type = row[10] ? row[10] : "";
        out_log.created_at = row[11] ? row[11] : "";
        found = true;
    }
    mysql_free_result(result);
    return found;
}

bool Database::DeleteLog(int id, const std::string& request_email, std::string& out_file_id) {
    std::lock_guard<std::mutex> lock(db_mutex);
    if (!conn) return false;
    
    std::stringstream sel_ss;
    sel_ss << "SELECT file_id, owner_email FROM compression_logs WHERE id = " << id << ";";
    if (mysql_query(conn, sel_ss.str().c_str())) return false;
    
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) return false;
    
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        std::string owner = row[1] ? row[1] : "";
        if (owner != request_email) {
            mysql_free_result(result);
            return false;
        }
        out_file_id = row[0] ? row[0] : "";
    } else {
        mysql_free_result(result);
        return false;
    }
    mysql_free_result(result);
    
    std::stringstream del_ss;
    del_ss << "DELETE FROM compression_logs WHERE id = " << id << ";";
    return mysql_query(conn, del_ss.str().c_str()) == 0;
}
