#include "GUI/IconButton.h"
#include "GUI/DarkLookAndFeel.h"

IconButton::IconButton (const juce::String& name, Icon iconToShow)
    : juce::Button (name), icon (iconToShow)
{
    setTooltip (name);
    setWantsKeyboardFocus (false);   // keeps the space bar for play/pause
}

void IconButton::setIcon (Icon newIcon)
{
    if (icon != newIcon)
    {
        icon = newIcon;
        repaint();
    }
}

juce::Path IconButton::createPath (Icon icon)
{
    juce::Path p;

    switch (icon)
    {
        case Icon::play:
            p.addTriangle (0.12f, 0.0f, 0.12f, 1.0f, 1.0f, 0.5f);
            break;

        case Icon::pause:
            p.addRectangle (0.1f, 0.0f, 0.28f, 1.0f);
            p.addRectangle (0.62f, 0.0f, 0.28f, 1.0f);
            break;

        case Icon::stop:
            p.addRectangle (0.05f, 0.05f, 0.9f, 0.9f);
            break;

        case Icon::previous:
            p.addRectangle (0.0f, 0.05f, 0.16f, 0.9f);
            p.addTriangle (1.0f, 0.05f, 1.0f, 0.95f, 0.2f, 0.5f);
            break;

        case Icon::next:
            p.addTriangle (0.0f, 0.05f, 0.0f, 0.95f, 0.8f, 0.5f);
            p.addRectangle (0.84f, 0.05f, 0.16f, 0.9f);
            break;
    }

    return p;
}

void IconButton::paintButton (juce::Graphics& g, bool isHighlighted, bool isDown)
{
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

    g.setColour (isDown ? Theme::outline.brighter (0.2f) : isHighlighted ? Theme::outline : Theme::panel);
    g.fillEllipse (bounds);

    const auto size = bounds.getWidth() * 0.36f;
    const auto area = juce::Rectangle<float> (size, size).withCentre (bounds.getCentre());

    g.setColour (isEnabled() ? Theme::text : Theme::dimText.withAlpha (0.4f));
    g.fillPath (createPath (icon), juce::AffineTransform::scale (size).translated (area.getX(), area.getY()));
}
