# IN1061 - Sistemas Distribuídos Avançados (IoT & Smart Cities)

Este repositório contém o material prático para o estudo de **Virtual IoT Devices (VIDs)** e Middlewares para Cidades Inteligentes. O objetivo é capacitar os alunos a desenvolverem camadas de software que virtualizam o sensoriamento físico.

## Estrutura do Projeto
- `/devices`: Código-fonte em C dos sensores virtuais (Recife, Jaboatão, etc).
- `CMakeLists.txt`: Configuração central de compilação.
- `build/`: Pasta gerada para artefatos de compilação (binários).

## Requisitos de Ambiente
Certifique-se de instalar as dependências de desenvolvimento (CURL e cJSON):
```bash
sudo apt update && sudo apt install build-essential cmake libcurl4-openssl-dev libcjson-dev```

# 1. Crie a pasta de build para manter a raiz limpa
mkdir -p build && cd build

# 2. Gere os arquivos de configuração do CMake
cmake ..

# 3. Compile o projeto
make

# Executando o dispositivo de Recife
./device_recife
