#include "TarefaBotoes.h"
#include "Configuracoes.h"
#include "pico/stdlib.h"
#include "Acionador.h"
#include "FreeRTOS.h"
#include "task.h"

void inicializarTarefaBotoes(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(
        tarefaBotoes,
        NOME_TAREFA_BOTOES,
        STACK_TAREFA_BOTOES,
        &contexto,
        PRIORIDADE_TAREFA_BOTOES,
        nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaBotoes(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    Acionador acionadorBotaoA(PINO_BOTAO_A);
    Acionador acionadorBotaoB(PINO_BOTAO_B);

    // Verifica se, logo após o boot, o botão B está pressionado por 5s.
    const uint32_t TEMPO_HOLD_ADMIN_MS = 5000;
    if (verificarBotaoPressionadoPorTempo(PINO_BOTAO_B, TEMPO_HOLD_ADMIN_MS))
    {
        sistema->atualizarModoOperacao(MODO_OPERACAO::ADMINISTRADOR);
        sistema->atualizarDisparoBuzzer(true);
    }

    for (;;)
    {

        if (acionadorBotaoA.verificarAcionamento())
        {
            STATUS_DISPLAY status_atual = sistema->obterStatusDisplay();
            STATUS_DISPLAY novo_status = proximoStatusDisplay(status_atual);
            sistema->atualizarStatusDisplay(novo_status);
            sistema->atualizarDisparoBuzzer(true);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

bool verificarBotaoPressionadoPorTempo(uint8_t pino, uint32_t tempo_ms)
{
    const uint32_t INTERVALO_VERIFICACAO_MS = 100;

    if (gpio_get(pino))
        return false;

    uint32_t tempo_acumulado = 0;
    while (tempo_acumulado < tempo_ms)
    {
        vTaskDelay(pdMS_TO_TICKS(INTERVALO_VERIFICACAO_MS));
        if (gpio_get(pino))
            return false;
        tempo_acumulado += INTERVALO_VERIFICACAO_MS;
    }

    return true;
}

STATUS_DISPLAY proximoStatusDisplay(STATUS_DISPLAY status_atual)
{
    static constexpr STATUS_DISPLAY ordem[] = {
        STATUS_DISPLAY::WIFI,
        STATUS_DISPLAY::INFO_REDE,
        STATUS_DISPLAY::INFO_REDE_2,
        STATUS_DISPLAY::AMBIENTE,
        STATUS_DISPLAY::DATA_HORA,
        STATUS_DISPLAY::SERVIDORES,
    };

    constexpr size_t quantidade = sizeof(ordem) / sizeof(ordem[0]);

    for (size_t i = 0; i < quantidade; ++i)
    {
        if (ordem[i] == status_atual)
        {
            return ordem[(i + 1) % quantidade];
        }
    }

    return STATUS_DISPLAY::WIFI;
}