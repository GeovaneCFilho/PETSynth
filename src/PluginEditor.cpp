#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Medidas tiradas das imagens (em px da própria imagem, coordenadas contínuas:
// o pixel de índice i ocupa o intervalo [i, i+1]).
namespace KnobGeom
{
    // petsynth_knob_preto.png (191 x 191)
    constexpr float pivotX = 83.0f;        // centro do corpo (não o centro da imagem, 95.5)
    constexpr float pivotY = 83.0f;
    constexpr float bodyRadius = 58.0f;    // corpo sólido: 116 px de diâmetro
    constexpr float shadowReach = 85.0f;   // sombra vai até ~83 px do centro (canto inferior direito)

    // Ponteiro branco embutido na imagem (é apagado da camada fixa e redesenhado em vetor)
    constexpr float pointerRestDeg = 41.85f; // direção na imagem (0° = direita, sentido horário)
    constexpr float pointerInner = 37.6f;
    constexpr float pointerOuter = 58.0f;
    constexpr float pointerWidth = 2.6f;
}

namespace LeverGeom
{
    // petsynth_knob_filters.png (165 x 124)
    constexpr float pivotX = 28.0f;        // meio da base da alavanca
    constexpr float pivotY = 68.0f;
    constexpr float tipX = 123.5f;         // ponta
    constexpr float tipY = 22.5f;
    constexpr float length = 106.0f;

    // Contorno da alavanca (para a sombra)
    constexpr float outline[][2] = {
        { 124.5f, 22.5f }, { 122.5f, 20.5f }, { 117.5f, 20.5f }, { 67.5f, 30.5f }, { 21.5f, 52.5f },
        { 20.5f, 57.5f },  { 31.5f, 80.5f },  { 36.5f, 82.5f },  { 84.5f, 59.5f },  { 121.5f, 28.5f }
    };

    // Início de cada marca da régua (20 Hz ... 20 kHz) medido no fundo,
    // relativo ao ponto de giro da alavanca, em px do painel
    constexpr float tickDX[] = { 64.5f, 102.0f, 105.5f, 116.5f, 105.5f, 102.0f, 64.5f };
    constexpr float tickDY[] = { -78.0f, -53.0f, -27.0f, 0.0f, 26.75f, 52.75f, 77.75f };
}

static void setupRotary(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    // 1.25π = marca inferior esquerda, 2.75π = marca inferior direita (0 = para cima, sentido horário)
    s.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                          juce::MathConstants<float>::pi * 2.75f, true);
}

//==============================================================================
// FigmaKnob
FigmaKnob::FigmaKnob()
{
    setupRotary(*this);
    base = makeBaseImage();
}

