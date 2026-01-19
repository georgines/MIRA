#include "sha256.h"

#include <cstring>

namespace
{

    constexpr uint32_t TOTAL_PALAVRAS_EXPANDIDAS = 64U;
    constexpr uint32_t TOTAL_PALAVRAS_BLOCO = 16U;
    constexpr uint32_t LIMITE_PADDING_BYTES = 56U;

    constexpr uint32_t rotacionarDireita(uint32_t valor, uint32_t quantidade_bits)
    {
        return (valor >> quantidade_bits) | (valor << (32U - quantidade_bits));
    }

    constexpr uint32_t escolherBits(uint32_t valor_x, uint32_t valor_y, uint32_t valor_z)
    {
        return (valor_x & valor_y) ^ (~valor_x & valor_z);
    }

    constexpr uint32_t maioriaBits(uint32_t valor_x, uint32_t valor_y, uint32_t valor_z)
    {
        return (valor_x & valor_y) ^ (valor_x & valor_z) ^ (valor_y & valor_z);
    }

    constexpr uint32_t maiusculoSigma0(uint32_t valor)
    {
        return rotacionarDireita(valor, 2U) ^ rotacionarDireita(valor, 13U) ^ rotacionarDireita(valor, 22U);
    }

    constexpr uint32_t maiusculoSigma1(uint32_t valor)
    {
        return rotacionarDireita(valor, 6U) ^ rotacionarDireita(valor, 11U) ^ rotacionarDireita(valor, 25U);
    }

    constexpr uint32_t minusculoSigma0(uint32_t valor)
    {
        return rotacionarDireita(valor, 7U) ^ rotacionarDireita(valor, 18U) ^ (valor >> 3U);
    }

    constexpr uint32_t minusculoSigma1(uint32_t valor)
    {
        return rotacionarDireita(valor, 17U) ^ rotacionarDireita(valor, 19U) ^ (valor >> 10U);
    }

    constexpr uint32_t CONSTANTES_K[TOTAL_PALAVRAS_EXPANDIDAS] = {
        0x428A2F98U, 0x71374491U, 0xB5C0FBCFU, 0xE9B5DBA5U, 0x3956C25BU, 0x59F111F1U, 0x923F82A4U, 0xAB1C5ED5U,
        0xD807AA98U, 0x12835B01U, 0x243185BEU, 0x550C7DC3U, 0x72BE5D74U, 0x80DEB1FEU, 0x9BDC06A7U, 0xC19BF174U,
        0xE49B69C1U, 0xEFBE4786U, 0x0FC19DC6U, 0x240CA1CCU, 0x2DE92C6FU, 0x4A7484AAU, 0x5CB0A9DCU, 0x76F988DAU,
        0x983E5152U, 0xA831C66DU, 0xB00327C8U, 0xBF597FC7U, 0xC6E00BF3U, 0xD5A79147U, 0x06CA6351U, 0x14292967U,
        0x27B70A85U, 0x2E1B2138U, 0x4D2C6DFCU, 0x53380D13U, 0x650A7354U, 0x766A0ABBU, 0x81C2C92EU, 0x92722C85U,
        0xA2BFE8A1U, 0xA81A664BU, 0xC24B8B70U, 0xC76C51A3U, 0xD192E819U, 0xD6990624U, 0xF40E3585U, 0x106AA070U,
        0x19A4C116U, 0x1E376C08U, 0x2748774CU, 0x34B0BCB5U, 0x391C0CB3U, 0x4ED8AA4AU, 0x5B9CCA4FU, 0x682E6FF3U,
        0x748F82EEU, 0x78A5636FU, 0x84C87814U, 0x8CC70208U, 0x90BEFFFAU, 0xA4506CEBU, 0xBEF9A3F7U, 0xC67178F2U};

}

CalculadoraSha256::CalculadoraSha256() = default;

CalculadoraSha256 &CalculadoraSha256::setarEstadoInicial()
{
    std::memset(dadosPendentes, 0, TAMANHO_BLOCO);
    quantidadeBytesPendentes = 0U;
    totalBitsProcessados = 0U;

    estado[0] = 0x6A09E667U;
    estado[1] = 0xBB67AE85U;
    estado[2] = 0x3C6EF372U;
    estado[3] = 0xA54FF53AU;
    estado[4] = 0x510E527FU;
    estado[5] = 0x9B05688CU;
    estado[6] = 0x1F83D9ABU;
    estado[7] = 0x5BE0CD19U;

    calculoIniciado = true;
    return *this;
}

CalculadoraSha256 &CalculadoraSha256::setarDadosParaProcessar(const uint8_t *dados, size_t tamanho_dados)
{
    if (!calculoIniciado)
    {
        setarEstadoInicial();
    }

    if ((dados == nullptr) || (tamanho_dados == 0U))
    {
        return *this;
    }

    for (size_t indice_byte = 0U; indice_byte < tamanho_dados; ++indice_byte)
    {
        dadosPendentes[quantidadeBytesPendentes] = dados[indice_byte];
        quantidadeBytesPendentes++;

        if (quantidadeBytesPendentes == TAMANHO_BLOCO)
        {
            processarBloco(dadosPendentes);
            totalBitsProcessados += static_cast<uint64_t>(TAMANHO_BLOCO) * 8ULL;
            quantidadeBytesPendentes = 0U;
            std::memset(dadosPendentes, 0, TAMANHO_BLOCO);
        }
    }

    return *this;
}

