#pragma once

#include "Containers/UnrealString.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

namespace AngelscriptTestPropertyPaths
{
	inline bool ResolvePropertyPath(const UObject* Object, const TCHAR* Path, const FProperty*& Field, const void*& Value)
	{
		TArray<FString> Segments;
		FString(Path).ParseIntoArray(Segments, TEXT("."), false);
		const UStruct* Struct = Object->GetClass();
		Value = Object;
		for (int32 Index = 0; Index < Segments.Num(); ++Index)
		{
			FString Name, ArrayIndex;
			const bool bIndexed = Segments[Index].Split(TEXT("["), &Name, &ArrayIndex);
			if (!bIndexed) Name = Segments[Index];
			Field = FindFProperty<FProperty>(Struct, *Name);
			if (!Field) return false;
			Value = Field->ContainerPtrToValuePtr<void>(Value);
			if (bIndexed)
			{
				int32 Element = INDEX_NONE;
				const auto* Array = CastField<FArrayProperty>(Field);
				if (!Array || !ArrayIndex.RemoveFromEnd(TEXT("]")) || !LexTryParseString(Element, *ArrayIndex)) return false;
				FScriptArrayHelper Elements(Array, Value);
				if (!Elements.IsValidIndex(Element)) return false;
				Field = Array->Inner;
				Value = Elements.GetRawPtr(Element);
			}
			if (Index + 1 == Segments.Num()) return true;
			const auto* Nested = CastField<FStructProperty>(Field);
			if (!Nested) return false;
			Struct = Nested->Struct;
		}
		return false;
	}

	template<typename Property, typename T>
	bool VerifyByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, const T& Expected, const TCHAR* Label)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Typed = CastField<Property>(Field);
		return Test.TestNotNull(Path, Typed) && Test.TestEqual(Label, Typed->GetPropertyValue(Value), Expected);
	}

	inline bool GetArrayNumByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32& Count)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Array = CastField<FArrayProperty>(Field);
		if (!Test.TestNotNull(Path, Array)) return false;
		Count = FScriptArrayHelper(Array, Value).Num();
		return true;
	}

	template<typename Property, typename T>
	bool WriteNativePropertyAtPath(FAutomationTestBase& Test, UObject* Object, const TCHAR* Path, const T& NewValue)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Typed = CastField<Property>(Field);
		if (!Test.TestNotNull(Path, Typed)) return false;
		Typed->SetPropertyValue(const_cast<void*>(Value), NewValue);
		return true;
	}

	inline bool CountNativeMapAtPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32& Count)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Map = CastField<FMapProperty>(Field);
		if (!Test.TestNotNull(Path, Map)) return false;
		Count = FScriptMapHelper(Map, Value).Num();
		return true;
	}


	template<typename T>
	bool ReadIntStructMapValueAtPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32 Key, T& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Map = CastField<FMapProperty>(Field);
		if (!Test.TestNotNull(Path, Map) || !Test.TestNotNull(TEXT("Map key is int"), CastField<FIntProperty>(Map->KeyProp))) return false;
		const auto* ValueType = CastField<FStructProperty>(Map->ValueProp);
		if (!Test.TestTrue(TEXT("Map value has the original struct type"), ValueType && ValueType->Struct == TBaseStructure<T>::Get())) return false;
		const void* Found = FScriptMapHelper(Map, Value).FindValueFromHash(&Key);
		if (!Test.TestNotNull(TEXT("Find the original map key"), Found)) return false;
		ValueType->CopyCompleteValue(&Out, Found);
		return true;
	}
}

#endif
