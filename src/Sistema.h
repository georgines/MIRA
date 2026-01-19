#ifndef SISTEMA_H
#define SISTEMA_H
#include "Configuracoes.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "cstddef"
#include "time.h"

class Sistema
{
public:
	Sistema();

	STATUS_Wifi obterEstadoWifi();
	void atualizarEstadoWifi(STATUS_Wifi novoEstado);

	void atualizarIPv4Wifi(const char *novo_ip);
	const char *obterIPv4Wifi();

	void atualizarGetewayWifi(const char *novo_gateway);
	const char *obterGetewayWifi();

	void atualizarMascaraSubredeWifi(const char *nova_mascara);
	const char *obterMascaraSubredeWifi();

	STATUS_DISPLAY obterStatusDisplay();
	void atualizarStatusDisplay(STATUS_DISPLAY novoStatus);

	DadosAmbiente obterDadosAmbiente();
	void atualizarDadosAmbiente(DadosAmbiente novosDados);

	time_t obterHorarioUnixAtual();
	void atualizarHorarioUnixAtual(time_t novoHorario);
	
	time_t obterHorarioUnixServidorNtp();
	void atualizarHorarioUnixServidorNtp(time_t novo_horario);

	STATUS_INTERNET obterStatusInternet();
	void atualizarStatusInternet(STATUS_INTERNET novoStatus);

	STATUS_RELOGIO obterStatusRelogio();
	void atualizarStatusRelogio(STATUS_RELOGIO novo_status);

	STATUS_SERVIDORES obterStatusServidorPrincipal();
	void atualizarStatusServidorPrincipal(STATUS_SERVIDORES novo_status);

	STATUS_SERVIDORES obterStatusServidorSecundario();
	void atualizarStatusServidorSecundario(STATUS_SERVIDORES novo_status);

	STATUS_SERVIDORES obterStatusServidorNtp();
	void atualizarStatusServidorNtp(STATUS_SERVIDORES novo_status);

	MODO_OPERACAO obterModoOperacao();
	void atualizarModoOperacao(MODO_OPERACAO novoModo);

	void obterMemoria(Memoria *memoria_destino);
	void atualizarMemoria(const Memoria *nova_memoria);

	bool obterDisparoBuzzer();
	void atualizarDisparoBuzzer(bool novo_estado);

	absolute_time_t obterTempoLimiteSessaoAdministrador();
	void atualizarTempoLimiteSessaoAdministrador(absolute_time_t novo_tempo);

	bool obterSessaoAdministrador();
	void definirSessaoAdministradorValida();
	void definirSessaoAdministradorInvalida();

	// Controle de reinicio do WiFi solicitado externamente
	void reiniciarWifiAgora();
	bool eNecessarioReiniciarOWifi();
	void confirmarReinicioWifi();

private:
	STATUS_DISPLAY statusDisplay;
	DadosAmbiente dadosAmbiente;
	STATUS_Wifi statusWifi;
	char ipv4Wifi[16];
	char gatewayWifi[16];
	char mascaraSubredeWifi[16];
	STATUS_INTERNET statusInternet;
	STATUS_RELOGIO statusRelogio;
	STATUS_SERVIDORES statusServidorPrincipal;
	STATUS_SERVIDORES statusServidorSecundario;
	STATUS_SERVIDORES statusServidorNtp;
	time_t horarioUnixAtual;
	time_t horarioUnixServidorNtp;
	MODO_OPERACAO modoOperacao;
	Memoria memoria;
	bool disparoBuzzer;
	bool dispararSalvarDadosNaEeprom;
	absolute_time_t tempoLimiteSessaoAdministrador;
	bool sessaoAdministradorValida;

	SemaphoreHandle_t mutexStatusDisplay;
	SemaphoreHandle_t mutexDadosAmbiente;
	SemaphoreHandle_t mutexWifi;
	SemaphoreHandle_t mutexStatusInternet;
	SemaphoreHandle_t mutexStatusRelogio;
	SemaphoreHandle_t mutexStatusServidorPrincipal;
	SemaphoreHandle_t mutexStatusServidorSecundario;
	SemaphoreHandle_t mutexStatusServidorNtp;
	SemaphoreHandle_t mutexHorarioUnixAtual;
	SemaphoreHandle_t mutexHorarioUnixServidorNtp;
	SemaphoreHandle_t mutexModoOperacao;
	SemaphoreHandle_t mutexMemoria;
	SemaphoreHandle_t mutexDisparoBuzzer;
	SemaphoreHandle_t mutexSalvarDadosNaEeprom;
	SemaphoreHandle_t mutexTempoLimiteSessaoAdministrador;
	SemaphoreHandle_t mutexSessaoAdministrador;
	bool reiniciarWifiSolicitado;
};

#endif