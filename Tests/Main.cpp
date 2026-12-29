// Polaris unit tests: runs every juce::UnitTest in this project. Exit code 0 = all passed.
//
// Run:  bin\<Config>\Tests\Polaris_Tests.exe           all tests
//       bin\<Config>\Tests\Polaris_Tests.exe Player    only the tests in one category (FileSearch, Player, Playlist, SingleInstance)

#include <juce_events/juce_events.h>
#include <iostream>

namespace
{
    // Prints every test result line as it comes
    class ConsoleRunner : public juce::UnitTestRunner
    {
        void logMessage (const juce::String& message) override
        {
            std::cout << message << std::endl;
        }
    };
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juce;   // the player needs JUCE's message manager

    ConsoleRunner runner;
    runner.setAssertOnFailure (false);

    if (argc > 1)
        runner.runTestsInCategory (argv[1]);
    else
        runner.runAllTests();

    int checks = 0, failures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        checks   += runner.getResult (i)->passes + runner.getResult (i)->failures;
        failures += runner.getResult (i)->failures;
    }

    const auto passed = failures == 0 && checks > 0;
    std::cout << "\n" << (passed ? "ALL TESTS PASSED" : "TESTS FAILED")
              << " (" << checks << " checks, " << failures << " failed)" << std::endl;
    return passed ? 0 : 1;
}
