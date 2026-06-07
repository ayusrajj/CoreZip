#include "crow.h"
#include "crow/middlewares/cors.h"
#include "database.h"
#include "huffman.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <string>
#include <uuid/uuid.h>

std::string generate_uuid() {
    uuid_t b;
    uuid_generate(b);
    char uuid_str[37];
    uuid_unparse_lower(b, uuid_str);
    return std::string(uuid_str);
}

int main() {
    Database::Init();

    // Enable CORS for frontend running on port 3000/5173
    crow::App<crow::CORSHandler> app;
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global().origin("*");
    cors.global().headers("Content-Type", "Accept");
    cors.global().methods(crow::HTTPMethod::Post, crow::HTTPMethod::Get, crow::HTTPMethod::Options, crow::HTTPMethod::Delete);

    std::filesystem::create_directories("../storage");

    CROW_ROUTE(app, "/api/compress").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        crow::multipart::message msg(req);
        auto file_part = msg.get_part_by_name("file");
        if (file_part.body.empty()) {
            return crow::response(400, "{\"error\":\"No file provided\"}");
        }
        
        std::string original_filename = msg.get_part_by_name("filename").body;
        if (original_filename.empty()) original_filename = "upload.bin";
        
        std::string owner_email = msg.get_part_by_name("owner_email").body;
        std::string allowed_email = msg.get_part_by_name("allowed_email").body;
        std::string password = msg.get_part_by_name("password").body;
        
        auto op_part = msg.get_part_by_name("operation");
        std::string operation = op_part.body.empty() ? "HUFFMAN" : op_part.body;

        std::string file_id = generate_uuid();
        std::string input_path = "../storage/" + file_id + "_raw";
        std::string output_path = "../storage/" + file_id + ".compressed";
        
        std::ofstream out(input_path, std::ios::binary);
        out.write(file_part.body.c_str(), file_part.body.size());
        out.close();

        long long original_size = std::filesystem::file_size(input_path);
        long long compressed_size = 0;
        double ratio = 0.0;
        int time_ms = 0;

        try {
            auto start = std::chrono::high_resolution_clock::now();
            if (operation == "HUFFMAN") {
                auto result = Huffman::Compress(input_path, output_path);
                time_ms = result.processing_time_ms;
            } else if (operation == "ZIP") {
                std::string temp_dir = "../storage/tmp_" + file_id;
                std::filesystem::create_directories(temp_dir);
                std::string safe_filename = original_filename;
                std::replace(safe_filename.begin(), safe_filename.end(), '/', '_');
                std::replace(safe_filename.begin(), safe_filename.end(), '\\', '_');
                std::string temp_input = temp_dir + "/" + safe_filename;
                std::filesystem::copy_file(input_path, temp_input);
                
                std::string zip_out = output_path + ".zip";
                std::string cmd = "cd \"" + temp_dir + "\" && zip -j \"../../storage/" + file_id + ".compressed.zip\" \"" + safe_filename + "\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                std::filesystem::remove_all(temp_dir);
                
                if (ret != 0 || !std::filesystem::exists(zip_out)) {
                    throw std::runtime_error("ZIP compression failed");
                }
                std::filesystem::rename(zip_out, output_path);
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "DECOMPRESS") {
                if (!Huffman::Decompress(input_path, output_path)) {
                    throw std::runtime_error("Huffman decompression failed");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "UNZIP") {
                std::string temp_dir = "../storage/temp_unzip_" + file_id;
                std::filesystem::create_directories(temp_dir);
                std::string cmd = "unzip -q -j \"" + input_path + "\" -d \"" + temp_dir + "\"";
                int ret = std::system(cmd.c_str());
                
                if (ret != 0) {
                    std::filesystem::remove_all(temp_dir);
                    throw std::runtime_error("UNZIP failed. Ensure file is a valid ZIP.");
                }
                
                bool found = false;
                for (const auto& entry : std::filesystem::directory_iterator(temp_dir)) {
                    if (entry.is_regular_file()) {
                        std::filesystem::rename(entry.path(), output_path);
                        original_filename = entry.path().filename().string();
                        found = true;
                        break;
                    }
                }
                
                std::filesystem::remove_all(temp_dir);
                if (!found) {
                    throw std::runtime_error("UNZIP failed: No files found in archive.");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "TARGZ") {
                std::string tar_out = output_path + ".tar.gz";
                std::string cmd = "tar -czf \"" + tar_out + "\" -C \"../storage\" \"" + file_id + "_raw\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                if (ret != 0 || !std::filesystem::exists(tar_out)) {
                    throw std::runtime_error("TAR.GZ compression failed");
                }
                std::filesystem::rename(tar_out, output_path);
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "PDF") {
                std::string cmd = "gs -sDEVICE=pdfwrite -dCompatibilityLevel=1.4 -dPDFSETTINGS=/screen -dNOPAUSE -dQUIET -dBATCH -sOutputFile=\"" + output_path + "\" \"" + input_path + "\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                if (ret != 0 || !std::filesystem::exists(output_path)) {
                    throw std::runtime_error("PDF compression failed. Ensure Ghostscript is installed.");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "JPG") {
                std::string cmd = "sips -s format jpeg -s formatOptions 40 \"" + input_path + "\" --out \"" + output_path + "\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                if (ret != 0 || !std::filesystem::exists(output_path)) {
                    throw std::runtime_error("JPG compression failed.");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "PNG") {
                std::string cmd = "sips -s format png \"" + input_path + "\" --out \"" + output_path + "\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                if (ret != 0 || !std::filesystem::exists(output_path)) {
                    throw std::runtime_error("PNG compression failed.");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else if (operation == "VIDEO") {
                std::string cmd = "ffmpeg -i \"" + input_path + "\" -vcodec libx264 -crf 28 -preset fast -acodec aac -b:a 128k -y \"" + output_path + "\" > /dev/null 2>&1";
                int ret = std::system(cmd.c_str());
                if (ret != 0 || !std::filesystem::exists(output_path)) {
                    throw std::runtime_error("Video compression failed. Ensure FFmpeg is installed.");
                }
                auto end = std::chrono::high_resolution_clock::now();
                time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            } else {
                throw std::runtime_error("Invalid operation type: " + operation);
            }

            compressed_size = std::filesystem::file_size(output_path);
            ratio = ((double)compressed_size / (original_size > 0 ? original_size : 1)) * 100.0;

            if (operation == "DECOMPRESS") {
                size_t pos = original_filename.rfind(".huff");
                if (pos != std::string::npos && pos == original_filename.length() - 5) {
                    original_filename = original_filename.substr(0, pos);
                }
            }

            Database::InsertLog(file_id, original_filename, owner_email, allowed_email, password, original_size, compressed_size, ratio, time_ms, operation);
            
            // Cleanup raw file
            std::filesystem::remove(input_path);
            
            crow::json::wvalue res;
            res["success"] = true;
            res["file_id"] = file_id;
            res["original_size"] = original_size;
            res["compressed_size"] = compressed_size;
            res["ratio"] = ratio;
            res["time_ms"] = time_ms;
            
            return crow::response(200, res);
        } catch (const std::exception& e) {
            if (std::filesystem::exists(input_path)) {
                std::filesystem::remove(input_path);
            }
            return crow::response(500, std::string("{\"error\":\"") + e.what() + "\"}");
        }
    });

    CROW_ROUTE(app, "/api/download/<string>")
    ([](const crow::request& req, crow::response& res, std::string file_id) {
        char* email_ptr = req.url_params.get("email");
        std::string email = email_ptr ? email_ptr : "";
        
        char* pass_ptr = req.url_params.get("password");
        std::string password = pass_ptr ? pass_ptr : "";
        
        CompressionLog log;
        if (!Database::GetLog(file_id, log)) {
            res.code = 404;
            res.write("File not found in database");
            res.end();
            return;
        }
        
        if (log.owner_email != email && log.allowed_email != email) {
            res.code = 403;
            res.write("Unauthorized");
            res.end();
            return;
        }

        if (log.has_password && log.file_password != password) {
            res.code = 401;
            res.write("Incorrect password");
            res.end();
            return;
        }

        std::string filepath = "../storage/" + file_id + ".compressed";
        if (!std::filesystem::exists(filepath)) {
            res.code = 404;
            res.write("File not found on disk");
            res.end();
            return;
        }
        
        std::ifstream is(filepath, std::ios::in | std::ios::binary);
        if (!is) {
            res.code = 404;
            res.write("File not found on disk");
            res.end();
            return;
        }
        
        is.seekg(0, std::ios::end);
        size_t size = is.tellg();
        std::string buffer(size, '\0');
        is.seekg(0);
        is.read(&buffer[0], size); 
        
        res.body = std::move(buffer);
        res.add_header("Content-Disposition", "attachment; filename=\"" + log.filename + "\"");
        res.add_header("Content-Type", "application/octet-stream");
        res.end();
    });

    CROW_ROUTE(app, "/api/history")
    ([](const crow::request& req) {
        char* email_ptr = req.url_params.get("email");
        std::string email = email_ptr ? email_ptr : "";
        if (email.empty()) {
            return crow::response(400, "{\"error\":\"Missing email parameter\"}");
        }

        auto history = Database::GetHistory(email);
        std::vector<crow::json::wvalue> json_history;
        for (const auto& log : history) {
            crow::json::wvalue j;
            j["id"] = log.id;
            j["file_id"] = log.file_id;
            j["filename"] = log.filename;
            j["owner_email"] = log.owner_email;
            j["allowed_email"] = log.allowed_email;
            j["has_password"] = log.has_password;
            j["original_size"] = log.original_size_bytes;
            j["compressed_size"] = log.compressed_size_bytes;
            j["ratio"] = log.compression_ratio;
            j["time_ms"] = log.processing_time_ms;
            j["operation"] = log.operation_type;
            j["created_at"] = log.created_at;
            json_history.push_back(std::move(j));
        }
        return crow::response(crow::json::wvalue(json_history));
    });

    CROW_ROUTE(app, "/api/history/<int>").methods(crow::HTTPMethod::DELETE)
    ([](const crow::request& req, int id) {
        char* email_ptr = req.url_params.get("email");
        std::string email = email_ptr ? email_ptr : "";
        if (email.empty()) {
            return crow::response(400, "{\"error\":\"Missing email parameter\"}");
        }

        std::string file_id;
        if (Database::DeleteLog(id, email, file_id)) {
            std::string filepath = "../storage/" + file_id + ".compressed";
            if (std::filesystem::exists(filepath)) {
                std::filesystem::remove(filepath);
            }
            return crow::response(200, "{\"success\":true}");
        }
        return crow::response(403, "{\"error\":\"Not found or unauthorized\"}");
    });

    CROW_ROUTE(app, "/api/users").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body || !body.has("email")) {
            return crow::response(400, "{\"error\":\"Invalid JSON or missing email\"}");
        }
        
        std::string email = body["email"].s();
        std::string display_name = body.has("displayName") ? body["displayName"].s() : std::string("");
        std::string photo_url = body.has("photoURL") ? body["photoURL"].s() : std::string("");
        
        Database::SaveUser(email, display_name, photo_url);
        return crow::response(200, "{\"success\":true}");
    });

    CROW_ROUTE(app, "/api/register").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body || !body.has("email") || !body.has("password")) {
            return crow::response(400, "{\"error\":\"Missing email or password\"}");
        }
        std::string email = body["email"].s();
        std::string password = body["password"].s();
        
        std::string hash_cmd = "echo -n '" + password + "' | shasum -a 256 | awk '{print $1}'";
        char buffer[128];
        std::string hashed;
        FILE* pipe = popen(hash_cmd.c_str(), "r");
        if (pipe) {
            if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                hashed = buffer;
                hashed.erase(hashed.find_last_not_of(" \n\r\t") + 1);
            }
            pclose(pipe);
        }

        if (Database::RegisterUser(email, hashed)) {
            return crow::response(200, "{\"success\":true}");
        }
        return crow::response(400, "{\"error\":\"Registration failed (user may already exist)\"}");
    });

    CROW_ROUTE(app, "/api/login").methods(crow::HTTPMethod::POST)
    ([](const crow::request& req) {
        auto body = crow::json::load(req.body);
        if (!body || !body.has("email") || !body.has("password")) {
            return crow::response(400, "{\"error\":\"Missing email or password\"}");
        }
        std::string email = body["email"].s();
        std::string password = body["password"].s();
        
        std::string hash_cmd = "echo -n '" + password + "' | shasum -a 256 | awk '{print $1}'";
        char buffer[128];
        std::string hashed;
        FILE* pipe = popen(hash_cmd.c_str(), "r");
        if (pipe) {
            if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                hashed = buffer;
                hashed.erase(hashed.find_last_not_of(" \n\r\t") + 1);
            }
            pclose(pipe);
        }

        std::string display_name, photo_url;
        if (Database::AuthenticateUser(email, hashed, display_name, photo_url)) {
            crow::json::wvalue res;
            res["email"] = email;
            res["displayName"] = display_name;
            res["photoURL"] = photo_url;
            return crow::response(200, res);
        }
        return crow::response(401, "{\"error\":\"Invalid credentials\"}");
    });

    app.port(8080).multithreaded().run();
    return 0;
}
