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
