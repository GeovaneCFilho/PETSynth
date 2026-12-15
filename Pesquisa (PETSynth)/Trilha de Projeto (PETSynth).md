# Trilha de Projeto (PETSynth)

## Trilha de Projeto

**PETSynth – Sintetizador Virtual com Interface Física Integrada**  

**Discente:** Geovane Caetano Filho

## Descrição do Projeto

O projeto PETSynth tem como objetivo o desenvolvimento de um sintetizador digital no formato de plugin VST, aliado à construção de uma interface física dedicada para controle em tempo real dos parâmetros sonoros.

No primeiro momento, será desenvolvido o software do sintetizador utilizando o framework JUCE em C++, contemplando geração de áudio, manipulação de parâmetros e interface gráfica. Em um segundo momento, será desenvolvido um controlador físico baseado em microcontrolador (como Arduino ou ESP32), capaz de enviar comandos ao software via MIDI ou comunicação serial.

O projeto integra conceitos de processamento digital de sinais, desenvolvimento de software e sistemas embarcados, resultando em um sistema híbrido completo.

## Estágios do Projeto

Fundamentação teórica em áudio digital, síntese sonora e C++

Desenvolvimento do plugin VST

Desenvolvimento do hardware controlador

Integração entre hardware e software

Validação, testes e documentação

## 1º SEMESTRE – Desenvolvimento do Software (VST)

**Foco:** desenvolvimento de um sintetizador funcional completo em software

### 1ª – 3ª Semana

- [x]  Introdução à síntese sonora e tipos de síntese (subtrativa)
- [x]  Instalação e configuração do ambiente JUCE
- [x]  Revisão de C++ com foco em orientação a objetos e manipulação de buffers
- [x]  Estudo dos conceitos básicos de áudio digital (amostragem, taxa de amostragem, buffer de áudio)

### 4ª – 5ª Semana

- [x]  Estudo das formas de onda básicas (senoidal, quadrada, dente de serra)
- [x]  Compreensão da geração de sinais periódicos discretos
- [x]  Análise da estrutura interna de um plugin VST (processBlock, parâmetros, callbacks)

### 6ª – 7ª Semana

- [x]  Implementação de um oscilador simples no JUCE
- [x]  Geração de sinal contínuo utilizando buffers de áudio
- [x]  Testes iniciais de reprodução de som no plugin

### 8ª – 9ª Semana

- [x]  Implementação de múltiplas formas de onda selecionáveis
- [x]  Criação de parâmetros ajustáveis (frequência, ganho)
- [x]  Testes de estabilidade do áudio em diferentes configurações

### 10ª – 11ª Semana

- [x]  Estudo do modelo ADSR (Attack, Decay, Sustain, Release)
- [x]  Implementação de envelope aplicado à amplitude do sinal
- [x]  Ajuste dos parâmetros do envelope via interface do plugin

### 12ª – 13ª Semana

- [x]  Estudo de filtros digitais simples (ênfase em low-pass)
- [x]  Implementação de filtro no sinal gerado
- [x]  Testes de comportamento do filtro em diferentes frequências

### 14ª Semana

- [x]  Desenvolvimento da interface gráfica utilizando componentes do JUCE
- [ ]  Criação de sliders e controles para parâmetros do sintetizador

### 15ª Semana

- [ ]  Integração entre interface gráfica e motor de áudio
- [ ]  Garantia de sincronização entre parâmetros e processamento

### 16ª Semana

- [ ]  Testes gerais de funcionamento
- [ ]  Correção de bugs e otimização básica do código

### Ponto de Parada – Semestre 1

Ao final do semestre espera-se:

- [ ]  Plugin VST funcional contendo oscilador, envelope ADSR e filtro
- [ ]  Interface gráfica básica operacional
- [ ]  Controle completo via interface do software

**Relatório semestral deve conter:**

- [ ]  Descrição dos conceitos estudados
- [ ]  Explicação da arquitetura do plugin
- [ ]  Registro das dificuldades encontradas
- [ ]  Demonstração dos resultados obtidos

## 2º SEMESTRE – Hardware e Integração

**Foco:** desenvolvimento da interface física e integração com o software

### 1ª – 2ª Semana

- [ ]  Estudo de microcontroladores (Arduino ou ESP32)
- [ ]  Estudo de entradas analógicas e digitais
- [ ]  Introdução à comunicação MIDI e serial

### 3ª – 4ª Semana

- [ ]  Montagem de circuito básico com potenciômetros e botões
- [ ]  Leitura de sinais analógicos (ex: variação de tensão)
- [ ]  Testes de aquisição de dados no microcontrolador

### 5ª – 6ª Semana

- [ ]  Implementação de envio de dados via serial ou MIDI
- [ ]  Estruturação do protocolo de comunicação entre hardware e computador
- [ ]  Testes de transmissão de dados em tempo real

### 7ª – 8ª Semana

- [ ]  Mapeamento dos controles físicos para parâmetros do sintetizador
- [ ]  Ajuste da escala e sensibilidade dos controles

### 9ª – 10ª Semana

- [ ]  Integração completa entre hardware e plugin VST
- [ ]  Testes de controle em tempo real dos parâmetros

### 11ª – 12ª Semana

- [ ]  Identificação e correção de problemas de latência
- [ ]  Ajustes de estabilidade e resposta dos controles

### 13ª Semana

- [ ]  Refinamento da interface física (organização, ergonomia)
- [ ]  Ajustes finais na interface gráfica do software

### 14ª Semana

- [ ]  Testes finais do sistema completo
- [ ]  Validação funcional do projeto

### 15ª – 16ª Semana

- [ ]  Elaboração de artigo ou relatório final
- [ ]  Documentação do projeto (código, circuito e funcionamento)
- [ ]  Preparação para apresentação

## Resultados Esperados

- [ ]  Plugin VST funcional com síntese sonora básica
- [ ]  Interface física capaz de controlar parâmetros em tempo real
- [ ]  Comunicação estável entre hardware e software
- [ ]  Protótipo validado e documentado