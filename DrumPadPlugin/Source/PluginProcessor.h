#pragma once

#include <array>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>


struct DrumPad
{
    juce::AudioBuffer<float> audioData;

    juce::String sampleName = "Empty";

    float volume = 1.0f;

    bool muted = false;

    bool soloed = false;

    int playPosition = -1;

    bool isLoaded = false;
};



class DrumPadAudioProcessor final
    : public juce::AudioProcessor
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



    void loadEmbeddedSample(
        int padIndex,
        const void* data,
        int dataSize,
        const juce::String& name);


    void loadSample(
        int padIndex,
        const juce::File& file);


    void triggerPad(
        int padIndex);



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



    double currentSampleRate = 44100.0;



    juce::AudioFormatManager
        formatManager;



    juce::CriticalSection
        lock;



    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        DrumPadAudioProcessor)
};