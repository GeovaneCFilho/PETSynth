#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Marcas da régua desenhada no painel (espaçadas igualmente na tela).
    // Entre duas marcas vizinhas a frequência varia em escala logarítmica.
    constexpr float cutoffTicks[] = { 20.0f, 200.0f, 500.0f, 1000.0f, 5000.0f, 10000.0f, 20000.0f };
    constexpr int   cutoffSegments = 6;

    juce::NormalisableRange<float> makeCutoffRange()
    {
        // posição normalizada p (0..1) -> frequência
        auto from0To1 = [](float, float, float p)
        {
            const float t = juce::jlimit(0.0f, 1.0f, p) * (float) cutoffSegments; // 0..6
            const int   i = juce::jlimit(0, cutoffSegments - 1, (int) t);         // trecho
            return cutoffTicks[i] * std::pow(cutoffTicks[i + 1] / cutoffTicks[i], t - (float) i);
        };

        // frequência -> posição normalizada (inversa exata da função acima)
        auto to0To1 = [](float, float, float f)
        {
            f = juce::jlimit(cutoffTicks[0], cutoffTicks[cutoffSegments], f);
            int i = 0;
            while (i < cutoffSegments - 1 && f > cutoffTicks[i + 1])
                ++i;
            const float frac = std::log(f / cutoffTicks[i]) / std::log(cutoffTicks[i + 1] / cutoffTicks[i]);
            return ((float) i + frac) / (float) cutoffSegments;
        };

        auto snap = [](float, float, float f)
        {
            return juce::jlimit(cutoffTicks[0], cutoffTicks[cutoffSegments], f);
        };

        return { cutoffTicks[0], cutoffTicks[cutoffSegments], from0To1, to0To1, snap };
    }
}

PETSynthAudioProcessor::PETSynthAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    ),
    treeState(*this, nullptr, "PARAMETERS", createParameterLayout())
#endif
{
    for (int i = 0; i < maxVoices; ++i)
    {
        voices[i].isPlaying = false;
        voices[i].midiNoteNumber = -1;
        voices[i].currentPhase = 0.0;
        voices[i].phaseIncrement = 0.0;
        voices[i].currentFreq = 0.0;
        voices[i].adsrState = AdsrState::Idle;
        voices[i].adsrLevel = 0.0;
    }
}

PETSynthAudioProcessor::~PETSynthAudioProcessor() {}

const juce::String PETSynthAudioProcessor::getName() const { return JucePlugin_Name; }
bool PETSynthAudioProcessor::acceptsMidi() const { return true; }
bool PETSynthAudioProcessor::producesMidi() const { return false; }
bool PETSynthAudioProcessor::isMidiEffect() const { return false; }
double PETSynthAudioProcessor::getTailLengthSeconds() const { return 0.5; }
int PETSynthAudioProcessor::getNumPrograms() { return 1; }
int PETSynthAudioProcessor::getCurrentProgram() { return 0; }
void PETSynthAudioProcessor::setCurrentProgram(int) {}
const juce::String PETSynthAudioProcessor::getProgramName(int) { return {}; }
void PETSynthAudioProcessor::changeProgramName(int, const juce::String&) {}

void PETSynthAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    for (int i = 0; i < maxVoices; ++i)
    {
        voices[i].isPlaying = false;
        voices[i].midiNoteNumber = -1;
        voices[i].currentPhase = 0.0;
        voices[i].phaseIncrement = 0.0;
        voices[i].currentFreq = 0.0;
        voices[i].adsrState = AdsrState::Idle;
        voices[i].adsrLevel = 0.0;
    }

    for (int c = 0; c < 2; ++c)
    {
        lpfState[c] = 0.0;
        hpfState[c] = 0.0;
    }

    currentPortaFreq = 440.0;
}

void PETSynthAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool PETSynthAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}
#endif

void PETSynthAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    double sampleRate = getSampleRate();

    // Lê parâmetros
    bool  isPoly = ((int)treeState.getRawParameterValue("polyMode")->load() == 1);
    // Gain em dB (escala do painel). No mínimo (-60 dB) = silêncio.
    const float gainDb = treeState.getRawParameterValue("gain")->load();
    const float gain = (gainDb <= -59.9f) ? 0.0f : juce::Decibels::decibelsToGain(gainDb);
    int   waveform = (int)treeState.getRawParameterValue("waveform")->load();
    float attack = treeState.getRawParameterValue("attack")->load();
    float decay = treeState.getRawParameterValue("decay")->load();
    float sustain = treeState.getRawParameterValue("sustain")->load();
    float release = treeState.getRawParameterValue("release")->load();
    float lpfCutoff = treeState.getRawParameterValue("lpfCutoff")->load();
    float hpfCutoff = treeState.getRawParameterValue("hpfCutoff")->load();
    bool  portaOn = treeState.getRawParameterValue("portaOn")->load() > 0.5f;
    float portaTime = treeState.getRawParameterValue("portaTime")->load();

    // Coeficientes ADSR
    double attackCoef = (attack > 0.0f) ? std::exp(-1.0 / (sampleRate * attack)) : 0.0;
    double decayCoef = (decay > 0.0f) ? std::exp(-1.0 / (sampleRate * decay)) : 0.0;
    double releaseCoef = (release > 0.0f) ? std::exp(-1.0 / (sampleRate * release)) : 0.0;

    // Coeficientes de filtro
    double lpfCoef = std::exp(-2.0 * juce::MathConstants<double>::pi * lpfCutoff / sampleRate);
    double hpfCoef = std::exp(-2.0 * juce::MathConstants<double>::pi * hpfCutoff / sampleRate);

    // Coeficiente de portamento
    double portaCoef = (portaOn && portaTime > 0.0f)
        ? std::exp(-1.0 / (sampleRate * portaTime))
        : 0.0;

    // Processa MIDI
    for (const auto metadata : midiMessages)
    {
        auto msg = metadata.getMessage();

        if (msg.isNoteOn() && msg.getVelocity() > 0)
        {
            int    noteNumber = msg.getNoteNumber();
            double noteFreq = msg.getMidiNoteInHertz(noteNumber);

            if (isPoly)
            {
                for (int i = 0; i < maxVoices; ++i)
                {
                    if (!voices[i].isPlaying)
                    {
                        voices[i].midiNoteNumber = noteNumber;
                        voices[i].currentFreq = noteFreq;
                        voices[i].phaseIncrement = (2.0 * juce::MathConstants<double>::pi * noteFreq) / sampleRate;
                        voices[i].currentPhase = 0.0;
                        voices[i].isPlaying = true;
                        voices[i].adsrState = AdsrState::Attack;
                        break;
                    }
                }
            }
            else
            {
                if (portaOn && voices[0].isPlaying)
                    currentPortaFreq = voices[0].currentFreq;
                else
                    currentPortaFreq = noteFreq;

                voices[0].midiNoteNumber = noteNumber;
                voices[0].currentFreq = noteFreq;
                voices[0].phaseIncrement = (2.0 * juce::MathConstants<double>::pi * noteFreq) / sampleRate;
                voices[0].isPlaying = true;
                voices[0].adsrState = AdsrState::Attack;
            }
        }
        else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0))
        {
            int noteNumber = msg.getNoteNumber();

            if (isPoly)
            {
                for (int i = 0; i < maxVoices; ++i)
                    if (voices[i].isPlaying && voices[i].midiNoteNumber == noteNumber)
                        voices[i].adsrState = AdsrState::Release;
            }
            else
            {
                if (voices[0].midiNoteNumber == noteNumber)
                    voices[0].adsrState = AdsrState::Release;
            }
        }
    }

    // Gera amostras
    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float sample_out = 0.0f;
        int voiceLimit = isPoly ? maxVoices : 1;

        for (int i = 0; i < voiceLimit; ++i)
        {
            if (voices[i].adsrState == AdsrState::Idle) continue;

            // Portamento (só mono)
            if (!isPoly && portaOn)
            {
                currentPortaFreq = voices[i].currentFreq + portaCoef * (currentPortaFreq - voices[i].currentFreq);
                voices[i].phaseIncrement = (2.0 * juce::MathConstants<double>::pi * currentPortaFreq) / sampleRate;
            }

            // ADSR
            switch (voices[i].adsrState)
            {
            case AdsrState::Attack:
                voices[i].adsrLevel = 1.0 - attackCoef * (1.0 - voices[i].adsrLevel);
                if (voices[i].adsrLevel >= 0.999)
                {
                    voices[i].adsrLevel = 1.0;
                    voices[i].adsrState = AdsrState::Decay;
                }
                break;
            case AdsrState::Decay:
                voices[i].adsrLevel = sustain + decayCoef * (voices[i].adsrLevel - sustain);
                if (voices[i].adsrLevel <= sustain + 0.001)
                {
                    voices[i].adsrLevel = sustain;
                    voices[i].adsrState = AdsrState::Sustain;
                }
                break;
            case AdsrState::Sustain:
                voices[i].adsrLevel = sustain;
                break;
            case AdsrState::Release:
                voices[i].adsrLevel = releaseCoef * voices[i].adsrLevel;
                if (voices[i].adsrLevel < 0.0001)
                {
                    voices[i].adsrLevel = 0.0;
                    voices[i].adsrState = AdsrState::Idle;
                    voices[i].isPlaying = false;
                    voices[i].midiNoteNumber = -1;
                }
                break;
            default: break;
            }

            // Gera sample da voz
            float voice_sample = 0.0f;
            switch (waveform)
            {
            case 0: voice_sample = (float)std::sin(voices[i].currentPhase); break;
            case 1: voice_sample = std::sin(voices[i].currentPhase) >= 0.0f ? 1.0f : -1.0f; break;
            case 2: voice_sample = (float)(voices[i].currentPhase / juce::MathConstants<double>::pi - 1.0); break;
            case 3: voice_sample = random.nextFloat() * 2.0f - 1.0f; break;
            default: voice_sample = 0.0f;
            }

            sample_out += voice_sample * (float)voices[i].adsrLevel;

            voices[i].currentPhase += voices[i].phaseIncrement;
            if (voices[i].currentPhase >= 2.0 * juce::MathConstants<double>::pi)
                voices[i].currentPhase -= 2.0 * juce::MathConstants<double>::pi;
        }

        sample_out *= gain;

        // Aplica filtros e escreve nos canais
        for (int ch = 0; ch < numChannels; ++ch)
        {
            lpfState[ch] = (1.0 - lpfCoef) * sample_out + lpfCoef * lpfState[ch];
            hpfState[ch] = (1.0 - hpfCoef) * lpfState[ch] + hpfCoef * hpfState[ch];
            double filtered = lpfState[ch] - hpfState[ch];
            buffer.setSample(ch, sample, (float)filtered);
        }
    }
}

