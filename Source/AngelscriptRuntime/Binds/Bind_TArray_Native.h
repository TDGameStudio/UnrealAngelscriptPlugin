#pragma once
#include "AngelscriptInclude.h"

class asCASTContext;
class asCGenericType;
struct asSExternalCallable;
class asCDefinitions;
class asCObjectType;

namespace UE::Angelscript::Private
{
	bool DescribeNativeArrayInstance(asCASTContext& Context, const asCGenericType& Generic, TArray<asSExternalCallable>& Out);
	bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance);
}
