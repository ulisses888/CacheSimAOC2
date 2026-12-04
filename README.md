# Simulador de Caches

Trabalho da disciplina **Arquitetura e Organização de Computadores II**, 2026/2
Universidade Federal de Pelotas (UFPel)

**Autor:** Ulisses Junior

---

## Descrição

Simulador funcional e parametrizável de uma hierarquia de caches com dois níveis:

- **L1 separada (split):** uma cache de **instruções** e uma cache de **dados**;
- **L2 unificada (unified):** guarda dados e instruções.

A memória é endereçada a bytes e os endereços têm **32 bits**. O simulador lê um arquivo binário (.bin) com os endereços pedidos pelo processador, todos de leitura, e gera um relatório com acessos, hits, misses e a classificação dos misses de cada cache.

## Compilação

```bash
g++ main.cpp -o cache_simulator
```

## Uso

O simulador aceita três formas de chamada:

```bash
# 1. Configuração default
./cache_simulator arquivo_de_entrada

# 2. Configura as duas L1 (a L2 usa a configuração default)
./cache_simulator nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 arquivo_de_entrada

# 3. Configura as duas L1 e a L2
./cache_simulator nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 nsets_L2 bsize_L2 assoc_L2 arquivo_de_entrada
```

| Parâmetro | Significado |
|---|---|---|
| `nsets` | número de conjuntos |
| `bsize` | tamanho do bloco em bytes |
| `assoc` | associatividade (número de vias por conjunto) |

O tamanho de cada cache, em bytes, é `nsets × bsize × assoc`.

### Configuração default

| Cache | nsets | bsize | assoc | Organização |
|---|---|---|---|---|
| L1 de instruções | 32 | 4 | 1 | mapeamento direto |
| L1 de dados | 32 | 4 | 1 | mapeamento direto |
| L2 unificada | 64 | 4 | 1 | mapeamento direto |

### Exemplos

```bash
# L1 2-way com 16 conjuntos e blocos de 8 bytes; L2 4-way com 128 conjuntos e blocos de 16 bytes
./cache_simulator 16 8 2 16 8 2 128 16 4 enderecos.bin

# Totalmente associativa (nsets = 1) nas L1
./cache_simulator 1 4 32 1 4 32 enderecos.bin
```

## Arquivo de entrada

- Formato **binário**, com uma sequência de endereços de **32 bits** (4 bytes cada).
- Os endereços são lidos em ordem, um por vez, com `fread`, na ordem de bytes da máquina (little-endian em x86).
- Todos os acessos são de **leitura**; não há escritas.

## Funcionamento

### Escolha da L1

Os primeiros **512 MB** da memória principal são a área de **dados**, e o restante é a área de **instruções**:

- endereço `< 0x20000000` → **L1 de dados**
- endereço `≥ 0x20000000` → **L1 de instruções**

### Hierarquia

Para cada endereço lido:

1. Acessa a L1 escolhida.
2. Se for **hit**, termina ali.
3. Se for **miss**, o bloco é carregado na L1 e o acesso desce para a **L2**.
4. Se a L2 também der **miss**, o bloco é carregado na L2, como se viesse da memória principal.

### Divisão do endereço

```
| tag | índice | offset |
```

- `offset` = log2(bsize) bits: o byte dentro do bloco;
- `índice` = log2(nsets) bits: qual conjunto;
- `tag` = o restante dos 32 bits: identifica o bloco dentro do conjunto.

### Substituição

A política de substituição é **randômica**: em todo miss, a via que recebe o bloco é sorteada com `rand() % assoc`. A semente esta fixa (`srand(1)`), então os resultados são reproduzíveis mas pode ser alterada no código.

### Classificação dos misses

- **Compulsório (cold start):** a via sorteada ainda estava vazia (bit de validade igual a 0). Por isso o total de misses compulsórios nunca passa de `nsets × assoc`.
- **Capacidade + conflito:** a via sorteada já estava ocupada (bit de validade igual a 1), então o bloco que estava lá é substituído.

A separação entre misses de capacidade e de conflito (Hill e Smith, 1989) era um item extra opcional e não foi implementada.

## Saída

Exemplo com a configuração default e um arquivo de 16 endereços, todos na área de dados:

```
Total de enderecos lidos: 18000

=== L1 de instrucoes (nsets=32, bsize=4, assoc=1) ===
Total de acessos:            8000
Total de hits:               4776 (hit ratio: 0.5970)
Total de misses:             3224 (miss ratio: 0.4030)
  Misses compulsorios:       32
  Misses capacidade+conflito: 3192

=== L1 de dados (nsets=32, bsize=4, assoc=1) ===
Total de acessos:            10000
Total de hits:               4647 (hit ratio: 0.4647)
Total de misses:             5353 (miss ratio: 0.5353)
  Misses compulsorios:       32
  Misses capacidade+conflito: 5321

=== L2 unificada (nsets=64, bsize=4, assoc=1) ===
Total de acessos:            8577
Total de hits:               2755 (hit ratio: 0.3212)
Total de misses:             5822 (miss ratio: 0.6788)
  Misses compulsorios:       64
  Misses capacidade+conflito: 5758
```
