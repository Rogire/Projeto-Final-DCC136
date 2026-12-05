# Estrutura do Projeto

## Pastas

- `build/`: arquivos gerados pelo build.
- `docs/`: documentação e fundamentação teórica.
- `include/`: headers do projeto.
- `instances/`: instâncias e geradores de instâncias.
- `src/`: implementação dos headers.

## Instâncias

As instâncias têm como base os conjuntos CAB e TR. As variantes estocásticas são geradas pelos geradores de cenários.

Cada cenário possui duas matrizes `n x n`:

- matriz de custos;
- matriz de fluxos.

## Representação do problema

### `Instance.h`

Representação das instâncias do problema.

### `Scenario`

Representa um cenário da instância.

- `prob`: probabilidade do cenário.
- `cost`: matriz `n x n` de custos unitários de transporte.
- `flow`: matriz `n x n` de fluxos origem-destino.

### `Matrix`

Representação contígua para matrizes `n x n`.

### `Instance`

Representa a instância do problema.

- `n`: número de nós da rede.
- `p`: número de hubs a ativar.
- `alpha`: fator de desconto no transporte entre hubs.
- `beta`: nível de risco do CVaR.
- `scenarios`: cenários da instância.

## Função objetivo

### `FOeval.hpp`

Avalia soluções. Calcula o custo por cenário, o CVaR e funções auxiliares, como `greedyScore`.

## Metaheurísticas

### `Metaheuristic.hpp`

Classe base das metaheurísticas. Define interface comum para execução e acesso à melhor solução.

### `AG.hpp`

Implementação do algoritmo genético.

### `DE.hpp`

Implementação do algoritmo de evolução diferencial.

## Testes e benchmark

### `tests.hpp`

Executa testes, mede tempos e calcula métricas.

## Estruturas auxiliares

### `Result`

Estrutura para armazenar resultados de execução, como solução, custo e métricas.

## Utilitários

### `include_headers.h`

Inclusão unificada de headers padrão.

### `include_local.h`

Inclusão unificada de headers locais, evitando dependências circulares.

## Build

O build usa CMake. O `CMakeLists.txt` apenas compila.

Para compilar e executar:

```bash
./exec.sh