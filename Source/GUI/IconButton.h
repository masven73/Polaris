#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// A round button with one of the usual player symbols
class IconButton : public juce::Button
{
public:
    enum class Icon { play, pause, stop, previous, next };

    IconButton (const juce::String& name, Icon iconToShow);

    void setIcon (Icon newIcon);
    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    static juce::Path createPath (Icon);   // inside a 1 x 1 square

    Icon icon;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IconButton)
};
