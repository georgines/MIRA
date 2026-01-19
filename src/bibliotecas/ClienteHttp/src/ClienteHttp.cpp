#include "ClienteHttp.h"

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <cstdarg>

namespace
{
    constexpr char USER_AGENT_PADRAO[] = "User-Agent: PicoHttpCliente/1.0\r\n";
    constexpr char CONEXAO_FECHAR[] = "Connection: close\r\n";
    constexpr char CABECALHO_HOST_FORMATO[] = "Host: %s\r\n";
    constexpr char CABECALHO_AUTORIZACAO_FORMATO[] = "Authorization: %s\r\n";
    constexpr char CABECALHO_CONTENT_LENGTH_FORMATO[] = "Content-Length: %u\r\n";
    constexpr char LINHA_VAZIA[] = "\r\n";
    constexpr char ROTA_PADRAO[] = "/";
    constexpr char METODO_GET[] = "GET";
    constexpr char METODO_POST[] = "POST";
    constexpr char METODO_PUT[] = "PUT";
    constexpr char METODO_DELETE[] = "DELETE";
    constexpr uint16_t HTTP_STATUS_SUCESSO_INICIO = 200U;
    constexpr uint16_t HTTP_STATUS_SUCESSO_FIM = 299U;
    constexpr uint16_t HTTP_STATUS_REDIRECIONAMENTO_INICIO = 300U;
    constexpr uint16_t HTTP_STATUS_REDIRECIONAMENTO_FIM = 399U;
    constexpr uint16_t HTTP_STATUS_CLIENTE_INICIO = 400U;
    constexpr uint16_t HTTP_STATUS_CLIENTE_FIM = 499U;
    constexpr uint16_t HTTP_STATUS_SERVIDOR_INICIO = 500U;
    constexpr uint16_t HTTP_STATUS_SERVIDOR_FIM = 599U;

    const char *selecionarTextoErro(ResultadoClienteHttp erro)
    {
        switch (erro)
        {
            case ResultadoClienteHttp::SUCESSO:
                return "Operacao concluida com sucesso.";
            case ResultadoClienteHttp::ERRO_CONEXAO_RECUSADA:
                return "Servidor recusou a conexao.";
            case ResultadoClienteHttp::ERRO_ENVIO_CABECALHO:
                return "Falha ao enviar cabecalho HTTP.";
            case ResultadoClienteHttp::ERRO_ENVIO_CORPO:
                return "Falha ao enviar corpo da requisicao HTTP.";
            case ResultadoClienteHttp::ERRO_SEM_CONEXAO:
                return "Sem conexao Wi-Fi ativa.";
            case ResultadoClienteHttp::ERRO_CONEXAO_PERDIDA:
                return "Conexao perdida durante a requisicao.";
            case ResultadoClienteHttp::ERRO_SEM_RESPOSTA:
                return "Sem buffer para resposta HTTP.";
            case ResultadoClienteHttp::ERRO_URL_INVALIDA:
                return "URL invalida (host ausente).";
            case ResultadoClienteHttp::ERRO_MEMORIA_INSUFICIENTE:
                return "Memoria insuficiente para requisicao HTTP.";
            case ResultadoClienteHttp::ERRO_CODIFICACAO:
                return "Erro de codificacao de dados.";
            case ResultadoClienteHttp::ERRO_ESCRITA_RESPOSTA:
                return "Falha ao gravar resposta recebida.";
            case ResultadoClienteHttp::ERRO_TIMEOUT_LEITURA:
                return "Timeout na leitura da resposta HTTP.";
            case ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO:
                return "Falha ao formatar a requisicao HTTP.";
            case ResultadoClienteHttp::ERRO_TAMANHO_REQUISICAO:
                return "Buffer insuficiente para montar a requisicao HTTP.";
            case ResultadoClienteHttp::ERRO_HTTP_REDIRECIONAMENTO:
                return "Servidor solicitou redirecionamento HTTP.";
            case ResultadoClienteHttp::ERRO_HTTP_CLIENTE:
                return "Servidor retornou erro HTTP de cliente (4xx).";
            case ResultadoClienteHttp::ERRO_HTTP_SERVIDOR:
                return "Servidor retornou erro HTTP interno (5xx).";
            case ResultadoClienteHttp::ERRO_HTTP_DESCONHECIDO:
                return "Codigo HTTP nao identificado.";
            case ResultadoClienteHttp::ERRO_DESCONHECIDO:
            default:
                return "Erro desconhecido ao enviar requisicao HTTP.";
        }
    }

