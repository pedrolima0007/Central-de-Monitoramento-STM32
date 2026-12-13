# Central de Monitoramento Residencial – STM32

Trabalho Final da disciplina **Sistemas Embarcados I** – FEELT/UFU (2026)
Professor: Jeovane Vicente de Sousa – Turma B3

**Discentes:** Luísa Tonin Arruda · Pedro Henrique Lima Nascimento · Raphael Mota Duarte

## Descrição
Central de alarme residencial baseada no microcontrolador **STM32F103C8T6 (Blue Pill)**, com:
- sensores magnéticos MC-38 (porta e janela) e sensor de presença PIR HC-SR501;
- teclado matricial 4x4 para senha (armar, desarmar e trocar senha);
- display LCD 16x2 via I2C (PCF8574) com conversor de nível com 2N7000;
- LEDs de estado e buzzer acionado por transistor BC337;
- relógio de tempo real com base no **TIM2** (interrupção de 1 s);
- comunicação **USB CDC** (porta serial virtual) com protocolo de comandos em texto;
- firmware com **máquina de estados**, **interrupções (EXTI, TIM2, USB)** e laço principal não bloqueante.

## Estrutura do repositório
| Pasta / arquivo | Conteúdo |
|---|---|
| `Firmware/` | Projeto STM32CubeIDE (código-fonte em `Core/`, configuração CubeMX no arquivo `.ioc`) |
| `Hardware/` | Projeto KiCad (esquemático, PCB e bibliotecas) |
| `Hardware/Fabricacao/` | Arquivos de fabricação da PCB (Gerber e furação) |
| `Memorial_Descritivo.pdf` | Memorial descritivo completo do projeto |

## Protocolo USB (resumo)
Abra a porta COM da placa em um terminal serial (ex.: Termite) com fim de linha CR+LF:

| Comando | Função |
|---|---|
| `STATUS` | Estado do sistema, sensores e hora |
| `SENSORES` | Estado dos sensores |
| `HORA` / `HORA=HH:MM:SS` | Consulta / ajusta o relógio |
| `ARMAR=senha` / `DESARMAR=senha` | Arma / desarma o sistema |
| `SENHA=atual,nova` | Troca a senha |
| `AJUDA` | Lista os comandos |

A placa também envia eventos automaticamente: `EVENTO=ARMADO`, `EVENTO=DESARMADO`, `EVENTO=DISPARO MOTIVO=...`, `EVENTO=SENHA_ERRADA` (todos com `HORA=`).

## Como compilar e gravar
1. Abra a pasta `Firmware/TESTE_LED` no STM32CubeIDE (*File → Open Projects from File System*).
2. Compile (*Project → Build*) e grave com o ST-Link (*Run*).
3. Conecte o cabo micro-USB da Blue Pill ao computador para usar a comunicação serial.
