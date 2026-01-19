# MineBash

Biblioteca de console para interação via UART pensada para uso com o projeto do Cartão SD (CartaoSD) no Raspberry Pi Pico (RP2040).

## Objetivo

Fornecer um shell simples que pode ser integrado a uma aplicação embarcada. A biblioteca delega I/O serial e operações de cartão SD para as biblioteca `CartaoSD`.

## Requisitos

- Pico SDK 2.2.0
- Biblioteca `CartaoSD` [link](https://github.com/georgines/CartaoSD)

## Instruções de uso (CMake)

Adicione a pasta como subdiretório no `CMakeLists.txt` do projeto principal:

```cmake
add_subdirectory(caminho/para/biblioteca/CartaoSD)
add_subdirectory(caminho/para/biblioteca/MineBash)

target_link_libraries(seu_projeto
    pico_stdlib
    CartaoSD
    MineBash
)
```

## Exemplo mínimo de `main.cpp`

Exemplo completo e mínimo para integrar `MineBash` com `Uart` e `CartaoSD`. Adapte pinos e definições conforme seu hardware.

```cpp
#include <cstring>

#include <hardware/spi.h>
#include <hardware/uart.h>
#include "CartaoSD.h"
#include "MineBash.h"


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

static void callbackImprimirSerial(const char *texto, void *contexto)
{
    if (texto == nullptr || contexto == nullptr)
    {
        return;
    }

    uart_inst_t *uart = static_cast<uart_inst_t *>(contexto);
    uart_puts(uart, texto);
}

static bool callbackHaDadosSerial(void *contexto)
{
    if (contexto == nullptr)
    {
        return false;
    }

    uart_inst_t *uart = static_cast<uart_inst_t *>(contexto);
    return uart_is_readable(uart);
}

static bool callbackLerCaractereSerial(char &caractere, void *contexto)
{
    if (contexto == nullptr)
    {
        return false;
    }

    uart_inst_t *uart = static_cast<uart_inst_t *>(contexto);
    caractere = static_cast<char>(uart_getc(uart));
    return true;
}

static void executarPing(MineBash *console, const MineBash::ArgumentosComando *argumentos, void *contexto)
{
    if (console == nullptr)
    {
        return;
    }

    console->responderUsuario("pong!\r\n");
}

int main()
{
    CartaoSD cartao(SPI_CARTAO, PINO_SPI_MISO_CARTAO, PINO_SPI_MOSI_CARTAO,
                    PINO_SPI_SCK_CARTAO, PINO_SPI_CS_CARTAO, DMA_CARTAO_OBRIGATORIO);

    stdio_uart_deinit();
    stdio_uart_init_full(INTERFACE_UART, TAXA_BPS_UART, PINO_UART_TX, PINO_UART_RX);


    MineBash console;
    console.registrarCallbackEnvioSerial(callbackImprimirSerial, INTERFACE_UART);
    console.registrarCallbackDisponibilidadeSerial(callbackHaDadosSerial, INTERFACE_UART);
    console.registrarCallbackLeituraSerial(callbackLerCaractereSerial, INTERFACE_UART);
    console.registrarCartao(cartao);

    console.registrarComando("ping", "responde: pong!", executarPing, nullptr);  
    console.iniciar();

    while (true)
    {
        console.processar();
    }

    return 0;
}
```

## Observações

- O exemplo acima mostra as chamadas necessárias para integrar `MineBash` ao projeto. Ajuste a instanciação de `CartaoSD` com os pinos e o SPI corretos.
- Para qualquer dúvida sobre comandos expostos, verifique a implementação em `MineBash/src`.

---