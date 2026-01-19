#include "ConexaoHttpWifi.h"

#include <algorithm>
#include <cstring>

#include "lwip/dns.h"
#include "lwip/netif.h"
#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"
#ifdef HABILITAR_FREERTOS
#include "FreeRTOS.h"
#include "task.h"
#endif

ConexaoHttpWifi::ConexaoHttpWifi()
{
    controladorAtual = nullptr;
    enderecoServidor = {},
    dadosEnvio = nullptr;
    tamanhoEnvio = 0U;
    tamanhoCabecalho = 0U;
    bufferResposta = nullptr;
    tamanhoBufferResposta = 0U;
    bytesRecebidos = 0U;
    conclusaoAtingida = false;
    requisicaoBemSucedida = false;
    processamentoCancelado = false;
    erroAtual = ResultadoClienteHttp::SUCESSO;
}

bool ConexaoHttpWifi::enviarRequisicao(const DadosEnvioHttp &dados)
{
    bool envio_preparado = prepararEnvio(dados);
    if (!envio_preparado)
    {
        return false;
    }

    const char *host = dados.host;

    cyw43_arch_lwip_begin();
    err_t status_dns = dns_gethostbyname(host, &enderecoServidor, ConexaoHttpWifi::aoResolverDnsCallback, this);
    cyw43_arch_lwip_end();

    bool dns_concluido = status_dns == ERR_OK;
    if (dns_concluido)
    {
        aoResolverDns(&enderecoServidor);
    }

    bool dns_em_andamento = status_dns == ERR_INPROGRESS;
    bool dns_valido = dns_concluido || dns_em_andamento;
    if (!dns_valido)
    {
        erroAtual = mapearErroTcp(status_dns);
        return false;
    }

    bool conclusao_alcancada = aguardarConclusao();
    if (!conclusao_alcancada)
    {
        processamentoCancelado = true;
        erroAtual = ResultadoClienteHttp::ERRO_TIMEOUT_LEITURA;
        encerrar();
    }

    return requisicaoBemSucedida;
}

ResultadoClienteHttp ConexaoHttpWifi::obterErro() const
{
    return erroAtual;
}

void ConexaoHttpWifi::encerrar()
{
    if (!controladorAtual)
    {
        conclusaoAtingida = true;
        return;
    }

    cyw43_arch_lwip_begin();
    tcp_arg(controladorAtual, nullptr);
    tcp_recv(controladorAtual, nullptr);
    tcp_sent(controladorAtual, nullptr);
    tcp_err(controladorAtual, nullptr);
    tcp_poll(controladorAtual, nullptr, 0);
    err_t resultado = tcp_close(controladorAtual);
    if (resultado != ERR_OK)
    {
        tcp_abort(controladorAtual);
    }
    cyw43_arch_lwip_end();

    controladorAtual = nullptr;
    conclusaoAtingida = true;
}

ConexaoHttpWifi *ConexaoHttpWifi::obterInstancia(void *argumento)
{
    return static_cast<ConexaoHttpWifi *>(argumento);
}

err_t ConexaoHttpWifi::aoReceberCallback(void *argumento, tcp_pcb *controlador, pbuf *pacote, err_t codigo_status)
{
    ConexaoHttpWifi *instancia = obterInstancia(argumento);
    if (!instancia)
    {
        return ERR_VAL;
    }

    return instancia->aoReceber(controlador, pacote, codigo_status);
}

void ConexaoHttpWifi::aoErroCallback(void *argumento, err_t codigo)
{
    ConexaoHttpWifi *instancia = obterInstancia(argumento);
    if (!instancia)
    {
        return;
    }

    instancia->aoErro(codigo);
}

err_t ConexaoHttpWifi::aoEnviarCallback(void *argumento, tcp_pcb *controlador, u16_t bytes)
{
    ConexaoHttpWifi *instancia = obterInstancia(argumento);
    if (!instancia)
    {
        return ERR_VAL;
    }

    return instancia->aoEnviar(controlador, bytes);
}

err_t ConexaoHttpWifi::aoConectarCallback(void *argumento, tcp_pcb *controlador, err_t codigo_status)
{
    ConexaoHttpWifi *instancia = obterInstancia(argumento);
    if (!instancia)
    {
        return ERR_VAL;
    }

    return instancia->aoConectar(controlador, codigo_status);
}

void ConexaoHttpWifi::aoResolverDnsCallback(const char *nome, const ip_addr_t *endereco_ip, void *argumento)
{
    static_cast<void>(nome);
    ConexaoHttpWifi *instancia = obterInstancia(argumento);
    if (!instancia)
    {
        return;
    }

    instancia->aoResolverDns(endereco_ip);
}

bool ConexaoHttpWifi::prepararEnvio(const DadosEnvioHttp &dados)
{
    erroAtual = ResultadoClienteHttp::SUCESSO;

    bool dados_invalidos = !validarDadosEnvio(dados);
    if (dados_invalidos)
    {
        return false;
    }

    bool conexao_disponivel = verificarConexaoAtiva();
    if (!conexao_disponivel)
    {
        erroAtual = ResultadoClienteHttp::ERRO_SEM_CONEXAO;
        return false;
    }

    armazenarDadosEnvio(dados);
    prepararResposta();

    return true;
}

