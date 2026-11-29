#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FRuntimeArrayOperationsFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/array-operations") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("ArrayOperations.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptArrayOperations_") + Id;
			return Result;
		}
	};
}

struct FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ExplicitIntegerArrayConstructionOwnsIndependentStorage()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeExplicitIntArray\n{\n"
			" UFUNCTION()\n TArray<int> Copy(const TArray<int>& Source)\n"
			" { TArray<int> Empty = TArray<int>(); Empty.Add(31);"
			" TArray<int> Result = TArray<int>(Source); Result.Add(Empty[0]); return Result; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeExplicitIntArray")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Copy = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Copy));
		struct FParameters { TArray<int32> Source; TArray<int32> ReturnValue; } Parameters{{17, 29}, {99}};
		Object->ProcessEvent(Copy, &Parameters);
		ASSERT_THAT(AreEqual(2, Parameters.Source.Num()));
		ASSERT_THAT(AreEqual(17, Parameters.Source[0])); ASSERT_THAT(AreEqual(29, Parameters.Source[1]));
		ASSERT_THAT(AreEqual(3, Parameters.ReturnValue.Num()));
		ASSERT_THAT(AreEqual(17, Parameters.ReturnValue[0])); ASSERT_THAT(AreEqual(29, Parameters.ReturnValue[1]));
		ASSERT_THAT(AreEqual(31, Parameters.ReturnValue[2]));
		Parameters.Source[0] = -1;
		Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
		ASSERT_THAT(AreEqual(17, Parameters.ReturnValue[0])); ASSERT_THAT(AreEqual(31, Parameters.ReturnValue[2]));
	}

	void ExplicitStringArrayCopyRetainsIndependentElements()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeExplicitStringArray\n{\n"
			" UFUNCTION()\n TArray<FString> Copy(const TArray<FString>& Source, const FString& Extra)\n"
			" { TArray<FString> Result = TArray<FString>(Source); Result.Add(Extra); return Result; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeExplicitStringArray")); ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Copy = Class->FindFunctionByName(TEXT("Copy")); ASSERT_THAT(IsNotNull(Copy));
		struct FParameters { TArray<FString> Source; FString Extra; TArray<FString> ReturnValue; }
			Parameters{{TEXT("source-\u5C3E")}, TEXT("extra-\u5DF4"), {TEXT("old")}};
		Object->ProcessEvent(Copy, &Parameters);
		ASSERT_THAT(AreEqual(1, Parameters.Source.Num()));
		ASSERT_THAT(AreEqual(2, Parameters.ReturnValue.Num()));
		Parameters.Source[0] = TEXT("changed-source"); Parameters.Extra = TEXT("changed-extra");
		Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
		ASSERT_THAT(AreEqual(FString(TEXT("source-\u5C3E")), Parameters.ReturnValue[0]));
		ASSERT_THAT(AreEqual(FString(TEXT("extra-\u5DF4")), Parameters.ReturnValue[1]));
	}

	void IndexedIntegerAssignmentUpdatesReflectedStorage()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeIntArrayWrite\n{\n UPROPERTY()\n TArray<int> Values;\n"
			" UFUNCTION()\n void Write(int Index, int Value) { Values[Index] = Value; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArrayWrite")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get()); Native = {3, 5, 7};
		UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
		struct FParameters { int32 Index; int32 Value; } Parameters{1, 29};
		Object->ProcessEvent(Write, &Parameters);
		ASSERT_THAT(AreEqual(3, Native.Num()));
		ASSERT_THAT(AreEqual(3, Native[0])); ASSERT_THAT(AreEqual(29, Native[1])); ASSERT_THAT(AreEqual(7, Native[2]));
	}

	void IndexedCompoundOperationsEvaluateIndexOnce()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeIntArrayCompound\n{\n UPROPERTY()\n TArray<int> Values;\n UPROPERTY()\n int Calls = 0;\n"
			" int NextIndex() { Calls += 1; return 0; }\n"
			" UFUNCTION()\n int Mutate() { Values[NextIndex()] += 3; return Values[NextIndex()]++; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArrayCompound")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		FIntProperty* Calls = FindFProperty<FIntProperty>(Class, TEXT("Calls")); ASSERT_THAT(IsNotNull(Calls));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get()); Native = {10, 20};
		UFunction* Mutate = Class->FindFunctionByName(TEXT("Mutate")); ASSERT_THAT(IsNotNull(Mutate));
		struct FParameters { int32 ReturnValue; } Parameters{MIN_int32};
		Object->ProcessEvent(Mutate, &Parameters);
		ASSERT_THAT(AreEqual(13, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(14, Native[0])); ASSERT_THAT(AreEqual(20, Native[1]));
		ASSERT_THAT(AreEqual(2, Calls->GetPropertyValue_InContainer(Object.Get())));
	}

	void IndexedIntegerInOutArgumentUpdatesElement()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeIntArrayInOut\n{\n UPROPERTY()\n TArray<int> Values;\n"
			" void Change(int&inout Value) { Value += 13; }\n"
			" UFUNCTION()\n void Mutate() { Change(Values[1]); }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArrayInOut")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<int32>>(Object.Get()); Native = {3, 5, 7};
		UFunction* Mutate = Class->FindFunctionByName(TEXT("Mutate")); ASSERT_THAT(IsNotNull(Mutate));
		Object->ProcessEvent(Mutate, nullptr);
		ASSERT_THAT(AreEqual(3, Native[0])); ASSERT_THAT(AreEqual(18, Native[1])); ASSERT_THAT(AreEqual(7, Native[2]));
	}

	void IndexedStringAssignmentOwnsInputStorage()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringArrayWrite\n{\n UPROPERTY()\n TArray<FString> Values;\n"
			" UFUNCTION()\n void Write(const FString& Value) { Values[0] = Value; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringArrayWrite")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<FString>>(Object.Get()); Native = {TEXT("old"), TEXT("neighbor")};
		UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
		struct FParameters { FString Value; } Parameters{TEXT("owned-\u5C3E\u5DF4")};
		Object->ProcessEvent(Write, &Parameters); Parameters.Value = TEXT("caller-changed");
		ASSERT_THAT(AreEqual(FString(TEXT("owned-\u5C3E\u5DF4")), Native[0]));
		ASSERT_THAT(AreEqual(FString(TEXT("neighbor")), Native[1]));
	}

	void ConstIndexedArrayWritesRejectTheCandidate()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeConstArrayWrite\n{\n"
			" void Change(const TArray<int>& Values) { Values[0] = 99; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("assignment-requires-modifiable-lvalue")), *Runtime.GetDiagnostic()));
		ASSERT_THAT(AreEqual(0, Runtime.GetPublishedModuleCount()));
		ASSERT_THAT(IsNull(Runtime.FindScriptClass(TEXT("URuntimeConstArrayWrite"))));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
	}

	void IndexedByteAssignmentPreservesNeighborElements()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeByteArrayWrite\n{\n UPROPERTY()\n TArray<uint8> Values;\n"
			" UFUNCTION()\n void Write(uint8 Value) { Values[1] = Value; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeByteArrayWrite")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		ASSERT_THAT(IsNotNull(CastField<FByteProperty>(Values->Inner)));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<uint8>>(Object.Get()); Native = {11, 22, 33, 44, 55, 66, 77, 88};
		UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
		struct FParameters { uint8 Value; } Parameters{219};
		Object->ProcessEvent(Write, &Parameters);
		ASSERT_THAT(AreEqual(8, Native.Num()));
		const uint8 Expected[] = {11, 219, 33, 44, 55, 66, 77, 88};
		for (int32 Index = 0; Index < Native.Num(); ++Index) ASSERT_THAT(AreEqual(Expected[Index], Native[Index]));
	}

	void IndexedDoubleAssignmentAndCompoundPreserveAllEightBytes()
	{
		FRuntimeArrayOperationsFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeDoubleArrayWrite\n{\n UPROPERTY()\n TArray<double> Values;\n"
			" UFUNCTION()\n void Write(double Value) { Values[1] = Value; Values[1] += 1.25; }\n}\n"))));
		FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeDoubleArrayWrite")); ASSERT_THAT(IsNotNull(Class));
		FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		auto& Native = *Values->ContainerPtrToValuePtr<TArray<double>>(Object.Get()); Native = {-13.25, 0.0, -100.125};
		UFunction* Write = Class->FindFunctionByName(TEXT("Write")); ASSERT_THAT(IsNotNull(Write));
		struct FParameters { double Value; } Parameters{42.625};
		Object->ProcessEvent(Write, &Parameters);
		ASSERT_THAT(IsTrue(Native[0] == -13.25)); ASSERT_THAT(IsTrue(Native[1] == 43.875)); ASSERT_THAT(IsTrue(Native[2] == -100.125));
		ASSERT_THAT(IsTrue(Parameters.Value == 42.625));
	}

    void CurrentSourceObjectArrayCanAppendItsTypedParameter()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "class URuntimeArrayElement { UPROPERTY() int Number = 17; }\n"
            "class URuntimeSourceObjectArray {\n"
            " UFUNCTION() TArray<URuntimeArrayElement> Make(URuntimeArrayElement Value) {\n"
            "  TArray<URuntimeArrayElement> Result; Result.Add(Value); return Result; }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeSourceObjectArray")); ASSERT_THAT(IsNotNull(Class));
        UClass* ElementClass = Runtime.FindScriptClass(TEXT("URuntimeArrayElement")); ASSERT_THAT(IsNotNull(ElementClass));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UObject> Element(NewObject<UObject>(GetTransientPackage(), ElementClass));
        UFunction* Make = Class->FindFunctionByName(TEXT("Make")); ASSERT_THAT(IsNotNull(Make));
        struct FParameters { UObject* Value; TArray<UObject*> ReturnValue; } Parameters{Element.Get()};
        Object->ProcessEvent(Make, &Parameters); ASSERT_THAT(AreEqual(1, Parameters.ReturnValue.Num()));
        ASSERT_THAT(IsTrue(Parameters.ReturnValue[0] == Element.Get()));
    }
    void EmptyDefaultsAndExplicitCapacityPreserveIndependentStringCopies()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
            "class URuntimeArrayEmpty {\n"
            " UPROPERTY() TArray<FString> Values;\n"
            " UFUNCTION() void ClearDefault() { Values.Empty(); }\n"
            " UFUNCTION() void Clear(int ReservedSize) { Values.Empty(ReservedSize); }\n}\n"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeArrayEmpty")); ASSERT_THAT(IsNotNull(Class));
        FArrayProperty* Values = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto& Native = *Values->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Native = {FString::ChrN(128, TCHAR(0x5c3e)), TEXT("second")};
        const TArray<FString> Copy = Native;
        UFunction* Clear = Class->FindFunctionByName(TEXT("Clear")); ASSERT_THAT(IsNotNull(Clear));
        struct FParameters { int32 ReservedSize; } Parameters{7};
        Object->ProcessEvent(Clear, &Parameters);
        ASSERT_THAT(AreEqual(0, Native.Num())); ASSERT_THAT(IsTrue(Native.Max() >= 7));
        Native.Add(TEXT("reused storage"));
        UFunction* ClearDefault = Class->FindFunctionByName(TEXT("ClearDefault")); ASSERT_THAT(IsNotNull(ClearDefault));
        Object->ProcessEvent(ClearDefault, nullptr);
        ASSERT_THAT(AreEqual(0, Native.Num())); ASSERT_THAT(AreEqual(0, Native.Max()));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(2, Copy.Num()));
        ASSERT_THAT(AreEqual(FString::ChrN(128, TCHAR(0x5c3e)), Copy[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("second")), Copy[1]));
    }
    void InsertionCopiesNativeStringsAndRemovalPreservesShiftedValues()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeStringArrayMutation
{
    UPROPERTY() TArray<FString> Values;
    UFUNCTION() void Mutate(const FString& Value) { Values.Insert(Value, 1); Values.RemoveAt(0); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringArrayMutation")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FStrProperty>(Property->Inner)));
        UFunction* Mutate = Class->FindFunctionByName(TEXT("Mutate")); ASSERT_THAT(IsNotNull(Mutate));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get()); Values = {TEXT("left"), TEXT("right")};
        struct FInput { FString Value; } Input{TEXT("inserted-\u5C3E\u5DF4")};
        Object->ProcessEvent(Mutate, &Input); Input.Value = TEXT("caller-changed-to-a-different-long-value");
        ASSERT_THAT(AreEqual(2, Values.Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("inserted-\u5C3E\u5DF4")), Values[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("right")), Values[1]));
        const TArray<FString> Detached = Values;
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("inserted-\u5C3E\u5DF4")), Detached[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("right")), Detached[1]));
    }

    void ReservePreservesStringsAndKeepsExistingCapacityForSmallerRequests()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeStringArrayReserve
{
    UPROPERTY() TArray<FString> Values;
    UFUNCTION() void Reserve(int Requested) { Values.Reserve(Requested); }
    UFUNCTION() void Defaults() { Values.Reserve(); }
    UFUNCTION() void Append(const FString& Value) { Values.Add(Value); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringArrayReserve")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FStrProperty>(Property->Inner)));
        UFunction* Reserve = Class->FindFunctionByName(TEXT("Reserve")); UFunction* Defaults = Class->FindFunctionByName(TEXT("Defaults"));
        UFunction* Append = Class->FindFunctionByName(TEXT("Append"));
        ASSERT_THAT(IsNotNull(Reserve)); ASSERT_THAT(IsNotNull(Defaults)); ASSERT_THAT(IsNotNull(Append));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Object->ProcessEvent(Defaults, nullptr); ASSERT_THAT(AreEqual(0, Values.Num())); ASSERT_THAT(AreEqual(0, Values.Max()));
        const FString First(TEXT("first-long-value-\u5C3E\u5DF4")), Second(TEXT("second-independent-string"));
        Values = {First, Second};
        struct FReserve { int32 Requested; } Input{Values.Max() + 128};
        Object->ProcessEvent(Reserve, &Input);
        ASSERT_THAT(AreEqual(2, Values.Num())); ASSERT_THAT(IsTrue(Values.Max() >= Input.Requested));
        ASSERT_THAT(AreEqual(First, Values[0])); ASSERT_THAT(AreEqual(Second, Values[1]));
        const void* Data = Values.GetData(); const int32 Capacity = Values.Max();
        for (const int32 Requested : {0, 1, 2, -1, MIN_int32})
        {
            Input.Requested = Requested; Object->ProcessEvent(Reserve, &Input);
            ASSERT_THAT(IsTrue(Data == Values.GetData())); ASSERT_THAT(AreEqual(Capacity, Values.Max()));
            ASSERT_THAT(AreEqual(2, Values.Num())); ASSERT_THAT(AreEqual(First, Values[0])); ASSERT_THAT(AreEqual(Second, Values[1]));
        }
        Object->ProcessEvent(Defaults, nullptr); ASSERT_THAT(IsTrue(Data == Values.GetData()));
        struct FAppend { FString Value; } Added{TEXT("append-after-reserve")};
        Object->ProcessEvent(Append, &Added); Added.Value = TEXT("caller-mutated");
        ASSERT_THAT(IsTrue(Data == Values.GetData())); ASSERT_THAT(AreEqual(3, Values.Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("append-after-reserve")), Values[2]));
        const TArray<FString> Detached = Values;
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(First, Detached[0])); ASSERT_THAT(AreEqual(Second, Detached[1]));
        ASSERT_THAT(AreEqual(FString(TEXT("append-after-reserve")), Detached[2]));
    }

    void ResizeZeroInitializesScalarsAndResetRetainsOrGrowsCapacity()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeIntArrayResize
{
    UPROPERTY() TArray<int> Values;
    UFUNCTION() void Resize(int Count) { Values.SetNum(Count); }
    UFUNCTION() void Reset(int Capacity) { Values.Reset(Capacity); }
    UFUNCTION() void Defaults() { Values.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeIntArrayResize")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<int32>>(Object.Get()); Values = {7, 9};
        UFunction* Resize = Class->FindFunctionByName(TEXT("Resize")); UFunction* Reset = Class->FindFunctionByName(TEXT("Reset"));
        UFunction* Defaults = Class->FindFunctionByName(TEXT("Defaults"));
        ASSERT_THAT(IsNotNull(Resize)); ASSERT_THAT(IsNotNull(Reset)); ASSERT_THAT(IsNotNull(Defaults));
        struct FCount { int32 Value; } Input{6}; Object->ProcessEvent(Resize, &Input);
        ASSERT_THAT(AreEqual(6, Values.Num())); ASSERT_THAT(AreEqual(7, Values[0])); ASSERT_THAT(AreEqual(9, Values[1]));
        for (int32 Index = 2; Index < Values.Num(); ++Index) ASSERT_THAT(AreEqual(0, Values[Index]));
        Input.Value = 1; Object->ProcessEvent(Resize, &Input); ASSERT_THAT(AreEqual(1, Values.Num())); ASSERT_THAT(AreEqual(7, Values[0]));
        const int32 Capacity = Values.Max(); const void* Data = Values.GetData(); Object->ProcessEvent(Defaults, nullptr);
        ASSERT_THAT(AreEqual(0, Values.Num())); ASSERT_THAT(AreEqual(Capacity, Values.Max())); ASSERT_THAT(IsTrue(Data == Values.GetData()));
        Values.Add(41); Input.Value = Values.Max() + 128; Object->ProcessEvent(Reset, &Input);
        ASSERT_THAT(AreEqual(0, Values.Num())); ASSERT_THAT(IsTrue(Values.Max() >= Input.Value));
        const int32 GrownCapacity = Values.Max(); Input.Value = -1; Object->ProcessEvent(Reset, &Input);
        ASSERT_THAT(AreEqual(0, Values.Num())); ASSERT_THAT(AreEqual(GrownCapacity, Values.Max()));
    }

    void ResizeConstructsNativeStringsAndPreservesTheirOwnedValues()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeStringArrayResize
{
    UPROPERTY() TArray<FString> Values;
    UFUNCTION() void Resize(int Count) { Values.SetNum(Count); }
    UFUNCTION() void Reset() { Values.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringArrayResize")); ASSERT_THAT(IsNotNull(Class));
        auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
        auto& Values = *Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get()); Values = {TEXT("long-owned-first-\u5C3E\u5DF4"), TEXT("second")};
        UFunction* Resize = Class->FindFunctionByName(TEXT("Resize")); UFunction* Reset = Class->FindFunctionByName(TEXT("Reset"));
        ASSERT_THAT(IsNotNull(Resize)); ASSERT_THAT(IsNotNull(Reset));
        struct FCount { int32 Value; } Input{5}; Object->ProcessEvent(Resize, &Input);
        ASSERT_THAT(AreEqual(5, Values.Num())); ASSERT_THAT(AreEqual(FString(TEXT("long-owned-first-\u5C3E\u5DF4")), Values[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("second")), Values[1]));
        for (int32 Index = 2; Index < Values.Num(); ++Index) ASSERT_THAT(IsTrue(Values[Index].IsEmpty()));
        Values[4] = TEXT("native-write-after-default-construction"); Input.Value = 1; Object->ProcessEvent(Resize, &Input);
        ASSERT_THAT(AreEqual(1, Values.Num())); ASSERT_THAT(AreEqual(FString(TEXT("long-owned-first-\u5C3E\u5DF4")), Values[0]));
        const TArray<FString> Detached = Values; const int32 Capacity = Values.Max(); Object->ProcessEvent(Reset, nullptr);
        ASSERT_THAT(AreEqual(0, Values.Num())); ASSERT_THAT(AreEqual(Capacity, Values.Max()));
        Object.Reset(); CollectGarbage(RF_NoFlags, true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("long-owned-first-\u5C3E\u5DF4")), Detached[0]));
    }

    void SwapPreservesOwnedStringsStorageAndSelfSwap()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeStringArraySwap
{
    UPROPERTY() TArray<FString> Values;
    UFUNCTION() void Exchange(int First,int Second) { Values.Swap(First,Second); }
    UFUNCTION() void Clear() { Values.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeStringArraySwap")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Exchange=Class->FindFunctionByName(TEXT("Exchange")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Exchange)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        auto& Values=*Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Values={TEXT("first-owned-\u5C3E"),TEXT("middle-owned"),TEXT("last-owned-\u5DF4")};
        const void* Data=Values.GetData(); const int32 Capacity=Values.Max();
        struct FIndices { int32 First,Second; } Input{0,2}; Object->ProcessEvent(Exchange,&Input);
        ASSERT_THAT(AreEqual(3,Values.Num())); ASSERT_THAT(AreEqual(Capacity,Values.Max())); ASSERT_THAT(IsTrue(Data==Values.GetData()));
        ASSERT_THAT(AreEqual(FString(TEXT("last-owned-\u5DF4")),Values[0])); ASSERT_THAT(AreEqual(FString(TEXT("middle-owned")),Values[1]));
        ASSERT_THAT(AreEqual(FString(TEXT("first-owned-\u5C3E")),Values[2]));
        Input={1,1}; Object->ProcessEvent(Exchange,&Input); ASSERT_THAT(AreEqual(FString(TEXT("middle-owned")),Values[1]));
        ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
        const TArray<FString> Detached=Values; Object->ProcessEvent(Clear,nullptr);
        ASSERT_THAT(AreEqual(0,Values.Num())); Object.Reset(); CollectGarbage(RF_NoFlags,true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("last-owned-\u5DF4")),Detached[0])); ASSERT_THAT(AreEqual(FString(TEXT("first-owned-\u5C3E")),Detached[2]));
    }

    void ConstIteratorsAndRangeReferencesPreserveOwnedNativeStrings()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeArrayIterationStrings
{
    UPROPERTY() TArray<FString> Words;
    int CountConst(const TArray<FString>& Input)
    { auto It=Input.Iterator(); int Count=0; while(It.CanProceed) { const FString& Word=It.Proceed(); if(Word=="alpha" || Word=="beta") Count+=1; } return Count; }
    UFUNCTION() int Read() { return CountConst(Words); }
    UFUNCTION() void Modify() { for(FString& Word : Words) { Word+="!"; } }
    UFUNCTION() int CountModified() { int Count=0; for(const FString& Word : Words) { if(Word=="alpha!" || Word=="beta!") Count+=1; } return Count; }
    UFUNCTION() void Clear() { Words.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeArrayIterationStrings")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Words")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Read=Class->FindFunctionByName(TEXT("Read")); UFunction* Modify=Class->FindFunctionByName(TEXT("Modify"));
        UFunction* CountModified=Class->FindFunctionByName(TEXT("CountModified")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Read)); ASSERT_THAT(IsNotNull(Modify)); ASSERT_THAT(IsNotNull(CountModified)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class)); auto& Values=*Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Values={TEXT("alpha"),TEXT("beta")}; const void* Data=Values.GetData(); const int32 Capacity=Values.Max();
        struct FResult { int32 Value=-1; } Result; Object->ProcessEvent(Read,&Result); ASSERT_THAT(AreEqual(2,Result.Value));
        Object->ProcessEvent(Modify,nullptr); ASSERT_THAT(AreEqual(FString(TEXT("alpha!")),Values[0])); ASSERT_THAT(AreEqual(FString(TEXT("beta!")),Values[1]));
        Result.Value=-1; Object->ProcessEvent(CountModified,&Result); ASSERT_THAT(AreEqual(2,Result.Value));
        ASSERT_THAT(IsTrue(Data==Values.GetData())); ASSERT_THAT(AreEqual(Capacity,Values.Max()));
        const TArray<FString> Detached=Values; Object->ProcessEvent(Clear,nullptr); ASSERT_THAT(AreEqual(0,Values.Num()));
        Object.Reset(); CollectGarbage(RF_NoFlags,true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("alpha!")),Detached[0])); ASSERT_THAT(AreEqual(FString(TEXT("beta!")),Detached[1]));
    }

    void AppendPreservesOwnedStringsConstInputsAndSelfAppend()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeArrayAppendStrings
{
    UPROPERTY() TArray<FString> Source;
    UPROPERTY() TArray<FString> Values;
    void AddFrom(const TArray<FString>& Input) { Values.Append(Input); }
    UFUNCTION() void AppendSource() { AddFrom(Source); }
    UFUNCTION() void AppendSelf() { Values.Append(Values); }
    UFUNCTION() void AppendEmpty() { TArray<FString> Empty; Values.Append(Empty); }
    UFUNCTION() void Clear() { Source.Reset(); Values.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeArrayAppendStrings")); ASSERT_THAT(IsNotNull(Class));
        auto* SourceProperty=FindFProperty<FArrayProperty>(Class,TEXT("Source")); auto* ValuesProperty=FindFProperty<FArrayProperty>(Class,TEXT("Values"));
        ASSERT_THAT(IsNotNull(SourceProperty)); ASSERT_THAT(IsNotNull(ValuesProperty));
        UFunction* AppendSource=Class->FindFunctionByName(TEXT("AppendSource")); UFunction* AppendSelf=Class->FindFunctionByName(TEXT("AppendSelf"));
        UFunction* AppendEmpty=Class->FindFunctionByName(TEXT("AppendEmpty")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(AppendSource)); ASSERT_THAT(IsNotNull(AppendSelf)); ASSERT_THAT(IsNotNull(AppendEmpty)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        auto& Source=*SourceProperty->ContainerPtrToValuePtr<TArray<FString>>(Object.Get()); auto& Values=*ValuesProperty->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Source={TEXT("first-owned-\u5C3E"),TEXT("second-owned-\u5DF4")}; Values={TEXT("head-owned")}; Object->ProcessEvent(AppendSource,nullptr);
        ASSERT_THAT(AreEqual(2,Source.Num())); ASSERT_THAT(AreEqual(3,Values.Num())); ASSERT_THAT(AreEqual(Source[0],Values[1])); ASSERT_THAT(AreEqual(Source[1],Values[2]));
        Source[0]=TEXT("changed-source"); ASSERT_THAT(AreEqual(FString(TEXT("first-owned-\u5C3E")),Values[1]));
        Object->ProcessEvent(AppendSelf,nullptr); ASSERT_THAT(AreEqual(6,Values.Num()));
        for(int32 Index=0;Index<3;++Index) ASSERT_THAT(AreEqual(Values[Index],Values[Index+3]));
        const void* Data=Values.GetData(); const int32 Capacity=Values.Max(); Object->ProcessEvent(AppendEmpty,nullptr);
        ASSERT_THAT(AreEqual(6,Values.Num())); ASSERT_THAT(AreEqual(Capacity,Values.Max())); ASSERT_THAT(IsTrue(Data==Values.GetData()));
        const TArray<FString> Detached=Values; Object->ProcessEvent(Clear,nullptr); Object.Reset(); CollectGarbage(RF_NoFlags,true); Runtime.Stop();
        ASSERT_THAT(AreEqual(FString(TEXT("first-owned-\u5C3E")),Detached[1])); ASSERT_THAT(AreEqual(FString(TEXT("second-owned-\u5DF4")),Detached[5]));
    }

    void UniqueAndRemovePreserveNativeStringsAndAliasedSearchValues()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeArrayUniqueStrings
{
    UPROPERTY() TArray<FString> Words;
    UFUNCTION() int AddFlags() { bool Existing=Words.AddUnique("drop"); bool Added=Words.AddUnique("last"); return (Existing ? 1 : 0)+(Added ? 10 : 0); }
    UFUNCTION() int RemoveAlias() { return Words.Remove(Words[3]); }
    UFUNCTION() int RemoveMissing() { return Words.Remove("missing"); }
    UFUNCTION() void Clear() { Words.Reset(); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeArrayUniqueStrings")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Words")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Add=Class->FindFunctionByName(TEXT("AddFlags")); UFunction* Remove=Class->FindFunctionByName(TEXT("RemoveAlias"));
        UFunction* Missing=Class->FindFunctionByName(TEXT("RemoveMissing")); UFunction* Clear=Class->FindFunctionByName(TEXT("Clear"));
        ASSERT_THAT(IsNotNull(Add)); ASSERT_THAT(IsNotNull(Remove)); ASSERT_THAT(IsNotNull(Missing)); ASSERT_THAT(IsNotNull(Clear));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class)); auto& Words=*Property->ContainerPtrToValuePtr<TArray<FString>>(Object.Get());
        Words={TEXT("head"),TEXT("drop"),TEXT("keep"),TEXT("drop"),TEXT("tail")};
        struct FResult { int32 Value=-1; } Result; Object->ProcessEvent(Add,&Result); ASSERT_THAT(AreEqual(10,Result.Value)); ASSERT_THAT(AreEqual(6,Words.Num()));
        Result.Value=-1; Object->ProcessEvent(Remove,&Result); ASSERT_THAT(AreEqual(2,Result.Value)); ASSERT_THAT(AreEqual(4,Words.Num()));
        const FString Expected[]={TEXT("head"),TEXT("keep"),TEXT("tail"),TEXT("last")};
        for(int32 Index=0;Index<4;++Index) ASSERT_THAT(AreEqual(Expected[Index],Words[Index]));
        const void* Data=Words.GetData(); const int32 Capacity=Words.Max(); Result.Value=-1; Object->ProcessEvent(Missing,&Result);
        ASSERT_THAT(AreEqual(0,Result.Value)); ASSERT_THAT(IsTrue(Data==Words.GetData())); ASSERT_THAT(AreEqual(Capacity,Words.Max()));
        const TArray<FString> Detached=Words; Object->ProcessEvent(Clear,nullptr); Object.Reset(); CollectGarbage(RF_NoFlags,true); Runtime.Stop();
        for(int32 Index=0;Index<4;++Index) ASSERT_THAT(AreEqual(Expected[Index],Detached[Index]));
    }

    void NativeNamesSortByTheirComparisonAndPreserveNumberedValues()
    {
        FRuntimeArrayOperationsFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeNativeNameSort
{
    UPROPERTY() TArray<FName> Names;
    UFUNCTION() void Ascending() { Names.Sort(); }
    UFUNCTION() void Descending() { Names.Sort(true); }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeNativeNameSort")); ASSERT_THAT(IsNotNull(Class));
        auto* Property=FindFProperty<FArrayProperty>(Class,TEXT("Names")); ASSERT_THAT(IsNotNull(Property));
        UFunction* Ascending=Class->FindFunctionByName(TEXT("Ascending")); UFunction* Descending=Class->FindFunctionByName(TEXT("Descending"));
        ASSERT_THAT(IsNotNull(Ascending)); ASSERT_THAT(IsNotNull(Descending));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        auto& Native=*Property->ContainerPtrToValuePtr<TArray<FName>>(Object.Get());
        const TArray<FName> Original={FName(TEXT("Zulu_2")),FName(TEXT("Alpha_10")),FName(TEXT("Alpha_2")),FName(TEXT("Middle")),FName(TEXT("Alpha_2"))};
        TArray<FName> Expected=Original; Expected.Sort([](const FName& A,const FName& B) { return A.Compare(B)<0; });
        Native=Original; const void* Data=Native.GetData(); const int32 Capacity=Native.Max(); Object->ProcessEvent(Ascending,nullptr);
        ASSERT_THAT(AreEqual(Expected.Num(),Native.Num())); ASSERT_THAT(IsTrue(Data==Native.GetData())); ASSERT_THAT(AreEqual(Capacity,Native.Max()));
        for(int32 Index=0;Index<Expected.Num();++Index) { ASSERT_THAT(AreEqual(Expected[Index],Native[Index])); ASSERT_THAT(AreEqual(Expected[Index].ToString(),Native[Index].ToString())); }
        Object->ProcessEvent(Descending,nullptr); ASSERT_THAT(AreEqual(Expected.Num(),Native.Num()));
        for(int32 Index=0;Index<Expected.Num();++Index) { ASSERT_THAT(AreEqual(Expected[Expected.Num()-1-Index],Native[Index])); ASSERT_THAT(AreEqual(Expected[Expected.Num()-1-Index].ToString(),Native[Index].ToString())); }
    }

};

TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ExplicitIntegerArrayConstructionOwnsIndependentStorage", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ExplicitIntegerArrayConstructionOwnsIndependentStorage();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ExplicitStringArrayCopyRetainsIndependentElements", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ExplicitStringArrayCopyRetainsIndependentElements();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedIntegerAssignmentUpdatesReflectedStorage", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedIntegerAssignmentUpdatesReflectedStorage();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedCompoundOperationsEvaluateIndexOnce", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedCompoundOperationsEvaluateIndexOnce();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedIntegerInOutArgumentUpdatesElement", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedIntegerInOutArgumentUpdatesElement();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedStringAssignmentOwnsInputStorage", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedStringAssignmentOwnsInputStorage();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ConstIndexedArrayWritesRejectTheCandidate", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ConstIndexedArrayWritesRejectTheCandidate();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedByteAssignmentPreservesNeighborElements", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedByteAssignmentPreservesNeighborElements();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.IndexedDoubleAssignmentAndCompoundPreserveAllEightBytes", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.IndexedDoubleAssignmentAndCompoundPreserveAllEightBytes();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.CurrentSourceObjectArrayCanAppendItsTypedParameter", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.CurrentSourceObjectArrayCanAppendItsTypedParameter();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.EmptyDefaultsAndExplicitCapacityPreserveIndependentStringCopies", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.EmptyDefaultsAndExplicitCapacityPreserveIndependentStringCopies();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.InsertionCopiesNativeStringsAndRemovalPreservesShiftedValues", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.InsertionCopiesNativeStringsAndRemovalPreservesShiftedValues();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ReservePreservesStringsAndKeepsExistingCapacityForSmallerRequests", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ReservePreservesStringsAndKeepsExistingCapacityForSmallerRequests();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ResizeZeroInitializesScalarsAndResetRetainsOrGrowsCapacity", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ResizeZeroInitializesScalarsAndResetRetainsOrGrowsCapacity();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ResizeConstructsNativeStringsAndPreservesTheirOwnedValues", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ResizeConstructsNativeStringsAndPreservesTheirOwnedValues();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.SwapPreservesOwnedStringsStorageAndSelfSwap", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.SwapPreservesOwnedStringsStorageAndSelfSwap();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.ConstIteratorsAndRangeReferencesPreserveOwnedNativeStrings", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.ConstIteratorsAndRangeReferencesPreserveOwnedNativeStrings();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.AppendPreservesOwnedStringsConstInputsAndSelfAppend", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.AppendPreservesOwnedStringsConstInputsAndSelfAppend();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.UniqueAndRemovePreserveNativeStringsAndAliasedSearchValues", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.UniqueAndRemovePreserveNativeStringsAndAliasedSearchValues();
}
TEST_CASE("AngelscriptBind.Bindings.ArrayOperations.NativeNamesSortByTheirComparisonAndPreserveNumberedValues", "[Bindings][ArrayOperations]")
{
	FBindFixture_RuntimeArrayOperationsTests_ArrayOperations_0 FixtureInstance;
	FixtureInstance.NativeNamesSortByTheirComparisonAndPreserveNumberedValues();
}

#endif
