#pragma once
#include "AngelscriptInclude.h"

class asCASTContext;
class asCGenericType;
struct asSExternalCallable;
class asCDefinitions;
class asCObjectType;

namespace UE::Angelscript::Private
{
	bool DescribeNativeArrayInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out);
	bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance);
	bool DescribeNativeArrayIteratorInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out);
	bool BindNativeArrayIteratorInstance(asCDefinitions& Definitions, asCObjectType& Instance);
}
