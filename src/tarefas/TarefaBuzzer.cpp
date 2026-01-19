#include "TarefaBuzzer.h"
#include "Configuracoes.h"
#include "hardware/timer.h"
#include "hardware/irq.h"
#include "FreeRTOS.h"
#include "PWM.h"
#include "task.h"
#include "cstdint"

void inicializarTarefaBuzzer(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(
        tarefaBuzzer,
        NOME_TAREFA_BUZZER,
        STACK_TAREFA_BUZZER,
        &contexto,
        PRIORIDADE_TAREFA_BUZZER,
        nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaBuzzer(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);
 
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    PWM buzzer(PINO_BUZZER, WRAP_BUZZER, DIVISOR_CLOCK_BUZZER);
    buzzer.iniciar(DUTY_INICIAL_BUZZER);

    for (;;)
    {
        if (sistema->obterDisparoBuzzer())
        {
            buzzer.modificarDuty(DUTY_BUZZER);
            vTaskDelay(pdMS_TO_TICKS(TEMPO_BUZZER_MS));
            buzzer.modificarDuty(DUTY_DESLIGAR_BUZZER);
            sistema->atualizarDisparoBuzzer(false);
        }
        else
        {

            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}
