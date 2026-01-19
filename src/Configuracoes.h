#ifndef CONFIGURACOES_H
#define CONFIGURACOES_H
#include "cstdint"
#include "time.h"

// #define HABILITAR_DEBUG_SISTEMA (1)
#include "debug.h"

// Prioridades (quanto maior, mais importante)
#define PRIORIDADE_TAREFA_WIFI (3)
#define PRIORIDADE_TAREFA_MONITOR_CONEXAO (2)
#define PRIORIDADE_TAREFA_CONTROLE_REDE (3)
#define PRIORIDADE_TAREFA_DISPOSITIVOS (1)
#define PRIORIDADE_TAREFA_REGISTRO_SD (2)
#define PRIORIDADE_TAREFA_UART (4)
#define PRIORIDADE_TAREFA_DISPLAY (1)
#define PRIORIDADE_TAREFA_BOTOES (1)
#define PRIORIDADE_TAREFA_BUZZER (1)
#define PRIORIDADE_TAREFA_GERENCIAMENTO_EEPROM (4)

// Tamanho de stack (em palavras, não bytes)
#define STACK_TAREFA_WIFI (configMINIMAL_STACK_SIZE * 20)
#define STACK_TAREFA_MONITOR_CONEXAO (configMINIMAL_STACK_SIZE * 8)
#define STACK_TAREFA_CONTROLE_REDE (configMINIMAL_STACK_SIZE * 3)
#define STACK_TAREFA_UART (configMINIMAL_STACK_SIZE * 2)
#define STACK_TAREFA_DISPOSITIVOS (configMINIMAL_STACK_SIZE * 8)
#define STACK_TAREFA_REGISTRO_SD (configMINIMAL_STACK_SIZE * 8)
#define STACK_TAREFA_DISPLAY (configMINIMAL_STACK_SIZE * 2)
#define STACK_TAREFA_BOTOES (configMINIMAL_STACK_SIZE)
#define STACK_TAREFA_BUZZER (configMINIMAL_STACK_SIZE)

// Tamanho das filas
#define TAM_FILA_EVENTOS_CONEXAO (16)
#define TAM_FILA_AMOSTRAS_SD (64)
#define TAM_FILA_LOGS_TEXTO (32)

#define NOME_TAREFA_WIFI "TarefaWifi"
#define NOME_TAREFA_MONITOR_CONEXAO "TarefaMonitorConexao"
#define NOME_TAREFA_CONTROLE_REDE "TarefaControleRede"
#define NOME_TAREFA_DISPOSITIVOS "TarefaDispositivos"
#define NOME_TAREFA_REGISTRO_SD "TarefaRegistroSd"
#define NOME_TAREFA_DISPLAY "TarefaDisplay"
#define NOME_TAREFA_BOTOES "TarefaBotoes"
#define NOME_TAREFA_BUZZER "TarefaBuzzer"
#define NOME_TAREFA_GERENCIAMENTO_EEPROM "TarefaGerenciamentoEeprom"
#define NOME_TAREFA_UART "TarefaUart"

#define TEMPO_ESPERA_CONFIRMACAO_EEPROM_MS 2000

#define PINO_BOTAO_A 5
#define PINO_BOTAO_B 6

#define PINO_RELE_ROTEADOR 4U
#define PINO_LED_VERDE 11U
#define PINO_LED_VERMELHO 13U

#define PINO_BUZZER 10
#define WRAP_BUZZER 4095            // Configurado para 1 kHz
#define DIVISOR_CLOCK_BUZZER 30.52f // Configurado para 1 kHz
#define DUTY_INICIAL_BUZZER 0
#define DUTY_BUZZER 50
#define DUTY_DESLIGAR_BUZZER DUTY_INICIAL_BUZZER
#define TEMPO_BUZZER_MS 100

#define I2C_PORT i2c1
#define SDA_PIN 14
#define SCL_PIN 15
#define I2C_ADDR 0x3C

#define INTERFACE_I2C i2c0
#define PINO_SDA 0U
#define PINO_SCL 1U
#define FREQUENCIA_I2C 100000U
#define INTERVALO_LEITURA_MS 1000U

