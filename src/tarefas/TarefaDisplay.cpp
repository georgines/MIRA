#include "TarefaDisplay.h"
#include "Configuracoes.h"
#include "RelogioDS3231.h"
#include "u8g2pico.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cstdio"

const char *statusParaTexto(STATUS_Wifi status)
{
    switch (status)
    {
    case STATUS_Wifi::ERRO_DESCONHECIDO:
        return "Erro Desc.";
    case STATUS_Wifi::FALHA_NA_AUTENTICACAO:
        return "Falha na Auten.";
    case STATUS_Wifi::REDE_NAO_ENCONTRADA:
        return "Rede nao Enc.";
    case STATUS_Wifi::FALHA:
        return "falha";
    case STATUS_Wifi::DESLIGADO:
        return "Desligado";
    case STATUS_Wifi::CONECTANDO:
        return "Conectando...";
    case STATUS_Wifi::CONECTADO_SEM_IP:
        return "Conectado s/IP";
    case STATUS_Wifi::CONECTADO:
        return "Conectado!";
    default:
        return "Desconhecido";
    }
}

void centralizarTexto(u8g2pico_t *display, int coordenada_y, const char *texto)
{
    int largura_display_px = u8g2_GetDisplayWidth(display);
    int largura_texto_px = u8g2_GetStrWidth(display, texto);
    int coordenada_x = (largura_display_px - largura_texto_px) / 2;
    if (coordenada_x < 0)
    {
        coordenada_x = 0;
    }
    u8g2_DrawStr(display, coordenada_x, coordenada_y, texto);
};

void desenharLinhaRolagem(u8g2pico_t *controlador_display, int coordenada_x, int coordenada_y, const char *texto)
{
    if (controlador_display == nullptr)
    {
        return;
    }

    static int deslocamento_x = 0;
    constexpr int PASSO_SCROLL_PX = 4;
    constexpr int ESPACO_APOS_TEXTO_PX = 24;

    int largura_texto_px = u8g2_GetStrWidth(controlador_display, texto);
    int largura_total_px = largura_texto_px + ESPACO_APOS_TEXTO_PX;

    int x_desenho = coordenada_x - deslocamento_x;
    u8g2_DrawStr(controlador_display, x_desenho, coordenada_y, texto);
    u8g2_DrawStr(controlador_display, x_desenho + largura_total_px, coordenada_y, texto);

    deslocamento_x += PASSO_SCROLL_PX;
    bool fim_ciclo = (deslocamento_x >= largura_total_px);
    if (fim_ciclo)
    {
        deslocamento_x = 0;
    }
}

void inicializarTarefaDisplay(ContextoAplicacao &contexto)
{
    BaseType_t resultado_criacao = xTaskCreate(
        tarefaDisplay,
        NOME_TAREFA_DISPLAY,
        STACK_TAREFA_DISPLAY,
        &contexto,
        PRIORIDADE_TAREFA_DISPLAY,
        nullptr);

    bool criacao_realizada = (resultado_criacao == pdPASS);
    if (!criacao_realizada)
    {
        configASSERT(criacao_realizada);
    }
}