    const char *selecionarTextoCodigoHttp(uint16_t codigo)
    {
        switch (codigo)
        {
            case 200U:
                return "Sucesso";
            case 201U:
                return "Recurso criado";
            case 202U:
                return "Requisicao aceita";
            case 204U:
                return "Sem conteudo";
            case 301U:
                return "Movido permanentemente";
            case 302U:
                return "Recurso encontrado";
            case 400U:
                return "Requisicao invalida";
            case 401U:
                return "Nao autorizado";
            case 403U:
                return "Acesso proibido";
            case 404U:
                return "Nao encontrado";
            case 500U:
                return "Erro interno do servidor";
            case 502U:
                return "Gateway invalido";
            case 503U:
                return "Servico indisponivel";
            case 504U:
                return "Tempo excedido no gateway";
            default:
                break;
        }

        return "Codigo HTTP desconhecido";
    }
}

ClienteHttp::ClienteHttp()
{
    reiniciar();
}

ClienteHttp &ClienteHttp::reiniciar()
{
    bufferRequisicao.fill('\0');
    bufferResposta.fill('\0');
    limparCabecalhos();
    codigoHttp = 0U;
    ultimoErro = ResultadoClienteHttp::SUCESSO;
    hostServidor = nullptr;
    autorizacao = nullptr;
    return *this;
}

ClienteHttp &ClienteHttp::setarHostServidor(const char *host)
{
    bool host_nao_informado = host == nullptr;
    if (host_nao_informado)
    {
        hostServidor = nullptr;
        ultimoErro = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        return *this;
    }

    bool host_vazio = host[0] == '\0';
    if (host_vazio)
    {
        hostServidor = nullptr;
        ultimoErro = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        return *this;
    }

    reiniciar();
    hostServidor = host;
    return *this;
}

ClienteHttp &ClienteHttp::adicionarCabecalho(const char *nome, const char *valor)
{
    bool nome_invalido = nome == nullptr;
    if (nome_invalido)
    {
        return *this;
    }

    bool valor_invalido = valor == nullptr;
    if (valor_invalido)
    {
        return *this;
    }

    bool limite_cabecalhos_alcancado = totalCabecalhos >= TOTAL_MAXIMO_CABECALHOS;
    if (limite_cabecalhos_alcancado)
    {
        return *this;
    }

    cabecalhos[totalCabecalhos].nome = nome;
    cabecalhos[totalCabecalhos].valor = valor;
    totalCabecalhos++;
    return *this;
}

ClienteHttp &ClienteHttp::setarAutorizacao(const char *valor)
{
    bool valor_nao_informado = valor == nullptr;
    if (valor_nao_informado)
    {
        autorizacao = nullptr;
        return *this;
    }

    bool valor_vazio = valor[0] == '\0';
    if (valor_vazio)
    {
        autorizacao = nullptr;
        return *this;
    }

    autorizacao = valor;
    return *this;
}

uint16_t ClienteHttp::get(const char *rota, const char *query)
{
    return enviarRequisicao(METODO_GET, rota, nullptr, query);
}

uint16_t ClienteHttp::post(const char *rota, const char *dados)
{
    const char *conteudo = dados ? dados : "";
    return enviarRequisicao(METODO_POST, rota, conteudo, nullptr);
}

uint16_t ClienteHttp::put(const char *rota, const char *dados)
{
    const char *conteudo = dados ? dados : "";
    return enviarRequisicao(METODO_PUT, rota, conteudo, nullptr);
}

uint16_t ClienteHttp::deletar(const char *rota, const char *query)
{
    return enviarRequisicao(METODO_DELETE, rota, nullptr, query);
}

