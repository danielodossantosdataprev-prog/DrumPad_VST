#include "PluginEditor.h"

// Acentos escritos em bytes UTF-8, para nao depender da codificacao do arquivo
static juce::String utf8(const char* text)
{
    return juce::String::fromUTF8(text);
}

static juce::String noteName(int note)
{
    // Mesma numeracao do Ableton: nota 60 = C3
    return juce::MidiMessage::getMidiNoteName(note, true, true, 3);
}

//==============================================================================
juce::Colour Neon::forPad(int index)
{
    const float t = (float)(index % 4 + index / 4) / 6.0f;

    // Passa por um violeta no meio, para nao ficar acinzentado
    const juce::Colour violet{ 0xff8b7bff };

    return t < 0.5f
        ? cyan.interpolatedWith(violet, t * 2.0f)
        : violet.interpolatedWith(magenta, (t - 0.5f) * 2.0f);
}

juce::Font Neon::font(float height, bool bold)
{
   #if JUCE_WINDOWS
    const juce::String face = "Segoe UI";
   #else
    const juce::String face = juce::Font::getDefaultSansSerifFontName();
   #endif

    return juce::Font(juce::FontOptions(
        face, height, bold ? juce::Font::bold : juce::Font::plain));
}

void Neon::drawGlow(juce::Graphics& g, juce::Rectangle<float> area, float corner,
                    juce::Colour colour, float amount, int spread)
{
    for (int i = 1; i <= spread; ++i)
    {
        const float fade = 1.0f - (float)i / (float)(spread + 1);

        g.setColour(colour.withAlpha(juce::jlimit(0.0f, 1.0f, amount * fade * fade)));
        g.drawRoundedRectangle(area.expanded((float)i - 0.5f), corner + (float)i, 1.2f);
    }
}

//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour(juce::Label::textColourId, Neon::text);
    setColour(juce::Slider::textBoxTextColourId, Neon::text);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::TextEditor::highlightColourId, Neon::cyan.withAlpha(0.35f));
    setColour(juce::TextEditor::focusedOutlineColourId, Neon::cyan);
    setColour(juce::TextButton::buttonOnColourId, Neon::cyan);
}

// A cor "ligado" de cada botao (buttonOnColourId) define o neon dele
void NeonLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&, bool highlighted, bool down)
{
    const auto area = button.getLocalBounds().toFloat().reduced(4.0f);
    const auto accent = button.findColour(juce::TextButton::buttonOnColourId);
    const bool on = button.getToggleState();

    if (on)
        Neon::drawGlow(g, area, 6.0f, accent, 0.45f, 4);

    g.setColour(on ? Neon::surface.interpolatedWith(accent, 0.22f)
                   : Neon::surface.brighter(down ? 0.12f : highlighted ? 0.06f : 0.0f));
    g.fillRoundedRectangle(area, 6.0f);

    g.setColour(on ? accent
                   : highlighted ? accent.withAlpha(0.6f) : Neon::outline);
    g.drawRoundedRectangle(area.reduced(0.5f), 6.0f, 1.0f);
}

void NeonLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const auto accent = button.findColour(juce::TextButton::buttonOnColourId);

    g.setColour(button.getToggleState() ? accent.brighter(0.4f) : Neon::text);
    g.setFont(Neon::font(13.0f, true));
    g.drawText(button.getButtonText(), button.getLocalBounds(),
               juce::Justification::centred);
}

void NeonLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float, float,
                                       juce::Slider::SliderStyle, juce::Slider& slider)
{
    const auto accent = slider.findColour(juce::Slider::thumbColourId);
    const float centre = (float)y + (float)height * 0.5f;

    const juce::Rectangle<float> track((float)x, centre - 2.0f, (float)width, 4.0f);

    g.setColour(Neon::outline);
    g.fillRoundedRectangle(track, 2.0f);

    const auto filled = track.withRight(juce::jmax(track.getX(), sliderPos));

    if (filled.getWidth() > 1.0f)
    {
        Neon::drawGlow(g, filled, 2.0f, accent, 0.28f, 4);
        g.setColour(accent);
        g.fillRoundedRectangle(filled, 2.0f);
    }

    const auto thumb = juce::Rectangle<float>(14.0f, 14.0f).withCentre({ sliderPos, centre });

    g.setColour(Neon::background);
    g.fillEllipse(thumb);
    g.setColour(accent.brighter(slider.isMouseOverOrDragging() ? 0.5f : 0.2f));
    g.drawEllipse(thumb.reduced(1.0f), 2.0f);
}

juce::Label* NeonLookAndFeel::createSliderTextBox(juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(Neon::font(14.0f));
    return label;
}

//==============================================================================
PadButton::PadButton(int index, const juce::String& name)
    : padIndex(index), padName(name)
{
}

