#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

struct FactorySample
{
    const char* data;
    int size;
    const char* name;
};

static const FactorySample factorySamples[] =
{
    { BinaryData::chat_1_wav, BinaryData::chat_1_wavSize, "Chat 1" },
    { BinaryData::chat_2_wav, BinaryData::chat_2_wavSize, "Chat 2" },
    { BinaryData::clap_1_wav, BinaryData::clap_1_wavSize, "Clap 1" },
    { BinaryData::clap_2_wav, BinaryData::clap_2_wavSize, "Clap 2" },
    { BinaryData::crash_wav, BinaryData::crash_wavSize, "Crash" },
    { BinaryData::kick_1_wav, BinaryData::kick_1_wavSize, "Kick 1" },
    { BinaryData::kick_2_wav, BinaryData::kick_2_wavSize, "Kick 2" },
    { BinaryData::ohat_wav, BinaryData::ohat_wavSize, "Open Hat" },
    { BinaryData::rim_1_wav, BinaryData::rim_1_wavSize, "Rim 1" },
    { BinaryData::rim_2_wav, BinaryData::rim_2_wavSize, "Rim 2" },
    { BinaryData::rim_3_wav, BinaryData::rim_3_wavSize, "Rim 3" },
    { BinaryData::rim_4_wav, BinaryData::rim_4_wavSize, "Rim 4" },
    { BinaryData::rim_5_wav, BinaryData::rim_5_wavSize, "Rim 5" },
    { BinaryData::sino_wav, BinaryData::sino_wavSize, "Sino" },
    { BinaryData::snare_wav, BinaryData::snare_wavSize, "Snare" },
    { BinaryData::tom_wav, BinaryData::tom_wavSize, "Tom" },
};

static_assert(
    std::size(factorySamples) == DrumPadAudioProcessor::NUM_PADS,
    "Precisa haver um som de fabrica por pad");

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
    extraStateChanged = false;

    for (int i = 0; i < NUM_PADS; ++i)
        loadFactorySample(i);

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
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([](float v, int)
                    { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; })
                .withValueFromStringFunction([](const juce::String& t)
                    { return t.getFloatValue() / 100.0f; })));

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
    if (extraStateChanged.exchange(false))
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

    extraStateChanged = true;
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

    extraStateChanged = true;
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

bool DrumPadAudioProcessor::decodeIntoPad(
    int padIndex,
    const void* data,
    size_t dataSize,
    const juce::String& name)
{
    auto reader =
        std::unique_ptr<juce::AudioFormatReader>(
            formatManager.createReaderFor(
                std::make_unique<juce::MemoryInputStream>(
                    data, dataSize, false)));

    if (reader == nullptr
        || reader->numChannels <= 0
        || reader->lengthInSamples <= 0)
        return false;

    // Decodifica fora do lock, para nao interromper o audio
    juce::AudioBuffer<float> decoded(
        (int)reader->numChannels,
        (int)reader->lengthInSamples);

    if (!reader->read(
        &decoded,
        0,
        (int)reader->lengthInSamples,
        0,
        true,
        true))
        return false;

    const juce::ScopedLock sl(lock);

    auto& pad = pads[(size_t)padIndex];

    std::swap(pad.audioData, decoded);
    pad.sampleName = name;
    pad.playPosition = -1;
    pad.isLoaded = true;

    return true;
}

void DrumPadAudioProcessor::loadFactorySample(int padIndex)
{
    const auto& sample = factorySamples[padIndex];

    decodeIntoPad(
        padIndex,
        sample.data,
        (size_t)sample.size,
        sample.name);

    const juce::ScopedLock sl(customLock);

    pads[(size_t)padIndex].customData.reset();
    pads[(size_t)padIndex].customPath.clear();
}

