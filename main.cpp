#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unordered_set>
//cache_simulator arquivo_de_entrada (utilizando a configuração default)
//cache_simulator <nsets_iL1>: <bsize_iL1>: <assoc_iL1> <nsets_dL1>: <bsize_dL1>: <assoc_dL1> arquivo_de_entrada
//cache_simulator <nsets_iL1>: <bsize_iL1>: <assoc_iL1> <nsets_dL1>: <bsize_dL1>: <assoc_dL1> <nsets_L2>:<bsize_L2>:<assoc_L2> arquivo_de_entrada

#define LIMITE_DADOS 0x20000000   // 512MB: abaixo disso é dado, acima é instrução

    typedef struct {
        int valido;       // 0 = vazia, 1 = ocupada
        unsigned int tag; // qual bloco está aqui
    } Celula;

    typedef struct {
        int nsets;
        int bsize;
        int assoc;
        int bits_offset;   // log2(bsize)
        int bits_indice;   // log2(nsets)
        Celula *celulas;   // a tabela de células
        std::unordered_set<unsigned int> *vistos; // blocos já acessados (para miss compulsório)
        int acessos;
        int hits;
        int misses;
        int misses_compulsorios;
        int misses_conflito_capacidade;
    } Cache;

void cache_init(Cache *c, int nsets, int bsize, int assoc);
void cache_free(Cache *c);
int  cache_acessa(Cache *c, unsigned int endereco);
void cache_relatorio(const char *nome, Cache *c);
int  potencia_de_2(int x);

int main(int argc,char** argv){

    if(argc != 2 && argc != 8 && argc != 11){
        std::cout << "Use das seguintes formas:" << "\n" << "./main.cpp arquivo_de_entrada (utilizando a configuracao default)" << std::endl;
        std::cout << "./main.cpp nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 arquivo_de_entrada" << std::endl;
        std::cout << "./main.cpp nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 nsets_L2 bsize_L2 assoc_L2 arquivo_de_entrada" << std::endl;
        return 1;
    }

    int nsets_iL1, bsize_iL1, assoc_iL1;
    int nsets_dL1, bsize_dL1, assoc_dL1;
    int nsets_L2, bsize_L2, assoc_L2;

    // configuração default: mapeamento direto, bloco de 4 bytes, 64 conjuntos (L1 e L2)
    if (argc == 2) { 
        assoc_iL1 = 1; bsize_iL1 = 4; nsets_iL1 = 32;
        assoc_dL1 = 1; bsize_dL1 = 4; nsets_dL1 = 32;
        assoc_L2  = 1; bsize_L2  = 4; nsets_L2  = 64;
    }

    if (argc >= 8) {
        nsets_iL1 = std::stoi(argv[1]);
        bsize_iL1 = std::stoi(argv[2]);
        assoc_iL1 = std::stoi(argv[3]);

        nsets_dL1 = std::stoi(argv[4]);
        bsize_dL1 = std::stoi(argv[5]);
        assoc_dL1 = std::stoi(argv[6]);
    }

     if (argc == 11) {
        nsets_L2 = std::stoi(argv[7]);
        bsize_L2 = std::stoi(argv[8]);
        assoc_L2 = std::stoi(argv[9]);
    } else if (argc == 8) {
        assoc_L2  = 1; bsize_L2  = 4; nsets_L2  = 64;
    }

    std::string arquivo_de_entrada = argv[argc - 1];

    // nsets e bsize precisam ser potências de 2 (índice e offset são bits do endereço); assoc só precisa ser > 0
    if (!potencia_de_2(nsets_iL1) || !potencia_de_2(bsize_iL1) || assoc_iL1 < 1 ||
        !potencia_de_2(nsets_dL1) || !potencia_de_2(bsize_dL1) || assoc_dL1 < 1 ||
        !potencia_de_2(nsets_L2)  || !potencia_de_2(bsize_L2)  || assoc_L2  < 1) {
        printf("Erro: nsets e bsize devem ser potencias de 2 e assoc deve ser >= 1\n");
        return 1;
    }

    Cache L1_dados, L1_instrucoes, L2;

    cache_init(&L1_dados,        nsets_dL1, bsize_dL1, assoc_dL1);
    cache_init(&L1_instrucoes,   nsets_iL1, bsize_iL1, assoc_iL1);
    cache_init(&L2,              nsets_L2,  bsize_L2,  assoc_L2);

    FILE *arquivo = fopen(arquivo_de_entrada.c_str(), "rb");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo\n");
        return 1;
    }

    srand(1); // semente fixa: substituição randômica, mas resultados reproduzíveis

    unsigned int endereco;
    int k = 0;
    while (fread(&endereco, sizeof(unsigned int), 1, arquivo) == 1) {
        // escolhe a L1 conforme a região do endereço
        Cache *L1 = (endereco < LIMITE_DADOS) ? &L1_dados : &L1_instrucoes;

        // se der miss na L1, o acesso desce para a L2 (que já carrega o bloco em caso de miss)
        if (!cache_acessa(L1, endereco)) {
            cache_acessa(&L2, endereco);
        }
        k++;
    }

    fclose(arquivo);

    printf("Total de enderecos lidos: %d\n\n", k);
    cache_relatorio("L1 de instrucoes", &L1_instrucoes);
    cache_relatorio("L1 de dados", &L1_dados);
    cache_relatorio("L2 unificada", &L2);

    cache_free(&L1_dados);
    cache_free(&L1_instrucoes);
    cache_free(&L2);

    return 0;
}


