#ifndef GERADORHASH_H
#define GERADORHASH_H

#include <cstddef>
#include <cstdint>

class GeradorHash {
public:
    static constexpr size_t TAMANHO_HASH_BYTES = 32U;
    static constexpr size_t TAMANHO_HASH_HEX = (TAMANHO_HASH_BYTES * 2U) + 1U;

    GeradorHash();

    const char *gerarHash(const char *texto);
    const char *gerarHash(const uint8_t *dados, size_t tamanho_dados);  
    static bool compararHashes(const char *primeira_hash, const char *segunda_hash);
    static bool converterHashHexParaBytes(const char *hash_hexadecimal, uint8_t *destino, size_t tamanho_destino);
    static bool gerarHashBytes(const char *texto, uint8_t *destino, size_t tamanho_destino);
    static const uint8_t *gerarHashBytes(const char *texto);
    static bool compararHashesBytes(const uint8_t *primeiro_hash, const uint8_t *segundo_hash);

private:
    char hashHexadecimal[TAMANHO_HASH_HEX] = {0};
    uint8_t hashBinario[TAMANHO_HASH_BYTES] = {0};
    static uint8_t hashBytesCompartilhados[TAMANHO_HASH_BYTES];
    static GeradorHash geradorCompartilhado;
};

#endif
