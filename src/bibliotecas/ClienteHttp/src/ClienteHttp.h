#ifndef CLIENTEHTTP_CLIENTEHTTP_H
#define CLIENTEHTTP_CLIENTEHTTP_H

#include <array>
#include <cstddef>

#include "ClienteHttpErros.h"
#include "ConexaoHttpWifi.h"

class ClienteHttp {
public:
    ClienteHttp();

    ClienteHttp &reiniciar();
    ClienteHttp &setarHostServidor(const char *host);
    ClienteHttp &adicionarCabecalho(const char *nome, const char *valor);
    ClienteHttp &setarAutorizacao(const char *valor = nullptr);
    uint16_t get(const char *rota, const char *query);
    uint16_t post(const char *rota, const char *dados);
    uint16_t put(const char *rota, const char *dados);
    uint16_t deletar(const char *rota, const char *query);
    void encerrar();
    const char *obterResposta() const;
    ResultadoClienteHttp erro() const;
    const char *erroParaTexto(ResultadoClienteHttp erro) const;
    const char *codigoHttpParaTexto(uint16_t codigo) const;

private:
    static constexpr size_t TAMANHO_MAXIMO_REQUISICAO = 1024U;
    static constexpr size_t TAMANHO_MAXIMO_RESPOSTA = 1024U;
    static constexpr size_t TAMANHO_MAXIMO_ROTA = 256U;
    static constexpr size_t TOTAL_MAXIMO_CABECALHOS = 10U;

    struct CabecalhoHttp {
        const char *nome;
        const char *valor;
    };

    struct BufferMontagem {
        char *destino = nullptr;
        size_t capacidade = 0U;
        size_t posicaoAtual = 0U;
    };

    struct ContextoEnvioHttp {
        const char *metodo = nullptr;
        const char *rota = nullptr;
        const char *corpo = nullptr;
        const char *query = nullptr;
    };

    uint16_t enviarRequisicao(const char *metodo, const char *rota, const char *corpo, const char *query);
    bool validarContextoEnvio(const ContextoEnvioHttp &contexto);
    void prepararBuffer(BufferMontagem &buffer);
    bool registrarSegmento(BufferMontagem &buffer, const char *formato, ...);
    bool montarCabecalhosPadrao(BufferMontagem &buffer, const ContextoEnvioHttp &contexto, const char *caminho_formatado);
    bool anexarAutorizacaoSeNecessario(BufferMontagem &buffer);
    bool montarCabecalhos(BufferMontagem &buffer);
    size_t calcularTamanhoCorpo(const ContextoEnvioHttp &contexto) const;
    bool deveEnviarCorpo(const ContextoEnvioHttp &contexto) const;
    bool registrarLinhaVazia(BufferMontagem &buffer);
    bool copiarCorpoParaBuffer(BufferMontagem &buffer, const char *corpo, size_t tamanho_corpo);
    bool anexarCorpo(BufferMontagem &buffer, const ContextoEnvioHttp &contexto, size_t tamanho_corpo, size_t &tamanho_cabecalho);
    bool prepararRota(const char *rota, const char *query, char *destino, size_t tamanho_destino) const;
    uint16_t avaliarRespostaHttp();
    bool validarRespostaDisponivel(const char *resposta);
    bool extrairCodigoHttp(const char *resposta, uint16_t &codigo);
    void atualizarErroComCodigo(uint16_t codigo);
    void limparCabecalhos();

    ConexaoHttpWifi conexao{};
    const char *hostServidor = nullptr;
    const char *autorizacao = nullptr;
    CabecalhoHttp cabecalhos[TOTAL_MAXIMO_CABECALHOS]{};
    size_t totalCabecalhos = 0U;
    std::array<char, TAMANHO_MAXIMO_REQUISICAO> bufferRequisicao{};
    std::array<char, TAMANHO_MAXIMO_RESPOSTA> bufferResposta{};
    uint16_t codigoHttp = 0U;
    ResultadoClienteHttp ultimoErro = ResultadoClienteHttp::SUCESSO;
};

#endif
