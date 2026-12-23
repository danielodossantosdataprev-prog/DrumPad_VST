#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

DrumPadAudioProcessor::DrumPadAudioProcessor()
    : AudioProcessor(
        BusesProperties()
        .withOutput(
            "Output",
            juce::AudioChannelSet::stereo(),
            true)),
    apvts(*this, nullptr, "PARAMS", createParameters())
{
    formatManager.registerBasicFormats();

    for (int i = 0; i < NUM_PADS; ++i)
    {
        volumeParams[(size_t)i] = apvts.getRawParameterValue(volumeId(i));
        muteParams[(size_t)i] = apvts.getRawParameterValue(muteId(i));
        soloParams[(size_t)i] = apvts.getRawParameterValue(soloId(i));

        apvts.addParameterListener(triggerId(i), this);
    }

    resetMidiMap();
    midiMapChanged = false;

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

    startTimer(20);
}

DrumPadAudioProcessor::~DrumPadAudioProcessor()
{
    stopTimer();

    for (int i = 0; i < NUM_PADS; ++i)
        apvts.removeParameterListener(triggerId(i), this);
}

juce::AudioProcessorValueTreeState::ParameterLayout
DrumPadAudioProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < NUM_PADS; ++i)
    {
        const auto name = "Pad " + juce::String(i + 1);

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ triggerId(i), 1 }, name + " Tocar", false));

        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ volumeId(i), 1 }, name + " Volume",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ muteId(i), 1 }, name + " Mute", false));

        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ soloId(i), 1 }, name + " Solo", false));
    }

    return layout;
}

// Chamado quando um parametro "Tocar" muda (clique, botao mapeado, automacao).
// Pode vir da thread de audio, entao so usa atomicos.
void DrumPadAudioProcessor::parameterChanged(
    const juce::String& parameterID,
    float newValue)
{
    if (newValue < 0.5f)
        return;

    const int pad = parameterID.getTrailingIntValue() - 1;

    if (pad < 0 || pad >= NUM_PADS)
        return;

    triggerTimes[(size_t)pad] = juce::Time::getMillisecondCounter();
    pendingTriggers[(size_t)pad] = true;
}

// Desliga sozinho o parametro "Tocar" pouco depois do toque. Assim cada
// aperto do botao fisico toca uma vez, mesmo quando o host alterna liga/desliga.
void DrumPadAudioProcessor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();

    for (int i = 0; i < NUM_PADS; ++i)
    {
        auto* param = apvts.getParameter(triggerId(i));

        if (param->getValue() >= 0.5f
            && now - triggerTimes[(size_t)i] >= 100)
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(0.0f);
            param->endChangeGesture();
        }
    }

    // Avisa o host que o projeto tem alteracoes a salvar
    if (midiMapChanged.exchange(false))
        updateHostDisplay(
            ChangeDetails().withNonParameterStateChanged(true));
}

void DrumPadAudioProcessor::clickPad(int padIndex)
{
    if (padIndex < 0
        || padIndex >= NUM_PADS)
        return;

    auto* param = apvts.getParameter(triggerId(padIndex));

    param->beginChangeGesture();

    // Cliques muito rapidos: garante que o valor mude de novo
    if (param->getValue() >= 0.5f)
        param->setValueNotifyingHost(0.0f);

    param->setValueNotifyingHost(1.0f);
    param->endChangeGesture();
}

void DrumPadAudioProcessor::resetMidiMap()
{
    for (int i = 0; i < NUM_PADS; ++i)
    {
        padNotes[(size_t)i] = BASE_MIDI_NOTE + i;
        padCCs[(size_t)i] = BASE_MIDI_NOTE + i;
    }

    midiMapChanged = true;
}

void DrumPadAudioProcessor::learnMidi(
    int padIndex, bool isNote, int number)
{
    auto& used = isNote ? padNotes : padCCs;
    auto& other = isNote ? padCCs : padNotes;

    // Cada nota/CC toca um pad so
    for (auto& n : used)
        if (n == number)
            n = -1;

    used[(size_t)padIndex] = number;
    other[(size_t)padIndex] = -1;

    midiMapChanged = true;
}

void DrumPadAudioProcessor::prepareToPlay(
    double sampleRate,
    int)
{
    currentSampleRate = sampleRate;

    for (auto& t : pendingTriggers)
        t = false;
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
        if (isSoloed(i))
        {
            anySoloed = true;
            break;
        }
    }

    for (const auto metadata : midiMessages)
    {
        const auto msg =
            metadata.getMessage();

        const bool isNote = msg.isNoteOn();

        const bool isCC =
            msg.isController()
            && msg.getControllerValue() > 0;

        if (!isNote && !isCC)
            continue;

        const int number =
            isNote
            ? msg.getNoteNumber()
            : msg.getControllerNumber();

        // Modo MAPEAR MIDI: o primeiro botao apertado vira o do pad
        const int learning = learnPad.exchange(-1);

        if (learning >= 0 && learning < NUM_PADS)
            learnMidi(learning, isNote, number);

        const auto& map = isNote ? padNotes : padCCs;

        for (int i = 0; i < NUM_PADS; ++i)
            if (map[(size_t)i] == number)
                triggerPad(i);
    }

    for (int i = 0; i < NUM_PADS; ++i)
        if (pendingTriggers[(size_t)i].exchange(false))
            triggerPad(i);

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
            !isMuted(i)
            &&
            (
                !anySoloed
                ||
                isSoloed(i)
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
                volumeParams[(size_t)i]->load());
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

    if (auto params = apvts.copyState().createXml())
        xml.addChildElement(params.release());

    for (int i = 0;
        i < NUM_PADS;
        ++i)
    {
        auto* padXml =
            xml.createNewChildElement(
                "Pad");

        padXml->setAttribute("index", i);
        padXml->setAttribute("note", getPadNote(i));
        padXml->setAttribute("cc", getPadCC(i));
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

    if (auto* params = xml->getChildByName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*params));

    for (auto* padXml :
        xml->getChildWithTagNameIterator("Pad"))
    {
        const int i =
            padXml->getIntAttribute(
                "index", -1);

        if (i < 0
            || i >= NUM_PADS)
            continue;

        padNotes[(size_t)i] =
            padXml->getIntAttribute("note", BASE_MIDI_NOTE + i);

        padCCs[(size_t)i] =
            padXml->getIntAttribute("cc", BASE_MIDI_NOTE + i);

        // Projetos salvos na versao antiga, sem parametros
        if (padXml->hasAttribute("volume"))
        {
            auto set = [this](const juce::String& id, float value)
                {
                    apvts.getParameter(id)->setValueNotifyingHost(value);
                };

            set(volumeId(i), (float)padXml->getDoubleAttribute("volume", 1.0));
            set(muteId(i), padXml->getBoolAttribute("muted") ? 1.0f : 0.0f);
            set(soloId(i), padXml->getBoolAttribute("soloed") ? 1.0f : 0.0f);
        }
    }

    // Um "Tocar" salvo ligado nao deve disparar som ao abrir o projeto
    for (int i = 0; i < NUM_PADS; ++i)
    {
        apvts.getParameter(triggerId(i))->setValueNotifyingHost(0.0f);
        pendingTriggers[(size_t)i] = false;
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