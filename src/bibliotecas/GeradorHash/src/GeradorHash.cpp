#include "GeradorHash.h"

#include <cstring>

#include "sha256.h"

namespace {

static constexpr char ASCII_ZERO = '0';
static constexpr char ASCII_NOVE = '9';
static constexpr char ASCII_A_MINUSCULO = 'a';
static constexpr char ASCII_F_MINUSCULO = 'f';
static constexpr char ASCII_A_MAIUSCULO = 'A';
static constexpr char ASCII_F_MAIUSCULO = 'F';
static constexpr uint8_t VALOR_HEX_LETRA = 10U;

void limparBuffer(uint8_t *buffer, size_t tamanho) {
    if (buffer == nullptr || tamanho == 0U) {
        return;
    }

    std::memset(buffer, 0, tamanho);
}

void limparBuffer(char *buffer, size_t tamanho) {
    if (buffer == nullptr || tamanho == 0U) {
        return;
    }

    std::memset(buffer, 0, tamanho);
}

bool calcularHashBinario(const uint8_t *dados, size_t tamanho, uint8_t *destino) {
    if ((dados == nullptr) && (tamanho > 0U)) {
        return false;
    }

    if (destino == nullptr) {
        return false;
    }

    CalculadoraSha256 calculadora;
    calculadora.setarEstadoInicial();

    bool possui_dados = (dados != nullptr) && (tamanho > 0U);
    if (possui_dados) {
        calculadora.setarDadosParaProcessar(dados, tamanho);
    }

    calculadora.gerarHashFinal(destino);

    return true;
}

void converterHashParaHex(const uint8_t *hash_binario, char *destino, size_t tamanho_destino) {
    static constexpr char DIGITOS_HEX[] = "0123456789abcdef";

    if ((hash_binario == nullptr) || (destino == nullptr)) {
        return;
    }

    if (tamanho_destino < (GeradorHash::TAMANHO_HASH_HEX)) {
        return;
    }

    for (size_t indice_byte = 0U; indice_byte < GeradorHash::TAMANHO_HASH_BYTES; indice_byte++) {
        uint8_t valor_byte = hash_binario[indice_byte];

        char nibble_alto = DIGITOS_HEX[(valor_byte >> 4U) & 0x0FU];
        char nibble_baixo = DIGITOS_HEX[valor_byte & 0x0FU];

        size_t indice_hex = indice_byte * 2U;
        destino[indice_hex] = nibble_alto;
        destino[indice_hex + 1U] = nibble_baixo;
    }

    destino[GeradorHash::TAMANHO_HASH_HEX - 1U] = '\0';
}

bool converterCaractereHexParaNibble(char caractere, uint8_t &valor_nibble) {
    bool caractere_valido = (caractere >= ASCII_ZERO) && (caractere <= ASCII_NOVE);
    if (caractere_valido) {
        valor_nibble = static_cast<uint8_t>(caractere - ASCII_ZERO);
        return true;
    }

    bool caractere_minusculo = (caractere >= ASCII_A_MINUSCULO) && (caractere <= ASCII_F_MINUSCULO);
    if (caractere_minusculo) {
        valor_nibble = static_cast<uint8_t>(VALOR_HEX_LETRA + (caractere - ASCII_A_MINUSCULO));
        return true;
    }

    bool caractere_maiusculo = (caractere >= ASCII_A_MAIUSCULO) && (caractere <= ASCII_F_MAIUSCULO);
    if (caractere_maiusculo) {
        valor_nibble = static_cast<uint8_t>(VALOR_HEX_LETRA + (caractere - ASCII_A_MAIUSCULO));
        return true;
    }

    return false;
}

}

uint8_t GeradorHash::hashBytesCompartilhados[GeradorHash::TAMANHO_HASH_BYTES] = {0};
GeradorHash GeradorHash::geradorCompartilhado;

GeradorHash::GeradorHash() = default;

const char *GeradorHash::gerarHash(const char *texto) {
    bool texto_invalido = (texto == nullptr);
    if (texto_invalido) {
        limparBuffer(hashHexadecimal, TAMANHO_HASH_HEX);
        limparBuffer(hashBinario, TAMANHO_HASH_BYTES);
        return nullptr;
    }

    const uint8_t *dados_texto = reinterpret_cast<const uint8_t *>(texto);
    size_t tamanho_texto = std::strlen(texto);

    return gerarHash(dados_texto, tamanho_texto);
}

const char *GeradorHash::gerarHash(const uint8_t *dados, size_t tamanho_dados) {
    bool dados_invalidos = (dados == nullptr) && (tamanho_dados > 0U);
    if (dados_invalidos) {
        limparBuffer(hashHexadecimal, TAMANHO_HASH_HEX);
        limparBuffer(hashBinario, TAMANHO_HASH_BYTES);
        return nullptr;
    }

    bool calculo_ok = calcularHashBinario(dados, tamanho_dados, hashBinario);
    if (!calculo_ok) {
        limparBuffer(hashHexadecimal, TAMANHO_HASH_HEX);
        limparBuffer(hashBinario, TAMANHO_HASH_BYTES);
        return nullptr;
    }

    limparBuffer(hashHexadecimal, TAMANHO_HASH_HEX);
    converterHashParaHex(hashBinario, hashHexadecimal, TAMANHO_HASH_HEX);

    return hashHexadecimal;
}