void ClienteHttp::encerrar()
{
    conexao.encerrar();
    hostServidor = nullptr;
    autorizacao = nullptr;
    limparCabecalhos();
    bufferResposta.fill('\0');
    codigoHttp = 0U;
    ultimoErro = ResultadoClienteHttp::SUCESSO;
}

const char *ClienteHttp::obterResposta() const
{
    return bufferResposta.data();
}

ResultadoClienteHttp ClienteHttp::erro() const
{
    return ultimoErro;
}

const char *ClienteHttp::erroParaTexto(ResultadoClienteHttp erro) const
{
    return selecionarTextoErro(erro);
}

const char *ClienteHttp::codigoHttpParaTexto(uint16_t codigo) const
{
    return selecionarTextoCodigoHttp(codigo);
}

uint16_t ClienteHttp::enviarRequisicao(const char *metodo, const char *rota, const char *corpo, const char *query)
{
    ContextoEnvioHttp contexto{};
    contexto.metodo = metodo;
    contexto.rota = rota;
    contexto.corpo = corpo;
    contexto.query = query;

    bool contexto_valido = validarContextoEnvio(contexto);
    if (!contexto_valido)
    {
        return 0U;
    }

    char caminho_formatado[TAMANHO_MAXIMO_ROTA] = {0};
    bool rota_preparada = prepararRota(contexto.rota, contexto.query, caminho_formatado, sizeof(caminho_formatado));
    if (!rota_preparada)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_TAMANHO_REQUISICAO;
        codigoHttp = 0U;
        return 0U;
    }

    BufferMontagem buffer{};
    prepararBuffer(buffer);

    bool cabecalho_padrao_montado = montarCabecalhosPadrao(buffer, contexto, caminho_formatado);
    if (!cabecalho_padrao_montado)
    {
        return 0U;
    }

    bool autorizacao_inserida = anexarAutorizacaoSeNecessario(buffer);
    if (!autorizacao_inserida)
    {
        return 0U;
    }

    bool cabecalhos_extras_montados = montarCabecalhos(buffer);
    if (!cabecalhos_extras_montados)
    {
        return 0U;
    }

    size_t tamanho_corpo = calcularTamanhoCorpo(contexto);
    bool metodo_requer_corpo = deveEnviarCorpo(contexto);
    if (metodo_requer_corpo)
    {
        bool content_length_registrado = registrarSegmento(buffer, CABECALHO_CONTENT_LENGTH_FORMATO, static_cast<unsigned int>(tamanho_corpo));
        if (!content_length_registrado)
        {
            return 0U;
        }
    }

    bool linha_vazia_registrada = registrarLinhaVazia(buffer);
    if (!linha_vazia_registrada)
    {
        return 0U;
    }

    size_t tamanho_cabecalho = 0U;
    bool corpo_processado = anexarCorpo(buffer, contexto, tamanho_corpo, tamanho_cabecalho);
    if (!corpo_processado)
    {
        return 0U;
    }

    ConexaoHttpWifi::DadosEnvioHttp dados_envio{};
    dados_envio.setarHost(hostServidor)
        .setarDados(buffer.destino)
        .setarTamanhoCabecalho(tamanho_cabecalho)
        .setarTamanhoTotal(buffer.posicaoAtual)
        .setarBufferResposta(bufferResposta.data())
        .setarTamanhoBufferResposta(bufferResposta.size());

    bool envio_realizado = conexao.enviarRequisicao(dados_envio);
    bool envio_falhou = !envio_realizado;
    if (envio_falhou)
    {
        ultimoErro = conexao.obterErro();
        bool erro_indefinido = ultimoErro == ResultadoClienteHttp::SUCESSO;
        if (erro_indefinido)
        {
            ultimoErro = ResultadoClienteHttp::ERRO_DESCONHECIDO;
        }
        codigoHttp = 0U;
        return 0U;
    }

    return avaliarRespostaHttp();
}

bool ClienteHttp::validarContextoEnvio(const ContextoEnvioHttp &contexto)
{
    bool host_nao_configurado = hostServidor == nullptr;
    if (host_nao_configurado)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_URL_INVALIDA;
        codigoHttp = 0U;
        return false;
    }

    bool metodo_indefinido = contexto.metodo == nullptr;
    if (metodo_indefinido)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        codigoHttp = 0U;
        return false;
    }

    return true;
}

