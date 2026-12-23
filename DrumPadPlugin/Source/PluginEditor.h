#pragma once

#include <array>
#include <functional>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class PadButton : public juce::Component
{
public:

    std::function<void()> onTrigger;
    std::function<void()> onRightClick;

    PadButton(int index,
        const juce::String& name)
        : padIndex(index),
        padName(name)
    {
    }

    void updateName(const juce::String& name)
    {
        padName = name;
        repaint();
    }

    void setActive(bool a)
    {
        active = a;
        repaint();
    }

    void setMuted(bool m)
    {
        muted = m;
        repaint();
    }

    void setSoloed(bool s)
    {
        soloed = s;
        repaint();
    }

    void setLearning(bool l)
    {
        learning = l;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds =
            getLocalBounds().reduced(3);

        juce::Colour col;

        if (learning)
            col = juce::Colour(0xff1fa34a);

        else if (muted)
            col = juce::Colour(0xff3a3a3a);

        else if (soloed)
            col = juce::Colour(0xffffaa00);

        else if (active)
            col = juce::Colour(0xff00c8ff);

        else
            col = juce::Colour(0xff2a7fff);

        g.setColour(col);

        g.fillRoundedRectangle(
            bounds.toFloat(),
            6.0f);

        g.setColour(
            col.brighter(0.3f));

        g.drawRoundedRectangle(
            bounds.toFloat(),
            6.0f,
            1.5f);

        g.setColour(
            juce::Colours::white
            .withAlpha(0.5f));

        g.setFont(10.0f);

        g.drawText(
            juce::String(padIndex + 1),
            bounds.removeFromTop(14),
            juce::Justification::centred);

        g.setColour(
            juce::Colours::white);

        g.setFont(11.0f);

        g.drawFittedText(
            learning ? juce::String("TOQUE O BOTAO...") : padName,
            getLocalBounds().reduced(4),
            juce::Justification::centred,
            2);
    }

    void mouseDown(
        const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            if (onRightClick)
                onRightClick();

            return;
        }

        active = true;

        repaint();

        if (onTrigger)
            onTrigger();
    }

    void mouseUp(
        const juce::MouseEvent&) override
    {
        active = false;

        repaint();
    }

private:

    int padIndex = 0;

    juce::String padName;

    bool active = false;

    bool muted = false;

    bool soloed = false;

    bool learning = false;
};



class DrumPadAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
    public juce::Timer
{
public:

    explicit
        DrumPadAudioProcessorEditor(
            DrumPadAudioProcessor&);

    ~DrumPadAudioProcessorEditor()
        override;

    void paint(
        juce::Graphics&) override;

    void resized() override;

    void timerCallback() override;


private:

    DrumPadAudioProcessor&
        processorRef;


    static constexpr int
        kNumPads = 16;


    std::array<
        std::unique_ptr<PadButton>,
        kNumPads> padButtons;


    juce::Label
        selectedPadLabel;

    juce::Slider
        volumeSlider;

    juce::Label
        volumeLabel;

    juce::TextButton
        muteButton{ "MUTE" };

    juce::TextButton
        soloButton{ "SOLO" };

    juce::TextButton
        loadButton{ "TROCAR SOM" };

    juce::TextButton
        learnButton{ "MAPEAR MIDI" };

    juce::TextButton
        resetMapButton{ "MAPA PADRAO" };

    juce::Label
        midiLabel;


    using APVTS = juce::AudioProcessorValueTreeState;

    // Ligam os controles aos parametros do pad selecionado
    std::unique_ptr<APVTS::SliderAttachment> volumeAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> muteAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> soloAttachment;


    int selectedPad = 0;


    void selectPad(int index);

    void loadSampleForPad(int index);

    void updateControls();

    void updateMidiLabel();


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        DrumPadAudioProcessorEditor)
};