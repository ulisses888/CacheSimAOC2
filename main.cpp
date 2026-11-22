#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cmath>
#include <cstdint>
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
        Celula *celulas;   // a tabela de células
        int acessos;
        int hits;
        int misses;
    } Cache;

void cache_init(Cache *c, int nsets, int bsize, int assoc);

int main(int argc,char** argv){
    
    if(argc != 2 && argc != 8 && argc != 11){
        std::cout << "Use das seguintes formas:" << "\n" << "./main.cpp arquivo_de_entrada (utilizando a configuracao default)" << std::endl;
        std::cout << "./main.cpp nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 arquivo_de_entrada" << std::endl;
        std::cout << "./main.cpp nsets_iL1 bsize_iL1 assoc_iL1 nsets_dL1 bsize_dL1 assoc_dL1 nsets_L2 bsize_L2 assoc_L2 arquivo_de_entrada" << std::endl;
        return 1;
    }

    int total_acessos = 0;
    int hits = 0; int misses_compulsorios = 0; int misses_conflito_capacidade = 0;
    float hit_ratio; float miss_ratio;
    
    int nsets_iL1, bsize_iL1, assoc_iL1;
    int nsets_dL1, bsize_dL1, assoc_dL1;
    int nsets_L2, bsize_L2, assoc_L2;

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


    //std::log2(x)
    //offset
    int bits_offset_iL1 = std::log2(bsize_iL1);
    int bits_offset_dL1 = std::log2(bsize_dL1);
    int bits_offset_L2 = std::log2(bsize_L2);
    //indice
    int indice_iL1 = std::log2(nsets_iL1);
    int indice_dL1 = std::log2(nsets_dL1);
    int indice_L2 = std::log2(nsets_L2);

    Cache L1_dados, L1_instrucoes, L2;

    cache_init(&L1_dados,        nsets_dL1, bsize_dL1, assoc_dL1);
    cache_init(&L1_instrucoes,   nsets_iL1, bsize_iL1, assoc_iL1);
    cache_init(&L2,              nsets_L2,  bsize_L2,  assoc_L2);

        FILE *arquivo = fopen(arquivo_de_entrada.c_str(), "rb");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo\n");
        return 1;
    }

    unsigned int endereco;
    int k = 0;
    while (fread(&endereco, sizeof(unsigned int), 1, arquivo) == 1) {
        if (endereco < LIMITE_DADOS) {
            printf("endereco %d: 0x%08X -> cache de dados\n", k, endereco);
        } else {
            printf("endereco %d: 0x%08X -> cache de instrucoes\n", k, endereco);
        }
        k++;
    }

    fclose(arquivo);


    return 0;
}


void cache_init(Cache *c, int nsets, int bsize, int assoc) {
    c->nsets = nsets;
    c->bsize = bsize;
    c->assoc = assoc;
    c->celulas = (Celula *) calloc(nsets * assoc, sizeof(Celula));
    c->acessos = 0;
    c->hits = 0;
    c->misses = 0;
}
