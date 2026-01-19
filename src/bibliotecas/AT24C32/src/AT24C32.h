#ifndef AT24C32_H
#define AT24C32_H

#include <cstddef>
#include <cstdint>
#include "hardware/i2c.h"

class AT24C32 {
public:
    enum class CodigoErro : uint8_t {
        SEM_ERRO = 0U,
        ERRO_TAMANHO = 1U,
        ERRO_DISPOSITIVO_INACESSIVEL = 2U,
        ERRO_DADO_REJEITADO = 3U,
        ERRO_BARRAMENTO = 4U
    };

    explicit AT24C32(i2c_inst_t *interface, uint8_t endereco = 0x57U);

    AT24C32 &setarInterfaceI2c(i2c_inst_t *nova_interface);
    AT24C32 &setarEnderecoDispositivo(uint8_t novo_endereco = 0x57U);
    AT24C32 &setarTempoCicloEscritaUs(uint32_t novo_tempo = 6000U);

    uint8_t lerByte(uint16_t endereco_memoria);
    bool escreverByte(uint16_t endereco_memoria, uint8_t valor);
    bool atualizarByte(uint16_t endereco_memoria, uint8_t valor);

    template <typename TipoDado>
    bool gravarRegistro(uint16_t endereco_memoria, const TipoDado &origem);

    template <typename TipoDado>
    bool lerRegistro(uint16_t endereco_memoria, TipoDado &destino);

    int escreverBuffer(uint16_t endereco_memoria, const uint8_t *origem, size_t quantidade);
    int lerBuffer(uint16_t endereco_memoria, uint8_t *destino, size_t quantidade);

    uint16_t obterComprimento() const;
    CodigoErro obterUltimoErro() const;

private:
    static constexpr uint16_t TAMANHO_TOTAL_BYTES = 4096U;
    static constexpr uint8_t TAMANHO_PAGINA_BYTES = 32U;
    static constexpr size_t TAMANHO_MAX_OPERACAO_I2C = 128U;
    static constexpr uint8_t QUANTIDADE_BYTES_ENDERECO = 2U;

    i2c_inst_t *interfaceI2c = nullptr;
    uint8_t enderecoDispositivo = 0x57U;
    uint32_t tempoCicloEscritaUs = 6000U;

    CodigoErro ultimoErro = CodigoErro::SEM_ERRO;

    bool parametrosBasicosValidos(uint16_t endereco_memoria, size_t quantidade) const;
    bool enviarEnderecoMemoria(uint16_t endereco_memoria, bool manter_bus) const;
    bool aguardarConclusaoEscrita(uint16_t endereco_memoria) const;
    int escreverSegmento(uint16_t endereco_memoria, const uint8_t *origem, size_t quantidade);
    int lerSegmento(uint16_t endereco_memoria, uint8_t *destino, size_t quantidade);
    void registrarErroI2c(int codigo_retorno);
};

template <typename TipoDado>
bool AT24C32::gravarRegistro(uint16_t endereco_memoria, const TipoDado &origem) {
    constexpr size_t TAMANHO_DADO = sizeof(TipoDado);

    if (TAMANHO_DADO == 0U) {
        return false;
    }

    const uint8_t *dados_origem = reinterpret_cast<const uint8_t *>(&origem);
    int quantidade_escrita = escreverBuffer(endereco_memoria, dados_origem, TAMANHO_DADO);

    return quantidade_escrita == static_cast<int>(TAMANHO_DADO);
}

template <typename TipoDado>
bool AT24C32::lerRegistro(uint16_t endereco_memoria, TipoDado &destino) {
    constexpr size_t TAMANHO_DADO = sizeof(TipoDado);

    if (TAMANHO_DADO == 0U) {
        return false;
    }

    uint8_t *destino_bytes = reinterpret_cast<uint8_t *>(&destino);
    int quantidade_lida = lerBuffer(endereco_memoria, destino_bytes, TAMANHO_DADO);

    return quantidade_lida == static_cast<int>(TAMANHO_DADO);
}

#endif
