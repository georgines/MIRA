#include "TarefaControleRede.h"
#include "RelogioDS3231.h"
#include "Configuracoes.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cstdio"
#include "log.h"

void configurarPinosControleRede()
{
    gpio_init(PINO_RELE_ROTEADOR);
    gpio_set_dir(PINO_RELE_ROTEADOR, GPIO_OUT);

    gpio_init(PINO_LED_VERDE);
    gpio_set_dir(PINO_LED_VERDE, GPIO_OUT);

    gpio_init(PINO_LED_VERMELHO);
    gpio_set_dir(PINO_LED_VERMELHO, GPIO_OUT);
}

void acenderLedVerde()
{
    gpio_put(PINO_LED_VERDE, 1);
    gpio_put(PINO_LED_VERMELHO, 0);
}

void acenderLedVermelho()
{
    gpio_put(PINO_LED_VERDE, 0);
    gpio_put(PINO_LED_VERMELHO, 1);
}

void ligarRoteador(EstadoControleRede *estado)
{
    gpio_put(PINO_RELE_ROTEADOR, 1);
    acenderLedVerde();
    log_printf(estado->app, "Roteador ligado (rele em nivel alto, LED verde).\n");
}

void desligarRoteador(EstadoControleRede *estado)
{
    gpio_put(PINO_RELE_ROTEADOR, 0);
    acenderLedVermelho();
    log_printf(estado->app, "Roteador desligado (rele em nivel baixo, LED vermelho).\n");
}

void aguardarSegundos(uint32_t tempo_segundos)
{
    for (uint32_t tempo_restante = tempo_segundos; tempo_restante > 0U; --tempo_restante)
    {
        vTaskDelay(pdMS_TO_TICKS(1000U));
    }
}

void iniciarEstadoControleRede(EstadoControleRede &estado)
{
    estado.inicio_janela_reinicio = get_absolute_time();
    estado.ultimo_reinicio = get_absolute_time();
    estado.reinicios_na_janela = 0U;
    estado.tempo_sem_internet_segundos = 0U;
    estado.aguardando_estabilizacao = false;
    estado.tempo_restante_estabilizacao = 0U;
    estado.ja_teve_internet = false;
    log_printf(estado.app, "Controle de rede iniciado: janela e contadores zerados.\n");
}

bool internetDisponivel(EstadoControleRede *estado)
{
    STATUS_Wifi status_wifi = estado->app->sistema->obterEstadoWifi();
    bool wifi_conectado = (status_wifi == STATUS_Wifi::CONECTADO);
    if (!wifi_conectado)
    {
        return false;
    }

    STATUS_INTERNET status_internet = estado->app->sistema->obterStatusInternet();
    return status_internet == STATUS_INTERNET::INTERNET_CONFIRMADA;
}

void contarTempoSemInternet(EstadoControleRede *estado, bool internet_disponivel)
{
    if (internet_disponivel)
    {
        estado->tempo_sem_internet_segundos = 0U;
        return;
    }
    
    if (estado->tempo_sem_internet_segundos == 0U)
    {
        estado->app->sistema->reiniciarWifiAgora();
        log_printf(estado->app, "Internet caiu: detectado início da falta de conexão.\n");
    }
    estado->tempo_sem_internet_segundos++;
}

bool estabilizacaoConcluida(EstadoControleRede *estado)
{
    return estado->tempo_restante_estabilizacao == 0U;
}

void reduzirTempoEstabilizacao(EstadoControleRede *estado)
{
    if (estado->tempo_restante_estabilizacao == 0U)
    {
        return;
    }

    estado->tempo_restante_estabilizacao--;
}

void encerrarEstabilizacao(EstadoControleRede *estado)
{
    estado->aguardando_estabilizacao = false;
    estado->tempo_sem_internet_segundos = 0U;

    log_printf(estado->app, "Estabilizacao concluida; retomando monitoramento normal.\n");
}

bool janelaExpirada(EstadoControleRede *estado)
{
    absolute_time_t agora = get_absolute_time();
    int64_t tempo_decorrido_janela_us = absolute_time_diff_us(estado->inicio_janela_reinicio, agora);
    uint64_t janela_em_us = static_cast<uint64_t>(estado->janelaDesligamentoSegundos) * 1000000ULL;
    return static_cast<uint64_t>(tempo_decorrido_janela_us) >= janela_em_us;
}

