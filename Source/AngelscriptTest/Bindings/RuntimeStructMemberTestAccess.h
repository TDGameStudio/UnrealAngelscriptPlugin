#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Text.h"
#include "Misc/AutomationTest.h"
#include "PropertyBindingDataView.h"
#include "PropertyBindingPath.h"
#include "UObject/Object.h"
#include "UObject/NoExportTypes.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/WeakObjectPtrTemplates.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptStructMemberAccess
{
inline bool ResolvePathOnObject(
	FAutomationTestBase& Test,
	UObject* Object,
	FStringView Path,
	FPropertyBindingPathIndirection& OutLeaf,
	FString* OutError = nullptr)
{
	if (!Test.TestNotNull(TEXT("Reflective access requires a valid UObject"), Object))
	{
		return false;
	}

	FPropertyBindingPath BindingPath;
	if (!BindingPath.FromString(Path))
	{
		Test.AddError(FString::Printf(TEXT("Failed to parse property path '%.*s'"), Path.Len(), Path.GetData()));
		return false;
	}

	TArray<FPropertyBindingPathIndirection> Indirections;
	FString LocalError;
	const bool bResolved = BindingPath.ResolveIndirectionsWithValue(
		FPropertyBindingDataView(Object->GetClass(), Object),
		Indirections,
		OutError != nullptr ? OutError : &LocalError);

	if (!bResolved || Indirections.Num() == 0)
	{
		const FString& ErrorText = OutError != nullptr ? *OutError : LocalError;
		Test.AddError(FString::Printf(
			TEXT("Failed to resolve property path '%.*s' on %s: %s"),
			Path.Len(), Path.GetData(),
			*Object->GetClass()->GetName(),
			ErrorText.IsEmpty() ? TEXT("<no detail>") : *ErrorText));
		return false;
	}

	OutLeaf = Indirections.Last();
	return true;
}

template <typename StructType>
bool GetStructByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, StructType& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FStructProperty* StructProp = CastField<const FStructProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a USTRUCT"), Path.Len(), Path.GetData()),
			StructProp))
	{
		return false;
	}

	// Use TBaseStructure<T>::Get() so core types like FVector (which don't
	// declare a StaticStruct() member) are still supported.
	const UScriptStruct* ExpectedStruct = TBaseStructure<StructType>::Get();
	if (!Test.TestTrue(
			*FString::Printf(TEXT("USTRUCT property '%.*s' should match expected struct type"),
				Path.Len(), Path.GetData()),
			StructProp->Struct != nullptr && ExpectedStruct != nullptr
			&& StructProp->Struct->IsChildOf(ExpectedStruct)))
	{
		return false;
	}

	OutValue = *static_cast<const StructType*>(Leaf.GetPropertyAddress());
	return true;
}

inline bool GetObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FObjectPropertyBase* ObjProp = CastField<const FObjectPropertyBase>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a UObject reference"), Path.Len(), Path.GetData()),
			ObjProp))
	{
		return false;
	}

	OutValue = ObjProp->GetObjectPropertyValue(Leaf.GetPropertyAddress());
	return true;
}

inline bool GetWeakObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutObject)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FWeakObjectProperty* WeakProp = CastField<const FWeakObjectProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TWeakObjectPtr"), Path.Len(), Path.GetData()),
			WeakProp))
	{
		return false;
	}

	OutObject = WeakProp->GetObjectPropertyValue(Leaf.GetPropertyAddress());
	return true;
}

inline bool GetSoftObjectPathByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, FSoftObjectPath& OutPath)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FSoftObjectProperty* SoftProp = CastField<const FSoftObjectProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TSoftObjectPtr"), Path.Len(), Path.GetData()),
			SoftProp))
	{
		return false;
	}

	// FSoftObjectProperty stores an FSoftObjectPtr which embeds an FSoftObjectPath.
	const FSoftObjectPtr* SoftRef = static_cast<const FSoftObjectPtr*>(Leaf.GetPropertyAddress());
	OutPath = SoftRef->ToSoftObjectPath();
	return true;
}

inline bool GetSoftClassPathByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, FSoftObjectPath& OutPath)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FSoftClassProperty* SoftClassProp = CastField<const FSoftClassProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TSoftClassPtr"), Path.Len(), Path.GetData()),
			SoftClassProp))
	{
		return false;
	}

	const FSoftObjectPtr* SoftRef = static_cast<const FSoftObjectPtr*>(Leaf.GetPropertyAddress());
	OutPath = SoftRef->ToSoftObjectPath();
	return true;
}

inline bool GetTextByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, FText& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FTextProperty* TextProp = CastField<const FTextProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be FText"), Path.Len(), Path.GetData()),
			TextProp))
	{
		return false;
	}

	OutValue = TextProp->GetPropertyValue(Leaf.GetPropertyAddress());
	return true;
}
}
#endif
