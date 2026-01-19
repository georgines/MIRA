Biblioteca C++ para Raspberry Pi Pico W que abstrai a EEPROM AT24C32. Baseada na biblioteca Arduino arduino-library-at24cxxx, de stefangs (GitHub): https://github.com/stefangs/arduino-library-at24cxxx

## Recursos principais
- Lê, escreve e atualiza bytes individuais com métodos equivalentes ao `EEPROM` da Arduino.
- Grava structs completos com `gravarRegistro` e recupera com `lerRegistro` sem precisar quebrar campos manualmente.
- Movimenta buffers longos acima de 32 bytes dividindo automaticamente em páginas menores.
- Monitora erros I2C pelo `obterUltimoErro()` para facilitar diagnóstico rápido no campo.
- Adota builder pattern para configurar interface I2C, endereço e tempo de escrita sem construtores longos.

## Requisitos
- Raspberry Pi Pico W (RP2040) ou placa compatível com Pico SDK 2.2.0.
- Suporte a `hardware_i2c`, `pico_stdlib` e `stdio_uart` (para logs via `printf`).
- Barramento I2C inicializado antes do uso (pinos padrão GP0/GP1 com pull-up externo).

## Instalação e integração
1. Copie a pasta `AT24C32` para a raiz do seu projeto.
2. Inclua o diretório no `CMakeLists.txt` principal:
```cmake
add_subdirectory(AT24C32)

add_executable(main main.cpp)

target_link_libraries(main
    pico_stdlib
    AT24C32
)
```
3. Garanta que `pico_enable_stdio_uart(main 1)` esteja configurado caso use logs.

## Exemplo rápido
```cpp
#include "AT24C32.h"

struct Registro {
    uint16_t contador;
    float medida;
};

void exemploUso() {
    i2c_init(i2c0, 100000U); // precisa ser feito fora da biblioteca

    AT24C32 memoria(i2c0, 0x57U);

    Registro registro_gravado{42U, 1.5F};
    bool escrita_ok = memoria.gravarRegistro(0U, registro_gravado);
    if (!escrita_ok) {
        printf("Falha na escrita (%u)\r\n", static_cast<uint8_t>(memoria.obterUltimoErro()));
        return;
    }

    Registro registro_lido{};
    bool leitura_ok = memoria.lerRegistro(0U, registro_lido);
    if (leitura_ok) {
        printf("Valor: %u %.2f\r\n", registro_lido.contador, registro_lido.medida);
    }

    const char mensagem[] = "AT24C32";
    memoria.escreverBuffer(128U, reinterpret_cast<const uint8_t *>(mensagem), sizeof(mensagem));
}
```

## Documentação da API
- `AT24C32(i2c_inst_t *interface, uint8_t endereco = 0x57U)` cria o objeto com interface já inicializada.
```cpp
AT24C32 memoria(i2c0, 0x57U);
```
- `setarInterfaceI2c(i2c_inst_t *nova_interface)` troca rapidamente o barramento em tempo de execução.
```cpp
memoria.setarInterfaceI2c(i2c1);
```
- `setarEnderecoDispositivo(uint8_t novo_endereco)` seleciona outro chip na mesma linha I2C.
```cpp
memoria.setarEnderecoDispositivo(0x54U);
```
- `setarTempoCicloEscritaUs(uint32_t novo_tempo)` ajusta o atraso entre páginas para EEPROMs mais lentas.
```cpp
memoria.setarTempoCicloEscritaUs(8000U);
```
- `lerByte(uint16_t endereco)`, `escreverByte(uint16_t endereco, uint8_t valor)` e `atualizarByte(uint16_t endereco, uint8_t valor)` manipulam bytes isolados.
```cpp
uint8_t valor = memoria.lerByte(10U);
memoria.escreverByte(10U, 0xAAU);
memoria.atualizarByte(10U, 0xABU);
```
- `gravarRegistro(uint16_t endereco, const Tipo &origem)` e `lerRegistro(uint16_t endereco, Tipo &destino)` persistem structs triviais.
```cpp
Config config_gravar{1U, 2U};
memoria.gravarRegistro(0U, config_gravar);
Config config_ler{};
memoria.lerRegistro(0U, config_ler);
```
- `escreverBuffer(uint16_t endereco, const uint8_t *origem, size_t quantidade)` e `lerBuffer(uint16_t endereco, uint8_t *destino, size_t quantidade)` manipulam blocos grandes.
```cpp
uint8_t bloco[64]{};
memoria.escreverBuffer(256U, bloco, sizeof(bloco));
memoria.lerBuffer(256U, bloco, sizeof(bloco));
```
- `obterComprimento()` informa o tamanho útil (4096 bytes) e `obterUltimoErro()` retorna o código da última falha.
```cpp
uint16_t tamanho = memoria.obterComprimento();
AT24C32::CodigoErro erro = memoria.obterUltimoErro();
```

## Boas práticas
- Mantenha as escritas alinhadas com as páginas de 32 bytes sempre que possível para reduzir latência.
- Utilize `aguardarConclusaoEscrita` indiretamente (já chamado por `escreverBuffer`) antes de iniciar nova transação.
- Chame `obterUltimoErro()` após operações críticas para validar cabo solto ou endereço incorreto.
- Configure resistores de pull-up adequados (4k7 recomendados) e mantenha a frequência I2C dentro do limite do chip.
