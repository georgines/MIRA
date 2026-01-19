#include "AT24C32.h"
#include <algorithm>
#include <cstring>
#include "pico/error.h"
#include "pico/time.h"

static constexpr uint32_t TEMPO_REPETICAO_POLLING_US = 500U;

AT24C32::AT24C32(i2c_inst_t *interface, uint8_t endereco) {
    setarInterfaceI2c(interface);
    setarEnderecoDispositivo(endereco);
}

AT24C32 &AT24C32::setarInterfaceI2c(i2c_inst_t *nova_interface) {
    interfaceI2c = nova_interface;
    return *this;
}

AT24C32 &AT24C32::setarEnderecoDispositivo(uint8_t novo_endereco) {
    enderecoDispositivo = novo_endereco;
    return *this;
}

AT24C32 &AT24C32::setarTempoCicloEscritaUs(uint32_t novo_tempo) {
    tempoCicloEscritaUs = novo_tempo;
    return *this;
}

uint8_t AT24C32::lerByte(uint16_t endereco_memoria) {
    uint8_t valor = 0U;
    int quantidade_lida = lerBuffer(endereco_memoria, &valor, 1U);
    if (quantidade_lida != 1) {
        return 0U;
    }
    return valor;
}

bool AT24C32::escreverByte(uint16_t endereco_memoria, uint8_t valor) {
    uint8_t dado = valor;
    int quantidade_escrita = escreverBuffer(endereco_memoria, &dado, 1U);
    return quantidade_escrita == 1;
}

bool AT24C32::atualizarByte(uint16_t endereco_memoria, uint8_t valor) {
    uint8_t valor_atual = lerByte(endereco_memoria);
    bool precisa_atualizar = valor_atual != valor;

    if (!precisa_atualizar && ultimoErro == CodigoErro::SEM_ERRO) {
        return true;
    }

    return escreverByte(endereco_memoria, valor);
}

int AT24C32::escreverBuffer(uint16_t endereco_memoria, const uint8_t *origem, size_t quantidade) {
    ultimoErro = CodigoErro::SEM_ERRO;

    if (origem == nullptr) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    if (!parametrosBasicosValidos(endereco_memoria, quantidade)) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    size_t restante = quantidade;
    const uint8_t *ponteiro_origem = origem;
    uint16_t endereco_atual = endereco_memoria;
    int total_escrito = 0;

    while (restante > 0U) {
        uint16_t posicao_pagina = endereco_atual % TAMANHO_PAGINA_BYTES;
        size_t espaco_pagina = TAMANHO_PAGINA_BYTES - posicao_pagina;
        size_t bytes_desejados = std::min(espaco_pagina, restante);
        bytes_desejados = std::min(bytes_desejados, TAMANHO_MAX_OPERACAO_I2C);

        int quantidade_segmento = escreverSegmento(endereco_atual, ponteiro_origem, bytes_desejados);

        if (quantidade_segmento <= 0) {
            break;
        }

        total_escrito += quantidade_segmento;
        restante -= static_cast<size_t>(quantidade_segmento);
        ponteiro_origem += quantidade_segmento;
        endereco_atual = static_cast<uint16_t>(endereco_atual + quantidade_segmento);
    }

    return total_escrito;
}

int AT24C32::lerBuffer(uint16_t endereco_memoria, uint8_t *destino, size_t quantidade) {
    ultimoErro = CodigoErro::SEM_ERRO;

    if (destino == nullptr) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    if (!parametrosBasicosValidos(endereco_memoria, quantidade)) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    size_t restante = quantidade;
    uint8_t *ponteiro_destino = destino;
    uint16_t endereco_atual = endereco_memoria;
    int total_lido = 0;

    while (restante > 0U) {
        size_t bytes_desejados = std::min(restante, TAMANHO_MAX_OPERACAO_I2C);
        int quantidade_segmento = lerSegmento(endereco_atual, ponteiro_destino, bytes_desejados);

        if (quantidade_segmento <= 0) {
            break;
        }

        total_lido += quantidade_segmento;
        restante -= static_cast<size_t>(quantidade_segmento);
        ponteiro_destino += quantidade_segmento;
        endereco_atual = static_cast<uint16_t>(endereco_atual + quantidade_segmento);
    }

    return total_lido;
}

uint16_t AT24C32::obterComprimento() const {
    return TAMANHO_TOTAL_BYTES;
}

AT24C32::CodigoErro AT24C32::obterUltimoErro() const {
    return ultimoErro;
}

