#ifndef TAREFA_DISPLAY_H
#define TAREFA_DISPLAY_H

#include "ContextoAplicacao.h"
#include "u8g2pico.h"

void inicializarTarefaDisplay(ContextoAplicacao& contexto);
void tarefaDisplay(void* parametro);
void desenharLinhaRolagem(u8g2pico_t* controlador_display, int coordenada_x, int coordenada_y, const char* texto);
void centralizarTexto(u8g2pico_t *display, int coordenada_y, const char *texto);
#endif
