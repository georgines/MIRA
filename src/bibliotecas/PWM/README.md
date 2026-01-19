# PWM

Biblioteca C++ para Raspberry Pi Pico (RP2040) que encapsula o periférico PWM do SDK, oferecendo uma API simples e segura para inicializar canais PWM, ajustar duty-cycle em porcentagem, e controlar interrupções por slice.

## Recursos principais

- Inicialização de pino PWM com `iniciar()` (configura clock divider e wrap).
- Controle de duty em percentual com `modificarDuty()`.
- Habilitar/desabilitar PWM e habilitar/limpar interrupções por slice.

## Requisitos

- Pico SDK (RP2040) e headers `hardware_pwm`.

## Instalação

1. Copie a pasta `PWM/` para o diretório de bibliotecas do seu projeto.
2. No `CMakeLists.txt` do seu projeto, inclua a subpasta e vincule a biblioteca ao seu target:

```cmake
add_subdirectory(path/para/PWM)

target_link_libraries(seu_target PRIVATE
   PWM
)
```

## Exemplo rápido de uso

```cpp
#include "pico/stdlib.h"
#include "PWM.h"

int main() {
   stdio_init_all();

   // Constrói objeto PWM para pino GP4, wrap 1250 e clock divider 4.0
   PWM servo(4, 1250, 4.0f);
   servo.iniciar(0); // inicia com 0% duty

   while (true) {
      servo.modificarDuty(50); // 50%
      sleep_ms(1000);
      servo.modificarDuty(10); // 10%
      sleep_ms(1000);
   }
}
```

## API principal

- `PWM(uint8_t pino, uint16_t wrap, float divisor_clock)` — Construtor que registra pino, wrap e divisor de clock.
- `void iniciar(uint16_t duty_inicial)` — Configura o pino como PWM, aplica `wrap` e `clkdiv`, define duty inicial e habilita o slice.
- `void habilitar()` / `void desabilitar()` — Ativa/desativa o slice PWM.
- `void habilitarInterrupcao()` — Habilita interrupção do slice (o handler deve limpar IRQ com `limparInterrupcao`).
- `void modificarDuty(uint16_t duty)` — Duty em 0–100% (mapeado para 0..wrap).
- `static void modificarDuty(uint8_t pino, uint16_t wrap, uint16_t duty)` — Conveniência estática para setar nível diretamente.
- `static void limparInterrupcao(uint16_t slice)` — Limpa IRQ do slice.
- `static uint16_t pegarSlice(uint8_t pino)` — Retorna o slice associado ao pino.

## Boas práticas

- Evite chamadas frequentes e desnecessárias a `modificarDuty` em loops apertados; atualize apenas quando necessário.
- Use `pegarSlice` e trate interrupções do slice centralizando a lógica de ISR em um único handler por slice.
- Sempre configure `wrap` e `clkdiv` adequados para a resolução e frequência desejadas.

## Observações

- Os parâmetros de pino e hardware devem ser constantes definidas no projeto (conforme convenção do repositório).
- Esta biblioteca não faz gestão automática de conflitos de pino; garanta que o pino atribuído não esteja em uso por outro periférico.