void PadButton::setState(const juce::String& name, const juce::String& midi,
                         bool isMuted, bool isSoloed, bool isLearning, bool isSelected)
{
    if (name == padName && midi == midiText && isMuted == muted
        && isSoloed == soloed && isLearning == learning && isSelected == selected)
        return;

    padName = name;
    midiText = midi;
    muted = isMuted;
    soloed = isSoloed;
    learning = isLearning;
    selected = isSelected;
    repaint();
}

void PadButton::flash()
{
    glow = 1.0f;
    repaint();
}

void PadButton::animate()
{
    if (glow <= 0.0f)
        return;

    glow *= 0.84f;

    if (glow < 0.02f)
        glow = 0.0f;

    repaint();
}

void PadButton::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced((float)glowMargin);
    const float corner = 10.0f;

    const auto accent = learning ? Neon::green
                      : soloed   ? Neon::amber
                                 : Neon::forPad(padIndex);

    const float light = muted && !learning ? 0.0f
                      : learning ? 0.7f
                      : juce::jmax(glow, pressed ? 0.6f : 0.0f);

    const float resting = selected ? 0.28f : 0.0f;

    if (light > 0.0f || resting > 0.0f)
        Neon::drawGlow(g, area, corner, accent, juce::jmax(resting, light * 0.75f), glowMargin);

    // Corpo do pad
    const auto top = Neon::surface.interpolatedWith(accent, 0.05f + light * 0.45f);
    const auto bottom = Neon::panel.interpolatedWith(accent, 0.02f + light * 0.25f);

    g.setGradientFill(juce::ColourGradient::vertical(
        top.brighter(hovered ? 0.06f : 0.0f), area.getY(), bottom, area.getBottom()));
    g.fillRoundedRectangle(area, corner);

    // Contorno
    g.setColour(muted && !learning
        ? Neon::outline
        : accent.withAlpha(juce::jmin(1.0f, (selected || learning || soloed ? 1.0f : 0.5f) + light)));
    g.drawRoundedRectangle(area.reduced(0.75f), corner, selected || learning ? 2.0f : 1.3f);

    // Textos
    auto inner = area.reduced(11.0f, 8.0f);
    const auto topRow = inner.removeFromTop(15.0f);
    const auto bottomRow = inner.removeFromBottom(15.0f);

    g.setFont(Neon::font(13.0f, true));
    g.setColour(muted && !learning ? Neon::textDim : accent.brighter(0.2f + light * 0.6f));
    g.drawText(juce::String(padIndex + 1), topRow, juce::Justification::topLeft);

    if (muted || soloed)
    {
        g.setColour(muted ? Neon::red : Neon::amber);
        g.drawText(muted ? "MUTE" : "SOLO", topRow, juce::Justification::topRight);
    }

    g.setFont(Neon::font(12.0f));
    g.setColour(Neon::textDim.interpolatedWith(Neon::text, light));
    g.drawText(midiText, bottomRow, juce::Justification::bottomRight);

    g.setFont(Neon::font(16.0f, true));
    g.setColour(muted && !learning ? Neon::textDim : Neon::text);
    g.drawFittedText(learning ? utf8("Toque o bot\xc3\xa3o") : padName,
                     inner.toNearestInt(), juce::Justification::centred, 2, 0.8f);
}

void PadButton::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onRightClick)
            onRightClick();

        return;
    }

    pressed = true;
    repaint();

    if (onTrigger)
        onTrigger();
}

void PadButton::mouseUp(const juce::MouseEvent&)
{
    pressed = false;
    repaint();
}

void PadButton::mouseEnter(const juce::MouseEvent&)
{
    hovered = true;
    repaint();
}

void PadButton::mouseExit(const juce::MouseEvent&)
{
    hovered = false;
    repaint();
}