void ClienteHttp::prepararBuffer(BufferMontagem &buffer)
{
    bufferRequisicao.fill('\0');
    buffer.destino = bufferRequisicao.data();
    buffer.capacidade = bufferRequisicao.size();
    buffer.posicaoAtual = 0U;
    codigoHttp = 0U;
    ultimoErro = ResultadoClienteHttp::SUCESSO;
}

bool ClienteHttp::registrarSegmento(BufferMontagem &buffer, const char *formato, ...)
{
    size_t espaco_restante = buffer.capacidade - buffer.posicaoAtual;
    bool sem_espaco_para_escrita = espaco_restante == 0U;
    if (sem_espaco_para_escrita)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_TAMANHO_REQUISICAO;
        codigoHttp = 0U;
        return false;
    }

    va_list argumentos;
    va_start(argumentos, formato);
    int escrita = std::vsnprintf(buffer.destino + buffer.posicaoAtual, espaco_restante, formato, argumentos);
    va_end(argumentos);

    bool escrita_invalida = escrita <= 0;
    if (escrita_invalida)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_FORMATACAO_REQUISICAO;
        codigoHttp = 0U;
        return false;
    }

    size_t escrito_convertido = static_cast<size_t>(escrita);
    bool ultrapassa_buffer = escrito_convertido >= espaco_restante;
    if (ultrapassa_buffer)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_TAMANHO_REQUISICAO;
        codigoHttp = 0U;
        return false;
    }

    buffer.posicaoAtual += escrito_convertido;
    return true;
}

bool ClienteHttp::montarCabecalhosPadrao(BufferMontagem &buffer, const ContextoEnvioHttp &contexto, const char *caminho_formatado)
{
    bool linha_registrada = registrarSegmento(buffer, "%s %s HTTP/1.1\r\n", contexto.metodo, caminho_formatado);
    if (!linha_registrada)
    {
        return false;
    }

    bool host_registrado = registrarSegmento(buffer, CABECALHO_HOST_FORMATO, hostServidor);
    if (!host_registrado)
    {
        return false;
    }

    bool conexao_registrada = registrarSegmento(buffer, "%s%s", USER_AGENT_PADRAO, CONEXAO_FECHAR);
    if (!conexao_registrada)
    {
        return false;
    }

    return true;
}

bool ClienteHttp::anexarAutorizacaoSeNecessario(BufferMontagem &buffer)
{
    bool autorizacao_definida = autorizacao != nullptr;
    if (!autorizacao_definida)
    {
        return true;
    }

    bool autorizacao_vazia = autorizacao[0] == '\0';
    if (autorizacao_vazia)
    {
        return true;
    }

    bool autorizacao_registrada = registrarSegmento(buffer, CABECALHO_AUTORIZACAO_FORMATO, autorizacao);
    if (!autorizacao_registrada)
    {
        return false;
    }

    return true;
}

bool ClienteHttp::montarCabecalhos(BufferMontagem &buffer)
{
    for (size_t indice_cabecalho = 0U; indice_cabecalho < totalCabecalhos; indice_cabecalho++)
    {
        const CabecalhoHttp &cabecalho = cabecalhos[indice_cabecalho];

        bool nome_indefinido = cabecalho.nome == nullptr;
        if (nome_indefinido)
        {
            continue;
        }

        bool valor_indefinido = cabecalho.valor == nullptr;
        if (valor_indefinido)
        {
            continue;
        }

        bool cabecalho_registrado = registrarSegmento(buffer, "%s: %s\r\n", cabecalho.nome, cabecalho.valor);
        if (!cabecalho_registrado)
        {
            return false;
        }
    }

    return true;
}

size_t ClienteHttp::calcularTamanhoCorpo(const ContextoEnvioHttp &contexto) const
{
    bool corpo_informado = contexto.corpo != nullptr;
    if (!corpo_informado)
    {
        return 0U;
    }

    return std::strlen(contexto.corpo);
}