void CalculadoraSha256::gerarHashFinal(uint8_t hash[TAMANHO_HASH])
{
    if (hash == nullptr)
    {
        return;
    }

    if (!calculoIniciado)
    {
        setarEstadoInicial();
    }

    uint32_t bytes_pendentes_originais = quantidadeBytesPendentes;
    uint32_t indice_preenchimento = quantidadeBytesPendentes;

    dadosPendentes[indice_preenchimento++] = 0x80U;

    if (indice_preenchimento > LIMITE_PADDING_BYTES)
    {
        while (indice_preenchimento < TAMANHO_BLOCO)
        {
            dadosPendentes[indice_preenchimento++] = 0x00U;
        }
        processarBloco(dadosPendentes);
        std::memset(dadosPendentes, 0, TAMANHO_BLOCO);
        indice_preenchimento = 0U;
    }

    while (indice_preenchimento < LIMITE_PADDING_BYTES)
    {
        dadosPendentes[indice_preenchimento++] = 0x00U;
    }

    uint64_t comprimento_total_bits = totalBitsProcessados + static_cast<uint64_t>(bytes_pendentes_originais) * 8ULL;

    dadosPendentes[63] = static_cast<uint8_t>(comprimento_total_bits);
    dadosPendentes[62] = static_cast<uint8_t>(comprimento_total_bits >> 8U);
    dadosPendentes[61] = static_cast<uint8_t>(comprimento_total_bits >> 16U);
    dadosPendentes[60] = static_cast<uint8_t>(comprimento_total_bits >> 24U);
    dadosPendentes[59] = static_cast<uint8_t>(comprimento_total_bits >> 32U);
    dadosPendentes[58] = static_cast<uint8_t>(comprimento_total_bits >> 40U);
    dadosPendentes[57] = static_cast<uint8_t>(comprimento_total_bits >> 48U);
    dadosPendentes[56] = static_cast<uint8_t>(comprimento_total_bits >> 56U);

    processarBloco(dadosPendentes);

    for (uint32_t indice_hash = 0U; indice_hash < 4U; ++indice_hash)
    {
        hash[indice_hash] = static_cast<uint8_t>(estado[0] >> (24U - indice_hash * 8U));
        hash[indice_hash + 4U] = static_cast<uint8_t>(estado[1] >> (24U - indice_hash * 8U));
        hash[indice_hash + 8U] = static_cast<uint8_t>(estado[2] >> (24U - indice_hash * 8U));
        hash[indice_hash + 12U] = static_cast<uint8_t>(estado[3] >> (24U - indice_hash * 8U));
        hash[indice_hash + 16U] = static_cast<uint8_t>(estado[4] >> (24U - indice_hash * 8U));
        hash[indice_hash + 20U] = static_cast<uint8_t>(estado[5] >> (24U - indice_hash * 8U));
        hash[indice_hash + 24U] = static_cast<uint8_t>(estado[6] >> (24U - indice_hash * 8U));
        hash[indice_hash + 28U] = static_cast<uint8_t>(estado[7] >> (24U - indice_hash * 8U));
    }

    quantidadeBytesPendentes = 0U;
    totalBitsProcessados = 0U;
    std::memset(dadosPendentes, 0, TAMANHO_BLOCO);
    calculoIniciado = false;
}

void CalculadoraSha256::processarBloco(const uint8_t bloco[TAMANHO_BLOCO])
{
    uint32_t palavras[TOTAL_PALAVRAS_EXPANDIDAS] = {0U};

    for (uint32_t indice_palavra = 0U, indice_byte = 0U; indice_palavra < TOTAL_PALAVRAS_BLOCO; ++indice_palavra, indice_byte += 4U)
    {
        palavras[indice_palavra] = (static_cast<uint32_t>(bloco[indice_byte]) << 24U) |
                                   (static_cast<uint32_t>(bloco[indice_byte + 1U]) << 16U) |
                                   (static_cast<uint32_t>(bloco[indice_byte + 2U]) << 8U) |
                                   (static_cast<uint32_t>(bloco[indice_byte + 3U]));
    }

    for (uint32_t indice_palavra = TOTAL_PALAVRAS_BLOCO; indice_palavra < TOTAL_PALAVRAS_EXPANDIDAS; ++indice_palavra)
    {
        palavras[indice_palavra] = minusculoSigma1(palavras[indice_palavra - 2U]) + palavras[indice_palavra - 7U] +
                                   minusculoSigma0(palavras[indice_palavra - 15U]) + palavras[indice_palavra - 16U];
    }

    uint32_t valor_a = estado[0];
    uint32_t valor_b = estado[1];
    uint32_t valor_c = estado[2];
    uint32_t valor_d = estado[3];
    uint32_t valor_e = estado[4];
    uint32_t valor_f = estado[5];
    uint32_t valor_g = estado[6];
    uint32_t valor_h = estado[7];

    for (uint32_t indice_etapa = 0U; indice_etapa < TOTAL_PALAVRAS_EXPANDIDAS; ++indice_etapa)
    {
        uint32_t valor_t1 = valor_h + maiusculoSigma1(valor_e) + escolherBits(valor_e, valor_f, valor_g) +
                            CONSTANTES_K[indice_etapa] + palavras[indice_etapa];
        uint32_t valor_t2 = maiusculoSigma0(valor_a) + maioriaBits(valor_a, valor_b, valor_c);

        valor_h = valor_g;
        valor_g = valor_f;
        valor_f = valor_e;
        valor_e = valor_d + valor_t1;
        valor_d = valor_c;
        valor_c = valor_b;
        valor_b = valor_a;
        valor_a = valor_t1 + valor_t2;
    }

    estado[0] += valor_a;
    estado[1] += valor_b;
    estado[2] += valor_c;
    estado[3] += valor_d;
    estado[4] += valor_e;
    estado[5] += valor_f;
    estado[6] += valor_g;
    estado[7] += valor_h;
}
