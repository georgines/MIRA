#include "TarefaRegistroSd.h"
#include "Configuracoes.h"
#include "ContextoRtos.h"
#include "GeradorHash.h"
#include "FreeRTOS.h"
#include "task.h"
#include "CartaoSD.h"
#include "mineBash.h"
#include "cstring"
#include "ctime"
#include "cstdio"
#include "cstdint"
#include "cstdlib"
#include "log.h"

namespace
{
    constexpr const uint32_t TEMPO_SESSAO_ADMIN_SEGUNDOS = 300U;
    constexpr size_t TAMANHO_NOME_ARQUIVO_LOG = 32U;
    constexpr size_t TAMANHO_LINHA_LOG = 160U;
    constexpr TickType_t TEMPO_ESPERA_FILA_REGISTRO_SD = 0;
    constexpr TickType_t TEMPO_ESPERA_FILA_PORTA_SERIAL = 0;
    constexpr const char *NOME_PADRAO_LOG = "log_sem_data.txt";
    constexpr const char *FORMATO_NOME_LOG = "%d%m%Y.txt";
    constexpr const char *FORMATO_LINHA_LOG = "%02d:%02d:%02d - wifi=%s;internet=%s;umidade=%.2f;temperatura=%.2f;luminosidade=%.2f\r\n";
    constexpr const char *MENSAGEM_FALHA_ABRIR_LOG = "Falha ao abrir o arquivo de log: %s\r\n";
    constexpr const char *MENSAGEM_FALHA_GRAVAR_LOG = "Falha ao gravar o log no arquivo: %s\r\n";
}

