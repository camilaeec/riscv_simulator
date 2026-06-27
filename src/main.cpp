#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <cstdint>
#include "cpu.h"

using namespace std;

void print_help() {
    cout << "Comandos disponibles:\n"
         << "  step              - Ejecutar siguiente instrucción\n"
         << "  step N            - Ejecutar N instrucciones\n"
         << "  pc                - Mostrar contador de programa\n"
         << "  regs [x1 x2 ...]  - Mostrar registros (todos si no hay argumentos)\n"
         << "  mem ADDR [END]    - Mostrar memoria en rango [ADDR, END]\n"
         << "  disasm [N]        - Desensamblar N instrucciones desde PC\n"
         << "  dump FILE         - Guardar estado en archivo\n"
         << "  help              - Mostrar esta ayuda\n"
         << "  exit              - Salir\n";
}

void print_memory(const CPU& cpu, uint32_t start, uint32_t end) {
    cout << "Memoria (0x" << hex << setfill('0') << setw(8) << start 
         << "-0x" << setw(8) << end << "): ";
    for (uint32_t addr = start; addr <= end; addr++) {
        cout << setw(2) << (int)cpu.read_byte(addr) << " ";
    }
    cout << dec << endl;
}

void print_registers(const CPU& cpu, const vector<string>& reg_names = {}) {
    if (reg_names.empty()) {
        // Mostrar todos los registros
        for (int i = 0; i < 32; i++) {
            cout << "x" << setfill(' ') << setw(2) << i << " = 0x" 
                 << hex << setfill('0') << setw(8) << cpu.get_register(i) << dec << "\n";
        }
    } else {
        // Mostrar registros específicos
        for (const string& name : reg_names) {
            int reg_num = stoi(name.substr(1));
            if (reg_num >= 0 && reg_num < 32) {
                cout << name << " = 0x" << hex << setfill('0') << setw(8) 
                     << cpu.get_register(reg_num) << dec << "\n";
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "Uso: " << argv[0] << " <archivo_binario>" << endl;
        return 1;
    }

    CPU cpu;
    string program_file = argv[1];

    // Cargar programa
    ifstream file(program_file, ios::binary);
    if (!file.is_open()) {
        cerr << "Error: No se puede abrir archivo \"" << program_file << "\"" << endl;
        return 1;
    }

    // Leer archivo binario y cargar en memoria
    file.seekg(0, ios::end);
    size_t file_size = file.tellg();
    file.seekg(0, ios::beg);
    
    vector<uint8_t> buffer(file_size);
    file.read(reinterpret_cast<char*>(buffer.data()), file_size);
    file.close();

    // Cargar en memoria a partir de 0x00000000
    for (size_t i = 0; i < buffer.size(); i++) {
        cpu.write_byte(i, buffer[i]);
    }

    cout << "\"" << program_file << "\" cargado a memoria (" << dec << file_size 
         << " bytes)." << endl;
    cout << "Escribe 'help' para ver los comandos disponibles." << endl;

    string line;
    while (true) {
        cout << "> ";
        if (!getline(cin, line)) break;

        // Parsear comando
        istringstream iss(line);
        string cmd;
        iss >> cmd;

        if (cmd.empty()) continue;

        if (cmd == "exit" || cmd == "quit") {
            cout << "See you next time...\n";
            cout << "Program exited with code 0." << endl;
            break;
        }
        else if (cmd == "help") {
            print_help();
        }
        else if (cmd == "pc") {
            cout << "pc = 0x" << hex << setfill('0') << setw(8) 
                 << cpu.get_pc() << dec << endl;
        }
        else if (cmd == "step") {
            string count_str;
            int count = 1;
            if (iss >> count_str) {
                count = stoi(count_str);
            }
            
            for (int i = 0; i < count; i++) {
                try {
                    cpu.execute_instruction();
                    cout << "Instrucción ejecutada (PC = 0x" << hex << setfill('0') 
                         << setw(8) << cpu.get_pc() << dec << ")" << endl;
                } catch (const exception& e) {
                    cerr << "Error: " << e.what() << endl;
                    break;
                }
            }
        }
        else if (cmd == "regs") {
            vector<string> reg_names;
            string reg;
            while (iss >> reg) {
                reg_names.push_back(reg);
            }
            print_registers(cpu, reg_names);
        }
        else if (cmd == "mem") {
            string start_str, end_str;
            if (!(iss >> start_str)) {
                cerr << "Uso: mem ADDR [END_ADDR]" << endl;
                continue;
            }
            
            uint32_t start = stoul(start_str, nullptr, 16);
            uint32_t end = start + 3;
            
            if (iss >> end_str) {
                end = stoul(end_str, nullptr, 16);
            }
            
            print_memory(cpu, start, end);
        }
        else if (cmd == "disasm") {
            string count_str;
            int count = 10;
            if (iss >> count_str) {
                count = stoi(count_str);
            }
            
            uint32_t pc = cpu.get_pc();
            for (int i = 0; i < count; i++) {
                uint32_t instr = cpu.read_word(pc);
                cout << "0x" << hex << setfill('0') << setw(8) << pc << ": "
                     << setw(8) << instr << " " << cpu.disassemble(instr) << dec << endl;
                pc += 4;
            }
        }
        else if (cmd == "dump") {
            string filename;
            if (iss >> filename) {
                ofstream out(filename);
                out << "PC: 0x" << hex << setfill('0') << setw(8) << cpu.get_pc() << dec << "\n";
                out << "\nRegistros:\n";
                for (int i = 0; i < 32; i++) {
                    out << "x" << setfill(' ') << setw(2) << i << " = 0x" 
                        << hex << setfill('0') << setw(8) << cpu.get_register(i) << dec << "\n";
                }
                out.close();
                cout << "Estado guardado en " << filename << endl;
            }
        }
        else {
            cerr << "Comando desconocido: " << cmd << endl;
            cout << "Escribe 'help' para ver los comandos disponibles." << endl;
        }
    }

    return 0;
}
