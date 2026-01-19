#ifndef GERADORHASH_SHA256_H
#define GERADORHASH_SHA256_H

#include <cstddef>
#include <cstdint>

class CalculadoraSha256 {
public:
    static constexpr size_t TAMANHO_HASH = 32U;
    static constexpr size_t TAMANHO_BLOCO = 64U;

    CalculadoraSha256();

    CalculadoraSha256 &setarEstadoInicial();
    CalculadoraSha256 &setarDadosParaProcessar(const uint8_t *dados, size_t tamanho_dados);
    void gerarHashFinal(uint8_t hash[TAMANHO_HASH]);

private:
    void processarBloco(const uint8_t bloco[TAMANHO_BLOCO]);

    uint8_t dadosPendentes[TAMANHO_BLOCO] = {0};
    uint32_t quantidadeBytesPendentes = 0U;
    uint64_t totalBitsProcessados = 0U;
    uint32_t estado[8] = {0U};
    bool calculoIniciado = false;
};

#endif
