#pragma once

#include <JuceHeader.h>
#include <array>

class PETSynthAudioProcessor : public juce::AudioProcessor
{
public:
    PETSynthAudioProcessor();
    ~PETSynthAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState treeState;

private:
    enum { maxVoices = 8 };

    // Estados do envelope ADSR por voz
    enum class AdsrState { Idle, Attack, Decay, Sustain, Release };

    struct SynthVoice
    {
        int    midiNoteNumber = -1;
        double currentPhase = 0.0;
        double phaseIncrement = 0.0;
        double currentFreq = 0.0; // frequência atual (para portamento)
        bool   isPlaying = false;

        // ADSR
        AdsrState adsrState = AdsrState::Idle;
        double    adsrLevel = 0.0;
    };

    std::array<SynthVoice, maxVoices> voices;

    double frequency = 440.0;
    bool   isPlaying = false;
    juce::Random random;

    // Filtros (um par por canal: L e R)
    double lpfState[2] = { 0.0, 0.0 };
    double hpfState[2] = { 0.0, 0.0 };

    // Portamento
    double currentPortaFreq = 440.0; // frequência interpolada atual (mono)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PETSynthAudioProcessor)
};