bool ClienteHttp::deveEnviarCorpo(const ContextoEnvioHttp &contexto) const
{
    bool metodo_definido = contexto.metodo != nullptr;
    if (!metodo_definido)
    {
        return false;
    }

    int comparacao_post = std::strcmp(contexto.metodo, METODO_POST);
    bool metodo_eh_post = comparacao_post == 0;
    if (metodo_eh_post)
    {
        return true;
    }

    int comparacao_put = std::strcmp(contexto.metodo, METODO_PUT);
    bool metodo_eh_put = comparacao_put == 0;
    if (metodo_eh_put)
    {
        return true;
    }

    return false;
}

bool ClienteHttp::registrarLinhaVazia(BufferMontagem &buffer)
{
    bool linha_vazia_registrada = registrarSegmento(buffer, "%s", LINHA_VAZIA);
    if (!linha_vazia_registrada)
    {
        return false;
    }

    return true;
}

bool ClienteHttp::copiarCorpoParaBuffer(BufferMontagem &buffer, const char *corpo, size_t tamanho_corpo)
{
    bool corpo_nao_informado = corpo == nullptr;
    if (corpo_nao_informado)
    {
        return true;
    }

    size_t limite_total = buffer.posicaoAtual + tamanho_corpo;
    bool ultrapassa_limite_total = limite_total >= buffer.capacidade;
    if (ultrapassa_limite_total)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_TAMANHO_REQUISICAO;
        codigoHttp = 0U;
        return false;
    }

    std::memcpy(buffer.destino + buffer.posicaoAtual, corpo, tamanho_corpo);
    buffer.posicaoAtual += tamanho_corpo;
    buffer.destino[buffer.posicaoAtual] = '\0';
    return true;
}

bool ClienteHttp::anexarCorpo(BufferMontagem &buffer, const ContextoEnvioHttp &contexto, size_t tamanho_corpo, size_t &tamanho_cabecalho)
{
    tamanho_cabecalho = buffer.posicaoAtual;

    bool metodo_requer_corpo = deveEnviarCorpo(contexto);
    if (!metodo_requer_corpo)
    {
        return true;
    }

    bool corpo_possui_dados = tamanho_corpo > 0U;
    if (!corpo_possui_dados)
    {
        return true;
    }

    bool corpo_copiado = copiarCorpoParaBuffer(buffer, contexto.corpo, tamanho_corpo);
    if (!corpo_copiado)
    {
        return false;
    }

    return true;
}

bool ClienteHttp::prepararRota(const char *rota, const char *query, char *destino, size_t tamanho_destino) const
{
    bool destino_indefinido = destino == nullptr;
    if (destino_indefinido)
    {
        return false;
    }

    bool tamanho_invalido = tamanho_destino == 0U;
    if (tamanho_invalido)
    {
        return false;
    }

    const char *rota_valida = ROTA_PADRAO;
    bool rota_recebida = rota != nullptr;
    if (rota_recebida)
    {
        bool rota_vazia = rota[0] == '\0';
        if (!rota_vazia)
        {
            rota_valida = rota;
        }
    }

    const char *query_valida = "";
    bool query_recebida = query != nullptr;
    if (query_recebida)
    {
        bool query_vazia = query[0] == '\0';
        if (!query_vazia)
        {
            query_valida = query;
        }
    }

    const char *separador = "";
    bool query_possui_conteudo = query_valida[0] != '\0';
    if (query_possui_conteudo)
    {
        separador = "?";
    }

    int escrita = std::snprintf(destino, tamanho_destino, "%s%s%s", rota_valida, separador, query_valida);
    bool escrita_negativa = escrita < 0;
    if (escrita_negativa)
    {
        destino[0] = '\0';
        return false;
    }

    size_t escrita_convertida = static_cast<size_t>(escrita);
    bool ultrapassa_buffer = escrita_convertida >= tamanho_destino;
    if (ultrapassa_buffer)
    {
        destino[tamanho_destino - 1U] = '\0';
        return false;
    }

    return true;
}

