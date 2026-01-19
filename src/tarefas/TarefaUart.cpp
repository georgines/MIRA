#include "TarefaUart.h"
#include "ContextoAplicacao.h"
#include "hardware/uart.h"
#include "RelogioDS3231.h"
#include "Configuracoes.h"
#include "ContextoRtos.h"
#include "PortaSerial.h"
#include "FreeRTOS.h"
#include "task.h"

void inicializarTarefaTerminalUart(ContextoAplicacao &contexto)
{
    BaseType_t resultado = xTaskCreate(
        tarefaTerminalUart,
        NOME_TAREFA_UART,
        STACK_TAREFA_UART,
        &contexto,
        PRIORIDADE_TAREFA_UART,
        nullptr);

    bool criacao_realizada = (resultado == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaTerminalUart(void *parametro)
{
    auto *contexto_aplicacao = static_cast<ContextoAplicacao *>(parametro);
    ContextoRtos *contexto_rtos = contexto_aplicacao->rtos;
    Sistema *sistema = contexto_aplicacao->sistema;

    DadosSerial dados{};
    PortaSerial porta_serial(INTERFACE_UART, TAXA_BPS_UART, PINO_UART_TX, PINO_UART_RX);
    porta_serial.iniciar();

    for (;;)
    {
            bool recebeu = contexto_rtos->receberDaFilaPortaSerial(&dados, pdMS_TO_TICKS(10));
            if (recebeu)
            {
                processarDadosParaSaida(&dados, sistema);
            }

            processarEntradaDaPorta(&porta_serial, contexto_rtos);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

const char *obterHorarioAtualFormatado(Sistema *sistema)
{
    time_t horario_atual_unix = sistema->obterHorarioUnixAtual();
    HorarioRTC horario_atual_rtc = RelogioDS3231::converterUnixParaRTC(horario_atual_unix);
    return horario_atual_rtc.obterHoraFormatada();
}

void processarDadosParaSaida(const DadosSerial *dados, Sistema *sistema)
{
    if (dados->tipoDado == TIPO_DADO_UART::LOG)
    {
        const char *horario = obterHorarioAtualFormatado(sistema);
        uart_puts(INTERFACE_UART, horario);
        uart_puts(INTERFACE_UART, " - ");
    }
    uart_puts(INTERFACE_UART, dados->texto);
}

void processarEntradaDaPorta(PortaSerial *porta_serial, ContextoRtos *rtos)
{
    while (porta_serial->haDadosDisponiveis())
    {
        char c = 0;
        if (porta_serial->lerCaractere(c))
        {
            rtos->enviarEntradaSerial(c);
        }
    }
}
