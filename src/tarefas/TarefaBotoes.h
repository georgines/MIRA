#ifndef TAREFA_BOTOES_H
#define TAREFA_BOTOES_H

#include "ContextoAplicacao.h"
#include <stdint.h>

void inicializarTarefaBotoes(ContextoAplicacao& contexto);
void tarefaBotoes(void* parametro);
STATUS_DISPLAY proximoStatusDisplay(STATUS_DISPLAY status_atual);
bool verificarBotaoPressionadoPorTempo(uint8_t pino, uint32_t tempo_ms);

#endif