void inicializarTarefaRegistroSd(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(tarefaRegistroSd, NOME_TAREFA_REGISTRO_SD, STACK_TAREFA_REGISTRO_SD, &contexto, PRIORIDADE_TAREFA_REGISTRO_SD, nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaRegistroSd(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    rtos->sinalizarEventoArmazenamento();

    CartaoSD cartao(SPI_CARTAO, PINO_SPI_MISO_CARTAO, PINO_SPI_MOSI_CARTAO, PINO_SPI_SCK_CARTAO, PINO_SPI_CS_CARTAO, DMA_CARTAO_OBRIGATORIO);

    dbg_printf("Iniciando sistema de registro em SD...\r\n");

    MineBash console;
    console.registrarCallbackEnvioSerial(callbackImprimirSerial, app);
    console.registrarCallbackDisponibilidadeSerial(callbackHaDadosSerial, app);
    console.registrarCallbackLeituraSerial(callbackLerCaractereSerial, app);
    console.registrarCartao(cartao);
    console.registrarComando("wifi", "modifica as informações do wifi <ssid> <senha>", executarComandoWifi, app);
    console.registrarComando("eeprom", "eeprom <comando> [salvar, ler, mostrar, padrao]", executarComandoEeprom, app);
    console.registrarComando("controle_rede", "controle_rede <parametro> <valor> [desligamento, estabilizacao, janela, max_reinicializacao]", executarComandoControleRede, app);
    console.registrarComando("log_serial", "log_serial <parametro> [habilitar, desabilitar]", executarComandoLogSerial, app);
    console.registrarAdministrador(executarAdmin, app, TEMPO_SESSAO_ADMIN_SEGUNDOS);
    console.iniciar();

    for (;;)
    {

        MODO_OPERACAO modo_operacao = sistema->obterModoOperacao();

        switch (modo_operacao)
        {
        case MODO_OPERACAO::ADMINISTRADOR:
            console.processar();
            break;
        case MODO_OPERACAO::AUTOMATICO:
        {
            descartarDadosRecebidosPelaSerial(app);
            processarFilaRegistroSd(app, cartao);
        }
        break;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void callbackImprimirSerial(const char *texto, void *contexto)
{
    if (texto == nullptr || contexto == nullptr)
    {
        return;
    }

    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    texto_printf(app, "%s", texto);
}

bool callbackHaDadosSerial(void *contexto)
{
    if (contexto == nullptr)
    {
        return false;
    }

    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    if (app == nullptr || app->rtos == nullptr)
    {
        return false;
    }

    return app->rtos->haDadosEntradaSerial();
}

bool callbackLerCaractereSerial(char &caractere, void *contexto)
{
    if (contexto == nullptr)
    {
        return false;
    }

    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    if (app == nullptr || app->rtos == nullptr)
    {
        return false;
    }

    return app->rtos->receberEntradaSerial(&caractere, 0);
}

void descartarDadosRecebidosPelaSerial(ContextoAplicacao *app)
{
    if (app == nullptr || app->rtos == nullptr)
    {
        return;
    }

    char descartado = 0;
    while (app->rtos->receberEntradaSerial(&descartado, 0))
    {
    }
}

void executarComandoWifi(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    if (argumentos->quantidadeParametros < 2)
    {
        console->responderUsuario("Uso: wifi <ssid> <senha>\r\n");
        return;
    }

    const char *novo_ssid = argumentos->parametros[0];
    const char *nova_senha = argumentos->parametros[1];

    dbg_printf("Atualizando configuraes WiFi: SSID='%s', Senha='%s'\n", novo_ssid, nova_senha);

    Memoria memoria_atual;
    sistema->obterMemoria(&memoria_atual);
    strcpy(memoria_atual.ssidWifi, novo_ssid);
    strcpy(memoria_atual.senhaWifi, nova_senha);
    sistema->atualizarMemoria(&memoria_atual);

    RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM);

    responderConfirmacaoEeprom(console,
                               resultado_confirmacao,
                               "Dados do WiFi gravados na EEPROM.\r\n",
                               "Falha ao gravar os dados do WiFi na EEPROM.\r\n");
}

void executarComandoEeprom(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    if (argumentos->quantidadeParametros < 1)
    {
        console->responderUsuario("Uso: eeprom <comando> [salvar, ler, mostrar, padrao]\r\n");
        return;
    }

    const char *comando = argumentos->parametros[0];

    if (strcmp(comando, "salvar") == 0)
    {
        RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM);
        responderConfirmacaoEeprom(console,
                                   resultado_confirmacao,
                                   "Dados salvos na EEPROM com sucesso.\r\n",
                                   "Falha ao salvar os dados na EEPROM.\r\n");
        return;
    }
    else if (strcmp(comando, "ler") == 0)
    {
        RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::LER_DADOS_MEMORIA_DA_EEPROM);
        responderConfirmacaoEeprom(console,
                                   resultado_confirmacao,
                                   "Dados lidos da EEPROM com sucesso.\r\n",
                                   "Falha ao ler os dados da EEPROM.\r\n");
        return;
    }
    else if (strcmp(comando, "mostrar") == 0)
    {
        RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::LER_DADOS_MEMORIA_DA_EEPROM);
        responderConfirmacaoEeprom(console,
                                   resultado_confirmacao,
                                   "Dados lidos da EEPROM com sucesso.\r\n",
                                   "Falha ao ler os dados da EEPROM.\r\n");

        Memoria memoriaTemporaria;
        app->sistema->obterMemoria(&memoriaTemporaria);
        char linha_log[TAMANHO_LINHA_LOG];
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "SSID WiFi: %s\n", memoriaTemporaria.ssidWifi);
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Senha WiFi: %s\n", memoriaTemporaria.senhaWifi);
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Habilitar log serial: %s\n", memoriaTemporaria.habilitarLogSerial ? "Sim" : "Nao");
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Janela de desligamento (s): %u\n", memoriaTemporaria.janelaDesligamentoSegundos);
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Numero maximo de reinicializacoes entre janela: %u\n", memoriaTemporaria.numeroMaximoReinicializacoesEntreJanela);
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Tempo desligado (s): %u\n", memoriaTemporaria.tempoDesligadoSegundos);
        console->responderUsuario(linha_log);
        sniprintf(linha_log, TAMANHO_LINHA_LOG, "Tempo estabilizacao (s): %u\n", memoriaTemporaria.tempoEstabilizacaoSegundos);
        console->responderUsuario(linha_log);
        return;
    }
    else if (strcmp(comando, "padrao") == 0)
    {
        RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::RESTAURAR_MEMORIA_PADRAO_NA_RAM);
        responderConfirmacaoEeprom(console,
                                   resultado_confirmacao,
                                   "Memória restaurada para valores padrão com sucesso.\r\n",
                                   "Falha ao restaurar a memória padrão na EEPROM.\r\n");
        return;
    }
}

