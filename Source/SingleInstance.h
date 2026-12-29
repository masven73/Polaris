#pragma once

#include <juce_events/juce_events.h>

//==============================================================================
// Lets one instance of the app run, and the others pass their files on to it.
// JUCE's own way (moreThanOneInstanceAllowed) sends to the windows of all JUCE apps, also to other instances that are
// sending. When Explorer starts many at once, they wait for each other, for up to 8 seconds. This sends to the first only.
class SingleInstance : private juce::AsyncUpdater
{
public:
    // The first instance with this name gets the files of the others in onFiles, on the message thread
    SingleInstance (const juce::String& name, std::function<void (const juce::StringArray&)> onFiles);
    ~SingleInstance() override;

    bool isFirst() const noexcept    { return isFirstInstance; }

    // Returns false if the first instance didn't answer within a few seconds. Paths must be full paths.
    bool sendToFirst (const juce::StringArray& paths) const;

private:
    struct Window;

    void handleAsyncUpdate() override;

    const juce::String windowClass;
    const std::function<void (const juce::StringArray&)> callback;
    juce::InterProcessLock lock;
    const bool isFirstInstance;
    std::vector<juce::StringArray> received;
    std::unique_ptr<Window> window;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SingleInstance)
};
