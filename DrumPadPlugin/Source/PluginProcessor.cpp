#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

DrumPadAudioProcessor::DrumPadAudioProcessor()
    : AudioProcessor(
        BusesProperties()
        .withOutput(
            "Output",
            juce::AudioChannelSet::stereo(),
            true))
{
    formatManager.registerBasicFormats();

    loadEmbeddedSample(0, BinaryData::chat_1_wav, BinaryData::chat_1_wavSize, "Chat 1");
    loadEmbeddedSample(1, BinaryData::chat_2_wav, BinaryData::chat_2_wavSize, "Chat 2");
    loadEmbeddedSample(2, BinaryData::clap_1_wav, BinaryData::clap_1_wavSize, "Clap 1");
    loadEmbeddedSample(3, BinaryData::clap_2_wav, BinaryData::clap_2_wavSize, "Clap 2");
    loadEmbeddedSample(4, BinaryData::crash_wav, BinaryData::crash_wavSize, "Crash");
    loadEmbeddedSample(5, BinaryData::kick_1_wav, BinaryData::kick_1_wavSize, "Kick 1");
    loadEmbeddedSample(6, BinaryData::kick_2_wav, BinaryData::kick_2_wavSize, "Kick 2");
    loadEmbeddedSample(7, BinaryData::ohat_wav, BinaryData::ohat_wavSize, "Open Hat");
    loadEmbeddedSample(8, BinaryData::rim_1_wav, BinaryData::rim_1_wavSize, "Rim 1");
    loadEmbeddedSample(9, BinaryData::rim_2_wav, BinaryData::rim_2_wavSize, "Rim 2");
    loadEmbeddedSample(10, BinaryData::rim_3_wav, BinaryData::rim_3_wavSize, "Rim 3");
    loadEmbeddedSample(11, BinaryData::rim_4_wav, BinaryData::rim_4_wavSize, "Rim 4");
    loadEmbeddedSample(12, BinaryData::rim_5_wav, BinaryData::rim_5_wavSize, "Rim 5");
    loadEmbeddedSample(13, BinaryData::sino_wav, BinaryData::sino_wavSize, "Sino");
    loadEmbeddedSample(14, BinaryData::snare_wav, BinaryData::snare_wavSize, "Snare");
    loadEmbeddedSample(15, BinaryData::tom_wav, BinaryData::tom_wavSize, "Tom");
}

DrumPadAudioProcessor::~DrumPadAudioProcessor()
{
}

void DrumPadAudioProcessor::prepareToPlay(
    double sampleRate,
    int)
{
    currentSampleRate = sampleRate;
}

void DrumPadAudioProcessor::releaseResources()
{
}

bool DrumPadAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    auto mainOut =
        layouts.getMainOutputChannelSet();

    return mainOut
        == juce::AudioChannelSet::mono()
        || mainOut
        == juce::AudioChannelSet::stereo();
}

void DrumPadAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    bool anySoloed = false;

    for (int i = 0; i < NUM_PADS; ++i)
    {
        if (pads[i].soloed)
        {
            anySoloed = true;
            break;
        }
    }

    for (const auto metadata : midiMessages)
    {
        const auto msg =
            metadata.getMessage();

        if (msg.isNoteOn())
        {
            int padIndex =
                msg.getNoteNumber()
                - BASE_MIDI_NOTE;

            if (padIndex >= 0
                && padIndex < NUM_PADS)
            {
                triggerPad(padIndex);
            }
        }
        else if (msg.isController())
        {
            int padIndex =
                msg.getControllerNumber()
                - BASE_MIDI_NOTE;

            if (padIndex >= 0
                && padIndex < NUM_PADS)
            {
                if (msg.getControllerValue() > 0)
                    triggerPad(padIndex);
            }
        }
    }

    juce::ScopedTryLock sl(lock);

    if (!sl.isLocked())
        return;

    int outputChannels =
        buffer.getNumChannels();

    int outputSamples =
        buffer.getNumSamples();

    for (int i = 0; i < NUM_PADS; ++i)
    {
        auto& pad = pads[i];

        if (!pad.isLoaded)
            continue;

        if (pad.playPosition < 0)
            continue;

        int sourceChannels =
            pad.audioData.getNumChannels();

        int sourceSamples =
            pad.audioData.getNumSamples();

        if (sourceChannels <= 0)
        {
            pad.playPosition = -1;
            continue;
        }

        if (sourceSamples <= 0)
        {
            pad.playPosition = -1;
            continue;
        }

        bool shouldPlay =
            !pad.muted
            &&
            (
                !anySoloed
                ||
                pad.soloed
                );

        if (!shouldPlay)
        {
            pad.playPosition = -1;
            continue;
        }

        int samplesAvailable =
            sourceSamples
            - pad.playPosition;

        if (samplesAvailable <= 0)
        {
            pad.playPosition = -1;
            continue;
        }

        int samplesToCopy =
            juce::jmin(
                outputSamples,
                samplesAvailable);

        for (int ch = 0;
            ch < outputChannels;
            ++ch)
        {
            int srcCh =
                ch % sourceChannels;

            buffer.addFrom(
                ch,
                0,
                pad.audioData,
                srcCh,
                pad.playPosition,
                samplesToCopy,
                pad.volume);
        }

        pad.playPosition +=
            samplesToCopy;

        if (pad.playPosition
            >= sourceSamples)
        {
            pad.playPosition = -1;
        }
    }
}