//==============================================================================
DrumPadAudioProcessorEditor::DrumPadAudioProcessorEditor(DrumPadAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p),
      about("DRUM PAD",
            { utf8("16 pads com sons prontos"),
              utf8("Troque o som de cada pad por um arquivo seu"),
              utf8("O kit fica salvo dentro do projeto"),
              utf8("Mapeamento MIDI de cada pad, por nota ou CC"),
              utf8("Volume, mute e solo por pad"),
              utf8("Controles vis\xc3\xadveis no Configure do Ableton") })
{
    setLookAndFeel(&lookAndFeel);
    setOpaque(true);

    for (int i = 0; i < kNumPads; ++i)
    {
        auto& button = padButtons[(size_t)i];

        button = std::make_unique<PadButton>(i, processorRef.getPad(i).sampleName);

        button->onTrigger = [this, i]
        {
            if (learnButton.getToggleState())
                processorRef.startMidiLearn(i);
            else
                processorRef.clickPad(i);

            selectPad(i);
        };

        button->onRightClick = [this, i]
        {
            selectPad(i);
            loadSampleForPad(i);
        };

        lastHits[(size_t)i] = processorRef.getHitCount(i);

        addAndMakeVisible(*button);
    }

    padNumberLabel.setFont(Neon::font(13.0f, true));
    padNameLabel.setFont(Neon::font(20.0f, true));
    padNameLabel.setMinimumHorizontalScale(0.7f);

    volumeLabel.setText("Volume", juce::dontSendNotification);

    for (auto* label : { &volumeLabel, &midiLabel })
    {
        label->setFont(Neon::font(14.0f));
        label->setColour(juce::Label::textColourId, Neon::textDim);
    }

    for (auto* label : { &padNumberLabel, &padNameLabel, &volumeLabel, &midiLabel })
    {
        label->setBorderSize({});
        addAndMakeVisible(label);
    }

    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 22);
    addAndMakeVisible(volumeSlider);

    muteButton.setButtonText("MUTE");
    soloButton.setButtonText("SOLO");
    loadButton.setButtonText("TROCAR SOM");
    learnButton.setButtonText("MAPEAR MIDI");
    resetMapButton.setButtonText(utf8("MAPA PADR\xc3\x83O"));

    muteButton.setColour(juce::TextButton::buttonOnColourId, Neon::red);
    soloButton.setColour(juce::TextButton::buttonOnColourId, Neon::amber);
    learnButton.setColour(juce::TextButton::buttonOnColourId, Neon::green);

    for (auto* button : { &muteButton, &soloButton, &learnButton })
        button->setClickingTogglesState(true);

    for (auto* button : { &muteButton, &soloButton, &loadButton, &learnButton, &resetMapButton })
        addAndMakeVisible(button);

    loadButton.onClick = [this] { loadSampleForPad(selectedPad); };

    learnButton.onClick = [this]
    {
        if (!learnButton.getToggleState())
            processorRef.stopMidiLearn();

        updateTexts();
    };

    resetMapButton.onClick = [this]
    {
        processorRef.stopMidiLearn();
        processorRef.resetMidiMap();
        updateTexts();
    };

    aboutButton.setButtonText("SOBRE");
    aboutButton.onClick = [this] { about.setVisible(true); };
    addAndMakeVisible(aboutButton);
    addChildComponent(about);       // por cima de tudo, escondido

    selectPad(0);

    // Precisa vir depois de criar os componentes: setSize() chama resized(),
    // que so posiciona o que ja existe.
    setSize(720, 640);

    startTimerHz(30);
}

DrumPadAudioProcessorEditor::~DrumPadAudioProcessorEditor()
{
    stopTimer();
    processorRef.stopMidiLearn();
    setLookAndFeel(nullptr);
}

//==============================================================================
static juce::Rectangle<int> controlPanelBounds(juce::Rectangle<int> editor)
{
    return editor.reduced(24, 0).withTop(488).withBottom(editor.getBottom() - 20);
}

void DrumPadAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Neon::background);

    // Titulo
    auto header = getLocalBounds().reduced(24, 0).removeFromTop(64);

    auto titleFont = Neon::font(24.0f, true);
    titleFont.setExtraKerningFactor(0.16f);

    g.setFont(titleFont);
    g.setGradientFill(juce::ColourGradient::horizontal(
        Neon::cyan, (float)header.getX(), Neon::magenta, (float)header.getX() + 170.0f));
    g.drawText("DRUM PAD", header, juce::Justification::centredLeft);

    g.setFont(Neon::font(13.0f));
    g.setColour(Neon::textDim);
    g.drawText(utf8("Clique para tocar. Bot\xc3\xa3o direito para trocar o som."),
               header.withTrimmedRight(92), juce::Justification::centredRight);

    // Painel de controles
    const auto panel = controlPanelBounds(getLocalBounds()).toFloat();

    g.setColour(Neon::panel);
    g.fillRoundedRectangle(panel, 12.0f);
    g.setColour(Neon::outline);
    g.drawRoundedRectangle(panel.reduced(0.5f), 12.0f, 1.0f);
}

