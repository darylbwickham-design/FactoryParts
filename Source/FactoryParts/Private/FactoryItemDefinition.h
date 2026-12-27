#pragma once
#include "FactoryItem.h"

struct FFactoryItemDefinition
{
    const TCHAR* Id;
    const TCHAR* Alias;
    const TCHAR* Title;
    const TCHAR* Details;
    EResourceForm Form;
    EStackSize Stack;
    float Energy;
    float Radiation;
    const TCHAR* Peer;
    const TCHAR* Art;
    UClass* (*Descriptor)();
};

TConstArrayView<FFactoryItemDefinition> FactoryItemDefinitions();
