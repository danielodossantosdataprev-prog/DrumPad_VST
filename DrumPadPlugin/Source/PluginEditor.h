#pragma once

#include <array>
#include <functional>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

//==============================================================================
// Cores e fontes do visual neon. Para mudar o tema, mexa so aqui.
namespace Neon
{
    const juce::Colour background{ 0xff0b0c12 };
    const juce::Colour panel     { 0xff12141d };
    const juce::Colour surface   { 0xff1a1d29 };
    const juce::Colour outline   { 0xff2b3042 };
    const juce::Colour text      { 0xffe9ecf5 };
    const juce::Colour textDim   { 0xff8790a8 };

    const juce::Colour cyan      { 0xff22d3ee };
    const juce::Colour magenta   { 0xffe64bd6 };
    const juce::Colour amber     { 0xffffb020 };
    const juce::Colour red       { 0xffff4d5e };
    const juce::Colour green     { 0xff34e58a };

    // Do ciano ao magenta, na diagonal da grade 4x4
    juce::Colour forPad(int index);

    juce::Font font(float height, bool bold = false);

    void drawGlow(juce::Graphics&, juce::Rectangle<float>, float corner,
                  juce::Colour, float amount, int spread);
}

#include "About.h"

//==============================================================================
class NeonLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel();

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                              bool highlighted, bool down) override;

    void drawButtonText(juce::Graphics&, juce::TextButton&,
                        bool highlighted, bool down) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPos, float minPos, float maxPos,
                          juce::Slider::SliderStyle, juce::Slider&) override;

    juce::Label* createSliderTextBox(juce::Slider&) override;
};

//==============================================================================
class PadButton final : public juce::Component
{
public:
    // Espaco em volta do pad reservado para o brilho
    static constexpr int glowMargin = 6;

    std::function<void()> onTrigger;
    std::function<void()> onRightClick;

    PadButton(int index, const juce::String& name);

    // So redesenha se algo mudou
    void setState(const juce::String& name, const juce::String& midi,
                  bool isMuted, bool isSoloed, bool isLearning, bool isSelected);

    // Acende o pad; animate() vai apagando aos poucos
    void flash();
    void animate();

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseEnter(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    const int padIndex;

    juce::String padName, midiText;

    float glow = 0.0f;

    bool pressed = false;
    bool hovered = false;
    bool muted = false;
    bool soloed = false;
    bool learning = false;
    bool selected = false;
};

//==============================================================================
class DrumPadAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      public juce::Timer
{
public:
    explicit DrumPadAudioProcessorEditor(DrumPadAudioProcessor&);
    ~DrumPadAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    static constexpr int kNumPads = DrumPadAudioProcessor::NUM_PADS;

    using APVTS = juce::AudioProcessorValueTreeState;

    void selectPad(int index);
    void loadSampleForPad(int index);
    void updateTexts();
    juce::String describeMidi(int pad) const;

    DrumPadAudioProcessor& processorRef;

    // Declarado antes dos componentes, para ser destruido depois deles
    NeonLookAndFeel lookAndFeel;

    std::array<std::unique_ptr<PadButton>, kNumPads> padButtons;
    std::array<juce::uint32, kNumPads> lastHits{};

    juce::Label padNumberLabel, padNameLabel, volumeLabel, midiLabel;
    juce::Slider volumeSlider;

    juce::TextButton muteButton, soloButton, loadButton, learnButton, resetMapButton, aboutButton;
    AboutPanel about;

    // Ligam os controles aos parametros do pad selecionado
    std::unique_ptr<APVTS::SliderAttachment> volumeAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> muteAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> soloAttachment;

    int selectedPad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumPadAudioProcessorEditor)
};
