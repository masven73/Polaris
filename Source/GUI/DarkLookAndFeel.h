#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Colour palette for the whole GUI (Northlight's, and warning)
namespace Theme
{
    inline const juce::Colour background { 0xff15171c };
    inline const juce::Colour panel      { 0xff1f2229 };
    inline const juce::Colour outline    { 0xff2e333d };
    inline const juce::Colour text       { 0xffd7dce4 };
    inline const juce::Colour dimText    { 0xff8a93a3 };
    inline const juce::Colour accent     { 0xff3ec8e0 };
    inline const juce::Colour warning    { 0xffe0b85a };
    inline const juce::Colour error      { 0xffe07a6a };
}

//==============================================================================
class DarkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DarkLookAndFeel()
    {
        using namespace juce;

        setColour (ResizableWindow::backgroundColourId, Theme::background);
        setColour (Label::textColourId,                 Theme::text);
        setColour (ListBox::backgroundColourId,         Theme::panel);
        setColour (ScrollBar::thumbColourId,            Theme::dimText.withAlpha (0.6f));
        setColour (TextButton::buttonColourId,          Theme::panel);
        setColour (TextButton::textColourOffId,         Theme::text);
        setColour (ComboBox::outlineColourId,           Theme::outline);   // also the outline of text buttons
    }

    // Horizontal sliders: a thin line, filled up to a round thumb
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float, float, juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        const auto centreY = (float) y + (float) height * 0.5f;
        const auto track = juce::Rectangle<float> ((float) x, centreY - 2.0f, (float) width, 4.0f);

        g.setColour (Theme::outline);
        g.fillRoundedRectangle (track, 2.0f);

        if (! slider.isEnabled())
            return;

        g.setColour (Theme::accent);
        g.fillRoundedRectangle (track.withRight (sliderPos), 2.0f);

        const auto radius = slider.isMouseOverOrDragging() ? 7.0f : 5.0f;
        g.setColour (Theme::text);
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre ({ sliderPos, centreY }));
    }

    int getSliderThumbRadius (juce::Slider&) override    { return 7; }
};