bool executarAdmin(MineBash::EventoAdministrador evento, const char *parametro_um, const char *parametro_dois, uint32_t tempo_segundos, void *contexto)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    switch (evento)
    {
    case MineBash::EventoAdministrador::VerificarSenha:
    {
        bool senhas_nao_correspondem = !senhasCorrespondem(app, parametro_um);
        if (senhas_nao_correspondem)
        {
            sistema->definirSessaoAdministradorInvalida();
            return false;
        }
        atualizarSessaoAdministrador(app, tempo_segundos);
        return true;
    }
    case MineBash::EventoAdministrador::SessaoValida:
    {
        return sessaoAindaValida(app);
    }
    case MineBash::EventoAdministrador::AtualizarTempo:
    {
        bool sessao_invalida = !sessaoAindaValida(app);
        if (sessao_invalida)
        {
            return false;
        }
        atualizarSessaoAdministrador(app, tempo_segundos);
        return true;
    }
    case MineBash::EventoAdministrador::TrocarSenha:
    {
        bool senhas_nao_corresponde = !senhasCorrespondem(app, parametro_um);
        if (senhas_nao_corresponde)
        {
            return false;
        }

        Memoria memoria_atual;
        sistema->obterMemoria(&memoria_atual);

        uint8_t novo_hash[TAM_HASH_SENHA];
        bool hash_gerado = GeradorHash::gerarHashBytes(parametro_dois, novo_hash, TAM_HASH_SENHA);

        if (!hash_gerado)
        {
            return false;
        }
        memcpy(memoria_atual.hashSenha, novo_hash, TAM_HASH_SENHA);

        sistema->atualizarMemoria(&memoria_atual);

        RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM);
        bool gravacao_confirmada = resultado_confirmacao == RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_SUCESSO;
        if (!gravacao_confirmada)
        {
            return false;
        }

        return true;
    }
    case MineBash::EventoAdministrador::Logout:
    {
        sistema->definirSessaoAdministradorInvalida();
        return true;
    }
    default:
    {
        return false;
    }
    }
}

void atualizarSessaoAdministrador(ContextoAplicacao *contexto, uint32_t tempo_segundos)
{
    Sistema *sistema = contexto->sistema;

    const int32_t tempo_milisegundos = tempo_segundos * 1000;
    absolute_time_t novo_limite = make_timeout_time_ms(tempo_milisegundos);
    sistema->atualizarTempoLimiteSessaoAdministrador(novo_limite);
    sistema->definirSessaoAdministradorValida();
}

bool sessaoAindaValida(ContextoAplicacao *contexto)
{
    Sistema *sistema = contexto->sistema;

    absolute_time_t agora = get_absolute_time();
    absolute_time_t limite = sistema->obterTempoLimiteSessaoAdministrador();
    const int64_t tempo_restante = absolute_time_diff_us(agora, limite);
    if (tempo_restante <= 0)
    {
        sistema->definirSessaoAdministradorInvalida();
        return false;
    }
    return true;
}

bool senhasCorrespondem(const ContextoAplicacao *contexto, const char *senha_informada)
{
    Sistema *sistema = contexto->sistema;
    Memoria memoria_atual;
    sistema->obterMemoria(&memoria_atual);

    uint8_t hash_informado[TAM_HASH_SENHA];
    GeradorHash::gerarHashBytes(senha_informada, hash_informado, TAM_HASH_SENHA);

    return GeradorHash::compararHashesBytes(memoria_atual.hashSenha, hash_informado);
}

RESULTADO_CONFIRMACAO_EEPROM enviarComandoEepromESincronizar(ContextoRtos *rtos, ComandoDispositivo comando)
{
    if (rtos == nullptr)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_FALHA;
    }

    bool preparado = rtos->prepararConfirmacaoEeprom();
    if (!preparado)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_FALHA;
    }

    bool comando_enviado = rtos->enviarParaFilaDispositivos(comando);
    if (!comando_enviado)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_FALHA;
    }

    TickType_t tempo_espera = pdMS_TO_TICKS(TEMPO_ESPERA_CONFIRMACAO_EEPROM_MS);
    return rtos->aguardarConfirmacaoEeprom(tempo_espera);
}

