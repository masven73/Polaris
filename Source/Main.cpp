#include "GUI/DarkLookAndFeel.h"
#include "GUI/MainComponent.h"

//==============================================================================
class MainWindow : public juce::DocumentWindow
{
public:
    MainWindow()
        : DocumentWindow ("Polaris", Theme::background, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new MainComponent(), true);
        setResizable (true, false);
        setResizeLimits (480, 320, 4000, 4000);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    MainComponent& getMainComponent()       { return *dynamic_cast<MainComponent*> (getContentComponent()); }
    void closeButtonPressed() override      { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
};

//==============================================================================
class PolarisApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override       { return "Polaris"; }
    const juce::String getApplicationVersion() override    { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override             { return false; }

    void initialise (const juce::String&) override
    {
        juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
        window = std::make_unique<MainWindow>();
        window->getMainComponent().addFiles (getCommandLineParameterArray(), true);
    }

    void shutdown() override
    {
        window.reset();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    // Files opened from Explorer while Polaris is running arrive here
    void anotherInstanceStarted (const juce::String& commandLine) override
    {
        if (window == nullptr)
            return;

        auto paths = juce::StringArray::fromTokens (commandLine, true);

        for (auto& path : paths)
            path = path.unquoted();

        paths.removeEmptyStrings();
        window->getMainComponent().addFiles (paths, true);
        window->toFront (true);
    }

private:
    DarkLookAndFeel lookAndFeel;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (PolarisApplication)
