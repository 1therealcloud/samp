#ifndef KDFF_ARRAY_H
#define KDFF_ARRAY_H

#include <stdlib.h>

#pragma pack(push, 1)
// Array of pointers, the pointed objects belong to the user of the array.
template <class T>
class CPointerArray
{
public:
    T** Items;
    unsigned int Count;

    CPointerArray() : Items(0), Count(0) {}
    ~CPointerArray() { Clear(); }

    void Clear()
    {
        if (Items)
        {
            free(Items);
            Items = 0;
        }
        Count = 0;
    }

    bool Resize(unsigned int NewCount);
    T* Get(unsigned int Index)
    {
        if (Index >= Count)
            return 0;
        return Items[Index];
    }

    int FindFree()
    {
        for (unsigned int i = 0; i != Count; i++)
            if (!Items[i])
                return i;
        return -1;
    }

    int Add(T* Value);
};

// 0x00001d10
template <class T>
bool CPointerArray<T>::Resize(unsigned int NewCount)
{
    if (!NewCount)
    {
        Clear();
        return true;
    }
    T** Resized = (T**)realloc(Items, NewCount * sizeof(T*));
    if (!Resized)
        return false;
    Items = Resized;
    if (Count < NewCount)
    {
        for (unsigned int i = Count; i != NewCount; i++)
            Items[i] = 0;
    }
    Count = NewCount;
    return true;
}

// 0x00003b30
template <class T>
int CPointerArray<T>::Add(T* Value)
{
    int Index = FindFree();
    if (Index >= 0)
    {
        Items[Index] = Value;
        return Index;
    }
    Index = Count;
    if (!Resize(Count + 1))
        return -1;
    Items[Index] = Value;
    return Index;
}
#pragma pack(pop)

#endif