void responderConfirmacaoEeprom(MineBash *console, RESULTADO_CONFIRMACAO_EEPROM resultado, const char *mensagem_sucesso, const char *mensagem_falha)
{
    if (console == nullptr)
    {
        return;
    }

    if (resultado == RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_SUCESSO)
    {
        console->responderUsuario(mensagem_sucesso);
        return;
    }

    if (resultado == RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_TEMPO_ESGOTADO)
    {
        console->responderUsuario("Nao houve confirmacao da EEPROM dentro do tempo limite.\r\n");
        return;
    }

    console->responderUsuario(mensagem_falha);
}

void executarComandoControleRede(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    if (argumentos->quantidadeParametros < 2)
    {
        console->responderUsuario("Uso: controle_rede <parametro> <valor> [desligamento, estabilizacao, janela, max_reinicializacao]\r\n");
        return;
    }

    const char *parametro = argumentos->parametros[0];
    const char *valor_str = argumentos->parametros[1];

    Memoria memoria_atual;
    sistema->obterMemoria(&memoria_atual);

    bool parametro_valido = false;

    if (strcmp(parametro, "desligamento") == 0)
    {
        uint16_t valor = static_cast<uint16_t>(atoi(valor_str));
        memoria_atual.tempoDesligadoSegundos = valor;
        parametro_valido = true;
    }
    else if (strcmp(parametro, "estabilizacao") == 0)
    {
        uint16_t valor = static_cast<uint16_t>(atoi(valor_str));
        memoria_atual.tempoEstabilizacaoSegundos = valor;
        parametro_valido = true;
    }
    else if (strcmp(parametro, "janela") == 0)
    {
        uint32_t valor = static_cast<uint32_t>(atol(valor_str));
        memoria_atual.janelaDesligamentoSegundos = valor;
        parametro_valido = true;
    }
    else if (strcmp(parametro, "max_reinicializacao") == 0)
    {
        uint8_t valor = static_cast<uint8_t>(atoi(valor_str));
        memoria_atual.numeroMaximoReinicializacoesEntreJanela = valor;
        parametro_valido = true;
    }

    if (!parametro_valido)
    {
        console->responderUsuario("Parametro invalido. Use: desligamento, estabilizacao, janela, max_reinicializacao\r\n");
        return;
    }

    sistema->atualizarMemoria(&memoria_atual);
    RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM);

    responderConfirmacaoEeprom(console,
                               resultado_confirmacao,
                               "Parametro atualizado e salvo na EEPROM com sucesso.\r\n",
                               "Falha ao salvar o parametro na EEPROM.\r\n");
}

void executarComandoLogSerial(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(contexto);
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    if (argumentos->quantidadeParametros < 1)
    {
        console->responderUsuario("Uso: log_serial <parametro> [habilitar, desabilitar]\r\n");
        return;
    }

    const char *parametro = argumentos->parametros[0];
    const char *valor_str = argumentos->parametros[1];

    Memoria memoria_atual;
    sistema->obterMemoria(&memoria_atual);

    bool parametro_valido = false;

    if (strcmp(parametro, "habilitar") == 0)
    {
        memoria_atual.habilitarLogSerial = true;
        parametro_valido = true;
    }
    else if (strcmp(parametro, "desabilitar") == 0)
    {
        memoria_atual.habilitarLogSerial = false;
        parametro_valido = true;
    }

    if (!parametro_valido)
    {
        console->responderUsuario("Parametro invalido. Use: habilitar, desabilitar\r\n");
        return;
    }

    sistema->atualizarMemoria(&memoria_atual);
    RESULTADO_CONFIRMACAO_EEPROM resultado_confirmacao = enviarComandoEepromESincronizar(rtos, ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM);

    responderConfirmacaoEeprom(console,
                               resultado_confirmacao,
                               "Parametro atualizado e salvo na EEPROM com sucesso.\r\n",
                               "Falha ao salvar o parametro na EEPROM.\r\n");
}

const char *descreverStatusWifi(STATUS_Wifi status)
{
    bool wifi_conectado = (status == STATUS_Wifi::CONECTADO);
    if (wifi_conectado)
    {
        return "conectado";
    }

    return "desconectado";
}

