

#include "PluginEditor.h"

static constexpr int kNumPads = 16;

// função auxiliar de segurança
static bool isValidPadIndex(int index)
{
    return index >= 0 && index < kNumPads;
}

DrumPadAudioProcessorEditor::DrumPadAudioProcessorEditor(DrumPadAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    selectedPad = 0;

    for (int i = 0; i < kNumPads; ++i)
    {
        auto& pad = processorRef.getPad(i);

        padButtons[i] = std::make_unique<PadButton>(
            i,
            pad.sampleName
        );

        padButtons[i]->onTrigger = [this, i]()
            {
                if (!isValidPadIndex(i))
                    return;

                processorRef.triggerPad(i);
                selectPad(i);
            };

        padButtons[i]->onRightClick = [this, i]()
            {
                if (!isValidPadIndex(i))
                    return;

                selectPad(i);
                loadSampleForPad(i);
            };

        addAndMakeVisible(*padButtons[i]);
    }

    selectedPadLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    selectedPadLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    selectedPadLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(selectedPadLabel);

    volumeLabel.setText("Volume", juce::dontSendNotification);
    volumeLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    volumeLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(volumeLabel);

    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(1.0);
    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 20);
    volumeSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff2a7fff));

    volumeSlider.onValueChange = [this]()
        {
            if (!isValidPadIndex(selectedPad))
                return;

            processorRef.getPad(selectedPad).volume =
                (float)volumeSlider.getValue();
        };

    addAndMakeVisible(volumeSlider);

    muteButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff3a3a3a));

    muteButton.setColour(
        juce::TextButton::buttonOnColourId,
        juce::Colour(0xffcc0000));

    muteButton.setClickingTogglesState(true);

    muteButton.onClick = [this]()
        {
            if (!isValidPadIndex(selectedPad))
                return;

            auto& pad = processorRef.getPad(selectedPad);

            pad.muted = muteButton.getToggleState();

            if (padButtons[selectedPad] != nullptr)
                padButtons[selectedPad]->setMuted(pad.muted);
        };

    addAndMakeVisible(muteButton);

    soloButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff3a3a3a));

    soloButton.setColour(
        juce::TextButton::buttonOnColourId,
        juce::Colour(0xffffaa00));

    soloButton.setClickingTogglesState(true);

    soloButton.onClick = [this]()
        {
            if (!isValidPadIndex(selectedPad))
                return;

            auto& pad = processorRef.getPad(selectedPad);

            pad.soloed = soloButton.getToggleState();

            if (padButtons[selectedPad] != nullptr)
                padButtons[selectedPad]->setSoloed(pad.soloed);
        };

    addAndMakeVisible(soloButton);

    loadButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff2a5a2a));

    loadButton.setColour(
        juce::TextButton::textColourOffId,
        juce::Colours::lightgreen);

    loadButton.onClick = [this]()
        {
            if (!isValidPadIndex(selectedPad))
                return;

            loadSampleForPad(selectedPad);
        };

    addAndMakeVisible(loadButton);

    selectPad(0);

    // Precisa vir depois de criar os pads: setSize() chama resized(),
    // que so posiciona os componentes que ja existem.
    setSize(620, 520);

    startTimer(80);
}

DrumPadAudioProcessorEditor::~DrumPadAudioProcessorEditor()
{
    stopTimer();
}

void DrumPadAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1a1a1a));

    g.setColour(juce::Colour(0xff2a7fff));
    g.setFont(juce::Font(20.0f, juce::Font::bold));

    g.drawText(
        "DRUM PAD",
        0,
        10,
        getWidth(),
        26,
        juce::Justification::centred);

    g.setColour(juce::Colours::grey);
    g.setFont(10.0f);

    g.drawText(
        "clique para tocar  |  botao direito para trocar som",
        0,
        34,
        getWidth(),
        14,
        juce::Justification::centred);

    g.setColour(juce::Colour(0xff2a7fff).withAlpha(0.3f));

    g.drawLine(
        20,
        390,
        getWidth() - 20,
        390,
        1.0f);

    g.setColour(juce::Colour(0xff222222));

    g.fillRoundedRectangle(
        10,
        395,
        getWidth() - 20,
        115,
        8.0f);
}

void DrumPadAudioProcessorEditor::resized()
{
    int padW = 134;
    int padH = 72;

    int padGapX = 8;
    int padGapY = 8;

    int startX =
        (getWidth() - (4 * padW + 3 * padGapX)) / 2;

    int startY = 54;

    for (int i = 0; i < kNumPads; ++i)
    {
        if (padButtons[i] == nullptr)
            continue;

        int col = i % 4;
        int row = i / 4;

        padButtons[i]->setBounds(
            startX + col * (padW + padGapX),
            startY + row * (padH + padGapY),
            padW,
            padH);
    }

    int ctrlY = 400;

    selectedPadLabel.setBounds(20, ctrlY, 380, 22);

    loadButton.setBounds(
        getWidth() - 130,
        ctrlY,
        118,
        22);

    volumeLabel.setBounds(
        20,
        ctrlY + 30,
        58,
        20);

    volumeSlider.setBounds(
        82,
        ctrlY + 30,
        330,
        20);

    muteButton.setBounds(
        422,
        ctrlY + 28,
        58,
        24);

    soloButton.setBounds(
        488,
        ctrlY + 28,
        58,
        24);
}

void DrumPadAudioProcessorEditor::timerCallback()
{
    for (int i = 0; i < kNumPads; ++i)
    {
        if (!isValidPadIndex(i))
            continue;

        if (padButtons[i] == nullptr)
            continue;

        auto& pad = processorRef.getPad(i);

        padButtons[i]->updateName(pad.sampleName);

        padButtons[i]->setMuted(pad.muted);

        padButtons[i]->setSoloed(pad.soloed);
    }
}

void DrumPadAudioProcessorEditor::selectPad(int index)
{
    if (!isValidPadIndex(index))
        return;

    selectedPad = index;

    updateControls();
}

void DrumPadAudioProcessorEditor::updateControls()
{
    if (!isValidPadIndex(selectedPad))
        return;

    auto& pad =
        processorRef.getPad(selectedPad);

    selectedPadLabel.setText(
        "Pad "
        + juce::String(selectedPad + 1)
        + "  -  "
        + pad.sampleName,
        juce::dontSendNotification);

    volumeSlider.setValue(
        pad.volume,
        juce::dontSendNotification);

    muteButton.setToggleState(
        pad.muted,
        juce::dontSendNotification);

    soloButton.setToggleState(
        pad.soloed,
        juce::dontSendNotification);
}

void DrumPadAudioProcessorEditor::loadSampleForPad(int index)
{
    if (!isValidPadIndex(index))
        return;

    auto chooser =
        std::make_shared<juce::FileChooser>(
            "Selecione uma amostra de audio",
            juce::File::getSpecialLocation(
                juce::File::userHomeDirectory),
            "*.wav;*.aif;*.aiff;*.mp3");

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode
        |
        juce::FileBrowserComponent::canSelectFiles,

        [this, index, chooser]
        (const juce::FileChooser& fc)
        {
            if (!isValidPadIndex(index))
                return;

            auto result =
                fc.getResult();

            if (result.existsAsFile())
            {
                processorRef.loadSample(
                    index,
                    result);

                updateControls();

                if (padButtons[index] != nullptr)
                {
                    padButtons[index]->updateName(
                        processorRef
                        .getPad(index)
                        .sampleName);
                }
            }
        });
}









