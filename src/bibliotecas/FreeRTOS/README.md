# Biblioteca FreeRTOS

Esta biblioteca integra o núcleo oficial do FreeRTOS já portado para o Raspberry Pi Pico W, ativando multitarefa com configuração padronizada, heap pronto para uso e definição de compilação única (`HABILITAR_FREERTOS`) para todo o firmware.

## Recursos principais
- Expõe `FreeRTOSConfig.h` ajustado para o RP2040, com heap 4, suporte a SMP e integração com `pico_sync` e `pico_time`.
- Reaproveita o `FreeRTOS_Kernel_import.cmake` oficial, garantindo atualização simples do kernel.
- Encapsula o include path via `freertos_config` e publica o alvo `FreeRTOS` para qualquer módulo vincular sem repetição de diretórios.


## Requisitos
- Raspberry Pi Pico W (RP2040) com Pico SDK 2.2.0.
- CMake 3.13 ou superior.
- Toolchain `arm-none-eabi` alinhada ao pacote 14_2_Rel1.
- Pasta `FreeRTOS/src/freertos` intacta (importada do kernel oficial).

## Arquitetura da biblioteca
- `CMakeLists.txt` cria dois alvos:
  - `freertos_config` (INTERFACE) publica `FreeRTOSConfig.h`.
  - `FreeRTOS` (INTERFACE) agrega `freertos_config`, `FreeRTOS-Kernel` e `FreeRTOS-Kernel-Heap4`.
- A macro `FREERTOS_HEAP` permanece fixada em `4`, alinhada à escolha de heap dinâmico seguro para o Pico.
- O cache `FREERTOS_KERNEL_PATH` aponta para `src/freertos`, evitando erros quando o kernel é movido.

## Como adicionar ao projeto
- Garanta que a pasta `FreeRTOS/` esteja na raiz do firmware.
- No `CMakeLists.txt` principal adicione o subdiretório e vincule o alvo `FreeRTOS` ao seu firmware:

```cmake
add_subdirectory(FreeRTOS)

target_link_libraries(meu_firmware PRIVATE
    FreeRTOS
)
```

## Exemplo rápido
Piscar o LED embarcado com temporização do FreeRTOS.

```cpp
#include "FreeRTOS.h"
#include "task.h"
#include "pico/stdlib.h"

static constexpr uint32_t PINO_LED = 13;
static constexpr uint32_t INTERVALO_PISCAR_MS = 500U;
static constexpr uint16_t TAMANHO_PILHA_LED = 256U;

void tarefaPiscarLed(void *parametros)
{
	gpio_init(PINO_LED);
	gpio_set_dir(PINO_LED, GPIO_OUT);

	bool led_ligado = false;

	while (true)
	{
		led_ligado = !led_ligado;
		gpio_put(PINO_LED, led_ligado);
		vTaskDelay(pdMS_TO_TICKS(INTERVALO_PISCAR_MS));
	}
}

int main()
{
	xTaskCreate(tarefaPiscarLed, "LED", TAMANHO_PILHA_LED, nullptr, tskIDLE_PRIORITY + 1, nullptr);
	vTaskStartScheduler();

	while (true)
	{
		tight_loop_contents();
	}
}
```

## Documentação da API essencial
Consulte a referência oficial para detalhes: [FreeRTOS API Reference](https://www.freertos.org/a00106.html).

## Boas práticas
- Ajuste prioridades começando em `tskIDLE_PRIORITY + 1` e suba apenas quando precisar preemptar outra tarefa.
- Prefira filas ou semáforos para dialogar com interrupções; evita `volatile` e disputas de memória.
- Planeje tarefas curtas e focadas em uma única responsabilidade para manter o sistema previsível.

## Documentação oficial
- Guia completo da API: [https://www.freertos.org/a00106.html](https://www.freertos.org/a00106.html)
- Guia de configuração do kernel: [https://www.freertos.org/a00110.html](https://www.freertos.org/a00110.html)

## Licença
O núcleo do FreeRTOS segue a licença MIT provida pela Amazon (consulte `src/freertos/LICENSE.md`).
