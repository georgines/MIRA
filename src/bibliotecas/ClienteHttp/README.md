# ClienteHttp

Biblioteca que monta e envia requisicoes HTTP simples usando o Wi-Fi do Raspberry Pi Pico W por meio da pilha lwIP.

## Recursos principais
- Envia requisicoes HTTP com os metodos `GET`, `POST`, `PUT` e `DELETE` reutilizando um unico objeto `ClienteHttp`.
- Gera cabecalhos padrao e permite registrar cabecalhos extras antes de cada envio.
- Traduz codigos HTTP e erros internos em textos legiveis para facilitar logs e depuracao.
- Integra com a biblioteca `Wifi` para resolver DNS e controlar o socket TCP automaticamente.

## Requisitos
- Raspberry Pi Pico W executando o Pico SDK 2.2.0 ou superior.
- Biblioteca `Wifi` deste mesmo projeto para gerenciar a conexao sem fio.
- Dependencia `pico_cyw43_arch_lwip_threadsafe_background` habilitada no CMake do projeto.
- Ambiente de build com CMake e Ninja configurados conforme o Pico SDK.

## Como adicionar ao projeto
1. Garanta que as pastas `Wifi` e `ClienteHttp` estejam ao lado do `CMakeLists.txt` principal.
2. No arquivo de build do aplicativo, inclua a biblioteca e seus alvos:

```cmake
add_subdirectory(Wifi)
add_subdirectory(ClienteHttp)

add_executable(seu_app
	main.cpp
)

target_link_libraries(seu_app
	PRIVATE
		ClienteHttp
		pico_stdlib
)

pico_add_extra_outputs(seu_app)
```

Caso deseje compartilhar a biblioteca com outros modulos, mantenha `ClienteHttp` como dependencia PUBLIC para que os arquivos de cabecalho fiquem acessiveis automaticamente.

## Exemplo rapido de uso

```cpp
#include "Wifi.h"
#include "ClienteHttp.h"

static const char *SSID = "SuaRede";
static const char *SENHA = "SenhaSegura";

void enviarRequisicaoBasica()
{
	Wifi wifi(SSID, SENHA);
	bool wifi_ok = wifi.iniciar();
	if (!wifi_ok) {
		return;
	}

	bool conectado = wifi.garantirConexao();
	if (!conectado) {
		return;
	}

	ClienteHttp cliente;
	cliente.reiniciar()
		.setarHostServidor("httpbin.org")
		.adicionarCabecalho("Content-Type", "application/json");

	const char *rota = "/get";
	uint16_t codigo_http = cliente.get(rota, nullptr);
	const char *resposta = cliente.obterResposta();

	if (codigo_http != 200U) {
		ResultadoClienteHttp erro_atual = cliente.erro();
		const char *texto = cliente.erroParaTexto(erro_atual);
		return;
	}

	cliente.encerrar();
}
```

## Documentacao da API

- `ClienteHttp::reiniciar()` reinicia buffers internos e cabecalhos, permitindo montar uma nova requisicao.

```cpp
ClienteHttp cliente;
cliente.reiniciar();
```

- `ClienteHttp::setarHostServidor(const char *host)` define o host remoto esperado pela conexao.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
```

- `ClienteHttp::adicionarCabecalho(const char *nome, const char *valor)` registra cabecalhos adicionais ate o limite configurado.

```cpp
ClienteHttp cliente;
cliente.reiniciar().adicionarCabecalho("Content-Type", "application/json");
```

- `ClienteHttp::setarAutorizacao(const char *valor)` injeta cabecalho `Authorization` com o texto informado.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarAutorizacao("Bearer token");
```

- `ClienteHttp::get(const char *rota, const char *query)` envia requisicao `GET` e retorna o codigo HTTP recebido.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
uint16_t codigo = cliente.get("/get", nullptr);
```

- `ClienteHttp::post(const char *rota, const char *dados)` envia `POST` com corpo literal em `dados`.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
uint16_t codigo = cliente.post("/post", "{\"valor\":123}");
```

- `ClienteHttp::put(const char *rota, const char *dados)` envia `PUT` com corpo literal em `dados`.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
uint16_t codigo = cliente.put("/put", "{\"valor\":456}");
```

- `ClienteHttp::deletar(const char *rota, const char *query)` envia `DELETE` com query string se necessario.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
uint16_t codigo = cliente.deletar("/delete", "id=7");
```

- `ClienteHttp::obterResposta()` devolve ponteiro para buffer interno com a ultima resposta.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
cliente.get("/get", nullptr);
const char *resposta = cliente.obterResposta();
```

- `ClienteHttp::erro()` retorna enumeracao `ResultadoClienteHttp` que indica o estado da ultima operacao.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("host.invalido");
cliente.get("/rotas", nullptr);
ResultadoClienteHttp resultado = cliente.erro();
```

- `ClienteHttp::erroParaTexto(ResultadoClienteHttp erro)` converte o enumerado em mensagem pronta para logs.

```cpp
ClienteHttp cliente;
ResultadoClienteHttp resultado = ResultadoClienteHttp::ERRO_CONEXAO;
const char *descricao = cliente.erroParaTexto(resultado);
```

- `ClienteHttp::codigoHttpParaTexto(uint16_t codigo)` traduz codigos HTTP comuns em descricoes curtas.

```cpp
ClienteHttp cliente;
const char *descricao = cliente.codigoHttpParaTexto(404U);
```

- `ClienteHttp::encerrar()` fecha a conexao TCP preservando o buffer de resposta para consulta posterior.

```cpp
ClienteHttp cliente;
cliente.reiniciar().setarHostServidor("httpbin.org");
cliente.get("/get", nullptr);
cliente.encerrar();
```

## Boas praticas
- Execute `reiniciar()` antes de configurar uma nova requisicao para liberar cabecalhos antigos.
- Preencha todos os cabecalhos obrigatorios (por exemplo `Content-Type`) de acordo com o corpo enviado.
- Utilize `cliente.encerrar()` apos processar a resposta para liberar recursos de rede.
- Armazene o ponteiro retornado por `obterResposta()` apenas enquanto o objeto `ClienteHttp` existir.
- Monitore `cliente.erro()` sempre que o codigo HTTP nao for 2xx, diferenciando problemas de rede e do servidor remoto.

## Licenca

Seguir a mesma licenca adotada pelo projeto principal.
