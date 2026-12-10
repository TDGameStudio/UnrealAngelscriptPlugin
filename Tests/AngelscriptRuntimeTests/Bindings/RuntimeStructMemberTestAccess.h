#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Text.h"
#include "Misc/AutomationTest.h"
#include "UObject/Object.h"
#include "UObject/NoExportTypes.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/WeakObjectPtrTemplates.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptStructMemberAccess
{
struct FPropertyBindingPathIndirection
{
	const FProperty* Property = nullptr;
	const void* Address = nullptr;

	const FProperty* GetProperty() const { return Property; }
	const void* GetPropertyAddress() const { return Address; }
};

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

	const UStruct* CurrentStruct = Object->GetClass();
	const void* CurrentContainer = Object;
	const FProperty* CurrentProp = nullptr;
	const void* CurrentAddr = nullptr;

	TArray<FString> Segments;
	FString(Path).ParseIntoArray(Segments, TEXT("."), true);
	if (Segments.IsEmpty())
	{
		if (OutError) *OutError = TEXT("Empty property path");
		Test.AddError(FString::Printf(TEXT("Failed to parse property path '%.*s'"), Path.Len(), Path.GetData()));
		return false;
	}

	for (int32 SegIdx = 0; SegIdx < Segments.Num(); ++SegIdx)
	{
		FString Seg = Segments[SegIdx];
		int32 ArrayIndex = INDEX_NONE;
		int32 OpenBracket = INDEX_NONE;
		if (Seg.FindChar(TEXT('['), OpenBracket))
		{
			int32 CloseBracket = INDEX_NONE;
			if (!Seg.FindChar(TEXT(']'), CloseBracket) || CloseBracket <= OpenBracket + 1)
			{
				if (OutError) *OutError = TEXT("Malformed array index");
				Test.AddError(FString::Printf(TEXT("Failed to parse property path '%.*s'"), Path.Len(), Path.GetData()));
				return false;
			}
			ArrayIndex = FCString::Atoi(*Seg.Mid(OpenBracket + 1, CloseBracket - OpenBracket - 1));
			Seg = Seg.Left(OpenBracket);
		}

		if (!CurrentStruct || !CurrentContainer)
		{
			if (OutError) *OutError = TEXT("Null intermediate container");
			Test.AddError(FString::Printf(TEXT("Failed to resolve property path '%.*s' on %s"), Path.Len(), Path.GetData(), *Object->GetClass()->GetName()));
			return false;
		}

		const FProperty* Prop = CurrentStruct->FindPropertyByName(FName(*Seg));
		if (!Prop)
		{
			if (OutError) *OutError = FString::Printf(TEXT("Property '%s' not found on '%s'"), *Seg, *CurrentStruct->GetName());
			Test.AddError(FString::Printf(TEXT("Failed to resolve property path '%.*s' on %s"), Path.Len(), Path.GetData(), *Object->GetClass()->GetName()));
			return false;
		}

		const void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(CurrentContainer);
		if (ArrayIndex != INDEX_NONE)
		{
			if (const FArrayProperty* ArrayProp = CastField<const FArrayProperty>(Prop))
			{
				FScriptArrayHelper Helper(ArrayProp, ValuePtr);
				if (!Helper.IsValidIndex(ArrayIndex))
				{
					if (OutError) *OutError = TEXT("Array index out of bounds");
					Test.AddError(FString::Printf(TEXT("Array index out of bounds in '%.*s'"), Path.Len(), Path.GetData()));
					return false;
				}
				Prop = ArrayProp->Inner;
				ValuePtr = Helper.GetRawPtr(ArrayIndex);
			}
			else if (ArrayIndex >= 0 && ArrayIndex < Prop->ArrayDim)
			{
				ValuePtr = Prop->ContainerPtrToValuePtr<void>(CurrentContainer, ArrayIndex);
			}
			else
			{
				if (OutError) *OutError = TEXT("Indexed non-array property");
				Test.AddError(FString::Printf(TEXT("Failed to index '%.*s'"), Path.Len(), Path.GetData()));
				return false;
			}
		}

		CurrentProp = Prop;
		CurrentAddr = ValuePtr;

		if (SegIdx + 1 < Segments.Num())
		{
			if (const FStructProperty* StructProp = CastField<const FStructProperty>(Prop))
			{
				CurrentStruct = StructProp->Struct;
				CurrentContainer = ValuePtr;
			}
			else if (const FObjectPropertyBase* ObjProp = CastField<const FObjectPropertyBase>(Prop))
			{
				UObject* SubObj = ObjProp->GetObjectPropertyValue(ValuePtr);
				CurrentStruct = SubObj ? SubObj->GetClass() : nullptr;
				CurrentContainer = SubObj;
			}
			else
			{
				CurrentStruct = nullptr;
				CurrentContainer = nullptr;
			}
		}
	}

	OutLeaf.Property = CurrentProp;
	OutLeaf.Address = CurrentAddr;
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