juce::Image FigmaKnob::makeBaseImage()
{
    using namespace KnobGeom;

    auto src = juce::ImageCache::getFromMemory(BinaryData::petsynth_knob_preto_png,
                                               BinaryData::petsynth_knob_preto_pngSize);
    if (! src.isValid())
        return {};

    auto img = src.convertedToFormat(juce::Image::ARGB).createCopy();
    auto ref = img.createCopy();

    juce::Image::BitmapData rd(ref, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData wd(img, juce::Image::BitmapData::readWrite);

    const float a0 = juce::degreesToRadians(pointerRestDeg);
    const float ca = std::cos(a0), sa = std::sin(a0);

    // Lê um pixel no sistema (ao longo do ponteiro, perpendicular ao ponteiro)
    auto sample = [&](float along, float off)
    {
        const int sx = juce::roundToInt(pivotX + along * ca - off * sa - 0.5f);
        const int sy = juce::roundToInt(pivotY + along * sa + off * ca - 0.5f);
        return rd.getPixelColour(juce::jlimit(0, ref.getWidth() - 1, sx),
                                 juce::jlimit(0, ref.getHeight() - 1, sy));
    };

    // Apaga o ponteiro original: cada pixel do traço recebe a média dos
    // pixels logo ao lado (4 px para cada lado, fora do traço)
    for (int y = 0; y < img.getHeight(); ++y)
    {
        for (int x = 0; x < img.getWidth(); ++x)
        {
            const float dx = (float) x + 0.5f - pivotX;
            const float dy = (float) y + 0.5f - pivotY;
            const float along = dx * ca + dy * sa;
            const float off = -dx * sa + dy * ca;

            if (along >= 34.0f && along <= 62.0f && std::abs(off) <= 2.6f)
                wd.setPixelColour(x, y, sample(along, 4.0f).interpolatedWith(sample(along, -4.0f), 0.5f));
        }
    }

    return img;
}

void FigmaKnob::place(juce::Point<float> centreInParent, float newScale)
{
    centre = centreInParent;
    scale = newScale;

    // A caixa precisa conter a sombra inteira, senão o JUCE corta o desenho
    const float half = KnobGeom::shadowReach * scale;
    setBounds(juce::Rectangle<float>(centre.x - half, centre.y - half, 2.0f * half, 2.0f * half)
                  .getSmallestIntegerContainer());
    repaint();
}

void FigmaKnob::paint(juce::Graphics& g)
{
    using namespace KnobGeom;

    const auto c = centre - getPosition().toFloat(); // centro em coordenadas locais

    // Camada fixa: leva o centro do corpo (83, 83) para c, sem girar
    if (base.isValid())
        g.drawImageTransformed(base,
            juce::AffineTransform::translation(-pivotX, -pivotY).scaled(scale).translated(c),
            false);

    // Ponteiro: ângulo linear no valor normalizado (0 = para cima, sentido horário)
    const float p = (float) valueToProportionOfLength(getValue());
    const auto rp = getRotaryParameters();
    const float angle = rp.startAngleRadians + p * (rp.endAngleRadians - rp.startAngleRadians);
    const juce::Point<float> dir(std::sin(angle), -std::cos(angle));

    juce::Path pointer;
    pointer.startNewSubPath(c + dir * (pointerInner * scale));
    pointer.lineTo(c + dir * (pointerOuter * scale));

    g.setColour(juce::Colours::white);
    g.strokePath(pointer, juce::PathStrokeType(juce::jmax(1.0f, pointerWidth * scale),
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::butt));
}

bool FigmaKnob::hitTest(int x, int y)
{
    // Só o corpo do knob responde ao mouse (a sombra não)
    const auto c = centre - getPosition().toFloat();
    return c.getDistanceFrom({ (float) x, (float) y }) <= KnobGeom::bodyRadius * scale * 1.1f;
}

//==============================================================================
// FigmaLever
FigmaLever::FigmaLever()
{
    setupRotary(*this);

    // Corpo sem a sombra embutida: remapeia o alfa (sombra da imagem tem alfa <= ~60/255)
    auto src = juce::ImageCache::getFromMemory(BinaryData::petsynth_knob_filters_png,
                                               BinaryData::petsynth_knob_filters_pngSize);
    if (src.isValid())
    {
        body = src.convertedToFormat(juce::Image::ARGB).createCopy();
        juce::Image::BitmapData bd(body, juce::Image::BitmapData::readWrite);
        const float cut = 60.0f / 255.0f;

        for (int y = 0; y < body.getHeight(); ++y)
            for (int x = 0; x < body.getWidth(); ++x)
            {
                const auto col = bd.getPixelColour(x, y);
                const float a = juce::jlimit(0.0f, 1.0f, (col.getFloatAlpha() - cut) / (1.0f - cut));
                bd.setPixelColour(x, y, col.withAlpha(a));
            }
    }

    outline.startNewSubPath(LeverGeom::outline[0][0], LeverGeom::outline[0][1]);
    for (size_t i = 1; i < std::size(LeverGeom::outline); ++i)
        outline.lineTo(LeverGeom::outline[i][0], LeverGeom::outline[i][1]);
    outline.closeSubPath();

    for (size_t i = 0; i < tickAngles.size(); ++i)
        tickAngles[i] = std::atan2(LeverGeom::tickDY[i], LeverGeom::tickDX[i]);
}

float FigmaLever::angleForProportion(float proportion) const
{
    // 7 marcas = 6 trechos. O parâmetro de cutoff usa o mesmo mapeamento
    // (PluginProcessor.cpp), então a ponta sempre aponta para a frequência real.
    const float t = juce::jlimit(0.0f, 1.0f, proportion) * 6.0f;
    const int i = juce::jlimit(0, 5, (int) t);
    const float frac = t - (float) i;
    return tickAngles[(size_t) i] + (tickAngles[(size_t) i + 1] - tickAngles[(size_t) i]) * frac;
}

void FigmaLever::place(juce::Point<float> pivotInParent, float newScale)
{
    pivot = pivotInParent;
    scale = newScale;

    // Alcance = comprimento da alavanca + folga para sombra (offset + desfoque)
    const float reach = LeverGeom::length * scale + 24.0f;
    setBounds(juce::Rectangle<float>(pivot.x - 50.0f, pivot.y - reach, 50.0f + reach, 2.0f * reach)
                  .getSmallestIntegerContainer());
    repaint();
}

void FigmaLever::paint(juce::Graphics& g)
{
    using namespace LeverGeom;

    const auto pv = pivot - getPosition().toFloat();
    const float axis = std::atan2(tipY - pivotY, tipX - pivotX); // inclinação já desenhada na imagem
    const float target = angleForProportion((float) valueToProportionOfLength(getValue()));

    // 1. leva a base para a origem  2. desfaz a inclinação original e aplica o alvo
    // 3. escala  4. leva a base para o ponto de giro no painel
    const auto t = juce::AffineTransform::translation(-pivotX, -pivotY)
                       .rotated(target - axis)
                       .scaled(scale)
                       .translated(pv);

    // Sombra num escopo próprio: DropShadow chama g.setColour(preto 40%) e não desfaz.
    // Sem o escopo, a alavanca herdava essa opacidade e ficava 40% transparente.
    {
        juce::Graphics::ScopedSaveState state(g);
        juce::Path shadowPath(outline);
        shadowPath.applyTransform(t);
        juce::DropShadow(juce::Colours::black.withAlpha(0.4f), 14, { 5, 7 }).drawForPath(g, shadowPath);
    }

    if (body.isValid())
    {
        g.setOpacity(1.0f); // garante corpo 100% opaco
        g.drawImageTransformed(body, t, false);
    }
}

bool FigmaLever::hitTest(int x, int y)
{
    const auto d = juce::Point<float>((float) x, (float) y) - (pivot - getPosition().toFloat());
    return d.x >= -30.0f * scale && d.getDistanceFromOrigin() <= 110.0f * scale;
}

void FigmaLever::mouseDrag(const juce::MouseEvent& e)
{
    // 20 Hz fica em cima: arrastar para baixo deve levar a alavanca para baixo
    // (frequência maior). Espelha o movimento vertical em relação ao clique.
    auto pos = e.position;
    pos.y = 2.0f * e.mouseDownPosition.y - pos.y;
    juce::Slider::mouseDrag(e.withNewPosition(pos));
}

//==============================================================================
// Editor
PETSynthAudioProcessorEditor::PETSynthAudioProcessorEditor(PETSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    background = juce::ImageCache::getFromMemory(BinaryData::petsynth_fundo_texto_png,
                                                 BinaryData::petsynth_fundo_texto_pngSize);

    // === OSCILADOR ===
    // O estado dos LEDs é controlado por updateWaveButtons, não pelo clique
    for (auto* b : { &sineButton, &squareButton, &sawtoothButton, &noiseButton })
    {
        b->setClickingTogglesState(false);
        addAndMakeVisible(b);
    }

    sineButton.onClick     = [this] { waveformSelector.setSelectedId(1); updateWaveButtons(0); };
    squareButton.onClick   = [this] { waveformSelector.setSelectedId(2); updateWaveButtons(1); };
    sawtoothButton.onClick = [this] { waveformSelector.setSelectedId(3); updateWaveButtons(2); };
    noiseButton.onClick    = [this] { waveformSelector.setSelectedId(4); updateWaveButtons(3); };

    waveformSelector.addItem("Sine", 1);
    waveformSelector.addItem("Square", 2);
    waveformSelector.addItem("Sawtooth", 3);
    waveformSelector.addItem("White Noise", 4);

    // Quando o parâmetro muda por fora (automação, preset, sessão salva), os LEDs acompanham
    waveformSelector.onChange = [this] { updateWaveButtons(waveformSelector.getSelectedId() - 1); };

    // === KNOBS E ALAVANCAS ===
    for (auto* s : { &attackSlider, &decaySlider, &sustainSlider, &releaseSlider, &gainSlider, &portaSlider })
        addAndMakeVisible(s);

    addAndMakeVisible(lpfSlider);
    addAndMakeVisible(hpfSlider);

    // === BOTÕES INFERIORES ===
    portaButton.setClickingTogglesState(true);
    addAndMakeVisible(portaButton);

    polyButton.setClickingTogglesState(true);
    addAndMakeVisible(polyButton);

    // === ATTACHMENTS ===
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    auto& ts = audioProcessor.treeState;

    gainAttachment     = std::make_unique<SA>(ts, "gain", gainSlider);
    attackAttachment   = std::make_unique<SA>(ts, "attack", attackSlider);
    decayAttachment    = std::make_unique<SA>(ts, "decay", decaySlider);
    sustainAttachment  = std::make_unique<SA>(ts, "sustain", sustainSlider);
    releaseAttachment  = std::make_unique<SA>(ts, "release", releaseSlider);
    lpfAttachment      = std::make_unique<SA>(ts, "lpfCutoff", lpfSlider);
    hpfAttachment      = std::make_unique<SA>(ts, "hpfCutoff", hpfSlider);
    portaAttachment    = std::make_unique<SA>(ts, "portaTime", portaSlider);
    waveformAttachment = std::make_unique<CA>(ts, "waveform", waveformSelector);
    portaOnAttachment  = std::make_unique<BA>(ts, "portaOn", portaButton);
    polyModeAttachment = std::make_unique<BA>(ts, "polyMode", polyButton);

    // Estado inicial vem do parâmetro (não mais fixo em "sine")
    updateWaveButtons(waveformSelector.getSelectedId() - 1);

    setSize(1200, 600); // mesmo tamanho de petsynth_fundo_texto.png
}

void PETSynthAudioProcessorEditor::updateWaveButtons(int selectedIndex)
{
    sineButton.setToggleState(selectedIndex == 0, juce::dontSendNotification);
    squareButton.setToggleState(selectedIndex == 1, juce::dontSendNotification);
    sawtoothButton.setToggleState(selectedIndex == 2, juce::dontSendNotification);
    noiseButton.setToggleState(selectedIndex == 3, juce::dontSendNotification);
}

void PETSynthAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    if (background.isValid())
        g.drawImage(background, getLocalBounds().toFloat());
}

