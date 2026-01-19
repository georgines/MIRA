#ifndef CONTEXTO_RTOS_H
#define CONTEXTO_RTOS_H
#include "Configuracoes.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "event_groups.h"

class ContextoRtos
{
public:

    ContextoRtos();

    bool enviarParaFilaDispositivos(ComandoDispositivo comando);
    bool receberDaFilaDispositivos(ComandoDispositivo *comando, TickType_t tempo_espera = portMAX_DELAY);

    bool enviarParaFilaRegistroSd(DadosArmazenamento dados);
    bool receberDaFilaRegistroSd(DadosArmazenamento *dados, TickType_t tempo_espera = portMAX_DELAY);

    bool enviarParaFilaPortaSerial(DadosSerial dados);
    bool receberDaFilaPortaSerial(DadosSerial *dados, TickType_t tempo_espera = portMAX_DELAY);
    bool enviarEntradaSerial(char caractere);
    bool receberEntradaSerial(char *caractere, TickType_t tempo_espera = 0);
    bool haDadosEntradaSerial();

    bool criarGrupoEventosArmazenamento();
    bool sinalizarEventoArmazenamento();
    bool aguardarEventoArmazenamento();

    bool criarGrupoEventosDispositivos();
    bool sinalizarEventoDispositivos();
    bool aguardarEventoDispositivos();

    bool criarGrupoEventosWifi();
    bool sinalizarEventoWifi();
    bool aguardarEventoWifi();

    bool criarGrupoEventosConfirmacaoEeprom();
    bool prepararConfirmacaoEeprom();
    RESULTADO_CONFIRMACAO_EEPROM aguardarConfirmacaoEeprom(TickType_t tempo_espera);
    bool sinalizarResultadoConfirmacaoEeprom(bool gravacao_realizada);

private:
    QueueHandle_t filaDispositivos{nullptr};
    QueueHandle_t filaRegistroSd{nullptr};
    QueueHandle_t filaPortaSerial{nullptr};
    QueueHandle_t filaEntradaSerial{nullptr};
    EventGroupHandle_t grupoEventosArmazenamento{nullptr};
    EventGroupHandle_t grupoEventosDispositivos{nullptr};
    EventGroupHandle_t grupoEventosWifi{nullptr};
    EventGroupHandle_t grupoEventosConfirmacaoEeprom{nullptr};

    static constexpr EventBits_t BIT_EVENTO_ARMAZENAMENTO = (1U << 0U);
    static constexpr EventBits_t BIT_EVENTO_DISPOSITIVOS = (1U << 1U);
    static constexpr EventBits_t BIT_EVENTO_WIFI = (1U << 2U);
    static constexpr EventBits_t BIT_CONFIRMACAO_EEPROM_SUCESSO = (1U << 3U);
    static constexpr EventBits_t BIT_CONFIRMACAO_EEPROM_FALHA = (1U << 4U);
};

#endif