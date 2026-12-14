#pragma once

#include <libcore/lock/lock.hpp>
#include <stddef.h>
#include <stdint.h>
struct ReceivedIpcMessage;

namespace kernel
{

struct BlockMutex
{
    fc::Lock lock = {};

    // if a task block a mutex, then it release it, then relock it but another task wait on the old one,
    // acquire_uid will change
    size_t acquire_uid = 0;

    bool mutex_acquire()
    {
        lock.lock();
        return true;
    }

    // note: need to be done in a single instruction because,
    // before we did:
    // if(try_lock) { release(); return false; } else { release(); return true; }
    // but we could have a release() called by another task between the try_lock
    // and the release() leading to a double release()
    bool mutex_release()
    {
        return lock._locked.exchange(0, fc::MemoryOrder::AcqRel) != 0;
    }

    bool mutex_value()
    {
        return lock.view_locked();
    }
};

} // namespace kernel
