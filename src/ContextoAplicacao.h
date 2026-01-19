#ifndef CONTEXTO_APLICACAO_H
#define CONTEXTO_APLICACAO_H


#include "Sistema.h"
#include "ContextoRtos.h"

struct ContextoAplicacao
{    
    Sistema* sistema;
    ContextoRtos* rtos;
};

#endif