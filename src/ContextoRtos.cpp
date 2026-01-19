#include "ContextoRtos.h"

ContextoRtos::ContextoRtos()
{
    filaDispositivos = xQueueCreate(2, sizeof(ComandoDispositivo));
    filaRegistroSd = xQueueCreate(5, sizeof(DadosArmazenamento));
    filaPortaSerial = xQueueCreate(10, sizeof(DadosSerial));
    filaEntradaSerial = xQueueCreate(128, sizeof(char));
    grupoEventosArmazenamento = xEventGroupCreate();
    grupoEventosDispositivos = xEventGroupCreate();
    grupoEventosWifi = xEventGroupCreate();
    grupoEventosConfirmacaoEeprom = xEventGroupCreate();
}

bool ContextoRtos::enviarParaFilaPortaSerial(DadosSerial dados)
{
    if (filaPortaSerial == nullptr)
    {
        return false;
    }
    return xQueueSend(filaPortaSerial, &dados, portMAX_DELAY) == pdTRUE;
}


bool ContextoRtos::receberDaFilaPortaSerial(DadosSerial *dados, TickType_t tempo_espera)
{
    if (filaPortaSerial == nullptr)
    {
        return false;
    }
    return xQueueReceive(filaPortaSerial, dados, tempo_espera) == pdTRUE;
}

bool ContextoRtos::criarGrupoEventosArmazenamento()
{
    if (grupoEventosArmazenamento != nullptr)
    {
        return true;
    }

    grupoEventosArmazenamento = xEventGroupCreate();
    return grupoEventosArmazenamento != nullptr;
}

bool ContextoRtos::enviarParaFilaDispositivos(ComandoDispositivo comando)
{
    if (filaDispositivos == nullptr)
    {
        return false;
    }

    return xQueueSend(filaDispositivos, &comando, portMAX_DELAY) == pdTRUE;
}

bool ContextoRtos::receberDaFilaDispositivos(ComandoDispositivo *comando, TickType_t tempo_espera)
{
    if (filaDispositivos == nullptr)
    {
        return false;
    }

    return xQueueReceive(filaDispositivos, comando, tempo_espera) == pdTRUE;
}

bool ContextoRtos::enviarParaFilaRegistroSd(DadosArmazenamento dados)
{
    if (filaRegistroSd == nullptr)
    {
        return false;
    }

    return xQueueSend(filaRegistroSd, &dados, portMAX_DELAY) == pdTRUE;
}

bool ContextoRtos::receberDaFilaRegistroSd(DadosArmazenamento *dados, TickType_t tempo_espera)
{
    if (filaRegistroSd == nullptr)
    {
        return false;
    }

    return xQueueReceive(filaRegistroSd, dados, tempo_espera) == pdTRUE;
}

bool ContextoRtos::sinalizarEventoArmazenamento()
{
    if (!criarGrupoEventosArmazenamento())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupSetBits(grupoEventosArmazenamento, BIT_EVENTO_ARMAZENAMENTO);
    return (resultado & BIT_EVENTO_ARMAZENAMENTO) == BIT_EVENTO_ARMAZENAMENTO;
}

bool ContextoRtos::aguardarEventoArmazenamento()
{
    if (!criarGrupoEventosArmazenamento())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupWaitBits(grupoEventosArmazenamento, BIT_EVENTO_ARMAZENAMENTO, pdFALSE, pdTRUE, portMAX_DELAY);
    return (resultado & BIT_EVENTO_ARMAZENAMENTO) == BIT_EVENTO_ARMAZENAMENTO;
}

bool ContextoRtos::sinalizarEventoDispositivos()
{
    if (!criarGrupoEventosDispositivos())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupSetBits(grupoEventosDispositivos, BIT_EVENTO_DISPOSITIVOS);
    return (resultado & BIT_EVENTO_DISPOSITIVOS) == BIT_EVENTO_DISPOSITIVOS;
}

bool ContextoRtos::aguardarEventoDispositivos()
{
    if (!criarGrupoEventosDispositivos())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupWaitBits(grupoEventosDispositivos, BIT_EVENTO_DISPOSITIVOS, pdFALSE, pdTRUE, portMAX_DELAY);
    return (resultado & BIT_EVENTO_DISPOSITIVOS) == BIT_EVENTO_DISPOSITIVOS;
}