bool ConexaoHttpWifi::validarDadosEnvio(const DadosEnvioHttp &dados)
{
    bool host_nao_informado = dados.host == nullptr;
    if (host_nao_informado)
    {
        erroAtual = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        return false;
    }

    bool host_vazio = dados.host[0] == 0;
    if (host_vazio)
    {
        erroAtual = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        return false;
    }

    bool dados_nao_informados = dados.dados == nullptr;
    if (dados_nao_informados)
    {
        erroAtual = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        return false;
    }

    bool tamanho_total_invalido = dados.tamanhoTotal == 0U;
    if (tamanho_total_invalido)
    {
        erroAtual = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        return false;
    }

    bool tamanho_cabecalho_invalido = dados.tamanhoCabecalho == 0U;
    if (tamanho_cabecalho_invalido)
    {
        erroAtual = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        return false;
    }

    bool cabecalho_ultrapassa = dados.tamanhoCabecalho > dados.tamanhoTotal;
    if (cabecalho_ultrapassa)
    {
        erroAtual = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        return false;
    }

    bool buffer_indisponivel = dados.bufferResposta == nullptr;
    if (buffer_indisponivel)
    {
        erroAtual = ResultadoClienteHttp::ERRO_SEM_RESPOSTA;
        return false;
    }

    bool tamanho_buffer_zero = dados.tamanhoBufferResposta == 0U;
    if (tamanho_buffer_zero)
    {
        erroAtual = ResultadoClienteHttp::ERRO_SEM_RESPOSTA;
        return false;
    }

    return true;
}

void ConexaoHttpWifi::armazenarDadosEnvio(const DadosEnvioHttp &dados)
{
    dadosEnvio = dados.dados;
    tamanhoEnvio = dados.tamanhoTotal;
    tamanhoCabecalho = dados.tamanhoCabecalho;
    bufferResposta = dados.bufferResposta;
    tamanhoBufferResposta = dados.tamanhoBufferResposta;
    bytesRecebidos = 0U;
    conclusaoAtingida = false;
    requisicaoBemSucedida = false;
    processamentoCancelado = false;
}

bool ConexaoHttpWifi::aguardarConclusao()
{
    uint32_t tempo_decorrido = 0U;
    while (!conclusaoAtingida && tempo_decorrido < TEMPO_ESPERA_MS)
    {
        pausarExecucaoPorMilissegundos(INTERVALO_POLL_MS);
        tempo_decorrido += INTERVALO_POLL_MS;
    }

    return conclusaoAtingida;
}

void ConexaoHttpWifi::prepararResposta()
{
    if (!bufferResposta || tamanhoBufferResposta == 0U)
    {
        return;
    }

    bufferResposta[0] = 0;
}

err_t ConexaoHttpWifi::aoReceber(tcp_pcb *controlador, pbuf *pacote, err_t codigo_status)
{
    if (processamentoCancelado)
    {
        return ERR_CLSD;
    }

    if (!pacote)
    {
        requisicaoBemSucedida = true;
        encerrar();
        return ERR_OK;
    }

    if (codigo_status != ERR_OK)
    {
        requisicaoBemSucedida = false;
        erroAtual = mapearErroTcp(codigo_status);
        pbuf_free(pacote);
        encerrar();
        return ERR_OK;
    }

    size_t posicao = bytesRecebidos;
    for (pbuf *parte = pacote; parte != nullptr; parte = parte->next)
    {
        size_t bytes_disponiveis = static_cast<size_t>(parte->len);
        size_t espaco_restante = (tamanhoBufferResposta > 0U) ? tamanhoBufferResposta - 1U - posicao : 0U;
        size_t bytes_para_copiar = std::min(bytes_disponiveis, espaco_restante);

        if (bytes_para_copiar > 0U)
        {
            std::memcpy(bufferResposta + posicao, parte->payload, bytes_para_copiar);
            posicao += bytes_para_copiar;
        }

        if (bytes_para_copiar < bytes_disponiveis)
        {
            erroAtual = ResultadoClienteHttp::ERRO_ESCRITA_RESPOSTA;
        }
    }

    bytesRecebidos = posicao;
    if (tamanhoBufferResposta > 0U)
    {
        bufferResposta[std::min(bytesRecebidos, tamanhoBufferResposta - 1U)] = 0;
    }

    tcp_recved(controlador, pacote->tot_len);
    pbuf_free(pacote);
    return ERR_OK;
}

void ConexaoHttpWifi::aoErro(err_t codigo)
{
    erroAtual = mapearErroTcp(codigo);
    requisicaoBemSucedida = false;
    conclusaoAtingida = true;
    controladorAtual = nullptr;
}

