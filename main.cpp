#include "stdio.h"
#include "freeRTOS.h"
#include "task.h"
#include "Configuracoes.h"
#include "Sistema.h"
#include "ContextoRtos.h"
#include "ContextoAplicacao.h"
#include "TarefaWifi.h"
#include "TarefaDisplay.h"
#include "TarefaDispositivos.h"
#include "TarefaMonitorConexao.h"
#include "TarefaControleRede.h"
#include "TarefaRegistroSd.h"
#include "TarefaBotoes.h"
#include "TarefaBuzzer.h"
#include "TarefaUart.h"

int main()
{
  ContextoAplicacao app;
  Sistema sistema;
  ContextoRtos contextoRtos;

  app.sistema = &sistema;
  app.rtos = &contextoRtos;

  inicializarTarefaTerminalUart(app);
  inicializarTarefaRegistroSd(app);
  inicializarTarefaWifi(app);
  inicializarTarefaDisplay(app);
  inicializarTarefaDispositivos(app);
  inicializarTarefaMonitorConexao(app);
  inicializarTarefaControleRede(app);
  inicializarTarefaBotoes(app);
  inicializarTarefaBuzzer(app);
  vTaskStartScheduler();
}
