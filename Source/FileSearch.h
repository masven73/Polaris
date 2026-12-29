#pragma once

#include <juce_core/juce_core.h>
#include <functional>

//==============================================================================
// Replaces the folders in a list of paths with the files in them, sorted by path with numbers in counting order.
// Files keep their place in the list. Only gives files that canOpen accepts.
// Can take long, so run it in the background: it gives up, with nothing found, when shouldStop returns true.
juce::Array<juce::File> findFiles (const juce::StringArray& paths,
                                   const std::function<bool (const juce::File&)>& canOpen,
                                   const std::function<bool()>& shouldStop);