bool GeradorHash::compararHashes(const char *primeira_hash, const char *segunda_hash) {
    bool primeira_hash_invalida = (primeira_hash == nullptr);
    if (primeira_hash_invalida) {
        return false;
    }

    bool segunda_hash_invalida = (segunda_hash == nullptr);
    if (segunda_hash_invalida) {
        return false;
    }

    size_t tamanho_primeira = std::strlen(primeira_hash);
    size_t tamanho_segunda = std::strlen(segunda_hash);

    bool tamanho_primeira_incorreto = (tamanho_primeira != (TAMANHO_HASH_HEX - 1U));
    bool tamanho_segunda_incorreto = (tamanho_segunda != (TAMANHO_HASH_HEX - 1U));
    if (tamanho_primeira_incorreto || tamanho_segunda_incorreto) {
        return false;
    }

    int resultado_comparacao = std::strncmp(primeira_hash, segunda_hash, TAMANHO_HASH_HEX - 1U);
    bool hashes_iguais = (resultado_comparacao == 0);
    return hashes_iguais;
}

bool GeradorHash::converterHashHexParaBytes(const char *hash_hexadecimal, uint8_t *destino, size_t tamanho_destino) {
    bool hash_invalido = (hash_hexadecimal == nullptr);
    if (hash_invalido) {
        return false;
    }

    bool destino_invalido = (destino == nullptr);
    if (destino_invalido) {
        return false;
    }

    bool tamanho_destino_insuficiente = (tamanho_destino < TAMANHO_HASH_BYTES);
    if (tamanho_destino_insuficiente) {
        return false;
    }

    size_t tamanho_hash = std::strlen(hash_hexadecimal);
    bool tamanho_hash_incorreto = (tamanho_hash != (TAMANHO_HASH_HEX - 1U));
    if (tamanho_hash_incorreto) {
        return false;
    }

    limparBuffer(destino, tamanho_destino);

    for (size_t indice_byte = 0U; indice_byte < TAMANHO_HASH_BYTES; indice_byte++) {
        size_t indice_hex = indice_byte * 2U;
        char nibble_alto = hash_hexadecimal[indice_hex];
        char nibble_baixo = hash_hexadecimal[indice_hex + 1U];

        uint8_t valor_nibble_alto = 0U;
        bool conversao_alto_ok = converterCaractereHexParaNibble(nibble_alto, valor_nibble_alto);
        if (!conversao_alto_ok) {
            return false;
        }

        uint8_t valor_nibble_baixo = 0U;
        bool conversao_baixo_ok = converterCaractereHexParaNibble(nibble_baixo, valor_nibble_baixo);
        if (!conversao_baixo_ok) {
            return false;
        }

        destino[indice_byte] = static_cast<uint8_t>((valor_nibble_alto << 4U) | valor_nibble_baixo);
    }

    return true;
}

bool GeradorHash::gerarHashBytes(const char *texto, uint8_t *destino, size_t tamanho_destino) {
    bool texto_invalido = (texto == nullptr);
    bool destino_invalido = (destino == nullptr);
    bool tamanho_invalido = (tamanho_destino < TAMANHO_HASH_BYTES);

    bool parametros_invalidos = texto_invalido || destino_invalido || tamanho_invalido;
    if (parametros_invalidos) {
        if (!destino_invalido) {
            limparBuffer(destino, tamanho_destino);
        }
        return false;
    }

    const char *hash_hexadecimal = geradorCompartilhado.gerarHash(texto);
    bool hash_nulo = (hash_hexadecimal == nullptr);
    if (hash_nulo) {
        limparBuffer(destino, tamanho_destino);
        return false;
    }

    bool conversao_ok = converterHashHexParaBytes(hash_hexadecimal, destino, tamanho_destino);
    if (!conversao_ok) {
        limparBuffer(destino, tamanho_destino);
        return false;
    }

    return true;
}

const uint8_t *GeradorHash::gerarHashBytes(const char *texto) {
    bool sucesso = gerarHashBytes(texto, hashBytesCompartilhados, TAMANHO_HASH_BYTES);
    if (!sucesso) {
        return nullptr;
    }

    return hashBytesCompartilhados;
}

bool GeradorHash::compararHashesBytes(const uint8_t *primeiro_hash, const uint8_t *segundo_hash) {
    bool primeiro_hash_invalido = (primeiro_hash == nullptr);
    if (primeiro_hash_invalido) {
        return false;
    }

    bool segundo_hash_invalido = (segundo_hash == nullptr);
    if (segundo_hash_invalido) {
        return false;
    }

    int resultado = std::memcmp(primeiro_hash, segundo_hash, TAMANHO_HASH_BYTES);
    bool hashes_iguais = (resultado == 0);
    return hashes_iguais;
}
