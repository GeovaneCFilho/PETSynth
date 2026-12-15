# PETSynth

**Sintetizador virtual (VST3) com interface física integrada**, desenvolvido em C++ com [JUCE](https://juce.com) como Trilha de Projeto do **PET EEL – UFSC**.

![PETSynth](Renders/PETSynth_3D_v3.jpg)

O projeto tem duas partes:

1. **Software:** um plugin sintetizador VST3 com oscilador, envelope ADSR, filtros e interface gráfica própria.
2. **Hardware:** um controlador físico baseado em microcontrolador, que vai mudar os parâmetros do plugin em tempo real.

---

## Status

| Etapa | Situação |
|---|---|
| Fundamentação (áudio digital, síntese, C++) | ✅ Concluída |
| Plugin VST3: motor de áudio | ✅ Funcional |
| Plugin VST3: interface gráfica | ✅ Fiel ao layout do Figma |
| Hardware controlador | 🔜 Próxima etapa |
| Integração hardware ↔ software | ⏳ Planejada |
| Validação, testes e documentação | ⏳ Planejada |

O cronograma completo está em [`Pesquisa (PETSynth)/Trilha de Projeto (PETSynth).md`](<Pesquisa (PETSynth)/Trilha de Projeto (PETSynth).md>).

---

## Funcionalidades do plugin

- **Oscilador** com 4 formas de onda: senoidal, dente de serra, quadrada e ruído branco
- **Envelope ADSR** aplicado à amplitude
- **Filtros** passa-baixa e passa-alta (1 polo), com corte de 20 Hz a 20 kHz e alavanca que segue a régua do painel
- **Modo mono ou poli** (até 8 vozes) e **portamento**
- **Gain** em dB, de −60 dB (mudo) a 0 dB
- **Estado salvo** na sessão da DAW e em presets

### Interface do plugin

![Interface do PETSynth](Interface/PETSynth.png)

### Detalhes da interface

- Os knobs giram em torno do centro do corpo. A sombra e o brilho ficam fixos, e só o ponteiro gira.
- As alavancas de filtro giram pela base, e a ponta aponta para a frequência real da régua (escala logarítmica entre as marcas).
- Todas as posições foram medidas no fundo de 1200×600 px exportado do Figma.

---

## Estrutura do repositório

```
├── PETSynth/
│   └── plugin/PETSynth/
│       ├── PETSynth.jucer            # Projeto do Projucer
│       ├── Source/                   # Código-fonte (processor + editor)
│       ├── JuceLibraryCode/          # Gerado pelo Projucer (inclui BinaryData com as imagens)
│       └── Builds/VisualStudio2026/  # Solução do Visual Studio
├── Interface/                        # Imagens da UI (fundo, knobs, botões) e mockups
├── Renders/                          # Imagens de apresentação do produto
├── Hardware/                         # Especificação do controlador físico
└── Pesquisa (PETSynth)/              # Material de estudo e trilha do projeto
```

---

## Como compilar (Windows)

**Pré-requisitos:** Visual Studio 2026 com o workload *Desktop development with C++* e JUCE 8.0.12.

1. Abra `PETSynth/plugin/PETSynth/PETSynth.jucer` no **Projucer**.
2. Em *Global Paths*, aponte o caminho dos módulos do JUCE para a sua instalação e salve o projeto (Ctrl+S).
3. Abra `Builds/VisualStudio2026/PETSynth.sln`.
4. Selecione **Release | x64** e clique em **Build → Build Solution**.
5. O plugin é gerado em `Builds/VisualStudio2026/x64/Release/VST3/PETSynth.vst3`. Copie para `C:\Program Files\Common Files\VST3\` ou adicione essa pasta às pastas de plugins da sua DAW.

> Sempre que trocar uma imagem em `Interface/`, salve de novo o `.jucer` no Projucer para que o `BinaryData` seja gerado outra vez.

---

## Hardware (próxima etapa)

A especificação atual está em [`Hardware/PETSynth_Hardware_v2.pdf`](Hardware/PETSynth_Hardware_v2.pdf): um microcontrolador, 4 potenciômetros (Gain, Attack, Release, LPF), 4 botões de forma de onda e uma chave mono/poli, numa carcaça de acrílico cortado a laser.

---

## Autor

**Geovane Caetano Filho**, graduando em Engenharia Elétrica na UFSC e membro do PET EEL.
