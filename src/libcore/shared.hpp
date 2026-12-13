#pragma once

#include <libcore/bound.hpp>
#include <stddef.h>
#include <utility>

namespace fc
{

template <typename T>
class SharedPtr
{
public:
    using Deleter = void(void *);

    // gnu::may_alias is used
    // because the compiler always assume that:
    // SharedPtr<int>::ControlBlock and SharedPtr<float>::ControlBlock are different types and will not alias each other
    // but with static_pointer_cast it is possible to share the same controlblock but not the type
    // https://anqur.lu/post/20250305-c-as-an-ir/
    struct [[gnu::may_alias]] ControlBlock
    {
        size_t ref_count = 1;
        Deleter *deleter = nullptr;
        T data = {};

        ControlBlock() = default;

        template <typename... Args>
        ControlBlock(Args &&...args)
            : data(std::forward<Args>(args)...)
        {
        }
    };

private:
    // default deleter for SharedPtr<T>::ControlBlock so ~T is called when ref_count reaches 0
    // this is for handling virtual destructors
    static void default_delete(void *p)
    {
        delete static_cast<ControlBlock *>(p);
    }

    static void release(ControlBlock *cb)
    {
        if (cb == nullptr)
            return;
        cb->ref_count--;

        if (cb->ref_count == 0)
            cb->deleter(cb);
    }

public:
    ControlBlock *control_block = nullptr;

    template <typename T2>
    SharedPtr<T2> static_pointer_cast() const
    {
        SharedPtr<T2> ptr = {};

        if (control_block)
            control_block->ref_count++;

        ptr.control_block = (typename SharedPtr<T2>::ControlBlock *)control_block;
        return ptr;
    }

    template <typename... Args>
    static SharedPtr<T> make(Args &&...args)
    {
        return SharedPtr<T>(new ControlBlock(std::forward<Args>(args)...));
    }

    explicit operator bool() const { return control_block != nullptr; }

    SharedPtr() = default;

    explicit SharedPtr(ControlBlock *cb, Deleter deleter = &default_delete)
        : control_block(cb)
    {
        if (control_block != nullptr)
            control_block->deleter = deleter;
    }

    SharedPtr(SharedPtr &&val)
        : control_block(val.control_block)
    {
        val.control_block = nullptr;
    }

    SharedPtr(const SharedPtr &copy)
        : control_block(copy.control_block)
    {
        if (control_block)
            control_block->ref_count++;
    }

    T &operator*() bounded$
    {
        return control_block->data;
    }

    T const &operator*() const bounded$
    {
        return control_block->data;
    }

    T *operator->() bounded$
    {
        return &(control_block->data);
    }

    T const *operator->() const bounded$
    {
        return &(control_block->data);
    }

    SharedPtr &operator=(SharedPtr &&other)
    {
        if (this != &other)
        {
            auto *old = control_block;
            control_block = other.control_block;
            other.control_block = nullptr;
            release(old);
        }
        return *this;
    }

    SharedPtr &operator=(const SharedPtr &other)
    {
        if (this->control_block != other.control_block)
        {
            auto *next = other.control_block;

            if (next)
                next->ref_count++;

            auto *old = control_block;
            control_block = next;
            release(old);
        }
        return *this;
    }

    ~SharedPtr()
    {
        auto *old = control_block;
        control_block = nullptr;
        release(old);
    }
};
} // namespace fc