bool ContextoRtos::sinalizarEventoWifi()
{
    if (!criarGrupoEventosWifi())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupSetBits(grupoEventosWifi, BIT_EVENTO_WIFI);
    return (resultado & BIT_EVENTO_WIFI) == BIT_EVENTO_WIFI;
}

bool ContextoRtos::aguardarEventoWifi()
{
    if (!criarGrupoEventosWifi())
    {
        return false;
    }

    EventBits_t resultado = xEventGroupWaitBits(grupoEventosWifi, BIT_EVENTO_WIFI, pdFALSE, pdTRUE, portMAX_DELAY);
    return (resultado & BIT_EVENTO_WIFI) == BIT_EVENTO_WIFI;
}

bool ContextoRtos::criarGrupoEventosConfirmacaoEeprom()
{
    if (grupoEventosConfirmacaoEeprom != nullptr)
    {
        return true;
    }

    grupoEventosConfirmacaoEeprom = xEventGroupCreate();
    return grupoEventosConfirmacaoEeprom != nullptr;
}

bool ContextoRtos::prepararConfirmacaoEeprom()
{
    if (!criarGrupoEventosConfirmacaoEeprom())
    {
        return false;
    }

    xEventGroupClearBits(grupoEventosConfirmacaoEeprom, BIT_CONFIRMACAO_EEPROM_SUCESSO | BIT_CONFIRMACAO_EEPROM_FALHA);
    return true;
}

RESULTADO_CONFIRMACAO_EEPROM ContextoRtos::aguardarConfirmacaoEeprom(TickType_t tempo_espera)
{
    bool grupo_invalido = !criarGrupoEventosConfirmacaoEeprom();
    if (grupo_invalido)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_FALHA;
    }

    EventBits_t resultado = xEventGroupWaitBits(
        grupoEventosConfirmacaoEeprom,
        BIT_CONFIRMACAO_EEPROM_SUCESSO | BIT_CONFIRMACAO_EEPROM_FALHA,
        pdTRUE,
        pdFALSE,
        tempo_espera);

    bool sucesso_recebido = (resultado & BIT_CONFIRMACAO_EEPROM_SUCESSO) != 0U;
    if (sucesso_recebido)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_SUCESSO;
    }

    bool falha_recebida = (resultado & BIT_CONFIRMACAO_EEPROM_FALHA) != 0U;
    if (falha_recebida)
    {
        return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_FALHA;
    }

    return RESULTADO_CONFIRMACAO_EEPROM::CONFIRMACAO_EEPROM_TEMPO_ESGOTADO;
}

bool ContextoRtos::sinalizarResultadoConfirmacaoEeprom(bool operacao_realizada)
{
    if (!criarGrupoEventosConfirmacaoEeprom())
    {
        return false;
    }

    EventBits_t mascara = BIT_CONFIRMACAO_EEPROM_FALHA;
    if (operacao_realizada)
    {
        mascara = BIT_CONFIRMACAO_EEPROM_SUCESSO;
    }

    EventBits_t resultado = xEventGroupSetBits(grupoEventosConfirmacaoEeprom, mascara);
    return (resultado & mascara) == mascara;
}

bool ContextoRtos::criarGrupoEventosDispositivos()
{
    if (grupoEventosDispositivos != nullptr)
    {
        return true;
    }

    grupoEventosDispositivos = xEventGroupCreate();
    return grupoEventosDispositivos != nullptr;
}

bool ContextoRtos::criarGrupoEventosWifi()
{
    if (grupoEventosWifi != nullptr)
    {
        return true;
    }

    grupoEventosWifi = xEventGroupCreate();
    return grupoEventosWifi != nullptr;
}

bool ContextoRtos::enviarEntradaSerial(char caractere)
{
    if (filaEntradaSerial == nullptr)
    {
        return false;
    }
    return xQueueSend(filaEntradaSerial, &caractere, portMAX_DELAY) == pdTRUE;
}

bool ContextoRtos::receberEntradaSerial(char *caractere, TickType_t tempo_espera)
{
    if (filaEntradaSerial == nullptr || caractere == nullptr)
    {
        return false;
    }
    return xQueueReceive(filaEntradaSerial, caractere, tempo_espera) == pdTRUE;
}

bool ContextoRtos::haDadosEntradaSerial()
{
    if (filaEntradaSerial == nullptr)
    {
        return false;
    }
    return uxQueueMessagesWaiting(filaEntradaSerial) > 0U;
}