bool PETSynthAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* PETSynthAudioProcessor::createEditor()
{
    return new PETSynthAudioProcessorEditor(*this);
}

// Salva/restaura todos os parâmetros (sessão da DAW e presets)
void PETSynthAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = treeState.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void PETSynthAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(treeState.state.getType()))
            treeState.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PETSynthAudioProcessor();
}

juce::AudioProcessorValueTreeState::ParameterLayout PETSynthAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Escala do painel: -50 ... -10 dB nas marcas; fim de curso = -60 (mudo) e 0 dB
    layout.add(std::make_unique<juce::AudioParameterFloat>("gain", "Gain",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.01f), -20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("freq", "Frequency", 20.0f, 2000.0f, 440.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("attack", "Attack", 0.001f, 5.0f, 0.01f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("decay", "Decay", 0.001f, 5.0f, 0.1f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("sustain", "Sustain", 0.0f, 1.0f, 0.7f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("release", "Release", 0.001f, 5.0f, 0.3f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("lpfCutoff", "LPF Cutoff", makeCutoffRange(), 20000.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("hpfCutoff", "HPF Cutoff", makeCutoffRange(), 20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("portaTime", "Portamento", 0.0f, 2.0f, 0.1f));
    layout.add(std::make_unique<juce::AudioParameterBool>("portaOn", "Porta On", false));
    layout.add(std::make_unique<juce::AudioParameterChoice>("waveform", "Waveform",
        juce::StringArray("Sine", "Square", "Sawtooth", "White Noise"), 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("polyMode", "Voice Mode",
        juce::StringArray("Monophonic", "Polyphonic"), 0));

    return layout;
}