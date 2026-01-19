#ifndef TAREFA_UART_H
#define TAREFA_UART_H

#include "ContextoAplicacao.h"
#include "Configuracoes.h"
#include "PortaSerial.h"

void inicializarTarefaTerminalUart(ContextoAplicacao &contexto);
void tarefaTerminalUart(void *parametro);
const char *obterHorarioAtualFormatado(Sistema *sistema);
void processarDadosParaSaida(const DadosSerial *dados, Sistema *sistema);
void processarEntradaDaPorta(PortaSerial *porta_serial, ContextoRtos *rtos);

#endif