void DrumPadAudioProcessor::loadEmbeddedSample(
    int padIndex,
    const void* data,
    int dataSize,
    const juce::String& name)
{
    if (padIndex < 0
        || padIndex >= NUM_PADS)
        return;

    auto input =
        std::make_unique<juce::MemoryInputStream>(
            data,
            (size_t)dataSize,
            false);

    auto reader =
        std::unique_ptr<juce::AudioFormatReader>(
            formatManager
            .createReaderFor(
                std::move(input)));

    if (reader == nullptr)
        return;

    if (reader->numChannels <= 0)
        return;

    if (reader->lengthInSamples <= 0)
        return;

    juce::ScopedLock sl(lock);

    auto& pad =
        pads[padIndex];

    pad.audioData.setSize(
        (int)reader->numChannels,
        (int)reader->lengthInSamples);

    reader->read(
        &pad.audioData,
        0,
        (int)reader->lengthInSamples,
        0,
        true,
        true);

    pad.sampleName =
        name;

    pad.playPosition =
        -1;

    pad.isLoaded =
        true;
}

void DrumPadAudioProcessor::loadSample(
    int padIndex,
    const juce::File& file)
{
    if (padIndex < 0
        || padIndex >= NUM_PADS)
        return;

    auto reader =
        std::unique_ptr<juce::AudioFormatReader>(
            formatManager
            .createReaderFor(
                file));

    if (reader == nullptr)
        return;

    if (reader->numChannels <= 0)
        return;

    if (reader->lengthInSamples <= 0)
        return;

    juce::ScopedLock sl(lock);

    auto& pad =
        pads[padIndex];

    pad.audioData.setSize(
        (int)reader->numChannels,
        (int)reader->lengthInSamples);

    reader->read(
        &pad.audioData,
        0,
        (int)reader->lengthInSamples,
        0,
        true,
        true);

    pad.sampleName =
        file.getFileNameWithoutExtension();

    pad.playPosition =
        -1;

    pad.isLoaded =
        true;
}

void DrumPadAudioProcessor::triggerPad(
    int padIndex)
{
    if (padIndex < 0
        || padIndex >= NUM_PADS)
        return;

    juce::ScopedLock sl(lock);

    auto& pad =
        pads[padIndex];

    if (!pad.isLoaded)
        return;

    if (pad.audioData.getNumSamples() <= 0)
        return;

    pad.playPosition = 0;
}

void DrumPadAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    juce::XmlElement xml(
        "DrumPadState");

    for (int i = 0;
        i < NUM_PADS;
        ++i)
    {
        auto* padXml =
            xml.createNewChildElement(
                "Pad");

        padXml->setAttribute(
            "index", i);

        padXml->setAttribute(
            "volume",
            pads[i].volume);

        padXml->setAttribute(
            "muted",
            pads[i].muted);

        padXml->setAttribute(
            "soloed",
            pads[i].soloed);
    }

    copyXmlToBinary(
        xml,
        destData);
}

void DrumPadAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    auto xml =
        getXmlFromBinary(
            data,
            sizeInBytes);

    if (xml == nullptr)
        return;

    for (auto* padXml :
        xml->getChildIterator())
    {
        int i =
            padXml->getIntAttribute(
                "index");

        if (i < 0
            || i >= NUM_PADS)
            continue;

        pads[i].volume =
            (float)
            padXml->getDoubleAttribute(
                "volume",
                1.0);

        pads[i].muted =
            padXml->getBoolAttribute(
                "muted",
                false);

        pads[i].soloed =
            padXml->getBoolAttribute(
                "soloed",
                false);
    }
}

juce::AudioProcessorEditor*
DrumPadAudioProcessor::createEditor()
{
    return new
        DrumPadAudioProcessorEditor(
            *this);
}

juce::AudioProcessor*
JUCE_CALLTYPE createPluginFilter()
{
    return new
        DrumPadAudioProcessor();
}