const char *descreverStatusInternet(STATUS_INTERNET status)
{
    bool internet_confirmada = (status == STATUS_INTERNET::INTERNET_CONFIRMADA);
    if (internet_confirmada)
    {
        return "online";
    }

    return "offline";
}

bool formatarNomeArquivoLog(time_t horario_unix, char *destino, size_t capacidade)
{
    bool destino_invalido = (destino == nullptr);
    if (destino_invalido)
    {
        return false;
    }

    bool capacidade_invalida = (capacidade == 0U);
    if (capacidade_invalida)
    {
        return false;
    }

    time_t horario_valido = horario_unix;
    bool horario_invalido = (horario_valido == 0);
    if (horario_invalido)
    {
        return false;
    }

    tm *horario_local = localtime(&horario_valido);
    bool conversao_invalida = (horario_local == nullptr);
    if (conversao_invalida)
    {
        return false;
    }

    size_t caracteres_escritos = strftime(destino, capacidade, FORMATO_NOME_LOG, horario_local);
    bool escrita_realizada = caracteres_escritos > 0U;
    return escrita_realizada;
}

void montarLinhaLog(const DadosArmazenamento &dados, char *destino, size_t capacidade)
{
    if (destino == nullptr || capacidade == 0U)
    {
        return;
    }

    time_t horario_valido = dados.horarioUnix;
    tm *horario_local = localtime(&horario_valido);

    int hora = 0;
    int minuto = 0;
    int segundo = 0;

    bool horario_valido_obtido = (horario_local != nullptr);
    if (horario_valido_obtido)
    {
        hora = horario_local->tm_hour;
        minuto = horario_local->tm_min;
        segundo = horario_local->tm_sec;
    }

    const char *descricao_wifi = descreverStatusWifi(dados.statusWifi);
    const char *descricao_internet = descreverStatusInternet(dados.statusInternet);

    snprintf(destino,
             capacidade,
             FORMATO_LINHA_LOG,
             hora,
             minuto,
             segundo,
             descricao_wifi,
             descricao_internet,
             dados.umidade,
             dados.temperatura,
             dados.luminosidade);
}

bool escreverRegistroNoArquivo(CartaoSD &cartao, const char *nome_arquivo, const DadosArmazenamento &dados)
{
    char linha[TAMANHO_LINHA_LOG];
    montarLinhaLog(dados, linha, sizeof(linha));

    ArquivoSd arquivo_log = cartao.abrir(nome_arquivo, MODO_ESCRITA | MODO_ACRESCENTAR);
    bool arquivo_aberto = arquivo_log.estaAberto();
    if (!arquivo_aberto)
    {
        dbg_printf(MENSAGEM_FALHA_ABRIR_LOG, nome_arquivo);
        return false;
    }

    bool escrita_realizada = arquivo_log.escreverTexto(linha);
    bool sincronizado = arquivo_log.sincronizar();
    arquivo_log.fechar();

    bool falha_escrita = (!escrita_realizada) || (!sincronizado);
    if (falha_escrita)
    {
        dbg_printf(MENSAGEM_FALHA_GRAVAR_LOG, nome_arquivo);
        return false;
    }

    return true;
}

void processarFilaRegistroSd(ContextoAplicacao *contexto, CartaoSD &cartao)
{
    bool contexto_invalido = (contexto == nullptr);
    if (contexto_invalido)
    {
        return;
    }

    ContextoRtos *rtos = contexto->rtos;
    Sistema *sistema = contexto->sistema;

    DadosArmazenamento dados_registro{};
    bool dados_disponiveis = rtos->receberDaFilaRegistroSd(&dados_registro, TEMPO_ESPERA_FILA_REGISTRO_SD);

    if (dados_disponiveis)
    {
        char nome_arquivo[TAMANHO_NOME_ARQUIVO_LOG];
        bool nome_criado = formatarNomeArquivoLog(dados_registro.horarioUnix, nome_arquivo, sizeof(nome_arquivo));
        if (!nome_criado)
        {
            strncpy(nome_arquivo, NOME_PADRAO_LOG, sizeof(nome_arquivo) - 1U);
            nome_arquivo[sizeof(nome_arquivo) - 1U] = 0;
        }
        escreverRegistroNoArquivo(cartao, nome_arquivo, dados_registro);
    }
}
