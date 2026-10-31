#pragma once
#include "AngelscriptInclude.h"
class asCDefinitions;
class asCObjectType;
namespace UE::Angelscript::Private
{
    bool BindNativeSoftReferenceInstance(asCDefinitions& Definitions,asCObjectType& Instance);
    bool BindNativeWeakReferenceInstance(asCDefinitions& Definitions,asCObjectType& Instance);
}
