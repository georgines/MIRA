#include "Sistema.h"
#include <cstdio>
#include "hardware/watchdog.h"
#include "pico/stdlib.h"
#include "cstring"

namespace
{
    constexpr uint32_t TEMPO_ESPERA_REINICIO_MS = 10U;
    constexpr uint32_t TEMPO_LIMITE_SESSAO_ADMINISTRADOR_MS_INICIAL = 0U;
}

Sistema::Sistema()
{
    mutexStatusDisplay = xSemaphoreCreateMutex();
    mutexDadosAmbiente = xSemaphoreCreateMutex();
    mutexWifi = xSemaphoreCreateMutex();
    mutexHorarioUnixAtual = xSemaphoreCreateMutex();
    mutexHorarioUnixServidorNtp = xSemaphoreCreateMutex();
    mutexStatusInternet = xSemaphoreCreateMutex();
    mutexStatusRelogio = xSemaphoreCreateMutex();
    mutexStatusServidorPrincipal = xSemaphoreCreateMutex();
    mutexStatusServidorSecundario = xSemaphoreCreateMutex();
    mutexStatusServidorNtp = xSemaphoreCreateMutex();
    mutexModoOperacao = xSemaphoreCreateMutex();
    mutexMemoria = xSemaphoreCreateMutex();
    mutexDisparoBuzzer = xSemaphoreCreateMutex();
    mutexSalvarDadosNaEeprom = xSemaphoreCreateMutex();
    mutexTempoLimiteSessaoAdministrador = xSemaphoreCreateMutex();
    mutexSessaoAdministrador = xSemaphoreCreateMutex();
    reiniciarWifiSolicitado = false;
    dadosAmbiente = {0.0f, 0.0f, 0.0f};
    statusDisplay = STATUS_DISPLAY::WIFI;
    statusWifi = STATUS_Wifi::DESLIGADO;
    const char *ipv4Wifi = "";
	const char *gatewayWifi = "";
	const char *mascaraSubredeWifi = "";
    statusInternet = STATUS_INTERNET::SEM_INTERNET;
    statusRelogio = STATUS_RELOGIO::ATRASADO;
    statusServidorPrincipal = STATUS_SERVIDORES::FALHA;
    statusServidorSecundario = STATUS_SERVIDORES::FALHA;
    statusServidorNtp = STATUS_SERVIDORES::FALHA;
    horarioUnixAtual = 0;
    horarioUnixServidorNtp = 0;
    modoOperacao = MODO_OPERACAO::AUTOMATICO;
    disparoBuzzer = false;
    dispararSalvarDadosNaEeprom = false;
    tempoLimiteSessaoAdministrador = make_timeout_time_ms(TEMPO_LIMITE_SESSAO_ADMINISTRADOR_MS_INICIAL);
    sessaoAdministradorValida = false;
    memset(&memoria, 0, sizeof(Memoria));
}

STATUS_Wifi Sistema::obterEstadoWifi()
{
    STATUS_Wifi estado;
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    estado = statusWifi;
    xSemaphoreGive(mutexWifi);
    return estado;
}

void Sistema::atualizarEstadoWifi(STATUS_Wifi novoEstado)
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    statusWifi = novoEstado;
    xSemaphoreGive(mutexWifi);
}

void Sistema::atualizarIPv4Wifi(const char *novo_ip)
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    snprintf(ipv4Wifi, sizeof(ipv4Wifi), "%s", novo_ip ? novo_ip : "");
    xSemaphoreGive(mutexWifi);
}

const char *Sistema::obterIPv4Wifi()
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    const char *ip = ipv4Wifi;
    xSemaphoreGive(mutexWifi);
    return ip;
}

void Sistema::atualizarGetewayWifi(const char *novo_gateway)
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    snprintf(gatewayWifi, sizeof(gatewayWifi), "%s", novo_gateway ? novo_gateway : "");
    xSemaphoreGive(mutexWifi);
}

const char *Sistema::obterGetewayWifi()
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    const char *gateway = gatewayWifi;
    xSemaphoreGive(mutexWifi);
    return gateway;
}

void Sistema::atualizarMascaraSubredeWifi(const char *nova_mascara)
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    snprintf(mascaraSubredeWifi, sizeof(mascaraSubredeWifi), "%s", nova_mascara ? nova_mascara : "");
    xSemaphoreGive(mutexWifi);
}

const char *Sistema::obterMascaraSubredeWifi()
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    const char *mascara = mascaraSubredeWifi;
    xSemaphoreGive(mutexWifi);
    return mascara;
}

STATUS_DISPLAY Sistema::obterStatusDisplay()
{
    STATUS_DISPLAY status;
    xSemaphoreTake(mutexStatusDisplay, portMAX_DELAY);
    status = statusDisplay;
    xSemaphoreGive(mutexStatusDisplay);
    return status;
}

