#ifndef TAREFA_DISPOSITIVOS_H
#define TAREFA_DISPOSITIVOS_H

#include "ContextoAplicacao.h"
#include "RelogioDS3231.h"
#include "AT24C32.h"

void inicializarTarefaDispositivos(ContextoAplicacao& contexto);
void tarefaDispositivos(void* parametro);
uint32_t calcularCRC32(const uint8_t *dados, size_t comprimento);
bool carregarDadosDaMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom);
bool restaurarMemoriaPadrao(ContextoAplicacao *app, AT24C32 *memoriaEeprom);
bool salvarDadosNaMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom);
bool gravarMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom, const Memoria &memoria_origem);
void acertarHorarioRTC(RelogioDS3231 &relogio, time_t horario_unix_ntp);

#endif