err_t ConexaoHttpWifi::aoEnviar(tcp_pcb *controlador, u16_t bytes)
{
    static_cast<void>(controlador);
    static_cast<void>(bytes);
    return ERR_OK;
}

err_t ConexaoHttpWifi::aoConectar(tcp_pcb *controlador, err_t codigo_status)
{
    if (processamentoCancelado)
    {
        return ERR_CLSD;
    }

    if (codigo_status != ERR_OK)
    {
        requisicaoBemSucedida = false;
        erroAtual = mapearErroTcp(codigo_status);
        encerrar();
        return codigo_status;
    }

    size_t tamanho_corpo = (tamanhoEnvio > tamanhoCabecalho) ? (tamanhoEnvio - tamanhoCabecalho) : 0U;

    err_t resultado = tcp_write(controlador, dadosEnvio, static_cast<u16_t>(tamanhoCabecalho), TCP_WRITE_FLAG_COPY);

    if (resultado != ERR_OK)
    {
        requisicaoBemSucedida = false;
        erroAtual = ResultadoClienteHttp::ERRO_ENVIO_CABECALHO;
        encerrar();
        return resultado;
    }

    if (tamanho_corpo > 0U)
    {
        resultado = tcp_write(controlador, dadosEnvio + tamanhoCabecalho, static_cast<u16_t>(tamanho_corpo), TCP_WRITE_FLAG_COPY);

        if (resultado != ERR_OK)
        {
            requisicaoBemSucedida = false;
            erroAtual = ResultadoClienteHttp::ERRO_ENVIO_CORPO;
            encerrar();
            return resultado;
        }
    }

    cyw43_arch_lwip_begin();
    resultado = tcp_output(controlador);
    cyw43_arch_lwip_end();

    if (resultado != ERR_OK)
    {
        requisicaoBemSucedida = false;
        erroAtual = ResultadoClienteHttp::ERRO_ENVIO_CABECALHO;
        encerrar();
        return resultado;
    }

    return ERR_OK;
}

void ConexaoHttpWifi::aoResolverDns(const ip_addr_t *endereco_ip)
{
    if (processamentoCancelado)
    {
        return;
    }

    if (!endereco_ip)
    {
        requisicaoBemSucedida = false;
        conclusaoAtingida = true;
        erroAtual = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        return;
    }

    cyw43_arch_lwip_begin();
    controladorAtual = tcp_new();
    if (!controladorAtual)
    {
        cyw43_arch_lwip_end();
        requisicaoBemSucedida = false;
        conclusaoAtingida = true;
        erroAtual = ResultadoClienteHttp::ERRO_MEMORIA_INSUFICIENTE;
        return;
    }

    tcp_arg(controladorAtual, this);
    tcp_recv(controladorAtual, ConexaoHttpWifi::aoReceberCallback);
    tcp_sent(controladorAtual, ConexaoHttpWifi::aoEnviarCallback);
    tcp_err(controladorAtual, ConexaoHttpWifi::aoErroCallback);

    err_t resultado = tcp_connect(controladorAtual, endereco_ip, PORTA_PADRAO_HTTP, ConexaoHttpWifi::aoConectarCallback);
    cyw43_arch_lwip_end();

    if (resultado != ERR_OK)
    {
        requisicaoBemSucedida = false;
        erroAtual = mapearErroTcp(resultado);
        encerrar();
    }
}

ResultadoClienteHttp ConexaoHttpWifi::mapearErroTcp(err_t codigo) const
{
    switch (codigo)
    {
    case ERR_OK:
        return ResultadoClienteHttp::SUCESSO;
    case ERR_CONN:
    case ERR_RST:
        return ResultadoClienteHttp::ERRO_CONEXAO_RECUSADA;
    case ERR_ABRT:
    case ERR_CLSD:
        return ResultadoClienteHttp::ERRO_CONEXAO_PERDIDA;
    case ERR_TIMEOUT:
        return ResultadoClienteHttp::ERRO_TIMEOUT_LEITURA;
    case ERR_MEM:
    case ERR_BUF:
        return ResultadoClienteHttp::ERRO_MEMORIA_INSUFICIENTE;
    case ERR_VAL:
    case ERR_ARG:
        return ResultadoClienteHttp::ERRO_URL_INVALIDA;
    default:
        break;
    }

    return ResultadoClienteHttp::ERRO_DESCONHECIDO;
}

bool ConexaoHttpWifi::verificarConexaoAtiva() const
{
    bool interface_indisponivel = netif_default == nullptr;
    if (interface_indisponivel)
    {
        return false;
    }

    bool link_operacional = netif_is_up(netif_default);
    if (!link_operacional)
    {
        return false;
    }

    bool link_comunicacao = netif_is_link_up(netif_default);
    return link_comunicacao;
}

void ConexaoHttpWifi::pausarExecucaoPorMilissegundos(uint32_t tempo_milissegundos)
{
#ifdef HABILITAR_FREERTOS
    vTaskDelay(pdMS_TO_TICKS(tempo_milissegundos));
#else
    sleep_ms(tempo_milissegundos);
#endif
}
