#ifndef CLIENTEHTTP_CONEXAOHTTPWIFI_H
#define CLIENTEHTTP_CONEXAOHTTPWIFI_H

#include <cstddef>
#include <cstdint>

#include "ClienteHttpErros.h"

#include "lwip/err.h"
#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"

class ConexaoHttpWifi {
public:
    class DadosEnvioHttp {
    public:
        DadosEnvioHttp &setarHost(const char *valor)
        {
            host = valor;
            return *this;
        }

        DadosEnvioHttp &setarDados(const char *valor)
        {
            dados = valor;
            return *this;
        }

        DadosEnvioHttp &setarTamanhoCabecalho(size_t valor)
        {
            tamanhoCabecalho = valor;
            return *this;
        }

        DadosEnvioHttp &setarTamanhoTotal(size_t valor)
        {
            tamanhoTotal = valor;
            return *this;
        }

        DadosEnvioHttp &setarBufferResposta(char *valor)
        {
            bufferResposta = valor;
            return *this;
        }

        DadosEnvioHttp &setarTamanhoBufferResposta(size_t valor)
        {
            tamanhoBufferResposta = valor;
            return *this;
        }

    private:
        const char *host = nullptr;
        const char *dados = nullptr;
        size_t tamanhoCabecalho = 0U;
        size_t tamanhoTotal = 0U;
        char *bufferResposta = nullptr;
        size_t tamanhoBufferResposta = 0U;

        friend class ConexaoHttpWifi;
    };

    ConexaoHttpWifi();

    bool enviarRequisicao(const DadosEnvioHttp &dados);
    ResultadoClienteHttp obterErro() const;

    void encerrar();

private:
    static constexpr uint32_t TEMPO_ESPERA_MS = 5000U;
    static constexpr uint32_t INTERVALO_POLL_MS = 10U;
    static constexpr uint16_t PORTA_PADRAO_HTTP = 80U;

    static ConexaoHttpWifi *obterInstancia(void *argumento);
    static err_t aoReceberCallback(void *argumento, tcp_pcb *controlador, pbuf *pacote, err_t codigo_status);
    static void aoErroCallback(void *argumento, err_t codigo);
    static err_t aoEnviarCallback(void *argumento, tcp_pcb *controlador, u16_t bytes);
    static err_t aoConectarCallback(void *argumento, tcp_pcb *controlador, err_t codigo_status);
    static void aoResolverDnsCallback(const char *nome, const ip_addr_t *endereco_ip, void *argumento);

    bool prepararEnvio(const DadosEnvioHttp &dados);
    bool validarDadosEnvio(const DadosEnvioHttp &dados);
    void armazenarDadosEnvio(const DadosEnvioHttp &dados);
    ResultadoClienteHttp mapearErroTcp(err_t codigo) const;
    bool verificarConexaoAtiva() const;

    bool aguardarConclusao();
    void prepararResposta();

    err_t aoReceber(tcp_pcb *controlador, pbuf *pacote, err_t codigo_status);
    void aoErro(err_t codigo);
    err_t aoEnviar(tcp_pcb *controlador, u16_t bytes);
    err_t aoConectar(tcp_pcb *controlador, err_t codigo_status);
    void aoResolverDns(const ip_addr_t *endereco_ip);
    void pausarExecucaoPorMilissegundos(uint32_t tempo_milissegundos);

    tcp_pcb *controladorAtual;
    ip_addr_t enderecoServidor;
    const char *dadosEnvio;
    size_t tamanhoEnvio;
    size_t tamanhoCabecalho;
    char *bufferResposta;
    size_t tamanhoBufferResposta;
    size_t bytesRecebidos;
    bool conclusaoAtingida;
    bool requisicaoBemSucedida;
    bool processamentoCancelado;
    ResultadoClienteHttp erroAtual;
};

#endif
