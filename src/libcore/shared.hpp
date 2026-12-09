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
    // gnu::may_alias is used
    // because the compiler always assume that:
    // SharedPtr<int>::ControlBlock and SharedPtr<float>::ControlBlock are different types and will not alias each other
    // but with static_pointer_cast it is possible to share the same controlblock but not the type
    // https://anqur.lu/post/20250305-c-as-an-ir/
    struct [[gnu::may_alias]] ControlBlock
    {
        size_t ref_count = {};

        T data = {};

        ControlBlock() = default;

        template <typename... Args>
        ControlBlock(Args &&...args)
            : data(std::forward<Args>(args)...)
        {
        }
    };

    ControlBlock *control_block;

    template <typename T2>
    SharedPtr<T2> static_pointer_cast()
    {
        SharedPtr<T2> ptr = {};
        if (control_block)
        {
            control_block->ref_count++;
        }
        ptr.control_block = (typename SharedPtr<T2>::ControlBlock *)control_block;
        return ptr;
    }

    template <typename... Args>
    static SharedPtr<T> make(Args &&...args)
    {
        SharedPtr<T> ptr = {};
        ptr.control_block = new ControlBlock(std::forward<Args>(args)...);

        ptr.control_block->ref_count = 1;
        return ptr;
    }

    explicit operator bool() const { return control_block != nullptr; }

    SharedPtr()
        : control_block(nullptr)

    {
    }

    SharedPtr(SharedPtr &&val)
        : control_block(val.control_block)
    {
        val.control_block = nullptr;
    }

    SharedPtr(const SharedPtr &copy)
    {
        control_block = copy.control_block;
        if (control_block)
        {
            control_block->ref_count++;
        }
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
        if (this->control_block != other.control_block)
        {
            if (control_block && --(control_block->ref_count) == 0)
            {
                delete control_block;
            }
            control_block = other.control_block;
            other.control_block = nullptr;
        }
        return *this;
    }

    SharedPtr &operator=(const SharedPtr &other)
    {
        if (this->control_block != other.control_block)
        {
            if (control_block)
            {
                control_block->ref_count--;
                if (control_block->ref_count == 0)
                {

                    delete control_block;
                }
            }
            control_block = other.control_block;
            if (control_block)
            {
                control_block->ref_count++;
            }
        }
        return *this;
    }

    ~SharedPtr()
    {
        if (control_block != nullptr)
        {
            control_block->ref_count--;
            if (control_block->ref_count == 0)
            {
                delete control_block;
            }
        }

        control_block = nullptr;
    }
};
} // namespace fc
