#ifndef MINEBASH_H
#define MINEBASH_H

#include "cstddef"
#include "cstdint"
#include "pico/stdlib.h"
#include "CartaoSD.h"

#ifndef MINEBASH_DEPURACAO_ATIVA
#define MINEBASH_DEPURACAO_ATIVA 0
#endif
class MineBash {
public:
    MineBash();

    static constexpr size_t QUANTIDADE_MAXIMA_PARAMETROS = 8u;

    struct ArgumentosComando {
        const char *argumentoOriginal;
        size_t quantidadeParametros;
        const char *parametros[QUANTIDADE_MAXIMA_PARAMETROS];
    };

    using CallbackExecucaoComando = void (*)(MineBash *console, const ArgumentosComando *argumentos, void *contexto);
    using CallbackEnvioSerial = void (*)(const char *mensagem, void *contexto);
    using CallbackDisponibilidadeSerial = bool (*)(void *contexto);
    using CallbackLeituraSerial = bool (*)(char &caractere, void *contexto);

    enum class EventoAdministrador {
        VerificarSenha,
        AtualizarTempo,
        SessaoValida,
        TrocarSenha,
        Logout
    };

    using CallbackAdministrador = bool (*)(EventoAdministrador evento, const char *parametro_um, const char *parametro_dois, uint32_t tempo_segundos, void *contexto);

    void registrarCallbackEnvioSerial(CallbackEnvioSerial callback_envio, void *contexto_envio);
    void registrarCallbackDisponibilidadeSerial(CallbackDisponibilidadeSerial callback_disponibilidade, void *contexto_disponibilidade);
    void registrarCallbackLeituraSerial(CallbackLeituraSerial callback_leitura, void *contexto_leitura);
    void registrarCartao(CartaoSD &cartao_sd);
    bool registrarComando(const char *nome_comando, const char *descricao_comando, CallbackExecucaoComando executor, void *contexto);
    bool registrarAdministrador(CallbackAdministrador callback, void *contexto, uint32_t tempo_acesso_segundos);
    void iniciar();
    void processar();
    void responderUsuario(const char *texto);

private:
    static constexpr size_t TAMANHO_BUFFER_COMANDO = 256u;
    static constexpr size_t TAMANHO_TOKEN = 32u;
    static constexpr size_t TAMANHO_DIRETORIO = 256u;
    static constexpr int64_t TEMPO_LEITURA_TIMEOUT_US = 1000;
    static constexpr uint32_t QUANTIDADE_MAXIMA_AGUARDO_SERIAL = 1000u;
    static constexpr size_t TAMANHO_AUXILIAR = 512u;
    static constexpr size_t TAMANHO_AREA_FORMATACAO = 4096u;
    static constexpr size_t QUANTIDADE_MAXIMA_COMANDOS = 10u;
    static constexpr size_t TAMANHO_DESCRICAO_COMANDO = 96u;
    static constexpr size_t TAMANHO_BUFFER_ARGUMENTOS = 256u;

    struct ComandoRegistrado {
        char nome[TAMANHO_TOKEN];
        char descricao[TAMANHO_DESCRICAO_COMANDO];
        CallbackExecucaoComando executor;
        void *contexto;
    };

    CartaoSD *cartaoSd;
    CallbackEnvioSerial callbackEnvioSerial;
    CallbackDisponibilidadeSerial callbackDisponibilidadeSerial;
    CallbackLeituraSerial callbackLeituraSerial;
    void *contextoEnvioSerial;
    void *contextoDisponibilidadeSerial;
    void *contextoLeituraSerial;
    bool callbacksSerialRegistrados;
    bool cartaoRegistrado;
    char diretorioAtual[TAMANHO_DIRETORIO];
    ComandoRegistrado comandosExtras[QUANTIDADE_MAXIMA_COMANDOS];
    size_t quantidadeComandosExtras;
    CallbackAdministrador callbackAdministrador;
    void *contextoAdministrador;
    uint32_t tempoAcessoAdministradorSegundos;
    bool administradorRegistrado;
    bool mensagemInicialExibida;
    bool administradorMensagemLoginEmitida;
    bool administradorSessaoAnteriorValida;
    bool promptAguardandoEntrada;

    void exibirPrompt();
    bool lerLinha(char *destino, size_t capacidade);
    void executarLinha(const char *linha);
    void executarAjuda();
    void executarLoginAdministrador(const char *argumento);
    void executarTrocarSenhaAdministrador(const char *argumento);
    void executarLogoutAdministrador();
    void executarListar(const char *argumento);
    void executarRemover(const char *argumento);
    void executarFormatar();
    void executarApagarPasta(const char *argumento);
    void executarCriarPasta(const char *argumento);
    void executarApagarArquivo(const char *argumento);
    void executarCriarArquivo(const char *argumento);
    void executarEntrar(const char *argumento);
    void executarSair();
    void executarEscreverArquivo(const char *argumento);
    void executarExibirArquivo(const char *argumento);
    void atualizarDiretorioAtual();
    const char *obterArgumento(const char *linha, size_t indice_inicio);
    size_t extrairToken(const char *linha, size_t indice_inicio, char *destino, size_t capacidade, size_t &indice_token_inicio, size_t &indice_token_fim);
    size_t pularEspacos(const char *linha, size_t indice_inicio) const;
    void removerEspacosLaterais(char *texto);
    void imprimirMensagem(const char *formato, ...);
    void imprimirDepuracao(const char *formato, ...);
    void limparComando(ComandoRegistrado &comando);
    bool nomeComandoJaUtilizado(const char *nome_normalizado) const;
    void prepararArgumentosPersonalizados(const char *argumento, ArgumentosComando &argumentos, char *armazenamento, size_t tamanho_armazenamento) const;
    bool administradorConfigurado() const;
    bool administradorSessaoValida();
    bool administradorExigeAutenticacao();
    void registrarInteracaoAdministrador();
    bool dispararCallbackAdministrador(EventoAdministrador evento, const char *parametro_um, const char *parametro_dois) const;
    void informarLoginNecessarioSeAplicavel();
    void exibirMensagemProntoSeNecessario();
    void invalidarSessaoAdministrador();
    void atualizarEstadoCallbacksSerial();
    void pausarExecucaoPorMilissegundos(uint32_t tempo_milissegundos);
};

#endif
