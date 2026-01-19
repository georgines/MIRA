#ifndef TAREFA_MONITOR_CONEXAO_H
#define TAREFA_MONITOR_CONEXAO_H

#include "ContextoAplicacao.h"
#include "UtilitariosRede.h"
#include "Configuracoes.h"
#include "NTPCliente.h"
#include "ClienteHttp.h"

void inicializarTarefaMonitorConexao(ContextoAplicacao& contexto);
void tarefaMonitorConexao(void* parametro);
bool testarInternetServidorPrimario(ClienteHttp* cliente);
bool testarInternetServidorSecundario(ClienteHttp* cliente);
bool testarObterHorarioNtp(Sistema* sistema, NTPCliente* ntp_cliente);

#endif