void DrumPadAudioProcessorEditor::resized()
{
    aboutButton.setBounds(getWidth() - 24 - 80, 13, 84, 38);
    about.setBounds(getLocalBounds());

    constexpr int gap = 12, padWidth = 159, padHeight = 90;
    constexpr int startX = 24, startY = 66;

    for (int i = 0; i < kNumPads; ++i)
        padButtons[(size_t)i]->setBounds(
            juce::Rectangle<int>(startX + (i % 4) * (padWidth + gap),
                                 startY + (i / 4) * (padHeight + gap),
                                 padWidth, padHeight)
                .expanded(PadButton::glowMargin));

    auto panel = controlPanelBounds(getLocalBounds()).reduced(16, 8);
    const int rowHeight = panel.getHeight() / 3;

    auto row = panel.removeFromTop(rowHeight);
    loadButton.setBounds(row.removeFromRight(130));
    padNumberLabel.setBounds(row.removeFromLeft(58));
    padNameLabel.setBounds(row.withTrimmedRight(12));

    row = panel.removeFromTop(rowHeight);
    soloButton.setBounds(row.removeFromRight(76));
    muteButton.setBounds(row.removeFromRight(76));
    row.removeFromRight(12);
    volumeLabel.setBounds(row.removeFromLeft(58));
    volumeSlider.setBounds(row);

    row = panel;
    // Os botoes tem 4 px de folga para o brilho; compensa no alinhamento
    learnButton.setBounds(row.removeFromLeft(130).translated(-4, 0));
    resetMapButton.setBounds(row.removeFromLeft(130).translated(-4, 0));
    midiLabel.setBounds(row.withTrimmedLeft(8));
}

//==============================================================================
void DrumPadAudioProcessorEditor::timerCallback()
{
    for (int i = 0; i < kNumPads; ++i)
    {
        auto& button = *padButtons[(size_t)i];
        const auto hits = processorRef.getHitCount(i);

        if (hits != lastHits[(size_t)i])
        {
            lastHits[(size_t)i] = hits;
            button.flash();
        }
        else
        {
            button.animate();
        }
    }

    updateTexts();
}

void DrumPadAudioProcessorEditor::selectPad(int index)
{
    selectedPad = juce::jlimit(0, kNumPads - 1, index);

    // Solta o pad anterior antes de ligar os controles ao novo
    volumeAttachment.reset();
    muteAttachment.reset();
    soloAttachment.reset();

    auto& state = processorRef.apvts;

    volumeAttachment = std::make_unique<APVTS::SliderAttachment>(
        state, DrumPadAudioProcessor::volumeId(selectedPad), volumeSlider);

    muteAttachment = std::make_unique<APVTS::ButtonAttachment>(
        state, DrumPadAudioProcessor::muteId(selectedPad), muteButton);

    soloAttachment = std::make_unique<APVTS::ButtonAttachment>(
        state, DrumPadAudioProcessor::soloId(selectedPad), soloButton);

    const auto accent = Neon::forPad(selectedPad);

    volumeSlider.setColour(juce::Slider::thumbColourId, accent);
    padNumberLabel.setColour(juce::Label::textColourId, accent);

    updateTexts();
}

juce::String DrumPadAudioProcessorEditor::describeMidi(int pad) const
{
    const int note = processorRef.getPadNote(pad);
    const int cc = processorRef.getPadCC(pad);

    juce::StringArray parts;

    if (note >= 0)
        parts.add("nota " + noteName(note) + " (" + juce::String(note) + ")");

    if (cc >= 0)
        parts.add("CC " + juce::String(cc));

    return parts.isEmpty() ? juce::String("sem MIDI") : parts.joinIntoString(" ou ");
}

void DrumPadAudioProcessorEditor::updateTexts()
{
    const int learningPad = processorRef.getLearnPad();

    for (int i = 0; i < kNumPads; ++i)
    {
        const int note = processorRef.getPadNote(i);
        const int cc = processorRef.getPadCC(i);

        padButtons[(size_t)i]->setState(
            processorRef.getPad(i).sampleName,
            note >= 0 ? noteName(note) : cc >= 0 ? "CC " + juce::String(cc) : juce::String(),
            processorRef.isMuted(i),
            processorRef.isSoloed(i),
            learningPad == i,
            selectedPad == i);
    }

    padNumberLabel.setText("PAD " + juce::String(selectedPad + 1), juce::dontSendNotification);
    padNameLabel.setText(processorRef.getPad(selectedPad).sampleName, juce::dontSendNotification);

    midiLabel.setText(
        learningPad >= 0 ? utf8("Aperte o bot\xc3\xa3o no controlador")
        : learnButton.getToggleState() ? juce::String("Clique no pad que quer mapear")
        : "Toca com " + describeMidi(selectedPad),
        juce::dontSendNotification);
}

void DrumPadAudioProcessorEditor::loadSampleForPad(int index)
{
    auto chooser = std::make_shared<juce::FileChooser>(
        utf8("Escolha um som para o pad ") + juce::String(index + 1),
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.wav;*.aif;*.aiff;*.mp3");

    // SafePointer: a janela do plugin pode ser fechada com o seletor aberto
    juce::Component::SafePointer<DrumPadAudioProcessorEditor> safeThis(this);

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis, index, chooser](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();

            if (safeThis == nullptr || !file.existsAsFile())
                return;

            if (safeThis->processorRef.loadSample(index, file))
                safeThis->updateTexts();
            else
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon,
                    "Drum Pad",
                    utf8("N\xc3\xa3o foi poss\xc3\xadvel ler este arquivo de \xc3\xa1udio."));
        });
}
