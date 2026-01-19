#include "debug.h"
#include "Configuracoes.h"
#include "cstdarg"
#include "cstdio"
#include "ContextoAplicacao.h"

#if HABILITAR_DEBUG_SISTEMA
void dbg_printf(const char *formato, ...)
{
    if (formato == nullptr)
    {
        return;
    }
    va_list lista_argumentos;
    va_start(lista_argumentos, formato);
    vprintf(formato, lista_argumentos);
    va_end(lista_argumentos);
}
#else
void dbg_printf(const char *formato, ...)
{
    (void)formato;
}
#endif