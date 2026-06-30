#include <iostream>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <string>
#include <cstdio>

#define SWITCHES_IPS_ARQUIVO "definitive/input/ip.txt"
#define ARQUIVO_SAIDA_RESULTADO "definitive/output/resultado_portas_ordenado.txt"

struct SwitchObj {
    std::string ip;
    std::unordered_map<std::string, int> portas;
};

std::string trim(std::string str) {
    str.erase(
        std::remove_if(str.begin(), str.end(),
            [](char c) {
                return c == '=' || c == ' ';
            }),
        str.end());
    return str;
}

bool comparaIP(const std::string& ip1, const std::string& ip2) {
    int a1 = 0, b1 = 0, c1 = 0, d1 = 0;
    int a2 = 0, b2 = 0, c2 = 0, d2 = 0;
    
    if (sscanf(ip1.c_str(), "%d.%d.%d.%d", &a1, &b1, &c1, &d1) == 4 &&
        sscanf(ip2.c_str(), "%d.%d.%d.%d", &a2, &b2, &c2, &d2) == 4) {
        if (a1 != a2) return a1 < a2;
        if (b1 != b2) return b1 < b2;
        if (c1 != c2) return c1 < c2;
        return d1 < d2;
    }
    return ip1 < ip2;
}

bool comparaPortaNatural(const std::string& a, const std::string& b) {
    int i = 0, j = 0;
    while (i < a.length() && j < b.length()) {
        if (isdigit(a[i]) && isdigit(b[j])) {
            int numA = 0, numB = 0;
            while (i < a.length() && isdigit(a[i])) { 
                numA = numA * 10 + (a[i] - '0'); 
                i++; 
            }
            while (j < b.length() && isdigit(b[j])) { 
                numB = numB * 10 + (b[j] - '0'); 
                j++; 
            }
            if (numA != numB) return numA < numB;
        } else {
            if (a[i] != b[j]) return a[i] < b[j];
            i++; 
            j++;
        }
    }
    return a.length() < b.length();
}

int main() {
    std::unordered_map<std::string, SwitchObj> switches;

    std::ifstream ips_input(SWITCHES_IPS_ARQUIVO);
    if (!ips_input.is_open()) {
        std::cerr << "[Erro de arquivo] Erro ao carregar arquivo de entrada.\n";
        return 1;
    }

    std::string linha;
    while (std::getline(ips_input, linha)) {
        linha = trim(linha);
        if (!linha.empty()) {
            switches[linha] = SwitchObj{linha, {}};
        }
    }
    ips_input.close();

    const std::string PARENT_DIR = "definitive/output/summary/";

    // ATENÇÃO: Edite as datas, horários e turnos abaixo de acordo com as coletas que você deseja consolidar.
    std::vector<std::string> dias = {"2026-06-01/", "2026-06-02/", "2026-06-03/"};
    std::vector<std::string> horarios = {"manha/", "tarde/", "noite/"};
    std::vector<std::string> turnos = {"12", "34", "56"};
    
    std::string arquivo = "";
    
    for (size_t i = 0; i < dias.size(); i++) {
        for (size_t j = 0; j < horarios.size(); j++) {
            for (size_t k = 0; k < turnos.size(); k++) {
                
                arquivo = PARENT_DIR + dias[i] + horarios[j] + static_cast<char>(std::toupper(horarios[j][0])) + turnos[k] + "/summary.txt";
                
                std::ifstream conciso(arquivo);
                if (!conciso.is_open()) {
                    std::cerr << "[Aviso] Arquivo nao encontrado ou falha na leitura: " << arquivo << "\n";
                    continue; 
                }

                std::string linha_interior;
                std::string ip_atual = "";

                while (std::getline(conciso, linha_interior)) {
                    if (linha_interior.empty()) continue;

                    if (linha_interior[0] == '=') {
                        ip_atual = trim(linha_interior);
                    } else {
                        if (!ip_atual.empty() && switches.count(ip_atual) > 0) {
                            std::string porta = linha_interior; 
                            switches[ip_atual].portas[porta]++;
                        }
                    }
                }
                conciso.close();
            }
        }
    }

    std::ofstream saida_txt(ARQUIVO_SAIDA_RESULTADO);
    if (!saida_txt.is_open()) {
        std::cerr << "[Erro de arquivo] Nao foi possivel criar o arquivo de saida.\n";
        return 1;
    }

    std::vector<std::string> ips_ordenados;
    for (const auto& par_switch : switches) {
        ips_ordenados.push_back(par_switch.first);
    }
    std::sort(ips_ordenados.begin(), ips_ordenados.end(), comparaIP);

    saida_txt << "=== RESULTADOS DO LEVANTAMENTO DE PORTAS ===\n\n";
    
    for (const std::string& ip : ips_ordenados) {
        const SwitchObj& sw = switches[ip];
        if (sw.portas.empty()) continue; 

        saida_txt << "Switch IP: " << sw.ip << "\n";
        
        std::vector<std::pair<std::string, int>> portas_ordenadas(sw.portas.begin(), sw.portas.end());
        std::sort(portas_ordenadas.begin(), portas_ordenadas.end(), 
            [](const auto& a, const auto& b) {
                return comparaPortaNatural(a.first, b.first);
            }
        );

        for (const auto& par_porta : portas_ordenadas) {
            saida_txt << "  - Porta: " << par_porta.first 
                      << " | Ocorrencias: " << par_porta.second << "\n";
        }
        saida_txt << "------------------------------------------\n";
    }
    saida_txt.close();
    
    std::cout << "[Sucesso] Todas as portas foram salvas ordenadas em '" << ARQUIVO_SAIDA_RESULTADO << "'.\n";

    return 0;
}
