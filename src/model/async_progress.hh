// -*- mode: c++; -*-

#pragma once

#include <string>

// Progress sink for long load/save operations, following the NVI pattern: the
// public methods forward to private virtuals a front-end may override to drive
// a progress bar. The base is a no-op, so headless callers (e.g. the viewer)
// can pass a bare instance.
class AsyncProgress
{
public:
    virtual ~AsyncProgress() { }

    void setTarget(unsigned int target) { real_setTarget(target); }
    void setMessage(const std::string &msg) { real_setMessage(msg); }
    void Notify() { real_Notify(); }

    void incrementProgress()
    {
        real_incrementProgress();
        Notify();
    }

    void incrementWithMessage(const std::string &msg)
    {
        real_incrementProgress();
        setMessage(msg);
        Notify();
    }

private:
    virtual void real_setTarget(unsigned int) { }
    virtual void real_setMessage(const std::string &) { }
    virtual void real_incrementProgress() { }
    virtual void real_Notify() { }
};
