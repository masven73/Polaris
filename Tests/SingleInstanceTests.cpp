#include "SingleInstance.h"

#define NOMINMAX
#include <windows.h>
#include <thread>

class SingleInstanceTests : public juce::UnitTest
{
public:
    SingleInstanceTests() : juce::UnitTest ("Single instance", "SingleInstance") {}

    void runTest() override
    {
        beginTest ("Many instances at once all pass their files on to the first");

        const juce::String instanceName = "PolarisTest" + juce::String (GetCurrentProcessId());
        constexpr int numSenders = 20;
        juce::StringArray received;
        int numMessages = 0;

        SingleInstance first (instanceName, [&] (const juce::StringArray& paths) { received.addArray (paths); ++numMessages; });
        expect (first.isFirst());

        std::atomic<int> numSent { 0 }, numFirst { 0 }, numFinished { 0 };
        std::vector<std::thread> senders;

        for (int i = 0; i < numSenders; ++i)
        {
            senders.emplace_back ([&, i]
            {
                {
                    SingleInstance other (instanceName, nullptr);
                    numFirst += other.isFirst() ? 1 : 0;

                    // The last one has no files: that only brings the window to the front
                    const auto path = juce::String (L"C:\\M\u00fasica \u5317\\") + juce::String (i) + ".mp3";
                    numSent += other.sendToFirst (i == numSenders - 1 ? juce::StringArray() : juce::StringArray (path, "x")) ? 1 : 0;
                }

                ++numFinished;
            });
        }

        const auto start = juce::Time::getMillisecondCounter();

        while ((numFinished < numSenders || numMessages < numSent) && juce::Time::getMillisecondCounter() - start < 10000)
        {
            for (MSG message; PeekMessageW (&message, nullptr, 0, 0, PM_REMOVE);)
                DispatchMessageW (&message);

            juce::Thread::sleep (1);
        }

        for (auto& sender : senders)
            sender.join();

        expectEquals (numFirst.load(), 0);
        expectEquals (numSent.load(), numSenders);
        expectEquals (numMessages, numSenders);
        expectEquals (received.size(), 2 * (numSenders - 1));
        expect (received.contains (juce::String (L"C:\\M\u00fasica \u5317\\7.mp3")));
        expect (juce::Time::getMillisecondCounter() - start < 2000);
    }
};

static SingleInstanceTests singleInstanceTests;