bool AT24C32::parametrosBasicosValidos(uint16_t endereco_memoria, size_t quantidade) const {
    if (interfaceI2c == nullptr) {
        return false;
    }

    if (quantidade == 0U) {
        return false;
    }

    uint32_t limite_superior = static_cast<uint32_t>(endereco_memoria) + static_cast<uint32_t>(quantidade);
    bool dentro_da_memoria = limite_superior <= TAMANHO_TOTAL_BYTES;

    return dentro_da_memoria;
}

bool AT24C32::enviarEnderecoMemoria(uint16_t endereco_memoria, bool manter_bus) const {
    uint8_t endereco_bytes[QUANTIDADE_BYTES_ENDERECO] = {0U};
    endereco_bytes[0U] = static_cast<uint8_t>(endereco_memoria >> 8U);
    endereco_bytes[1U] = static_cast<uint8_t>(endereco_memoria & 0xFFU);

    int bytes_enviados = i2c_write_blocking(interfaceI2c, enderecoDispositivo, endereco_bytes, QUANTIDADE_BYTES_ENDERECO, manter_bus);

    if (bytes_enviados == static_cast<int>(QUANTIDADE_BYTES_ENDERECO)) {
        return true;
    }

    return false;
}

bool AT24C32::aguardarConclusaoEscrita(uint16_t endereco_memoria) const {
    absolute_time_t tempo_limite = make_timeout_time_us(tempoCicloEscritaUs);

    while (!time_reached(tempo_limite)) {
        bool endereco_enviado = enviarEnderecoMemoria(endereco_memoria, false);

        if (endereco_enviado) {
            return true;
        }

        sleep_us(TEMPO_REPETICAO_POLLING_US);
    }

    return false;
}

int AT24C32::escreverSegmento(uint16_t endereco_memoria, const uint8_t *origem, size_t quantidade) {
    if (!parametrosBasicosValidos(endereco_memoria, quantidade)) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    uint8_t pacote[TAMANHO_PAGINA_BYTES + QUANTIDADE_BYTES_ENDERECO] = {0U};
    pacote[0U] = static_cast<uint8_t>(endereco_memoria >> 8U);
    pacote[1U] = static_cast<uint8_t>(endereco_memoria & 0xFFU);
    std::memcpy(&pacote[QUANTIDADE_BYTES_ENDERECO], origem, quantidade);

    size_t total_transmitir = quantidade + QUANTIDADE_BYTES_ENDERECO;
    int bytes_enviados = i2c_write_blocking(interfaceI2c, enderecoDispositivo, pacote, total_transmitir, false);

    if (bytes_enviados != static_cast<int>(total_transmitir)) {
        registrarErroI2c(bytes_enviados);
        return 0;
    }

    bool pronto = aguardarConclusaoEscrita(endereco_memoria);

    if (!pronto) {
        ultimoErro = CodigoErro::ERRO_DISPOSITIVO_INACESSIVEL;
        return 0;
    }

    return static_cast<int>(quantidade);
}

int AT24C32::lerSegmento(uint16_t endereco_memoria, uint8_t *destino, size_t quantidade) {
    if (!parametrosBasicosValidos(endereco_memoria, quantidade)) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return 0;
    }

    bool endereco_enviado = enviarEnderecoMemoria(endereco_memoria, true);

    if (!endereco_enviado) {
        ultimoErro = CodigoErro::ERRO_DISPOSITIVO_INACESSIVEL;
        return 0;
    }

    int bytes_lidos = i2c_read_blocking(interfaceI2c, enderecoDispositivo, destino, quantidade, false);

    if (bytes_lidos != static_cast<int>(quantidade)) {
        registrarErroI2c(bytes_lidos);
        return 0;
    }

    return bytes_lidos;
}

void AT24C32::registrarErroI2c(int codigo_retorno) {
    if (codigo_retorno >= 0) {
        ultimoErro = CodigoErro::ERRO_TAMANHO;
        return;
    }

    if (codigo_retorno == PICO_ERROR_GENERIC) {
        ultimoErro = CodigoErro::ERRO_DISPOSITIVO_INACESSIVEL;
        return;
    }

    if (codigo_retorno == PICO_ERROR_TIMEOUT) {
        ultimoErro = CodigoErro::ERRO_BARRAMENTO;
        return;
    }

    ultimoErro = CodigoErro::ERRO_BARRAMENTO;
}
