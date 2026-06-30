#include <iostream>
#include <fstream>
#include <vector>
#include <regex>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

#define LOG_BASE_DIR "definitive/output/logs"
#define OUTPUT_BASE_DIR "definitive/output/summary"

std::string to_lower(std::string str) {
    std::transform(
        str.begin(),
        str.end(),
        str.begin(),
        [](unsigned char c) {
            return std::tolower(c);
        }
    );
    return str;
}

bool is_prohibited(
    const std::string& line,
    const std::vector<std::regex>& prohibited_words
) {
    for (const auto& rgx : prohibited_words) {
        if (std::regex_search(line, rgx)) {
            return true;
        }
    }
    return false;
}

void process_file(const fs::path& input_file) {
    std::ifstream switches_list(input_file);
    if (!switches_list.is_open()) {
        std::cerr << "[ERRO] Couldn't open: " << input_file << "\n";
        return;
    }

    fs::path relative = fs::relative(input_file.parent_path(), LOG_BASE_DIR);
    fs::path output_dir = fs::path(OUTPUT_BASE_DIR) / relative;
    fs::create_directories(output_dir);

    fs::path output_file = output_dir / "summary.txt";
    std::ofstream summary(output_file);
    if (!summary.is_open()) {
        std::cerr << "[ERRO] Couldn't create: " << output_file << "\n";
        return;
    }

    // Lista de palavras proibidas nas portas. Modifique esta lista se quiser filtrar ou permitir termos adicionais.
    std::vector<std::regex> prohibited_words = {
        std::regex("unrouted"),
        std::regex("stack"),
        std::regex("vlan"),
        std::regex("null"),
        std::regex("inloop"),
        std::regex("channel"),
        std::regex("loopback"),
        std::regex("bridge")
    };

    std::string line;
    std::string current_host;

    while (std::getline(switches_list, line)) {
        std::string lower = to_lower(line);

        if (line.find("=====") != std::string::npos) {
            current_host = line;
            summary << "\n" << current_host << "\n";
            continue;
        }

        if (lower.find("[up]") == std::string::npos) {
            continue;
        }

        if (is_prohibited(lower, prohibited_words)) {
            continue;
        }

        summary << line << "\n";
    }

    std::cout << "[OK] " << input_file << " -> " << output_file << "\n";
}

int main() {
    if (!fs::exists(LOG_BASE_DIR)) {
        std::cerr << "[ERRO] Directory " << LOG_BASE_DIR << " does not exist.\n";
        return 1;
    }

    for (const auto& entry : fs::recursive_directory_iterator(LOG_BASE_DIR)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        fs::path file = entry.path();
        if (file.extension() != ".txt") {
            continue;
        }

        process_file(file);
    }

    std::cout << "\nFinished processing all collections.\n";
    return 0;
}
