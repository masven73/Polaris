#include "GUI/LevelMeter.h"
#include "GUI/DarkLookAndFeel.h"

namespace
{
    constexpr float lowestDecibels = -48.0f;   // the left end. The right end is 0, the loudest possible.
}

LevelMeter::LevelMeter (const LevelMeasurer& measurerToShow)
    : measurer (measurerToShow)
{
    setTooltip ("Sound level, left and right");
}

void LevelMeter::refresh()
{
    const auto toLights = [this] (float level)
    {
        const auto decibels = juce::Decibels::gainToDecibels (level, lowestDecibels);
        return juce::jlimit (0, getNumLights(), juce::roundToInt ((1.0f - decibels / lowestDecibels) * (float) getNumLights()));
    };

    Lights newLights;

    for (size_t i = 0; i < newLights.level.size(); ++i)
    {
        newLights.level[i] = toLights (measurer.getLevel ((int) i));
        newLights.peak[i]  = toLights (measurer.getPeak ((int) i));
    }

    if (newLights.level != lights.level || newLights.peak != lights.peak)
    {
        lights = newLights;
        repaint();
    }
}

void LevelMeter::paint (juce::Graphics& g)
{
    const auto numLights = getNumLights();
    const auto spacing = (float) getWidth() / (float) juce::jmax (1, numLights);
    const auto rowHeight = (float) getHeight() / (float) lights.level.size();

    for (int light = 1; light <= numLights; ++light)
    {
        const auto decibels = lowestDecibels * (1.0f - (float) light / (float) numLights);
        const auto colour = decibels > -3.0f ? Theme::error : decibels > -9.0f ? Theme::warning : Theme::accent;

        for (size_t i = 0; i < lights.level.size(); ++i)
        {
            const auto isLit = light <= lights.level[i] || light == lights.peak[i];

            g.setColour (isLit ? colour : Theme::outline);
            g.fillRect (juce::Rectangle<float> ((float) (light - 1) * spacing, (float) i * rowHeight, spacing, rowHeight)
                            .withTrimmedRight (2.0f).withTrimmedBottom (2.0f));
        }
    }
}
