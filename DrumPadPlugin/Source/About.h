#pragma once

// Tela "Sobre". O mesmo arquivo serve para o Click e para o DrumPad.
// Incluir depois das cores do namespace Neon.

#include <juce_gui_basics/juce_gui_basics.h>

class AboutPanel final : public juce::Component
{
public:
    AboutPanel(juce::String productName, juce::StringArray featureList)
        : product(std::move(productName)), features(std::move(featureList))
    {
        setInterceptsMouseClicks(true, false);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Neon::background.withAlpha(0.88f));

        const float featuresHeight = (float)features.size() * lineHeight;
        const auto card = juce::Rectangle<float>(500.0f, 248.0f + featuresHeight)
                              .withCentre(getLocalBounds().toFloat().getCentre());

        Neon::drawGlow(g, card, 16.0f, Neon::cyan, 0.35f, 8);
        g.setColour(Neon::panel);
        g.fillRoundedRectangle(card, 16.0f);
        g.setColour(Neon::outline);
        g.drawRoundedRectangle(card.reduced(0.5f), 16.0f, 1.0f);

        auto area = card.reduced(36.0f, 28.0f);

        const auto line = [&](float height, float size, bool bold, juce::Colour colour,
                              const juce::String& string)
        {
            g.setFont(Neon::font(size, bold));
            g.setColour(colour);
            g.drawText(string, area.removeFromTop(height), juce::Justification::centredLeft);
        };

        auto titleFont = Neon::font(30.0f, true);
        titleFont.setExtraKerningFactor(0.14f);

        g.setFont(titleFont);
        g.setGradientFill(juce::ColourGradient::horizontal(
            Neon::cyan, area.getX(), Neon::magenta, area.getX() + 200.0f));
        g.drawText(product, area.removeFromTop(38.0f), juce::Justification::centredLeft);

        line(24.0f, 14.0f, false, Neon::textDim, text("Vers\xc3\xa3o ") + JucePlugin_VersionString);
        area.removeFromTop(12.0f);
        line(26.0f, 17.0f, true, Neon::text, "Criado por Daniel Oliveira");
        area.removeFromTop(12.0f);

        for (const auto& feature : features)
        {
            auto row = area.removeFromTop(lineHeight);

            g.setColour(Neon::cyan);
            g.fillEllipse(juce::Rectangle<float>(6.0f, 6.0f)
                              .withCentre({ row.getX() + 4.0f, row.getCentreY() }));
            g.setFont(Neon::font(14.0f));
            g.setColour(Neon::text);
            g.drawText(feature, row.withTrimmedLeft(20.0f), juce::Justification::centredLeft);
        }

        area.removeFromTop(16.0f);
        line(20.0f, 13.0f, false, Neon::text,
             text("\xc2\xa9 2026 Daniel Oliveira. Todos os direitos reservados."));
        line(20.0f, 12.0f, false, Neon::textDim,
             text("Feito com JUCE. VST \xc3\xa9 marca da Steinberg Media Technologies GmbH."));
        area.removeFromTop(4.0f);
        line(20.0f, 12.0f, false, Neon::textDim, "Clique para fechar");
    }

    void mouseUp(const juce::MouseEvent&) override { setVisible(false); }

private:
    static juce::String text(const char* utf8) { return juce::String::fromUTF8(utf8); }

    static constexpr float lineHeight = 25.0f;

    const juce::String product;
    const juce::StringArray features;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AboutPanel)
};
