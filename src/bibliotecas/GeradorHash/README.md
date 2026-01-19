# GeradorHash
Biblioteca em C++ para o Pico SDK que calcula hashes SHA-256 sem alocação dinâmica. Ela entrega o resultado pronto em hexadecimal ou diretamente em 32 bytes.

## Recursos principais
- Gera hashes SHA-256 como texto (64 caracteres + terminador) ou em arrays de 32 bytes usando um único método.
- Aceita strings C e buffers binários, com validações de ponteiros e tamanhos para evitar leituras inválidas.
- Mantém buffers internos fixos (32 bytes binário + 65 caracteres texto) para operar sem `malloc` e sem fragmentação.
- Oferece comparação de hashes em texto e em bytes para validar mensagens ou arquivos recebidos.
- Expõe `CalculadoraSha256` para cenários de streaming, permitindo alimentar blocos manualmente.

## Requisitos
- Raspberry Pi Pico ou Pico W baseado no RP2040.
- Pico SDK 2.2.0 (dependências de `pico_stdlib`).
- Toolchain com CMake ≥ 3.24 e Ninja configurados.

## Instalação e integração
1. Copie a pasta `GeradorHash` para a raiz do projeto.
2. Inclua o subdiretório no `CMakeLists.txt` principal:
   ```cmake
   add_subdirectory(GeradorHash)

   add_executable(app main.cpp)

   target_link_libraries(app PRIVATE
       pico_stdlib
       GeradorHash
   )
   ```
3. Importe o cabeçalho nos arquivos que precisarão do hash:
   ```cpp
   #include "GeradorHash.h"
   ```
4. Compile com `ninja -C build` (ou use a tarefa *Compile Project* do VS Code) e gere o `.uf2` normalmente.

## Exemplo rápido
```cpp
#include "pico/stdlib.h"
#include "GeradorHash.h"

int main() {
    stdio_init_all();

    GeradorHash gerador;
    const char *hash_texto = gerador.gerarHash("maria123");
    printf("Hash texto: %s\n", hash_texto);

    uint8_t hash_bytes[GeradorHash::TAMANHO_HASH_BYTES] = {0};
    bool hash_bytes_ok = GeradorHash::gerarHashBytes("maria123", hash_bytes, sizeof(hash_bytes));
    if (hash_bytes_ok) {
        printf("Hash em bytes: ");
        for (size_t i = 0; i < GeradorHash::TAMANHO_HASH_BYTES; i++) {
            printf("%02X", hash_bytes[i]);
        }
        printf("\n");
    }

    bool iguais = GeradorHash::compararHashes(hash_texto, gerador.gerarHash("maria123"));
    printf(iguais ? "Mesma mensagem\n" : "Mensagens diferentes\n");

    return 0;
}
```

## Documentação da API
### Classe `GeradorHash`
- `const char *gerarHash(const char *texto);`
  - Converte strings terminadas em `\0` para hexadecimal pronto para UART.
  - Micro exemplo: `const char *assinatura = gerador.gerarHash("sensor=temp:25");`
- `const char *gerarHash(const uint8_t *dados, size_t tamanho_dados);`
  - Calcula o hash de buffers binários (ex.: blocos lidos do SD) e retorna a versão ASCII.
  - Micro exemplo: `const char *digest = gerador.gerarHash(pacote, tamanho_pacote);`
- `static bool gerarHashBytes(const char *texto, uint8_t *destino, size_t tamanho_destino);`
  - Grava o SHA-256 diretamente em `destino` (tamanho mínimo: 32 bytes).
  - Micro exemplo: `GeradorHash::gerarHashBytes("usuario", hash_bytes, sizeof(hash_bytes));`
- `static const uint8_t *gerarHashBytes(const char *texto);`
  - Retorna um ponteiro para um buffer interno de 32 bytes (será sobrescrito na próxima chamada).
  - Micro exemplo: `const uint8_t *hash = GeradorHash::gerarHashBytes("token");`
- `static bool converterHashHexParaBytes(const char *hash_hexadecimal, uint8_t *destino, size_t tamanho_destino);`
  - Transforma uma string SHA-256 em 32 bytes úteis.
  - Micro exemplo: `GeradorHash::converterHashHexParaBytes(hash_recebido, hash_bytes, 32);`
- `static bool compararHashes(const char *primeira_hash, const char *segunda_hash);`
  - Compara duas strings hexadecimais de 64 caracteres.
  - Micro exemplo: `bool ok = GeradorHash::compararHashes(hash_local, hash_remoto);`
- `static bool compararHashesBytes(const uint8_t *primeiro_hash, const uint8_t *segundo_hash);`
  - Garante igualdade byte a byte entre dois vetores de 32 posições.
  - Micro exemplo: `bool iguais = GeradorHash::compararHashesBytes(hash_a, hash_b);`

> Observação: sempre copie o resultado retornado em ponteiros internos (`gerarHash` e `gerarHashBytes` sem argumentos de saída) antes de chamar o método novamente.

### Classe `CalculadoraSha256`
- `CalculadoraSha256 &setarEstadoInicial();`
  - Reinicia o estado interno; use antes de um novo lote de dados.
  - Micro exemplo: `calculadora.setarEstadoInicial();`
- `CalculadoraSha256 &setarDadosParaProcessar(const uint8_t *dados, size_t tamanho_dados);`
  - Alimenta blocos de até 64 bytes, ideal para streams longos.
  - Micro exemplo: `calculadora.setarDadosParaProcessar(chunk, tamanho_chunk);`
- `void gerarHashFinal(uint8_t hash[32]);`
  - Conclui o padding e grava o digest binário final.
  - Micro exemplo: `calculadora.gerarHashFinal(buffer_saida);`

## Boas práticas
- Reutilize instâncias da classe para evitar limpezas repetidas de buffer.
- Valide ponteiros e tamanhos antes de chamar qualquer método.
- Copie imediatamente o resultado retornado por ponteiros internos quando precisar armazenar ou transmitir o hash.
- Gere hashes fora de ISR e apenas acione comparações rápidas dentro das interrupções.
- Para arquivos grandes, processe em blocos com `CalculadoraSha256` e finalize ao final da leitura.

