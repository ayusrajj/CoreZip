#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>

struct CompressionLog {
    int id;
    std::string file_id;
    std::string filename;
    std::string owner_email;
    std::string allowed_email;
    bool has_password;
    std::string file_password;
    long long original_size_bytes;
    long long compressed_size_bytes;
    double compression_ratio;
    int processing_time_ms;
    std::string operation_type;
    std::string created_at;
};

class Database {
public:
    static void Init();
    static void SaveUser(const std::string& email, const std::string& display_name, const std::string& photo_url);
    static bool RegisterUser(const std::string& email, const std::string& password_hash);
    static bool AuthenticateUser(const std::string& email, const std::string& password_hash, std::string& out_display_name, std::string& out_photo_url);
    static void InsertLog(const std::string& file_id, const std::string& filename, const std::string& owner_email, const std::string& allowed_email, const std::string& password, long long original_size, long long compressed_size, double ratio, int time_ms, const std::string& op_type);
    static std::vector<CompressionLog> GetHistory(const std::string& current_email);
    static bool DeleteLog(int id, const std::string& request_email, std::string& out_file_id);
    static bool GetLog(const std::string& file_id, CompressionLog& out_log);
};

#endif // DATABASE_H
