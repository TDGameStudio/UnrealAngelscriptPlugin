#pragma once
#include "AngelscriptInclude.h"

class asCDefinitions;
class asCObjectType;

namespace UE::Angelscript::Private
{
	bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance);
}
