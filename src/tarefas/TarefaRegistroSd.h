#ifndef TAREFA_REGISTRO_SD_H
#define TAREFA_REGISTRO_SD_H

#include "ContextoAplicacao.h"
#include "mineBash.h"

void inicializarTarefaRegistroSd(ContextoAplicacao &contexto);
void tarefaRegistroSd(void *parametro);
void callbackImprimirSerial(const char *texto, void *contexto);
bool callbackHaDadosSerial(void *contexto);
bool callbackLerCaractereSerial(char &caractere, void *contexto);
void descartarDadosRecebidosPelaSerial(ContextoAplicacao *app);
void executarComandoWifi(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto);
void executarComandoEeprom(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto);
void executarComandoControleRede(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto);
void executarComandoLogSerial(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto);
bool executarAdmin(MineBash::EventoAdministrador evento, const char *parametro_um, const char *parametro_dois, uint32_t tempo_segundos, void *contexto);
void atualizarSessaoAdministrador(ContextoAplicacao *contexto, uint32_t tempo_segundos);
bool sessaoAindaValida(ContextoAplicacao *contexto);
bool senhasCorrespondem(const ContextoAplicacao *contexto, const char *senha_informada);
RESULTADO_CONFIRMACAO_EEPROM enviarComandoEepromESincronizar(ContextoRtos *rtos, ComandoDispositivo comando);
void responderConfirmacaoEeprom(MineBash *console, RESULTADO_CONFIRMACAO_EEPROM resultado, const char *mensagem_sucesso, const char *mensagem_falha);
const char *descreverStatusWifi(STATUS_Wifi status);
const char *descreverStatusInternet(STATUS_INTERNET status);
bool formatarNomeArquivoLog(time_t horario_unix, char *destino, size_t capacidade);
void montarLinhaLog(const DadosArmazenamento &dados, char *destino, size_t capacidade);
bool escreverRegistroNoArquivo(CartaoSD &cartao, const char *nome_arquivo, const DadosArmazenamento &dados);
void processarFilaRegistroSd(ContextoAplicacao *contexto, CartaoSD &cartao);
#endif