void Sistema::atualizarStatusDisplay(STATUS_DISPLAY novoStatus)
{
    xSemaphoreTake(mutexStatusDisplay, portMAX_DELAY);
    statusDisplay = novoStatus;
    xSemaphoreGive(mutexStatusDisplay);
}

DadosAmbiente Sistema::obterDadosAmbiente()
{
    DadosAmbiente dados;
    xSemaphoreTake(mutexDadosAmbiente, portMAX_DELAY);
    dados = dadosAmbiente;
    xSemaphoreGive(mutexDadosAmbiente);
    return dados;
}

void Sistema::atualizarDadosAmbiente(DadosAmbiente novosDados)
{
    xSemaphoreTake(mutexDadosAmbiente, portMAX_DELAY);
    dadosAmbiente = novosDados;
    xSemaphoreGive(mutexDadosAmbiente);
}

void Sistema::atualizarHorarioUnixAtual(time_t novoHorario)
{
    xSemaphoreTake(mutexHorarioUnixAtual, portMAX_DELAY);
    horarioUnixAtual = novoHorario;
    xSemaphoreGive(mutexHorarioUnixAtual);
}

void Sistema::atualizarHorarioUnixServidorNtp(time_t novo_horario)
{
    xSemaphoreTake(mutexHorarioUnixServidorNtp, portMAX_DELAY);
    horarioUnixServidorNtp = novo_horario;
    xSemaphoreGive(mutexHorarioUnixServidorNtp);
}

void Sistema::atualizarStatusInternet(STATUS_INTERNET novoStatus)
{
    xSemaphoreTake(mutexStatusInternet, portMAX_DELAY);
    statusInternet = novoStatus;
    xSemaphoreGive(mutexStatusInternet);
}

STATUS_INTERNET Sistema::obterStatusInternet()
{
    STATUS_INTERNET status;
    xSemaphoreTake(mutexStatusInternet, portMAX_DELAY);
    status = statusInternet;
    xSemaphoreGive(mutexStatusInternet);
    return status;
}

void Sistema::atualizarStatusServidorPrincipal(STATUS_SERVIDORES novo_status)
{
    xSemaphoreTake(mutexStatusServidorPrincipal, portMAX_DELAY);
    statusServidorPrincipal = novo_status;
    xSemaphoreGive(mutexStatusServidorPrincipal);
}

STATUS_SERVIDORES Sistema::obterStatusServidorPrincipal()
{
    STATUS_SERVIDORES status;
    xSemaphoreTake(mutexStatusServidorPrincipal, portMAX_DELAY);
    status = statusServidorPrincipal;
    xSemaphoreGive(mutexStatusServidorPrincipal);
    return status;
}

void Sistema::atualizarStatusServidorSecundario(STATUS_SERVIDORES novo_status)
{
    xSemaphoreTake(mutexStatusServidorSecundario, portMAX_DELAY);
    statusServidorSecundario = novo_status;
    xSemaphoreGive(mutexStatusServidorSecundario);
}

STATUS_SERVIDORES Sistema::obterStatusServidorSecundario()
{
    STATUS_SERVIDORES status;
    xSemaphoreTake(mutexStatusServidorSecundario, portMAX_DELAY);
    status = statusServidorSecundario;
    xSemaphoreGive(mutexStatusServidorSecundario);
    return status;
}

void Sistema::atualizarStatusServidorNtp(STATUS_SERVIDORES novo_status)
{
    xSemaphoreTake(mutexStatusServidorNtp, portMAX_DELAY);
    statusServidorNtp = novo_status;
    xSemaphoreGive(mutexStatusServidorNtp);
}

STATUS_SERVIDORES Sistema::obterStatusServidorNtp()
{
    STATUS_SERVIDORES status;
    xSemaphoreTake(mutexStatusServidorNtp, portMAX_DELAY);
    status = statusServidorNtp;
    xSemaphoreGive(mutexStatusServidorNtp);
    return status;
}

void Sistema::atualizarStatusRelogio(STATUS_RELOGIO novo_status)
{
    xSemaphoreTake(mutexStatusRelogio, portMAX_DELAY);
    statusRelogio = novo_status;
    xSemaphoreGive(mutexStatusRelogio);
}

STATUS_RELOGIO Sistema::obterStatusRelogio()
{
    STATUS_RELOGIO status;
    xSemaphoreTake(mutexStatusRelogio, portMAX_DELAY);
    status = statusRelogio;
    xSemaphoreGive(mutexStatusRelogio);
    return status;
}

