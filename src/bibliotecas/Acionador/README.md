# Acionador

Biblioteca C++ para tratamento de entradas digitais com debounce e callbacks tiposafe. Simplifica a leitura de botões ou chaves, encapsulando a configuração do GPIO, pull-up interno e debounce por tempo.

## Recursos principais

- Configuração automática do pino como entrada com pull-up.
- Debounce configurado internamente (por padrão 50 ms).
- Registro de callbacks sem parâmetro ou com parâmetro tipado.

## Requisitos

- Pico SDK (RP2040).

## Instalação

1. Copie a pasta `Acionador/` para o diretório de bibliotecas do seu projeto.
2. No `CMakeLists.txt` do seu projeto, inclua a subpasta e vincule a biblioteca ao seu target:

```cmake
add_subdirectory(path/para/Acionador)

target_link_libraries(seu_target PRIVATE
   Acionador
)
```

## Exemplo rápido de uso

```cpp
#include "pico/stdlib.h"
#include "Acionador.h"

void onPress() {
   printf("Botão pressionado\r\n");
}

int main() {
   stdio_init_all();

   Acionador botao(5); // GP5
   botao.registrarCallback(onPress);

   while (true) {
      botao.verificarAcionamento();
      sleep_ms(10);
   }
}
```

## API principal

- `Acionador(uint8_t pino)` — Construtor que configura o pino com pull-up.
- `void registrarCallback(void (*callback)())` — Registra callback sem parâmetro.
- `template <typename T> void registrarCallback(void (*callback)(T*), T* valor)` — Registra callback com parâmetro tipado.
- `bool verificarAcionamento()` — Deve ser chamada periodicamente; retorna `true` quando detecta borda de pressão e dispara o callback.

## Boas práticas

- Chame `verificarAcionamento` em uma tarefa ou loop principal com intervalo curto (ex.: 10 ms).
- Não execute rotinas longas dentro do callback; apenas sinalize ou empilhe trabalho para uma tarefa dedicada.
- Use callbacks com parâmetro para passar contexto sem variáveis globais.

## Observações

- O debounce é configurado por `intervaloDebounceMs` (valor fixo na implementação atual). Se precisar de comportamento diferente, estenda a classe ou altere a constante conforme convenção do projeto.