void reiniciarJanela(EstadoControleRede *estado)
{
    absolute_time_t agora = get_absolute_time();
    estado->reinicios_na_janela = 0U;
    estado->inicio_janela_reinicio = agora;
    log_printf(estado->app, "Janela de reinicios reiniciada.\n");
    log_printf(estado->app, "Início do controle do tempo de janela de reinícios.\n");
}

bool limiteReiniciosAtingido(EstadoControleRede *estado)
{
    return estado->reinicios_na_janela >= estado->numeroMaximoReinicializacoesEntreJanela;
}

bool tempoSemInternetSuficiente(EstadoControleRede *estado)
{
    return estado->tempo_sem_internet_segundos >= estado->tempoEstabilizacaoSegundos;
}

bool deveReiniciarRoteador(EstadoControleRede *estado)
{
    bool nao_tem_tempo_suficiente_sem_internet = !tempoSemInternetSuficiente(estado);
    bool atingiu_limite = limiteReiniciosAtingido(estado);

    if (nao_tem_tempo_suficiente_sem_internet)
        return false;
    if (atingiu_limite)
        return false;
    return true;
}

void aplicarDesativacao(EstadoControleRede *estado)
{    
    uint32_t tempo_sem_internet = estado->tempo_sem_internet_segundos;
    uint16_t tempo_desligado = estado->tempoDesligadoSegundos;
    log_printf(estado->app, "Sem internet ha %u s; desligando roteador por %u s.\n", tempo_sem_internet, tempo_desligado);
    if (estado->app->sistema->obterModoOperacao() != MODO_OPERACAO::ADMINISTRADOR)
    {
        desligarRoteador(estado);
    }
    estado->reinicios_na_janela++;
    estado->ultimo_reinicio = get_absolute_time();
    aguardarSegundos(estado->tempoDesligadoSegundos);
}

void aplicarAtivacao(EstadoControleRede *estado)
{    
    ligarRoteador(estado);
    estado->tempo_sem_internet_segundos = 0U;
    estado->aguardando_estabilizacao = true;
    estado->tempo_restante_estabilizacao = estado->tempoEstabilizacaoSegundos;

    uint16_t tempo_estabilizacao = estado->tempoEstabilizacaoSegundos;
    log_printf(estado->app, "Roteador religado; aguardando estabilizacao por %u s.\n", tempo_estabilizacao);
    log_printf(estado->app, "Início do controle do tempo de estabilização.\n");
}

void inicializarTarefaControleRede(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(tarefaControleRede, NOME_TAREFA_CONTROLE_REDE,
                                               STACK_TAREFA_CONTROLE_REDE, &contexto, PRIORIDADE_TAREFA_CONTROLE_REDE, nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaControleRede(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    EstadoControleRede estado{};
    estado.app = app;

    configurarPinosControleRede();
    ligarRoteador(&estado);

    rtos->aguardarEventoWifi();    

    Memoria memoria_configuracoes;
    sistema->obterMemoria(&memoria_configuracoes);

    iniciarEstadoControleRede(estado);
    estado.janelaDesligamentoSegundos = memoria_configuracoes.janelaDesligamentoSegundos;
    estado.numeroMaximoReinicializacoesEntreJanela = memoria_configuracoes.numeroMaximoReinicializacoesEntreJanela;
    estado.tempoDesligadoSegundos = memoria_configuracoes.tempoDesligadoSegundos;
    estado.tempoEstabilizacaoSegundos = memoria_configuracoes.tempoEstabilizacaoSegundos;
   
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000U));

        bool internet_disponivel = internetDisponivel(&estado);
        
        if (!estado.ja_teve_internet)
        {
            if (!internet_disponivel)
                continue;

            estado.ja_teve_internet = true;
            log_printf(app, "Internet detectada pela primeira vez, controle de rede habilitado.\n");
        }

        if (estado.aguardando_estabilizacao && estabilizacaoConcluida(&estado))
        {
            encerrarEstabilizacao(&estado);
            continue;
        }
        if (estado.aguardando_estabilizacao)
        {
            reduzirTempoEstabilizacao(&estado);
            continue;
        }

        contarTempoSemInternet(&estado, internet_disponivel);

        bool janela_expirada = janelaExpirada(&estado);
        if (janela_expirada)
        {
            reiniciarJanela(&estado);
        }

        bool precisa_reiniciar = deveReiniciarRoteador(&estado);
        if (!precisa_reiniciar)
        {
            continue;
        }

        aplicarDesativacao(&estado);
        aplicarAtivacao(&estado);
    }
}
