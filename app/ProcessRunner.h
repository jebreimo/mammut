#pragma once

#include <mammut/progress.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

// Runs one long core operation at a time on a background thread, showing a
// progress window. The operation must not touch any GUI state; `done` runs
// on the message thread afterwards.
class ProcessRunner {
public:
    using Job = std::function<void(mammut::Progress&)>;
    // Called with an empty string on success, or the error message.
    using Done = std::function<void(const juce::String& error)>;

    ProcessRunner();
    ~ProcessRunner();

    void run(const juce::String& title, Job job, Done done);

    bool isBusy() const { return window != nullptr; }

private:
    class Window;
    std::unique_ptr<Window> window;
    // Lets pending completion callbacks see that the runner is gone.
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
};
