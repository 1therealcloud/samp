#ifndef MODELARRAY_H
#define MODELARRAY_H

#include <stdlib.h>
#include <windows.h>

// One pointer-array template behind the model arrays: each instantiation has
// its own Resize/Insert copy in the original (the names are ours).
template <class T>
struct CModelArray
{
    // 0x000bbc60 (material), 0x000bbc70 (mesh)
    CModelArray()
    {
        items = 0;
        count = 0;
    }
    // inline
    T Get(DWORD index)
    {
        if (index >= count)
            return 0;
        return items[index];
    }
    // inline
    DWORD GetCount()
    {
        return count;
    }
    // 0x0000d610 (geometry), 0x0000d5f0 (material), 0x0000d600 (mesh)
    ~CModelArray()
    {
        Clear();
    }
    // 0x0000cf80 (geometry), 0x0000cfa0 (material), 0x0000cfb0 (mesh)
    void Clear()
    {
        Resize(0);
    }

    T* items;
    DWORD count;
    // 0x0000cfc0 (records)
    bool Remove(DWORD index);
    // 0x0000cff0 (records)
    bool Set(DWORD index, T value);
    // 0x0000c4e0 (records), 0x0000c550 (material), 0x0000c5c0 (mesh), 0x0000c630 (geometry)
    bool Resize(DWORD size);
    // 0x0000c6a0 (records)
    void Trim();
    // 0x000bbe20 (geometry), 0x000bcdb0 (material), 0x000bce10 (mesh)
    DWORD Insert(T value)
    {
        DWORD previous = count, index = 0;
        if (previous)
        {
            T* entries = items;
            T* slot = entries;
            do
            {
                if (!*slot)
                {
                    if ((LONG)index >= 0)
                    {
                        entries[index] = value;
                        return index;
                    }
                    break;
                }
                ++index;
                ++slot;
            }
            while (index != previous);
        }
        if (!Resize(previous + 1))
            return 0xffffffff;
        items[previous] = value;
        return previous;
    }
};

template <class T>
bool CModelArray<T>::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    T* replacement = (T*)realloc(items, size * 4);
    if (!replacement)
        return false;
    items = replacement;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

template <class T>
void CModelArray<T>::Trim()
{
    DWORD size = GetCount();
    DWORD i = 0;
    DWORD last = 0xffffffff;
    if (size)
    {
        T* item = items;
        do
        {
            if (*item)
                last = i;
            ++i;
            ++item;
        }
        while (i != size);
    }
    if (last == 0xffffffff)
        Resize(0);
    else
        Resize(last + 1);
}

template <class T>
bool CModelArray<T>::Remove(DWORD index)
{
    if (index >= GetCount())
        return false;
    items[index] = 0;
    Trim();
    return true;
}

template <class T>
bool CModelArray<T>::Set(DWORD index, T value)
{
    if (index >= GetCount() && !Resize(index + 1))
        return false;
    items[index] = value;
    return true;
}

#endif // MODELARRAY_H
