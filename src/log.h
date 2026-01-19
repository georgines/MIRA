#ifndef LOG_H
#define LOG_H
#include "ContextoAplicacao.h"
#include "cstdarg"

void custom_vprintf(ContextoAplicacao *app, TIPO_DADO_UART tipo, const char *formato, va_list args);
void log_printf(ContextoAplicacao *app, const char *formato, ...);
void texto_printf(ContextoAplicacao *app, const char *formato, ...);
#endif