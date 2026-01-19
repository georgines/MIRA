#include "TarefaWifi.h"
#include "Configuracoes.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Wifi.h"
#include "cstddef"

void inicializarTarefaWifi(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(tarefaWifi, NOME_TAREFA_WIFI, STACK_TAREFA_WIFI, &contexto, PRIORIDADE_TAREFA_WIFI, nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaWifi(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;
    rtos->aguardarEventoDispositivos();

    dbg_printf("Iniciando sistema de WiFi...\r\n");

    Memoria memoria_temporaria;
    sistema->obterMemoria(&memoria_temporaria);
    const char *ssid = memoria_temporaria.ssidWifi;
    const char *senha = memoria_temporaria.senhaWifi;

    dbg_printf("SSID WiFi: %s\n", ssid);
    dbg_printf("Senha WiFi: %s\n", senha);

    Wifi wifi;
    wifi.iniciar(ssid, senha);

    rtos->sinalizarEventoWifi();

    for (;;)
    {
        if(sistema->eNecessarioReiniciarOWifi())
        {
            dbg_printf("Reiniciando WiFi conforme solicitado...\n");
            wifi.reiniciarWifi();
            sistema->confirmarReinicioWifi();
        }

        STATUS_Wifi estado = static_cast<STATUS_Wifi>(wifi.obterStatusWifi());

        dbg_printf("Status WiFi: %d\n", static_cast<int>(estado));

        sistema->atualizarEstadoWifi(estado);
        sistema->atualizarIPv4Wifi(wifi.obterIp());
        sistema->atualizarGetewayWifi(wifi.obterGatewayPadrao());
        sistema->atualizarMascaraSubredeWifi(wifi.obterMascaraDeRede());

        vTaskDelay(pdMS_TO_TICKS(100U));
    }
}
