# MIRA
## Sistema Inteligente de Monitoramento e Reinício Automático da Conexão de Internet

O **MIRA** é um sistema embarcado desenvolvido para monitorar continuamente a conectividade
com a internet e reiniciar automaticamente equipamentos de rede (roteadores e ONUs) em
situações de falha persistente.

O projeto foi desenvolvido no contexto da **Residência Tecnológica em Sistemas Embarcados – EmbarcaTech**,
como Projeto Final de IoT, com foco em autonomia operacional, robustez e previsibilidade temporal.

---

##  Objetivo do Projeto

Desenvolver uma solução embarcada baseada em Internet das Coisas (IoT) capaz de:

- Monitorar continuamente a conectividade de internet
- Identificar falhas reais de acesso à internet
- Reiniciar automaticamente equipamentos de rede
- Reduzir a necessidade de intervenção humana
- Aumentar a disponibilidade do serviço

---

##  Visão Geral

O sistema atua como um monitor autônomo da conexão de internet. Ele realiza verificações
periódicas de conectividade externa e, quando detecta falhas persistentes, executa o desligamento
e religamento controlado dos equipamentos de rede.

Toda a lógica de decisão ocorre localmente no dispositivo, garantindo funcionamento mesmo
em cenários de instabilidade ou ausência total de acesso à internet.

---

##  Arquitetura do Sistema

O MIRA adota uma arquitetura em camadas:

- Camada de Hardware
- Camada de Abstração de Hardware
- Camada do Sistema Operacional de Tempo Real (FreeRTOS)
- Camada de Aplicação e Lógica de Controle

Essa organização promove modularidade, previsibilidade e facilidade de manutenção.

---

##  Hardware Utilizado

- Microcontrolador RP2040 (BitDogLab)
- Sensores:
  - Temperatura e Umidade (AHT10)
  - Luminosidade (BH1750)
- Atuadores:
  - Relé de estado sólido
  - LED RGB
  - Buzzer
- Armazenamento:
  - Cartão SD via SPI com suporte a DMA
- Interfaces:
  - Wi-Fi
  - UART
  - I2C
- Exibição:
  - Display OLED

---

##  Firmware

O firmware foi desenvolvido em C/C++ utilizando FreeRTOS, adotando um modelo multitarefa,
sem laço principal de execução.

Características principais:

- Execução concorrente de tarefas independentes
- Comunicação entre tarefas via filas e grupos de eventos
- Uso de DMA para operações em cartão SD
- Arquitetura modular baseada em bibliotecas internas
- Estado global protegido por mecanismos de sincronização

---

## Principais Tarefas

- Registro em Cartão SD
- Gerenciamento de Dispositivos e Sensores
- Wi-Fi
- Monitoramento de Conectividade
- Controle de Rede com lógica anti-flap
- UART e terminal de comandos
- Display
- Botões e Buzzer

---

##  Lógica de Controle

O sistema diferencia falhas transitórias de falhas persistentes por meio de temporizadores
e limites de reinicialização. Um mecanismo anti-flap evita ciclos repetitivos de desligamento
e religamento, protegendo os equipamentos monitorados.

---

##  Protocolos Utilizados

- Wi-Fi
- TCP/IP
- HTTP
- NTP
- UART
- I2C
- SPI

---

##  Validação

O sistema foi validado por meio de testes em bancada, registros em cartão SD, interface serial,
display OLED e protótipo físico em operação.

---

##  Autor

Georgines Bezerra Pereira  
Residência Tecnológica em Sistemas Embarcados – EmbarcaTech  