#define INTERVALO_REPETICAO_TESTE_INTERNET_MS 10000U
#define INTERVALO_AGUARDAR_WIFI_MS 5000U

#define SPI_CARTAO spi0
#define PINO_SPI_MISO_CARTAO 16u
#define PINO_SPI_MOSI_CARTAO 19u
#define PINO_SPI_SCK_CARTAO 18u
#define PINO_SPI_CS_CARTAO 17u
#define DMA_CARTAO_OBRIGATORIO true

#define INTERFACE_UART uart1
#define TAXA_BPS_UART 115200u
#define PINO_UART_TX 8u
#define PINO_UART_RX 9u

// status display
enum class STATUS_DISPLAY : uint8_t
{
    WIFI = 0,
    INFO_REDE,
    INFO_REDE_2,
    AMBIENTE,
    DATA_HORA,
    SERVIDORES,
};

enum class STATUS_Wifi : int
{
    ERRO_DESCONHECIDO = -4,
    FALHA_NA_AUTENTICACAO,
    REDE_NAO_ENCONTRADA,
    FALHA,
    DESLIGADO,
    CONECTANDO,
    CONECTADO_SEM_IP,
    CONECTADO   
};

enum STATUS_INTERNET : uint8_t
{
    SEM_INTERNET = 0,
    INTERNET_CONFIRMADA = 1,
};

enum STATUS_SERVIDORES : uint8_t
{
    FALHA = 0,
    OK = 1,
};

enum STATUS_RELOGIO : uint8_t
{
    ATRASADO = 0,
    SEM_ATRASO = 1,
};

enum RESULTADO_CONFIRMACAO_EEPROM : uint8_t
{
    CONFIRMACAO_EEPROM_SUCESSO = 0,
    CONFIRMACAO_EEPROM_FALHA = 1,
    CONFIRMACAO_EEPROM_TEMPO_ESGOTADO = 2
};

enum MODO_OPERACAO : uint8_t
{
    AUTOMATICO = 0,
    ADMINISTRADOR = 1
};

#define TAM_SSID_WIFI 64
#define TAM_SENHA_WIFI 64
#define TAM_HASH_SENHA 32

struct Memoria
{
    char senhaWifi[TAM_SENHA_WIFI];
    char ssidWifi[TAM_SSID_WIFI];
    bool habilitarLogSerial;
    //variáveis controle anti desligamento sucessivos (anti-flap)
    uint32_t janelaDesligamentoSegundos;               // intervalo de tempo para contar numero de reinicializacoes maximo 24h
    uint8_t numeroMaximoReinicializacoesEntreJanela;   // numero maximo de reinicializacoes em um intervalo de tempo maximo 3
    uint16_t tempoDesligadoSegundos;                   // tempo para aguardar desligado antes de tentar ligar novamente
    uint16_t tempoEstabilizacaoSegundos;               // tempo para aguardar estabilizacao apos ligar o equipamento
    
    uint8_t hashSenha[TAM_HASH_SENHA];
};

enum ComandoDispositivo : uint8_t
{
    LER_SENSORES = 0,
    ATUALIZAR_RELOGIO = 1,
    SALVAR_DADOS_MEMORIA_NA_EEPROM = 2,
    RESTAURAR_MEMORIA_PADRAO_NA_RAM = 3,
    LER_DADOS_MEMORIA_DA_EEPROM = 4,
    MOSTRAR_DADOS_MEMORIA_NA_RAM = 5
};

#define ENDERECO_EEPROM_MEMORIA 0x00
#define ENDERECO_EEPROM_CRC32 (ENDERECO_EEPROM_MEMORIA + sizeof(Memoria))

struct DadosAmbiente
{
    float temperatura;
    float umidade;
    float luminosidade;
};

enum TIPO_DADO_UART : uint8_t
{
    LOG = 0,
    IMPRIMIR = 1
};


struct DadosSerial
{
    char texto[256];
    uint16_t tamanho;
    TIPO_DADO_UART tipoDado;

};

struct DadosArmazenamento
{
    float temperatura;
    float umidade;
    float luminosidade;
    time_t horarioUnix;
    STATUS_Wifi statusWifi;
    STATUS_INTERNET statusInternet;
};

#endif