void cache_init(Cache *c, int nsets, int bsize, int assoc) {
    c->nsets = nsets;
    c->bsize = bsize;
    c->assoc = assoc;
    c->bits_offset = (int) std::log2(bsize);
    c->bits_indice = (int) std::log2(nsets);
    c->celulas = (Celula *) calloc(nsets * assoc, sizeof(Celula));
    c->vistos = new std::unordered_set<unsigned int>();
    c->acessos = 0;
    c->hits = 0;
    c->misses = 0;
    c->misses_compulsorios = 0;
    c->misses_conflito_capacidade = 0;
}

void cache_free(Cache *c) {
    free(c->celulas);
    delete c->vistos;
}

// Retorna 1 se foi hit, 0 se foi miss (e nesse caso o bloco é carregado na cache)
int cache_acessa(Cache *c, unsigned int endereco) {
    c->acessos++;

    unsigned int bloco  = endereco >> c->bits_offset;      // tira o offset
    unsigned int indice = bloco & (c->nsets - 1);           // bits do índice (conjunto)
    unsigned int tag    = bloco >> c->bits_indice;          // o restante é a tag

    Celula *conjunto = &c->celulas[indice * c->assoc];      // primeira via do conjunto

    // procura o bloco nas vias do conjunto
    for (int k = 0; k < c->assoc; k++) {
        if (conjunto[k].valido && conjunto[k].tag == tag) {
            c->hits++;
            return 1;
        }
    }

    // miss: compulsório se o bloco nunca foi acessado antes, senão capacidade/conflito
    c->misses++;
    if (c->vistos->insert(bloco).second) {
        c->misses_compulsorios++;
    } else {
        c->misses_conflito_capacidade++;
    }

    // escolhe a via a substituir: primeiro uma vazia, se não houver, aleatória
    int via = -1;
    for (int k = 0; k < c->assoc; k++) {
        if (!conjunto[k].valido) {
            via = k;
            break;
        }
    }
    if (via == -1) {
        via = rand() % c->assoc;
    }

    conjunto[via].valido = 1;
    conjunto[via].tag = tag;
    return 0;
}

void cache_relatorio(const char *nome, Cache *c) {
    float hit_ratio = 0, miss_ratio = 0;
    if (c->acessos > 0) {
        hit_ratio  = (float) c->hits   / c->acessos;
        miss_ratio = (float) c->misses / c->acessos;
    }

    printf("=== %s (nsets=%d, bsize=%d, assoc=%d) ===\n", nome, c->nsets, c->bsize, c->assoc);
    printf("Total de acessos:            %d\n", c->acessos);
    printf("Total de hits:               %d (hit ratio: %.4f)\n", c->hits, hit_ratio);
    printf("Total de misses:             %d (miss ratio: %.4f)\n", c->misses, miss_ratio);
    printf("  Misses compulsorios:       %d\n", c->misses_compulsorios);
    printf("  Misses capacidade+conflito: %d\n\n", c->misses_conflito_capacidade);
}

int potencia_de_2(int x) {
    return x > 0 && (x & (x - 1)) == 0;
}