#include "log.h"
#include "cstdarg"
#include "cstdio"
#include "cstring"
#include "ContextoAplicacao.h"

void custom_vprintf(ContextoAplicacao *app, TIPO_DADO_UART tipo, const char *formato, va_list args)
{
    if (app == nullptr || formato == nullptr)
        return;

    char buffer[256];

    int tamanho = vsnprintf(buffer, sizeof(buffer), formato, args);
    if (tamanho < 0)
        return;

    if (tamanho >= (int)sizeof(buffer))
        tamanho = (int)sizeof(buffer) - 1;
    buffer[tamanho] = '\0';

    DadosSerial dados{};
    memcpy(dados.texto, buffer, (size_t)tamanho + 1);
    dados.tamanho = (uint16_t)tamanho;
    dados.tipoDado = tipo;

    app->rtos->enviarParaFilaPortaSerial(dados);
}

void log_printf(ContextoAplicacao *app, const char *formato, ...)
{
    if (app == nullptr || formato == nullptr)
    {
        return;
    }

    bool esta_no_modo_administrador = app->sistema->obterModoOperacao() == MODO_OPERACAO::ADMINISTRADOR;
    if (esta_no_modo_administrador)
    {
        return;
    }

    Memoria memoria_temporaria;
    app->sistema->obterMemoria(&memoria_temporaria);

    bool log_seria_desabilitado = !memoria_temporaria.habilitarLogSerial;
    if (log_seria_desabilitado)
    {
        return;
    }

    va_list args;
    va_start(args, formato);
    custom_vprintf(app, TIPO_DADO_UART::LOG, formato, args);
    va_end(args);
}

void texto_printf(ContextoAplicacao *app, const char *formato, ...)
{
    if (app == nullptr || formato == nullptr)
    {
        return;
    }

    va_list args;
    va_start(args, formato);
    custom_vprintf(app, TIPO_DADO_UART::IMPRIMIR, formato, args);
    va_end(args);
}