void PETSynthAudioProcessorEditor::resized()
{
    // Todas as posições foram medidas no fundo (1200 x 600) e conferidas contra o mockup do Figma.
    // Knobs e alavancas recebem o CENTRO/EIXO; a caixa é calculada pela própria classe.

    // === ENVELOPE (ADSR) === corpo com ~38 px de diâmetro
    const float envY = 180.0f;
    const float envScale = 0.33f;
    attackSlider.place({ 83.0f, envY }, envScale);
    decaySlider.place({ 216.0f, envY }, envScale);
    sustainSlider.place({ 349.0f, envY }, envScale);
    releaseSlider.place({ 482.0f, envY }, envScale);

    // === FILTROS === eixo no meio da régua (linha do 1 kHz)
    lpfSlider.place({ 60.5f, 328.5f }, 0.95f);
    hpfSlider.place({ 312.5f, 328.5f }, 0.95f);

    // === GAIN === corpo com 116 px (escala 1:1 da imagem)
    gainSlider.place({ 1022.5f, 294.0f }, 1.0f);

    // === OSCILADOR (LEDs) === à esquerda dos textos "sine / saw / square / white noise"
    const int ledX = 724, ledSize = 22;
    sineButton.setBounds(ledX, 169, ledSize, ledSize);
    sawtoothButton.setBounds(ledX, 239, ledSize, ledSize);
    squareButton.setBounds(ledX, 307, ledSize, ledSize);
    noiseButton.setBounds(ledX, 377, ledSize, ledSize);

    // === LINHA INFERIOR === (antes em y = 610, fora da janela de 600 px)
    portaSlider.place({ 83.0f, 506.0f }, envScale);
    portaButton.setBounds(154, 493, ledSize, ledSize); // amarelo
    polyButton.setBounds(196, 493, ledSize, ledSize);  // vermelho
}