void tarefaDisplay(void *parametro)
{
    ContextoAplicacao *app = static_cast<ContextoAplicacao *>(parametro);

    Sistema *sistema = app->sistema;
    ContextoRtos *rtos = app->rtos;

    static u8g2pico_t u8g2pico;

    u8g2_Setup_ssd1306_i2c_128x64_noname_f_pico(&u8g2pico, I2C_PORT, SDA_PIN, SCL_PIN, U8G2_R0, I2C_ADDR);

    u8g2_InitDisplay(&u8g2pico);
    u8g2_SetPowerSave(&u8g2pico, 0);

    for (;;)
    {

        constexpr int LINHA_0_Y = 12;
        constexpr int LINHA_1_Y = 32;
        constexpr int LINHA_2_Y = 44;
        constexpr int LINHA_3_Y = 56;

        u8g2_SetFont(&u8g2pico, u8g2_font_ncenB08_tr);
        u8g2_ClearBuffer(&u8g2pico);

        // buffers das linhas
        char texto_linha0[64];
        char texto_linha1[64];
        char texto_linha2[64];
        char texto_linha3[64];

        const char *estado_wifi = statusParaTexto(sistema->obterEstadoWifi());

        const char *ip = sistema->obterIPv4Wifi();
        const char *geteway = sistema->obterGetewayWifi();
        const char *mascara = sistema->obterMascaraSubredeWifi();

        const char *estado_internet = sistema->obterStatusInternet() == STATUS_INTERNET::INTERNET_CONFIRMADA ? "confirmada" : "falha";

        time_t horario_atual_unix = sistema->obterHorarioUnixAtual();
        HorarioRTC horario_atual_rtc = RelogioDS3231::converterUnixParaRTC(horario_atual_unix);
        const char *hora_atual = horario_atual_rtc.obterHoraFormatada();
        const char *data_atual = horario_atual_rtc.obterDataFormatada();

        DadosAmbiente dados_ambiente = sistema->obterDadosAmbiente();
        float temperatura_c = dados_ambiente.temperatura;
        float umidade_percent = dados_ambiente.umidade;
        int luminosidade_lux = dados_ambiente.luminosidade;

        const char *modo_supervisao = sistema->obterModoOperacao() == MODO_OPERACAO::AUTOMATICO ? "MIRA" : "ADMIN";

        const char *servidor_1_status = sistema->obterStatusServidorPrincipal() == STATUS_SERVIDORES::OK ? "On" : "Off";
        const char *servidor_2_status = sistema->obterStatusServidorSecundario() == STATUS_SERVIDORES::OK ? "On" : "Off";
        const char *servidor_ntp_status = sistema->obterStatusServidorNtp() == STATUS_SERVIDORES::OK ? "On" : "Off";

        STATUS_DISPLAY status = sistema->obterStatusDisplay();

        switch (status)
        {
        case STATUS_DISPLAY::WIFI:
            snprintf(texto_linha1, sizeof(texto_linha1), "Status de rede");
            snprintf(texto_linha2, sizeof(texto_linha2), "WiFi: %s", estado_wifi);
            snprintf(texto_linha3, sizeof(texto_linha3), "Internet: %s", estado_internet);
            break;
        case STATUS_DISPLAY::INFO_REDE:
            snprintf(texto_linha1, sizeof(texto_linha1), "Inform. de rede");
            snprintf(texto_linha2, sizeof(texto_linha2), "IP: %s", ip);
            snprintf(texto_linha3, sizeof(texto_linha3), "Gw: %s", geteway);
            break;
        case STATUS_DISPLAY::INFO_REDE_2:
            snprintf(texto_linha1, sizeof(texto_linha1), "Inform. de rede");
            snprintf(texto_linha2, sizeof(texto_linha2), "Masc: %s", mascara);
            snprintf(texto_linha3, sizeof(texto_linha3), "");
            break;
        case STATUS_DISPLAY::AMBIENTE:
            snprintf(texto_linha1, sizeof(texto_linha1), "Status de ambiente");
            snprintf(texto_linha2, sizeof(texto_linha2), "Temp: %.1fC  Umi: %.1f%%", temperatura_c, umidade_percent);
            snprintf(texto_linha3, sizeof(texto_linha3), "Lum: %dlx", luminosidade_lux);
            break;
        case STATUS_DISPLAY::DATA_HORA:
            snprintf(texto_linha1, sizeof(texto_linha1), "Data e Hora");
            snprintf(texto_linha2, sizeof(texto_linha2), "%s", hora_atual);
            snprintf(texto_linha3, sizeof(texto_linha3), "%s", data_atual);
            break;
        case STATUS_DISPLAY::SERVIDORES:
            snprintf(texto_linha1, sizeof(texto_linha1), "Status dos Servidores");
            snprintf(texto_linha2, sizeof(texto_linha2), "Serv 1: %s Serv 2: %s", servidor_1_status, servidor_2_status);
            snprintf(texto_linha3, sizeof(texto_linha3), "Serv NTP: %s", servidor_ntp_status);
            break;
        }

        // desenha no display
        centralizarTexto(&u8g2pico, LINHA_0_Y, modo_supervisao);
        u8g2_DrawStr(&u8g2pico, 0, LINHA_1_Y, texto_linha1);
        u8g2_DrawStr(&u8g2pico, 0, LINHA_2_Y, texto_linha2);
        u8g2_DrawStr(&u8g2pico, 0, LINHA_3_Y, texto_linha3);
        u8g2_SendBuffer(&u8g2pico);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
