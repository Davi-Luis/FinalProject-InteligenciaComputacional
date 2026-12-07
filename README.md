# Projeto de Inteligência Computacional: UMApHMP-CVaR

Implementação de metaheurísticas (**GRASP** e **Iterated Greedy (IG)**) para o problema de localização de *p-hubs* avesso ao risco, com alocação múltipla sob incerteza, utilizando a medida *Conditional Value at Risk* (CVaR).

---

## Requisitos

- Compilador C++ compatível com **C++17** (ex.: `g++` do MinGW no Windows ou GCC no Linux).
- Instâncias oficiais da literatura (arquivos `.txt`) armazenadas em uma pasta chamada `instancias/`, localizada na raiz do projeto.

---

## Como Compilar

### 1. Teste Individual (`main.cpp`)

Permite executar instâncias individualmente, testar a função objetivo (CVaR) e avaliar métodos isolados.

**Windows (MinGW):**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp main.cpp -o programa.exe
```

**Linux:**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp main.cpp -o programa
```

### 2. Calibração de Parâmetros (`calibracao.cpp`)

Executa a busca automática pelos melhores parâmetros (`alphaRcl` do GRASP e `d` do IG), utilizando 20% das instâncias de treino.

**Windows (MinGW):**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp calibracao.cpp -o calibrar.exe
```

**Linux:**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp calibracao.cpp -o calibrar
```

### 3. Bateria Oficial de Testes (`experimentos.cpp`)

Executa os testes em lote, utilizando múltiplas sementes aleatórias, e gera o arquivo de resultados `resultados.csv`.

**Windows (MinGW):**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp experimentos.cpp -o rodar_testes.exe
```

**Linux:**

```bash
g++ -O3 -std=c++17 Problem.cpp Solution.cpp IteratedGreedy.cpp Grasp.cpp experimentos.cpp -o rodar_testes
```

---

## Exemplos de Execução

### A. Execução Individual

O executável `programa.exe` permite testar uma única instância, informando os parâmetros necessários via linha de comando.

**Sintaxe:**

```bash
<programa> <arquivo> <n> <cenarios> <p> <alpha> <beta> <seed> <metodo> [parametros_extras...]
```

**Exemplo 1 — Validar o gabarito ótimo da Tabela 1 do artigo:**

Modo `eval`, utilizando os hubs 2, 12 e 21.

```bash
./programa.exe instancias/CAB-High10.txt 25 10 3 0.4 0.8 1 eval 2 12 21
```

**Exemplo 2 — Executar o GRASP:**

30 iterações, com `alphaRcl = 0.2`.

```bash
./programa.exe instancias/CAB-High10.txt 25 10 3 0.4 0.8 1 grasp 30 0.2
```

**Exemplo 3 — Executar o Iterated Greedy (IG):**

```bash
./programa.exe instancias/CAB-High10.txt 25 10 3 0.4 0.8 1 ig
```

### B. Execução da Calibração

Após compilar, execute o binário de calibração para exibir os melhores parâmetros encontrados:

```bash
./calibrar.exe
```

No Linux:

```bash
./calibrar
```

### C. Execução da Bateria de Experimentos

Executa todas as instâncias selecionadas com 10 sementes diferentes e gera o relatório consolidado `resultados.csv`.

**Windows:**

```bash
./rodar_testes.exe
```

**Linux:**

```bash
./rodar_testes
```

---

## Resultados

Os resultados da bateria de experimentos são consolidados no arquivo `resultados.csv`, permitindo a análise comparativa do desempenho das metaheurísticas implementadas.