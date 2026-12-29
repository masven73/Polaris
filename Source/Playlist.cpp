#include "Playlist.h"

void Playlist::add (const juce::Array<juce::File>& files)
{
    for (const auto& file : files)
        tracks.push_back ({ file });
}

void Playlist::remove (const juce::SparseSet<int>& rows)
{
    for (int i = size(); --i >= 0;)
    {
        if (! rows.contains (i))
            continue;

        tracks.erase (tracks.begin() + i);

        if (i == current)
        {
            current = -1;
            gap = i;
        }
        else if (i < current)
        {
            --current;
        }
        else if (current < 0 && i < gap)
        {
            --gap;
        }
    }
}

int Playlist::getNext() const noexcept
{
    const auto next = current >= 0 ? current + 1 : gap;
    return isValidIndex (next) ? next : -1;
}

int Playlist::getPrevious() const noexcept
{
    const auto previous = (current >= 0 ? current : gap) - 1;
    return isValidIndex (previous) ? previous : -1;
}
