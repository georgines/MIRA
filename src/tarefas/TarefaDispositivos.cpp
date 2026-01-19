#include "TarefaDispositivos.h"
#include "Configuracoes.h"
#include "RelogioDS3231.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Aht10.h"
#include "BH1750.h"
#include "AT24C32.h"
#include "cstdio"
#include "cstring"
#include "Log.h"

void inicializarTarefaDispositivos(ContextoAplicacao &contexto)
{

  BaseType_t resultado_criacao = xTaskCreate(tarefaDispositivos, NOME_TAREFA_DISPOSITIVOS,
                                             STACK_TAREFA_DISPOSITIVOS, &contexto, PRIORIDADE_TAREFA_DISPOSITIVOS, nullptr);

  bool criacao_realizada = (resultado_criacao == pdPASS);
  if (!criacao_realizada)
  {
    configASSERT(criacao_realizada);
  }
}

void tarefaDispositivos(void *parametro)
{
  ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);

  Sistema *sistema = app->sistema;
  ContextoRtos *rtos = app->rtos;

  rtos->aguardarEventoArmazenamento();

  dbg_printf("Iniciando sistema de dispositivos...\r\n");

  i2c_init(INTERFACE_I2C, FREQUENCIA_I2C);
  gpio_set_function(PINO_SDA, GPIO_FUNC_I2C);
  gpio_set_function(PINO_SCL, GPIO_FUNC_I2C);

  AT24C32 memoriaEeprom(INTERFACE_I2C);
  carregarDadosDaMemoriaEeprom(app, &memoriaEeprom);

  BH1750 sensorLuz(INTERFACE_I2C, PINO_SDA, PINO_SCL);
  sensorLuz.inicializarSensor();

  Aht10 sensorClima(INTERFACE_I2C, PINO_SDA, PINO_SCL);
  sensorClima.inicializar();

  RelogioDS3231 relogio(INTERFACE_I2C);
  relogio.iniciar();

  rtos->sinalizarEventoDispositivos();

  for (;;)
  {

    if (sistema->obterStatusRelogio() == STATUS_RELOGIO::ATRASADO && sistema->obterHorarioUnixServidorNtp() != 0)
    {
      time_t horario_unix_ntp = sistema->obterHorarioUnixServidorNtp();
      acertarHorarioRTC(relogio, horario_unix_ntp);
      sistema->atualizarStatusRelogio(STATUS_RELOGIO::SEM_ATRASO);
    }

    ComandoDispositivo comando;

    if (rtos->receberDaFilaDispositivos(&comando, 0))
    {
      switch (comando)
      {
      case ComandoDispositivo::SALVAR_DADOS_MEMORIA_NA_EEPROM:
      {
        bool gravacao_confirmada = salvarDadosNaMemoriaEeprom(app, &memoriaEeprom);
        rtos->sinalizarResultadoConfirmacaoEeprom(gravacao_confirmada);
      }
      break;
      case ComandoDispositivo::RESTAURAR_MEMORIA_PADRAO_NA_RAM:
      {
        bool gravacao_confirmada = restaurarMemoriaPadrao(app, &memoriaEeprom);
        rtos->sinalizarResultadoConfirmacaoEeprom(gravacao_confirmada);
      }
      break;
      case ComandoDispositivo::LER_DADOS_MEMORIA_DA_EEPROM:
      {
        bool leitura_confirmada = carregarDadosDaMemoriaEeprom(app, &memoriaEeprom);
        rtos->sinalizarResultadoConfirmacaoEeprom(leitura_confirmada);
      }
      break;   
      }
    }

    if (sensorClima.disponivel())
    {
      float luminosidade = sensorLuz.lerIntensidadeLuminosaLux();
      float temperatura = sensorClima.obterTemperaturaCelsius();
      float umidade = sensorClima.obterUmidadeRelativa();
      HorarioRTC horario = relogio.lerHorario();

      time_t horario_unix = relogio.converterRTCParaUnix(horario);
      sistema->atualizarHorarioUnixAtual(horario_unix);

      DadosAmbiente dados_ambiente;
      dados_ambiente.luminosidade = luminosidade;
      dados_ambiente.temperatura = temperatura;
      dados_ambiente.umidade = umidade;
      sistema->atualizarDadosAmbiente(dados_ambiente);
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

uint32_t calcularCRC32(const uint8_t *dados, size_t comprimento)
{
  uint32_t crc = 0xFFFFFFFF;
  for (size_t indice = 0; indice < comprimento; ++indice)
  {
    crc ^= dados[indice];
    for (uint8_t j = 0; j < 8; ++j)
    {
      if (crc & 1)
        crc = (crc >> 1) ^ 0xEDB88320;
      else
        crc >>= 1;
    }
  }
  return ~crc;
}

bool gravarMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom, const Memoria &memoria_origem)
{

  if (app->sistema == nullptr || memoriaEeprom == nullptr)
  {
    return false;
  }

  uint32_t crc_calculado = calcularCRC32(reinterpret_cast<const uint8_t *>(&memoria_origem), sizeof(Memoria));

  bool dados_gravados = memoriaEeprom->gravarRegistro(ENDERECO_EEPROM_MEMORIA, memoria_origem);
  if (!dados_gravados)
  {
    return false;
  }

  bool crc_gravado = memoriaEeprom->gravarRegistro(ENDERECO_EEPROM_CRC32, crc_calculado);
  if (!crc_gravado)
  {
    return false;
  }

  Memoria memoria_verificacao{};
  uint32_t crc_verificacao = 0;

  bool memoria_lida = memoriaEeprom->lerRegistro(ENDERECO_EEPROM_MEMORIA, memoria_verificacao);
  if (!memoria_lida)
  {
    return false;
  }

  bool crc_lido = memoriaEeprom->lerRegistro(ENDERECO_EEPROM_CRC32, crc_verificacao);
  if (!crc_lido)
  {
    return false;
  }

  uint32_t crc_recalculado = calcularCRC32(reinterpret_cast<const uint8_t *>(&memoria_verificacao), sizeof(Memoria));
  bool crc_correspondem = crc_recalculado == crc_verificacao;
  if (!crc_correspondem)
  {
    return false;
  }

  bool dados_identicos = std::memcmp(&memoria_verificacao, &memoria_origem, sizeof(Memoria)) == 0;
  if (!dados_identicos)
  {
    return false;
  }

  app->sistema->atualizarMemoria(&memoria_verificacao);
  return true;
}

bool restaurarMemoriaPadrao(ContextoAplicacao *app, AT24C32 *memoriaEeprom)
{
  Memoria memoriaPadrao;
  memoriaPadrao = {
      .senhaWifi = "meu_senha_wifi",
      .ssidWifi = "meu_ssid_wifi",
      .habilitarLogSerial = false,
      .janelaDesligamentoSegundos = 1800,           // 30 minutos
      .numeroMaximoReinicializacoesEntreJanela = 2, // 2 reinicializacoes
      .tempoDesligadoSegundos = 90,                 // 1 minuto e 30 segundos
      .tempoEstabilizacaoSegundos = 90,             // 1 minuto e 30 segundos
      .hashSenha = {0x8C, 0x69, 0x76, 0xE5, 0xB5, 0x41, 0x04, 0x15, 0xBD, 0xE9, 0x08, 0xBD, 0x4D, 0xEE, 0x15, 0xDF, 0xB1, 0x67, 0xA9, 0xC8, 0x73, 0xFC, 0x4B, 0xB8, 0xA8, 0x1F, 0x6F, 0x2A, 0xB4, 0x48, 0xA9, 0x18}};

  bool gravacao_realizada = gravarMemoriaEeprom(app, memoriaEeprom, memoriaPadrao);
  if (!gravacao_realizada)
  {
    return false;
  }

  dbg_printf("Memoria restaurada para valores padroes.\n");
  return true;
}

bool carregarDadosDaMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom)
{
  if (app->sistema == nullptr || memoriaEeprom == nullptr)
  {
    return false;
  }

  Memoria memoriaTemporariaArmazenada{};
  uint32_t crcArmazenado = 0;

  bool memoria_lida = memoriaEeprom->lerRegistro(ENDERECO_EEPROM_MEMORIA, memoriaTemporariaArmazenada);
  if (!memoria_lida)
  {
    return false;
  }

  bool crc_lido = memoriaEeprom->lerRegistro(ENDERECO_EEPROM_CRC32, crcArmazenado);
  if (!crc_lido)
  {
    return false;
  }

  uint32_t crcCalculado = calcularCRC32(reinterpret_cast<const uint8_t *>(&memoriaTemporariaArmazenada), sizeof(Memoria));

  if (crcCalculado != crcArmazenado)
  {
    restaurarMemoriaPadrao(app, memoriaEeprom);
    return false;
  }

  app->sistema->atualizarMemoria(&memoriaTemporariaArmazenada);
  return true;
}

bool salvarDadosNaMemoriaEeprom(ContextoAplicacao *app, AT24C32 *memoriaEeprom)
{
  Memoria memoriaTemporaria;
  app->sistema->obterMemoria(&memoriaTemporaria);
  return gravarMemoriaEeprom(app, memoriaEeprom, memoriaTemporaria);
}

void acertarHorarioRTC(RelogioDS3231 &relogio, time_t horario_unix_ntp)
{
  horario_unix_ntp += -3 * 3600; // Ajuste para o fuso horário de Fortaleza (UTC-3)
  HorarioRTC novo_horario_rtc = relogio.converterUnixParaRTC(horario_unix_ntp);
  relogio.definirHorario(novo_horario_rtc);
}