uint16_t ClienteHttp::avaliarRespostaHttp()
{
    codigoHttp = 0U;
    const char *resposta_http = bufferResposta.data();

    bool resposta_valida = validarRespostaDisponivel(resposta_http);
    if (!resposta_valida)
    {
        return 0U;
    }

    uint16_t codigo_extraido = 0U;
    bool codigo_obtido = extrairCodigoHttp(resposta_http, codigo_extraido);
    if (!codigo_obtido)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_DESCONHECIDO;
        return 0U;
    }

    codigoHttp = codigo_extraido;
    atualizarErroComCodigo(codigoHttp);
    return codigoHttp;
}

bool ClienteHttp::validarRespostaDisponivel(const char *resposta)
{
    bool resposta_indisponivel = resposta == nullptr;
    if (resposta_indisponivel)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_DESCONHECIDO;
        return false;
    }

    bool resposta_vazia = resposta[0] == '\0';
    if (resposta_vazia)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_DESCONHECIDO;
        return false;
    }

    return true;
}

bool ClienteHttp::extrairCodigoHttp(const char *resposta, uint16_t &codigo)
{
    const char *posicao_espaco = std::strchr(resposta, ' ');
    bool espaco_encontrado = posicao_espaco != nullptr;
    if (!espaco_encontrado)
    {
        return false;
    }

    const char *posicao_codigo = posicao_espaco + 1;
    char *posicao_fim = nullptr;
    long codigo_convertido = std::strtol(posicao_codigo, &posicao_fim, 10);

    bool conversao_invalida = posicao_fim == posicao_codigo;
    if (conversao_invalida)
    {
        return false;
    }

    bool codigo_invalido = codigo_convertido <= 0L;
    if (codigo_invalido)
    {
        return false;
    }

    long limite_maximo = static_cast<long>(std::numeric_limits<uint16_t>::max());
    bool excede_limite = codigo_convertido > limite_maximo;
    if (excede_limite)
    {
        return false;
    }

    codigo = static_cast<uint16_t>(codigo_convertido);
    return true;
}

void ClienteHttp::atualizarErroComCodigo(uint16_t codigo)
{
    bool faixa_sucesso_inicio = codigo >= HTTP_STATUS_SUCESSO_INICIO;
    bool faixa_sucesso_fim = codigo <= HTTP_STATUS_SUCESSO_FIM;
    bool codigo_sucesso = faixa_sucesso_inicio && faixa_sucesso_fim;
    if (codigo_sucesso)
    {
        ultimoErro = ResultadoClienteHttp::SUCESSO;
        return;
    }

    bool faixa_redirecionamento_inicio = codigo >= HTTP_STATUS_REDIRECIONAMENTO_INICIO;
    bool faixa_redirecionamento_fim = codigo <= HTTP_STATUS_REDIRECIONAMENTO_FIM;
    bool codigo_redirecionamento = faixa_redirecionamento_inicio && faixa_redirecionamento_fim;
    if (codigo_redirecionamento)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_REDIRECIONAMENTO;
        return;
    }

    bool faixa_cliente_inicio = codigo >= HTTP_STATUS_CLIENTE_INICIO;
    bool faixa_cliente_fim = codigo <= HTTP_STATUS_CLIENTE_FIM;
    bool codigo_cliente = faixa_cliente_inicio && faixa_cliente_fim;
    if (codigo_cliente)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_CLIENTE;
        return;
    }

    bool faixa_servidor_inicio = codigo >= HTTP_STATUS_SERVIDOR_INICIO;
    bool faixa_servidor_fim = codigo <= HTTP_STATUS_SERVIDOR_FIM;
    bool codigo_servidor = faixa_servidor_inicio && faixa_servidor_fim;
    if (codigo_servidor)
    {
        ultimoErro = ResultadoClienteHttp::ERRO_HTTP_SERVIDOR;
        return;
    }

    ultimoErro = ResultadoClienteHttp::ERRO_HTTP_DESCONHECIDO;
}

void ClienteHttp::limparCabecalhos()
{
    for (size_t indice_cabecalho = 0U; indice_cabecalho < TOTAL_MAXIMO_CABECALHOS; indice_cabecalho++)
    {
        cabecalhos[indice_cabecalho].nome = nullptr;
        cabecalhos[indice_cabecalho].valor = nullptr;
    }
    totalCabecalhos = 0U;
}
