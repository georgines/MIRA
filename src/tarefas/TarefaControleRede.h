#ifndef TAREFA_CONTROLE_REDE_H
#define TAREFA_CONTROLE_REDE_H

#include "ContextoAplicacao.h"

struct EstadoControleRede
{
	absolute_time_t inicio_janela_reinicio;
	absolute_time_t ultimo_reinicio;
	uint8_t reinicios_na_janela;
	uint32_t tempo_sem_internet_segundos;
	bool aguardando_estabilizacao;
	uint32_t tempo_restante_estabilizacao;
	bool ja_teve_internet;
	// Cópia das configurações de tempo
	uint32_t janelaDesligamentoSegundos;
	uint8_t numeroMaximoReinicializacoesEntreJanela;
	uint16_t tempoDesligadoSegundos;
	uint16_t tempoEstabilizacaoSegundos;	
	ContextoAplicacao *app;	
};

void configurarPinosControleRede();
void acenderLedVerde();
void acenderLedVermelho();
void ligarRoteador(EstadoControleRede *estado);
void desligarRoteador(EstadoControleRede *estado);
void aguardarSegundos(uint32_t tempo_segundos);
void iniciarEstadoControleRede(EstadoControleRede &estado);
bool internetDisponivel(EstadoControleRede *estado);
void contarTempoSemInternet(EstadoControleRede *estado, bool internet_disponivel);
bool estabilizacaoConcluida(EstadoControleRede *estado);
void reduzirTempoEstabilizacao(EstadoControleRede *estado);
void encerrarEstabilizacao(EstadoControleRede *estado);
bool janelaExpirada(EstadoControleRede *estado);
void reiniciarJanela(EstadoControleRede *estado);
bool limiteReiniciosAtingido(EstadoControleRede *estado);
bool tempoSemInternetSuficiente(EstadoControleRede *estado);
bool deveReiniciarRoteador(EstadoControleRede *estado);
void aplicarDesativacao(EstadoControleRede *estado);
void aplicarAtivacao(EstadoControleRede *estado);
void inicializarTarefaControleRede(ContextoAplicacao& contexto);
void tarefaControleRede(void* parametro);

#endif