time_t Sistema::obterHorarioUnixAtual()
{
    time_t horario;
    xSemaphoreTake(mutexHorarioUnixAtual, portMAX_DELAY);
    horario = horarioUnixAtual;
    xSemaphoreGive(mutexHorarioUnixAtual);
    return horario;
}

time_t Sistema::obterHorarioUnixServidorNtp()
{
    time_t horario;
    xSemaphoreTake(mutexHorarioUnixServidorNtp, portMAX_DELAY);
    horario = horarioUnixServidorNtp;
    xSemaphoreGive(mutexHorarioUnixServidorNtp);
    return horario;
}

void Sistema::atualizarModoOperacao(MODO_OPERACAO novoModo)
{
    xSemaphoreTake(mutexModoOperacao, portMAX_DELAY);
    modoOperacao = novoModo;
    xSemaphoreGive(mutexModoOperacao);
}

MODO_OPERACAO Sistema::obterModoOperacao()
{
    MODO_OPERACAO modo;
    xSemaphoreTake(mutexModoOperacao, portMAX_DELAY);
    modo = modoOperacao;
    xSemaphoreGive(mutexModoOperacao);
    return modo;
}

bool Sistema::obterDisparoBuzzer()
{
    bool estado_disparo;
    xSemaphoreTake(mutexDisparoBuzzer, portMAX_DELAY);
    estado_disparo = disparoBuzzer;
    xSemaphoreGive(mutexDisparoBuzzer);
    return estado_disparo;
}

void Sistema::atualizarDisparoBuzzer(bool novo_estado)
{
    xSemaphoreTake(mutexDisparoBuzzer, portMAX_DELAY);
    disparoBuzzer = novo_estado;
    xSemaphoreGive(mutexDisparoBuzzer);
}

void Sistema::obterMemoria(Memoria *memoria_destino)
{
    bool destino_invalido = (memoria_destino == nullptr);
    if (destino_invalido)
    {
        return;
    }

    xSemaphoreTake(mutexMemoria, portMAX_DELAY);
    memcpy(memoria_destino, &memoria, sizeof(Memoria));
    xSemaphoreGive(mutexMemoria);
}

void Sistema::atualizarMemoria(const Memoria *nova_memoria)
{
    bool memoria_invalida = (nova_memoria == nullptr);
    if (memoria_invalida)
    {
        return;
    }

    xSemaphoreTake(mutexMemoria, portMAX_DELAY);
    memcpy(&memoria, nova_memoria, sizeof(Memoria));
    xSemaphoreGive(mutexMemoria);
}

absolute_time_t Sistema::obterTempoLimiteSessaoAdministrador()
{
    absolute_time_t tempo_limite;
    xSemaphoreTake(mutexTempoLimiteSessaoAdministrador, portMAX_DELAY);
    tempo_limite = tempoLimiteSessaoAdministrador;
    xSemaphoreGive(mutexTempoLimiteSessaoAdministrador);
    return tempo_limite;
}

void Sistema::atualizarTempoLimiteSessaoAdministrador(absolute_time_t novo_tempo)
{
    xSemaphoreTake(mutexTempoLimiteSessaoAdministrador, portMAX_DELAY);
    tempoLimiteSessaoAdministrador = novo_tempo;
    xSemaphoreGive(mutexTempoLimiteSessaoAdministrador);
}

bool Sistema::obterSessaoAdministrador()
{
    bool sessao_valida;
    xSemaphoreTake(mutexSessaoAdministrador, portMAX_DELAY);
    sessao_valida = sessaoAdministradorValida;
    xSemaphoreGive(mutexSessaoAdministrador);
    return sessao_valida;
}

void Sistema::definirSessaoAdministradorValida()
{
    xSemaphoreTake(mutexSessaoAdministrador, portMAX_DELAY);
    sessaoAdministradorValida = true;
    xSemaphoreGive(mutexSessaoAdministrador);
}

void Sistema::definirSessaoAdministradorInvalida()
{
    xSemaphoreTake(mutexSessaoAdministrador, portMAX_DELAY);
    sessaoAdministradorValida = false;
    xSemaphoreGive(mutexSessaoAdministrador);
}

void Sistema::reiniciarWifiAgora()
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    reiniciarWifiSolicitado = true;
    xSemaphoreGive(mutexWifi);
}

bool Sistema::eNecessarioReiniciarOWifi()
{
    bool necessario = false;
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    necessario = reiniciarWifiSolicitado;
    xSemaphoreGive(mutexWifi);
    return necessario;
}

void Sistema::confirmarReinicioWifi()
{
    xSemaphoreTake(mutexWifi, portMAX_DELAY);
    reiniciarWifiSolicitado = false;
    xSemaphoreGive(mutexWifi);
}
