#pragma once
#include "AngelscriptInclude.h"
class asCDefinitions;
class asCObjectType;
namespace UE::Angelscript::Private
{
	bool BindNativeSubclassInstance(asCDefinitions& Definitions, asCObjectType& Instance);
}
