#include "TarefaMonitorConexao.h"
#include "UtilitariosRede.h"
#include "Configuracoes.h"
#include "ClienteHttp.h"
#include "NTPCliente.h"
#include "FreeRTOS.h"
#include "task.h"

void inicializarTarefaMonitorConexao(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(
        tarefaMonitorConexao,
        NOME_TAREFA_MONITOR_CONEXAO,
        STACK_TAREFA_MONITOR_CONEXAO,
        &contexto,
        PRIORIDADE_TAREFA_MONITOR_CONEXAO,
        nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaMonitorConexao(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);
 
    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;
    
    rtos->aguardarEventoWifi();    

    ClienteHttp cliente;
    NTPCliente ntp_cliente("pool.ntp.org", 123);
    STATUS_INTERNET status_internet_anterior = sistema->obterStatusInternet();

    for (;;)
    {

        STATUS_Wifi estado_wifi = sistema->obterEstadoWifi();
        while (estado_wifi != STATUS_Wifi::CONECTADO)
        {
            vTaskDelay(pdMS_TO_TICKS(INTERVALO_AGUARDAR_WIFI_MS));
            estado_wifi = sistema->obterEstadoWifi();
        }

        bool status_ntp = testarObterHorarioNtp(sistema, &ntp_cliente);
        sistema->atualizarStatusServidorNtp(status_ntp ? STATUS_SERVIDORES::OK : STATUS_SERVIDORES::FALHA);

        bool status_servidor_primario = testarInternetServidorPrimario(&cliente);
        sistema->atualizarStatusServidorPrincipal(status_servidor_primario ? STATUS_SERVIDORES::OK : STATUS_SERVIDORES::FALHA);

        bool status_servidor_secundario = testarInternetServidorSecundario(&cliente);
        sistema->atualizarStatusServidorSecundario(status_servidor_secundario ? STATUS_SERVIDORES::OK : STATUS_SERVIDORES::FALHA);

        bool internet_confirmada = (status_servidor_primario || status_servidor_secundario);
        STATUS_INTERNET status_internet_atual = internet_confirmada ? STATUS_INTERNET::INTERNET_CONFIRMADA : STATUS_INTERNET::SEM_INTERNET;
        sistema->atualizarStatusInternet(status_internet_atual);

        bool houve_transicao_internet = status_internet_atual != status_internet_anterior;
        if (houve_transicao_internet)
        {
            MODO_OPERACAO modo_operacao = sistema->obterModoOperacao();
            bool modo_automatico = (modo_operacao == MODO_OPERACAO::AUTOMATICO);
            if (modo_automatico)
            {
                DadosAmbiente dados_ambiente = sistema->obterDadosAmbiente();
                time_t horario_unix_atual = sistema->obterHorarioUnixAtual();

                DadosArmazenamento dados_registro{};
                dados_registro.temperatura = dados_ambiente.temperatura;
                dados_registro.umidade = dados_ambiente.umidade;
                dados_registro.luminosidade = dados_ambiente.luminosidade;
                dados_registro.horarioUnix = horario_unix_atual;
                dados_registro.statusInternet = status_internet_atual;
                dados_registro.statusWifi = estado_wifi;

                bool registro_enviado = rtos->enviarParaFilaRegistroSd(dados_registro);
                if (!registro_enviado)
                {
                    dbg_printf("Fila de registro SD cheia.\r\n");
                }
            }
        }

        status_internet_anterior = status_internet_atual;

        vTaskDelay(pdMS_TO_TICKS(INTERVALO_REPETICAO_TESTE_INTERNET_MS));
    }
}

bool testarInternetServidorPrimario(ClienteHttp *cliente)
{
    cliente->reiniciar().setarHostServidor("www.google.com.br");
    uint16_t codigo_http = cliente->get("/generate_204", nullptr);
    dbg_printf("Consultando Google em /generate_204 e recebendo codigo: %u\n", codigo_http);

    bool codigo_esperado = (codigo_http == 204U);
    cliente->encerrar();
    return codigo_esperado;
}

bool testarInternetServidorSecundario(ClienteHttp *cliente)
{
    cliente->reiniciar().setarHostServidor("1.1.1.1");
    uint16_t codigo_http = cliente->get("/generate_204", nullptr);
    dbg_printf("Consultando Cloudflare em /generate_204 e recebendo codigo: %u\n", codigo_http);

    bool codigo_esperado = (codigo_http == 301U);
    cliente->encerrar();
    return codigo_esperado;
}

bool testarObterHorarioNtp(Sistema *sistema, NTPCliente *ntp_cliente)
{
    time_t timestamp = ntp_cliente->obterTimestampUnix();

    if (timestamp == 0)
    {
        dbg_printf("Falha ao obter timestamp NTP.\r\n");
        return false;
    }

    sistema->atualizarHorarioUnixServidorNtp(timestamp);
    dbg_printf("Consultando servidor NTP e recebendo o timestamp: %ld\r\n", static_cast<long>(timestamp));
    return true;
}
