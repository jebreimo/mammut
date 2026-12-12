#include "ProcessRunner.h"

#include <mammut/error.h>

class ProcessRunner::Window : public juce::ThreadWithProgressWindow {
public:
    Window(ProcessRunner& runner, const juce::String& title, Job jobToRun, Done onDone)
        : ThreadWithProgressWindow(title, true, false), owner(runner), job(std::move(jobToRun)),
          done(std::move(onDone))
    {
    }

    void start()
    {
        pollTimer.startTimer(50);
        launchThread();
    }

    void run() override
    {
        try {
            job(progress);
        } catch (const mammut::Error& e) {
            error = e.what();
        } catch (const std::exception& e) {
            error = juce::String("Unexpected error: ") + e.what();
        }
    }

    void threadComplete(bool) override
    {
        pollTimer.stopTimer();
        // Destroy this window after the call returns, then report.
        auto callback = std::move(done);
        auto message = error;
        std::weak_ptr<bool> runnerAlive = owner.alive;
        juce::MessageManager::callAsync([&runner = owner, runnerAlive, callback, message] {
            if (runnerAlive.expired())
                return;
            runner.window.reset();
            if (callback)
                callback(message);
        });
    }

private:
    ProcessRunner& owner;
    Job job;
    Done done;
    mammut::Progress progress;
    juce::String error;
    juce::TimedCallback pollTimer{[this] { setProgress(progress.fraction()); }};
};

ProcessRunner::ProcessRunner() = default;

ProcessRunner::~ProcessRunner()
{
    alive.reset();
    if (window)
        window->stopThread(-1);
}

void ProcessRunner::run(const juce::String& title, Job job, Done done)
{
    jassert(!isBusy());
    window = std::make_unique<Window>(*this, title, std::move(job), std::move(done));
    window->start();
}
