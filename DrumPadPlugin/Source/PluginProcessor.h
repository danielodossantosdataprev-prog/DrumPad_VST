#pragma once

#include <array>
#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>


struct DrumPad
{
    juce::AudioBuffer<float> audioData;

    juce::String sampleName = "Empty";

    int playPosition = -1;

    bool isLoaded = false;

    // Som escolhido pelo usuario (vazio = som de fabrica).
    // customData guarda os bytes originais do arquivo, salvos no projeto.
    juce::MemoryBlock customData;

    juce::String customPath;

    bool isCustom() const
    {
        return customPath.isNotEmpty();
    }
};



class DrumPadAudioProcessor final
    : public juce::AudioProcessor,
    private juce::AudioProcessorValueTreeState::Listener,
    private juce::Timer
{
public:

    static constexpr int NUM_PADS = 16;

    static constexpr int BASE_MIDI_NOTE = 36;


    DrumPadAudioProcessor();

    ~DrumPadAudioProcessor() override;



    void prepareToPlay(
        double sampleRate,
        int samplesPerBlock) override;


    void releaseResources() override;


    bool isBusesLayoutSupported(
        const BusesLayout& layouts) const override;


    void processBlock(
        juce::AudioBuffer<float>&,
        juce::MidiBuffer&) override;


    using AudioProcessor::processBlock;



    juce::AudioProcessorEditor*
        createEditor() override;


    bool hasEditor() const override
    {
        return true;
    }


    const juce::String getName()
        const override
    {
        return "Drum Pad Plugin";
    }


    bool acceptsMidi() const override
    {
        return true;
    }


    bool producesMidi() const override
    {
        return false;
    }


    bool isMidiEffect() const override
    {
        return false;
    }


    double getTailLengthSeconds()
        const override
    {
        return 0.0;
    }


    int getNumPrograms() override
    {
        return 1;
    }


    int getCurrentProgram() override
    {
        return 0;
    }


    void setCurrentProgram(int) override
    {
    }


    const juce::String
        getProgramName(int) override
    {
        return {};
    }


    void changeProgramName(
        int,
        const juce::String&) override
    {
    }



    void getStateInformation(
        juce::MemoryBlock& destData) override;


    void setStateInformation(
        const void* data,
        int sizeInBytes) override;



    // Devolve false se o arquivo nao puder ser lido
    bool loadSample(
        int padIndex,
        const juce::File& file);


    void triggerPad(
        int padIndex);


    // Parametros visiveis para o host (Configure / automacao no Ableton).
    // Nao mude os IDs: projetos salvos dependem deles.
    juce::AudioProcessorValueTreeState apvts;

    static juce::String volumeId(int pad)  { return "vol"  + juce::String(pad + 1); }
    static juce::String muteId(int pad)    { return "mute" + juce::String(pad + 1); }
    static juce::String soloId(int pad)    { return "solo" + juce::String(pad + 1); }
    static juce::String triggerId(int pad) { return "trig" + juce::String(pad + 1); }

    bool isMuted(int pad) const  { return muteParams[(size_t)pad]->load() >= 0.5f; }
    bool isSoloed(int pad) const { return soloParams[(size_t)pad]->load() >= 0.5f; }

    // Clique no pad: toca e avisa o host, para o Configure reconhecer o pad
    void clickPad(int padIndex);


    // Mapeamento MIDI interno. -1 = nada mapeado.
    void startMidiLearn(int padIndex) { learnPad = padIndex; }
    void stopMidiLearn()              { learnPad = -1; }
    int  getLearnPad() const          { return learnPad; }
    int  getPadNote(int pad) const    { return padNotes[(size_t)pad]; }
    int  getPadCC(int pad) const      { return padCCs[(size_t)pad]; }
    void resetMidiMap();

    // Conta os toques de cada pad, para a tela acender o pad
    juce::uint32 getHitCount(int pad) const { return hitCounts[(size_t)pad]; }



    DrumPad& getPad(int index)
    {
        jassert(index >= 0 && index < NUM_PADS);

        if (index < 0)
            index = 0;

        if (index >= NUM_PADS)
            index = NUM_PADS - 1;

        return pads[index];
    }



private:

    std::array<
        DrumPad,
        NUM_PADS > pads;


    static juce::AudioProcessorValueTreeState::ParameterLayout
        createParameters();

    void parameterChanged(
        const juce::String& parameterID,
        float newValue) override;

    void timerCallback() override;

    void learnMidi(int padIndex, bool isNote, int number);


    // Arquivos maiores que isso sao salvos so pelo caminho
    static constexpr juce::int64 MAX_EMBEDDED_BYTES = 20 * 1024 * 1024;

    void loadFactorySample(int padIndex);

    bool decodeIntoPad(
        int padIndex,
        const void* data,
        size_t dataSize,
        const juce::String& name);

    void writeCustomSamples(juce::MemoryBlock& destData);

    void readCustomSamples(const void* data, int sizeInBytes);


    std::array<std::atomic<float>*, NUM_PADS> volumeParams{};
    std::array<std::atomic<float>*, NUM_PADS> muteParams{};
    std::array<std::atomic<float>*, NUM_PADS> soloParams{};

    std::array<std::atomic<bool>, NUM_PADS> pendingTriggers{};
    std::array<std::atomic<juce::uint32>, NUM_PADS> triggerTimes{};

    std::array<std::atomic<int>, NUM_PADS> padNotes{};
    std::array<std::atomic<int>, NUM_PADS> padCCs{};

    std::array<std::atomic<juce::uint32>, NUM_PADS> hitCounts{};

    std::atomic<int> learnPad{ -1 };
    std::atomic<bool> extraStateChanged{ false };



    double currentSampleRate = 44100.0;



    juce::AudioFormatManager
        formatManager;



    juce::CriticalSection
        lock;

    // Protege customData/customPath (nunca usado na thread de audio)
    juce::CriticalSection
        customLock;



    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        DrumPadAudioProcessor)
};