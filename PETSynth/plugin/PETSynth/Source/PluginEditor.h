#pragma once

#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"

// 1. Botões de LED (Opacidade 25% quando desativados para manter o contorno visível)
class FigmaImageButton : public juce::Button
{
public:
    FigmaImageButton(const void* imageData, int imageSize) : juce::Button("")
    {
        img = juce::ImageCache::getFromMemory(imageData, imageSize);
    }

    void paintButton(juce::Graphics& g, bool, bool) override
    {
        if (img.isValid())
        {
            g.setOpacity(getToggleState() ? 1.0f : 0.25f);
            g.drawImageWithin(img, 0, 0, getWidth(), getHeight(), juce::RectanglePlacement::centred);
        }
    }

private:
    juce::Image img;
};

// 2. Knob redondo (petsynth_knob_preto.png)
//    - Camada fixa: corpo + brilho da borda + sombra (NÃO gira, a luz não muda de lugar)
//    - Camada móvel: só o ponteiro branco, desenhado em vetor no ângulo do parâmetro
//    - Eixo = centro do CORPO do knob (83, 83 px na imagem), não o centro da imagem (95.5)
class FigmaKnob : public juce::Slider
{
public:
    FigmaKnob();

    // centreInParent: centro do corpo do knob em coordenadas do editor (px do Figma)
    // scale: 1.0 = tamanho original da imagem (corpo com 116 px de diâmetro)
    void place(juce::Point<float> centreInParent, float scale);

    void paint(juce::Graphics&) override;
    bool hitTest(int x, int y) override;

private:
    static juce::Image makeBaseImage();

    juce::Image base;
    juce::Point<float> centre;
    float scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FigmaKnob)
};

// 3. Alavanca dos filtros (petsynth_knob_filters.png)
//    - Gira em torno da BASE da alavanca (28, 68 px na imagem)
//    - A ponta aponta para as marcas da régua (20 Hz ... 20 kHz) do fundo
//    - Sombra recalculada a cada ângulo (direção da luz fixa)
class FigmaLever : public juce::Slider
{
public:
    FigmaLever();

    // pivotInParent: ponto de giro em coordenadas do editor
    void place(juce::Point<float> pivotInParent, float scale);

    void paint(juce::Graphics&) override;
    bool hitTest(int x, int y) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    float angleForProportion(float proportion) const;

    juce::Image body;   // alavanca sem a sombra embutida
    juce::Path outline; // contorno da alavanca (para gerar a sombra)
    std::array<float, 7> tickAngles{};

    juce::Point<float> pivot;
    float scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FigmaLever)
};

class PETSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    PETSynthAudioProcessorEditor(PETSynthAudioProcessor&);
    ~PETSynthAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;
    void updateWaveButtons(int selectedIndex);

private:
    PETSynthAudioProcessor& audioProcessor;

    juce::Image background;

    FigmaImageButton sineButton{ BinaryData::petsynth_botao_amarelo_png, BinaryData::petsynth_botao_amarelo_pngSize };
    FigmaImageButton squareButton{ BinaryData::petsynth_botao_amarelo_png, BinaryData::petsynth_botao_amarelo_pngSize };
    FigmaImageButton sawtoothButton{ BinaryData::petsynth_botao_amarelo_png, BinaryData::petsynth_botao_amarelo_pngSize };
    FigmaImageButton noiseButton{ BinaryData::petsynth_botao_amarelo_png, BinaryData::petsynth_botao_amarelo_pngSize };
    juce::ComboBox waveformSelector; // invisível: ponte entre os LEDs e o parâmetro "waveform"

    FigmaKnob attackSlider, decaySlider, sustainSlider, releaseSlider;
    FigmaLever lpfSlider, hpfSlider;
    FigmaKnob gainSlider;
    FigmaKnob portaSlider;

    FigmaImageButton portaButton{ BinaryData::petsynth_botao_amarelo_png, BinaryData::petsynth_botao_amarelo_pngSize };
    FigmaImageButton polyButton{ BinaryData::petsynth_botao_vermelho_png, BinaryData::petsynth_botao_vermelho_pngSize };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sustainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lpfAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpfAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> portaAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveformAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> portaOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> polyModeAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PETSynthAudioProcessorEditor)
};
