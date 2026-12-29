#include "GUI/DarkLookAndFeel.h"
#include "GUI/MainComponent.h"

#define NOMINMAX
#include <windows.h>
#include <dwmapi.h>

#pragma comment (lib, "dwmapi.lib")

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
        styleTitleBar();   // after the calls above, since they can create a new native window
        setVisible (true);
    }

    MainComponent& getMainComponent()       { return *dynamic_cast<MainComponent*> (getContentComponent()); }
    void closeButtonPressed() override      { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

private:
    // Gives Windows' title bar the colours of the window, and a sharp icon.
    // Windows 10 has no custom colours: it only gets dark there.
    void styleTitleBar()
    {
        const auto hwnd = (HWND) getWindowHandle();

        const auto set = [hwnd] (DWORD attribute, DWORD value)
        {
            DwmSetWindowAttribute (hwnd, attribute, &value, sizeof (value));
        };

        const auto toColorRef = [] (juce::Colour c) { return RGB (c.getRed(), c.getGreen(), c.getBlue()); };

        set (DWMWA_USE_IMMERSIVE_DARK_MODE, TRUE);
        set (DWMWA_CAPTION_COLOR, toColorRef (Theme::background));
        set (DWMWA_TEXT_COLOR,    toColorRef (Theme::text));
        set (DWMWA_BORDER_COLOR,  toColorRef (Theme::outline));

        // JUCE shrinks the 32 px icon for the title bar: use the one drawn for small sizes instead
        const auto dpi = GetDpiForWindow (hwnd);

        if (const auto icon = LoadImageW (GetModuleHandleW (nullptr), L"IDI_ICON1", IMAGE_ICON,
                                          GetSystemMetricsForDpi (SM_CXSMICON, dpi), GetSystemMetricsForDpi (SM_CYSMICON, dpi),
                                          LR_SHARED))
            SendMessageW (hwnd, WM_SETICON, ICON_SMALL, (LPARAM) icon);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
};

//==============================================================================
class PolarisApplication : public juce::JUCEApplication,
                           private juce::ActionListener,
                           private juce::Timer
{
public:
    const juce::String getApplicationName() override       { return "Polaris"; }
    const juce::String getApplicationVersion() override    { return "0.1.0"; }

    // Only one instance runs, but that is arranged here: JUCE's own way passes on the command line as it was typed,
    // and then file names without a full path are looked for in the running instance's folder.
    bool moreThanOneInstanceAllowed() override             { return true; }

    void initialise (const juce::String&) override
    {
        const auto paths = getPathsFromCommandLine();

        if (! instanceLock.enter (0))
        {
            juce::MessageManager::broadcastMessage (messageStart + paths.joinIntoString ("\n"));
            quit();
            return;
        }

        juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);
        window = std::make_unique<MainWindow>();
        openFiles (paths);
        juce::MessageManager::getInstance()->registerBroadcastListener (this);
    }

    void shutdown() override
    {
        juce::MessageManager::getInstance()->deregisterBroadcastListener (this);
        stopTimer();
        window.reset();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

private:
    static juce::StringArray getPathsFromCommandLine()
    {
        auto paths = getCommandLineParameterArray();
        paths.removeEmptyStrings();

        for (auto& path : paths)
            path = juce::File::getCurrentWorkingDirectory().getChildFile (path).getFullPathName();

        return paths;
    }

    // Files opened while Polaris is running arrive here, from the other instance. All JUCE apps get each other's messages.
    void actionListenerCallback (const juce::String& message) override
    {
        if (! message.startsWith (messageStart))
            return;

        openFiles (juce::StringArray::fromLines (message.substring (messageStart.length())));
        window->toFront (true);
    }

    // Explorer starts Polaris once for each selected file, and they arrive in any order. So wait until
    // no more come, then add them sorted by name and play the first one.
    void openFiles (const juce::StringArray& paths)
    {
        if (paths.isEmpty())
            return;

        filesToOpen.push_back (paths);
        startTimer (200);   // they come about 10 ms apart
    }

    void timerCallback() override
    {
        stopTimer();

        // Files given together on one command line stay in that order
        std::sort (filesToOpen.begin(), filesToOpen.end(), [] (const juce::StringArray& a, const juce::StringArray& b)
        {
            return a[0].compareNatural (b[0]) < 0;
        });

        juce::StringArray paths;

        for (const auto& group : filesToOpen)
            paths.addArray (group);

        filesToOpen.clear();
        window->getMainComponent().addFiles (paths, true);
    }

    const juce::String messageStart { "Polaris/open\n" };
    juce::InterProcessLock instanceLock { "Polaris" };
    DarkLookAndFeel lookAndFeel;
    std::unique_ptr<MainWindow> window;
    std::vector<juce::StringArray> filesToOpen;
};

START_JUCE_APPLICATION (PolarisApplication)
