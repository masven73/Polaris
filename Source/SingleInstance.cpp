#include "SingleInstance.h"

#define NOMINMAX
#include <windows.h>

namespace
{
    constexpr ULONG_PTR filesMessage = 0x506f6c61;   // "Pola"
    constexpr int timeoutMs = 5000;
}

// An invisible window that only receives messages
struct SingleInstance::Window
{
    explicit Window (SingleInstance& ownerToUse) : owner (ownerToUse)
    {
        WNDCLASSEXW info {};
        info.cbSize        = sizeof (info);
        info.lpfnWndProc   = handleMessage;
        info.hInstance     = GetModuleHandleW (nullptr);
        info.lpszClassName = owner.windowClass.toWideCharPointer();
        RegisterClassExW (&info);

        handle = CreateWindowExW (0, info.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, info.hInstance, nullptr);
        jassert (handle != nullptr);
        SetWindowLongPtrW (handle, GWLP_USERDATA, (LONG_PTR) this);
    }

    ~Window()
    {
        DestroyWindow (handle);
        UnregisterClassW (owner.windowClass.toWideCharPointer(), GetModuleHandleW (nullptr));
    }

    // Only stores the files: the sender waits until this returns
    static LRESULT CALLBACK handleMessage (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        auto* window = (Window*) GetWindowLongPtrW (hwnd, GWLP_USERDATA);

        if (message != WM_COPYDATA || window == nullptr)
            return DefWindowProcW (hwnd, message, wParam, lParam);

        const auto& data = *(const COPYDATASTRUCT*) lParam;

        if (data.dwData != filesMessage)
            return FALSE;

        const auto text = juce::String::fromUTF8 ((const char*) data.lpData, (int) data.cbData);
        window->owner.received.push_back (juce::StringArray::fromLines (text));
        window->owner.triggerAsyncUpdate();
        return TRUE;
    }

    SingleInstance& owner;
    HWND handle = nullptr;
};

//==============================================================================
SingleInstance::SingleInstance (const juce::String& name, std::function<void (const juce::StringArray&)> onFiles)
    : windowClass (name + "_SingleInstance"),
      callback (std::move (onFiles)),
      lock (name),
      isFirstInstance (lock.enter (0))
{
    if (isFirstInstance)
        window = std::make_unique<Window> (*this);
}

SingleInstance::~SingleInstance()
{
    window.reset();
    cancelPendingUpdate();
}

bool SingleInstance::sendToFirst (const juce::StringArray& paths) const
{
    const auto text = paths.joinIntoString ("\n");
    const auto start = juce::Time::getMillisecondCounter();

    // The first instance may have started just now, and not have its window yet
    auto* target = FindWindowExW (HWND_MESSAGE, nullptr, windowClass.toWideCharPointer(), nullptr);

    while (target == nullptr && juce::Time::getMillisecondCounter() - start < (juce::uint32) timeoutMs)
    {
        juce::Thread::sleep (10);
        target = FindWindowExW (HWND_MESSAGE, nullptr, windowClass.toWideCharPointer(), nullptr);
    }

    if (target == nullptr)
        return false;

    COPYDATASTRUCT data {};
    data.dwData = filesMessage;
    data.cbData = (DWORD) text.getNumBytesAsUTF8();
    data.lpData = (void*) text.toRawUTF8();

    DWORD_PTR result = 0;
    return SendMessageTimeoutW (target, WM_COPYDATA, 0, (LPARAM) &data, SMTO_ABORTIFHUNG, timeoutMs, &result) != 0
           && result == TRUE;
}

void SingleInstance::handleAsyncUpdate()
{
    for (const auto& paths : std::exchange (received, {}))
        callback (paths);
}
