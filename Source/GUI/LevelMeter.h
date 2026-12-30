#pragma once

#include "Audio/LevelMeasurer.h"
#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Shows the levels of a LevelMeasurer as two rows of lights, left above right. The highest peak is a single light.
class LevelMeter : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    explicit LevelMeter (const LevelMeasurer& measurerToShow);

    void refresh();   // call regularly: only repaints when a light has changed
    void paint (juce::Graphics&) override;

private:
    // The number of lights for each channel, and which of them (from 1) shows the peak. 0 is none.
    struct Lights
    {
        std::array<int, LevelMeasurer::numChannels> level {}, peak {};
    };

    int getNumLights() const noexcept    { return getWidth() / 6; }

    const LevelMeasurer& measurer;
    Lights lights;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
};
