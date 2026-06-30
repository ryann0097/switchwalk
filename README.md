# SwitchWalk

Ferramenta de automação para inventário de switches via SNMP. O projeto realiza a coleta de informações utilizando `snmpwalk`, filtra apenas interfaces válidas em estado **UP** e consolida os resultados em um relatório final ordenado por endereço IP.

---

## Estrutura do Projeto

```text
definitive/
├── input/
│   └── ip.txt                  # Lista de IPs dos switches
│
├── output/
│   ├── errors/                 # Logs de erros durante a coleta
│   ├── logs/                   # Logs brutos gerados pelo SNMP
│   ├── summary/                # Resultado da filtragem das interfaces
│   └── resultado_portas_ordenado.txt
│
├── scripts/
│   ├── collector.env           # Configuração da coleta SNMP
│   └── collector.sh            # Script responsável pela coleta
│
└── src/
    ├── cleaner/
    │   └── cleaner.cpp         # Filtragem das interfaces válidas
    └── assembler/
        └── counter.cpp         # Consolidação dos resultados
```

---

## Configuração

Antes da execução, configure os arquivos abaixo:

1. Edite `definitive/scripts/collector.env` com as credenciais e parâmetros da conexão SNMP.

2. Preencha `definitive/input/ip.txt` com os endereços IP dos switches que serão consultados, utilizando **um IP por linha**.

---

## Fluxo de Processamento

O processamento ocorre em três etapas sequenciais:

```text
ip.txt
   │
   ▼
collector.sh
   │
   ▼
output/logs
   │
   ▼
cleaner.cpp
   │
   ▼
output/summary
   │
   ▼
counter.cpp
   │
   ▼
resultado_portas_ordenado.txt
```

---

## Execução

> [!IMPORTANT]
> Todos os comandos abaixo devem ser executados a partir da **raiz do repositório**.

### 1. Coleta dos Dados SNMP

Realiza consultas SNMP em todos os switches informados e armazena os logs brutos da coleta.

```bash
bash definitive/scripts/collector.sh
```

---

### 2. Filtragem das Interfaces

Compila e executa o módulo responsável por identificar apenas interfaces válidas em estado **UP**.

```bash
g++ -std=c++17 definitive/src/cleaner/cleaner.cpp -o cleaner
./cleaner
```

---

### 3. Consolidação dos Resultados

Compila e executa o módulo responsável por consolidar todas as interfaces encontradas e gerar o relatório final.

```bash
g++ -std=c++17 definitive/src/assembler/counter.cpp -o counter
./counter
```

---

## Arquivos Gerados

Durante a execução, o projeto produz os seguintes artefatos:

| Caminho                                | Descrição                            |
| -------------------------------------- | ------------------------------------ |
| `output/logs/`                         | Logs brutos obtidos via SNMP         |
| `output/errors/`                       | Registros de falhas durante a coleta |
| `output/summary/`                      | Interfaces válidas após a filtragem  |
| `output/resultado_portas_ordenado.txt` | Relatório consolidado final          |

---

## Resultado Final

Ao final da execução será gerado o arquivo:

```text
definitive/output/resultado_portas_ordenado.txt
```

O relatório apresenta:

* Switches organizados por endereço IP;
* Interfaces ativas encontradas em cada equipamento;
* Quantidade de portas em uso;
* Resultado consolidado para análise e inventário da infraestrutura.