bool DrumPadAudioProcessor::loadSample(
    int padIndex,
    const juce::File& file)
{
    if (padIndex < 0
        || padIndex >= NUM_PADS)
        return false;

    juce::MemoryBlock bytes;

    if (!file.loadFileAsData(bytes))
        return false;

    if (!decodeIntoPad(
        padIndex,
        bytes.getData(),
        bytes.getSize(),
        file.getFileNameWithoutExtension()))
        return false;

    if ((juce::int64)bytes.getSize() > MAX_EMBEDDED_BYTES)
        bytes.reset();

    {
        const juce::ScopedLock sl(customLock);

        auto& pad = pads[(size_t)padIndex];

        pad.customData = std::move(bytes);
        pad.customPath = file.getFullPathName();
    }

    extraStateChanged = true;

    return true;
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

    ++hitCounts[(size_t)padIndex];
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

    writeCustomSamples(destData);
}

// Os sons trocados vao depois do XML, em binario:
// marca, quantidade e, para cada pad, indice, nome, caminho, tamanho e bytes.
static constexpr int customSamplesMagic = 0x44505331; // "DPS1"

void DrumPadAudioProcessor::writeCustomSamples(
    juce::MemoryBlock& destData)
{
    const juce::ScopedLock sl(customLock);

    int count = 0;

    for (const auto& pad : pads)
        if (pad.isCustom())
            ++count;

    juce::MemoryOutputStream out(destData, true);

    out.writeInt(customSamplesMagic);
    out.writeInt(count);

    for (int i = 0; i < NUM_PADS; ++i)
    {
        const auto& pad = pads[(size_t)i];

        if (!pad.isCustom())
            continue;

        out.writeInt(i);
        out.writeString(pad.sampleName);
        out.writeString(pad.customPath);
        out.writeInt((int)pad.customData.getSize());
        out.write(pad.customData.getData(), pad.customData.getSize());
    }
}

void DrumPadAudioProcessor::readCustomSamples(
    const void* data,
    int sizeInBytes)
{
    std::array<bool, NUM_PADS> restored{};

    juce::MemoryInputStream in(data, (size_t)sizeInBytes, false);

    // Cabecalho do copyXmlToBinary: marca, tamanho do texto, texto e um zero
    in.readInt();
    const auto xmlLength = (juce::int64)in.readInt();
    const auto start = 8 + xmlLength + 1;

    if (xmlLength >= 0
        && start + 8 <= sizeInBytes
        && in.setPosition(start)
        && in.readInt() == customSamplesMagic)
    {
        const int count = in.readInt();

        for (int n = 0; n < count && !in.isExhausted(); ++n)
        {
            const int i = in.readInt();
            const auto name = in.readString();
            const auto path = in.readString();
            const int size = in.readInt();

            if (i < 0 || i >= NUM_PADS
                || size < 0 || size > in.getNumBytesRemaining())
                break;

            juce::MemoryBlock bytes;
            in.readIntoMemoryBlock(bytes, size);

            auto& pad = pads[(size_t)i];

            // Mesmo som que ja esta carregado (ex.: desfazer no Live)
            if (path == pad.customPath
                && bytes == pad.customData)
            {
                restored[(size_t)i] = true;
                continue;
            }

            // Arquivo grande, salvo so pelo caminho
            juce::MemoryBlock fromDisk;

            if (size == 0
                && juce::File::isAbsolutePath(path))
                juce::File(path).loadFileAsData(fromDisk);

            const auto& audio = size > 0 ? bytes : fromDisk;

            const bool ok = decodeIntoPad(
                i, audio.getData(), audio.getSize(), name);

            if (!ok)
            {
                // Sem o arquivo: deixa o pad mudo em vez de tocar outro som,
                // e mantem o caminho para nao perder a referencia ao salvar
                const juce::ScopedLock sl(lock);

                pad.isLoaded = false;
                pad.playPosition = -1;
                pad.sampleName = name;
            }

            const juce::ScopedLock sl(customLock);

            pad.customData = std::move(bytes);
            pad.customPath = path;
            restored[(size_t)i] = true;
        }
    }

    // Pads sem som salvo voltam ao de fabrica
    for (int i = 0; i < NUM_PADS; ++i)
        if (!restored[(size_t)i] && pads[(size_t)i].isCustom())
            loadFactorySample(i);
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

    readCustomSamples(data, sizeInBytes);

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