# Simulador RISC-V (RV32I)

## Descripción

Este proyecto implementa un simulador educativo de la arquitectura **RISC-V RV32I** desarrollado en **C++17**. El simulador permite cargar programas en formato binario, ejecutar instrucciones paso a paso e inspeccionar el estado interno del procesador mediante una interfaz de línea de comandos (CLI).

El objetivo del proyecto es reproducir el comportamiento básico de una CPU RISC-V de 32 bits, permitiendo observar la ejecución de instrucciones, el contenido de los registros y el estado de la memoria durante la simulación.

Desarrollado para la asignatura **CS3051 - Arquitectura de Computadores**.

---

## Características

* Simulación de una CPU RISC-V RV32I.
* 32 registros de propósito general (`x0` - `x31`).
* Contador de programa (PC).
* Memoria simulada direccionable de 4 MB.
* Carga de programas binarios (`.bin`).
* Ejecución paso a paso.
* Desensamblador integrado.
* Inspección de registros y memoria.
* Exportación del estado de ejecución a un archivo de texto.
* Interfaz interactiva mediante terminal.

---

## Requisitos

* Compilador compatible con **C++17**.
* GCC/G++ 7.0 o superior.
* Windows, Linux o macOS.

No se requieren dependencias externas.

---

## Estructura del Proyecto

```text
riscv_simulator/
├── README.md
├── include/
│   └── cpu.h
├── src/
│   ├── main.cpp
│   └── cpu.cpp
└── build/               # se guarda el ejecutable luego de compilar
```

### Archivos Principales

| Archivo         | Descripción                                         |
| --------------- | --------------------------------------------------- |
| `src/main.cpp`  | Interfaz interactiva por línea de comandos          |
| `src/cpu.cpp`   | Implementación del simulador y del ISA              |
| `include/cpu.h` | Definición de la clase CPU y estructuras auxiliares |

---

## Compilación

Desde la raíz del proyecto:

### Windows

```powershell
g++ -std=c++17 -Wall -Wextra -O2 ^
-Iinclude ^
src/main.cpp ^
src/cpu.cpp ^
-o build\riscv-simulator.exe
```

### Linux / macOS

```bash
mkdir -p build

g++ -std=c++17 -Wall -Wextra -O2 \
-Iinclude \
src/main.cpp \
src/cpu.cpp \
-o build/riscv-simulator
```

---

## Ejecución

Una vez compilado el proyecto:

### Windows

```powershell
.\build\riscv-simulator.exe programa.bin
```

### Linux / macOS

```bash
./build/riscv-simulator programa.bin
```

Al cargar correctamente un programa se mostrará un mensaje similar a:

```text
"programa.bin" cargado a memoria (N bytes).
Escribe 'help' para ver los comandos disponibles.
>
```

---

## Comandos Disponibles

| Comando            | Descripción                                 |
| ------------------ | ------------------------------------------- |
| `help`             | Muestra la ayuda                            |
| `step`             | Ejecuta una instrucción                     |
| `step N`           | Ejecuta N instrucciones                     |
| `pc`               | Muestra el valor actual del PC              |
| `regs`             | Muestra todos los registros                 |
| `regs x5 x6 ...`   | Muestra registros específicos               |
| `mem ADDR`         | Muestra 4 bytes desde una dirección         |
| `mem ADDR END`     | Muestra un rango de memoria                 |
| `disasm`           | Desensambla las siguientes 10 instrucciones |
| `disasm N`         | Desensambla N instrucciones                 |
| `dump archivo.txt` | Guarda el estado actual                     |
| `exit`             | Finaliza la simulación                      |

---

## Ejemplo de Sesión

```text
> pc
pc = 0x00000000

> disasm 4
0x00000000: 00a00293 addi x5, x0, 10
0x00000004: 01400313 addi x6, x0, 20
0x00000008: 006303b3 add x7, x5, x6
0x0000000c: 00000013 addi x0, x0, 0

> step 3

> regs x5 x6 x7
x5 = 0x0000000a
x6 = 0x00000014
x7 = 0x0000001e
```

---

## ISA Implementado

El simulador implementa instrucciones pertenecientes al conjunto base **RV32I**, incluyendo los formatos:

### Tipo R

* add
* sub
* sll
* slt
* sltu
* xor
* srl
* sra
* or
* and

### Tipo I

* addi
* slti
* sltiu
* xori
* ori
* andi
* slli
* srli
* srai
* jalr

### Load

* lb
* lh
* lw
* lbu
* lhu

### Store

* sb
* sh
* sw

### Branch

* beq
* bne
* blt
* bge
* bltu
* bgeu

### Tipo U

* lui
* auipc

### Tipo J

* jal

---

## Arquitectura Simulada

### Registros

* 32 registros de propósito general de 32 bits.
* Registro `x0` cableado permanentemente a cero.
* Las escrituras sobre `x0` son ignoradas.

### Memoria

* Espacio de memoria simulado de **4 MB**.
* Direccionamiento por byte.
* Formato Little-Endian.

### Contador de Programa

* Registro PC de 32 bits.
* Incremento normal de 4 bytes por instrucción.
* Modificado por instrucciones de salto y branch.

---

## Limitaciones

* Solo se soporta el conjunto base RV32I implementado.
* No se incluyen extensiones M, A, F, D ni C.
* No existe simulación de pipeline.
* No existe ejecución fuera de orden.
* No existe predicción de saltos.
* No existe sistema operativo ni llamadas al sistema.

---

## Conclusión

El simulador proporciona una implementación funcional de una CPU RISC-V RV32I orientada al aprendizaje de conceptos fundamentales de arquitectura de computadores, permitiendo observar de manera interactiva el proceso de ejecución de programas y el comportamiento interno del procesador.
