#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FRuntimeStringFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-strings") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("Strings.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptStringTest_") + Id;
			return Result;
		}
	};
}

TEST_CLASS_WITH_FLAGS(StringInterop, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DefaultsReflectedWritesAndNativeArgumentsShareStorage)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringProperty\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" UFUNCTION()\n int Length() { return Text.Len(); }\n"
			" UFUNCTION()\n void Append(const FString& Suffix) { Text.Append(Suffix); }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringProperty"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Class->GetDefaultObject())));
		TStrongObjectPtr<UObject> First(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Second(NewObject<UObject>(GetTransientPackage(), Class));
		ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(First.Get())));
		Text->SetPropertyValue_InContainer(First.Get(), FString(TEXT("native-")));
		UFunction* Append = Class->FindFunctionByName(TEXT("Append"));
		UFunction* Length = Class->FindFunctionByName(TEXT("Length"));
		ASSERT_THAT(IsNotNull(Append));
		ASSERT_THAT(IsNotNull(Length));
		struct FAppendParameters { FString Suffix; } Parameters{TEXT("\u5C3E\u5DF4")};
		First->ProcessEvent(Append, &Parameters);
		ASSERT_THAT(AreEqual(FString(TEXT("native-\u5C3E\u5DF4")), Text->GetPropertyValue_InContainer(First.Get())));
		ASSERT_THAT(AreEqual(FString(TEXT("\u5C3E\u5DF4")), Parameters.Suffix));
		struct FLengthResult { int32 ReturnValue; } Result{MIN_int32};
		First->ProcessEvent(Length, &Result);
		ASSERT_THAT(AreEqual(9, Result.ReturnValue));
		ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Second.Get())));
		ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Class->GetDefaultObject())));

		UPackage* BlueprintPackage = CreatePackage(*(TEXT("/Temp/RuntimeStringBlueprint_") + Fixture.Id));
		BlueprintPackage->SetFlags(RF_Transient);
		TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class, BlueprintPackage,
			FName(*(TEXT("BP_RuntimeString_") + Fixture.Id)), BPTYPE_Normal,
			UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeStringInterop")));
		ASSERT_THAT(IsNotNull(Blueprint.Get()));
		FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
		ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));
		ASSERT_THAT(IsTrue(Blueprint->Status != BS_Error));
		Text->SetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject(), FString(TEXT("blueprint")));
		TStrongObjectPtr<UObject> BlueprintObject(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
		Result.ReturnValue = MIN_int32;
		BlueprintObject->ProcessEvent(Length, &Result);
		ASSERT_THAT(AreEqual(9, Result.ReturnValue));
		ASSERT_THAT(AreEqual(FString(TEXT("blueprint")), Text->GetPropertyValue_InContainer(BlueprintObject.Get())));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(CopyAndReturnKeepIndependentStorageAfterObjectCollection)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringReturn\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" UFUNCTION()\n FString CopyAndAppend(const FString& Suffix)\n"
			" { FString Result = Text; Result.Append(Suffix); return Result; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringReturn"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		TWeakObjectPtr<UObject> WeakObject(Object.Get());
		Text->SetPropertyValue_InContainer(Object.Get(), FString(TEXT("origin")));
		UFunction* CopyAndAppend = Class->FindFunctionByName(TEXT("CopyAndAppend"));
		ASSERT_THAT(IsNotNull(CopyAndAppend));
		struct FParameters { FString Suffix; FString ReturnValue; } Parameters{TEXT("-copy"), TEXT("replace-this")};
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Object->ProcessEvent(CopyAndAppend, &Parameters);
			ASSERT_THAT(AreEqual(FString(TEXT("origin-copy")), Parameters.ReturnValue));
			ASSERT_THAT(AreEqual(FString(TEXT("-copy")), Parameters.Suffix));
			ASSERT_THAT(AreEqual(FString(TEXT("origin")), Text->GetPropertyValue_InContainer(Object.Get())));
			Parameters.ReturnValue.Append(TEXT("!"));
			ASSERT_THAT(AreEqual(FString(TEXT("origin")), Text->GetPropertyValue_InContainer(Object.Get())));
		}
		Object.Reset();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(WeakObject.IsValid()));
		ASSERT_THAT(AreEqual(FString(TEXT("origin-copy!")), Parameters.ReturnValue));
		Runtime.Stop();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(FString(TEXT("origin-copy!")), Parameters.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(InOutStringAndMemberAssignmentCopyOwnedValues)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringReference\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" UFUNCTION()\n void Update(FString& InOut, const FString& Suffix)\n"
			" { InOut.Append(Suffix); Text = InOut; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringReference"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Update = Class->FindFunctionByName(TEXT("Update"));
		ASSERT_THAT(IsNotNull(Update));
		struct FParameters { FString InOut; FString Suffix; } Parameters{TEXT("native"), TEXT("-suffix")};
		Object->ProcessEvent(Update, &Parameters);
		ASSERT_THAT(AreEqual(FString(TEXT("native-suffix")), Parameters.InOut));
		ASSERT_THAT(AreEqual(FString(TEXT("-suffix")), Parameters.Suffix));
		ASSERT_THAT(AreEqual(FString(TEXT("native-suffix")), Text->GetPropertyValue_InContainer(Object.Get())));
		Parameters.InOut.Append(TEXT("!"));
		ASSERT_THAT(AreEqual(FString(TEXT("native-suffix")), Text->GetPropertyValue_InContainer(Object.Get())));
		Text->SetPropertyValue_InContainer(Object.Get(), FString(TEXT("reflected")));
		ASSERT_THAT(AreEqual(FString(TEXT("native-suffix!")), Parameters.InOut));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(ConstStringParametersCallReadOnlyNativeMethods)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeConstStringCall\n{\n UFUNCTION()\n"
			" int Length(const FString& Value) { return Value.Len(); }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeConstStringCall"));
		ASSERT_THAT(IsNotNull(Class));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Length = Class->FindFunctionByName(TEXT("Length"));
		ASSERT_THAT(IsNotNull(Length));
		struct FParameters { FString Value; int32 ReturnValue; } Parameters{TEXT("read-only"), MIN_int32};
		Object->ProcessEvent(Length, &Parameters);
		ASSERT_THAT(AreEqual(9, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(FString(TEXT("read-only")), Parameters.Value));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	TEST_METHOD(ScriptCallsKeepIndependentStringReturnsAcrossNestedFrames)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringNestedCalls\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" FString Decorate(const FString& Value, const FString& Suffix)\n"
			" { FString Result = Value; Result.Append(Suffix); return Result; }\n"
			" UFUNCTION()\n FString Compose(const FString& Suffix)\n"
			" { FString First = Decorate(Text, Suffix); return Decorate(First, Suffix); }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringNestedCalls"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Compose = Class->FindFunctionByName(TEXT("Compose"));
		ASSERT_THAT(IsNotNull(Compose));
		struct FParameters { FString Suffix; FString ReturnValue; } Parameters{TEXT("-tail"), TEXT("old-output")};
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Object->ProcessEvent(Compose, &Parameters);
			ASSERT_THAT(AreEqual(FString(TEXT("seed-tail-tail")), Parameters.ReturnValue));
			ASSERT_THAT(AreEqual(FString(TEXT("-tail")), Parameters.Suffix));
			ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Object.Get())));
			Parameters.ReturnValue.Append(TEXT("!"));
		}
		Runtime.Stop();
		ASSERT_THAT(AreEqual(FString(TEXT("seed-tail-tail!")), Parameters.ReturnValue));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(ExplicitDefaultAndCopyConstructionOwnTheirStorage)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringExplicitConstruction\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" UFUNCTION()\n FString Construct(const FString& Suffix)\n"
			" { FString Empty = FString(); FString Copy = FString(Text); Empty.Append(Copy); Empty.Append(Suffix); return Empty; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringExplicitConstruction"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Construct = Class->FindFunctionByName(TEXT("Construct"));
		ASSERT_THAT(IsNotNull(Construct));
		struct FParameters { FString Suffix; FString ReturnValue; } Parameters{TEXT("-copy"), TEXT("old-output")};
		Object->ProcessEvent(Construct, &Parameters);
		ASSERT_THAT(AreEqual(FString(TEXT("seed-copy")), Parameters.ReturnValue));
		Parameters.ReturnValue.Append(TEXT("!"));
		ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Object.Get())));
		ASSERT_THAT(AreEqual(FString(TEXT("-copy")), Parameters.Suffix));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(NativeStringReturnCanFeedAnotherNativeCall)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringNativeReturn\n{\n UPROPERTY()\n FString Text = \"mixed\";\n"
			" UFUNCTION()\n FString Upper(const FString& Suffix)\n"
			" { FString Result = Text.ToUpper(); Result.Append(Suffix); return Result; }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringNativeReturn"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Upper = Class->FindFunctionByName(TEXT("Upper"));
		ASSERT_THAT(IsNotNull(Upper));
		struct FParameters { FString Suffix; FString ReturnValue; } Parameters{TEXT("-tail"), TEXT("old-output")};
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Object->ProcessEvent(Upper, &Parameters);
			ASSERT_THAT(AreEqual(FString(TEXT("MIXED-tail")), Parameters.ReturnValue));
			ASSERT_THAT(AreEqual(FString(TEXT("mixed")), Text->GetPropertyValue_InContainer(Object.Get())));
		}
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}


	void VerifyNativeStringReferenceReturn(bool bAsArgument)
	{
		FRuntimeStringFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeStringReferenceReturn\n{\n UPROPERTY()\n FString Text = \"seed\";\n"
			" int ReadLength(const FString& Value) { return Value.Len(); }\n"
			" UFUNCTION()\n int Receiver(const FString& Suffix) { return Text.Append(Suffix).Len(); }\n"
			" UFUNCTION()\n int Argument(const FString& Suffix) { return ReadLength(Text.Append(Suffix)); }\n}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimeStringReferenceReturn"));
		ASSERT_THAT(IsNotNull(Class));
		FStrProperty* Text = FindFProperty<FStrProperty>(Class, TEXT("Text"));
		ASSERT_THAT(IsNotNull(Text));
		TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Other(NewObject<UObject>(GetTransientPackage(), Class));
		UFunction* Function = Class->FindFunctionByName(bAsArgument ? TEXT("Argument") : TEXT("Receiver"));
		ASSERT_THAT(IsNotNull(Function));
		struct FParameters { FString Suffix; int32 ReturnValue; } Parameters{TEXT("-tail"), MIN_int32};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Text->SetPropertyValue_InContainer(Object.Get(), FString(TEXT("seed")));
			Parameters.ReturnValue = MIN_int32;
			Object->ProcessEvent(Function, &Parameters);
			ASSERT_THAT(AreEqual(9, Parameters.ReturnValue));
			ASSERT_THAT(AreEqual(FString(TEXT("seed-tail")), Text->GetPropertyValue_InContainer(Object.Get())));
			ASSERT_THAT(AreEqual(FString(TEXT("-tail")), Parameters.Suffix));
			ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Other.Get())));
			ASSERT_THAT(AreEqual(FString(TEXT("seed")), Text->GetPropertyValue_InContainer(Class->GetDefaultObject())));
		}
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	TEST_METHOD(NativeReferenceReturnRemainsAReceiver) { VerifyNativeStringReferenceReturn(false); }
	TEST_METHOD(NativeReferenceReturnRemainsAReferenceArgument) { VerifyNativeStringReferenceReturn(true); }

    TEST_METHOD(PrimitiveConcatenationUsesExactScalarFormattingAndOwnedResults)
    {
        FRuntimeStringFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimePrimitiveStringConversion
{
    UFUNCTION() FString Convert_int8(int8 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_int16(int16 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_int32(int32 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_int64(int64 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_uint8(uint8 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_uint16(uint16 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_uint32(uint32 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_uint64(uint64 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_float32(float32 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_float64(float64 Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
    UFUNCTION() FString Convert_bool(bool Value) { FString Text="v="; Text+=Value; Text.Append(Value); return Text+Value; }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request());
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimePrimitiveStringConversion")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_int8")); ASSERT_THAT(IsNotNull(Function)); struct FInput { int8 Value; FString ReturnValue; } Input{-128, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=-128-128-128")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_int16")); ASSERT_THAT(IsNotNull(Function)); struct FInput { int16 Value; FString ReturnValue; } Input{-32768, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=-32768-32768-32768")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_int32")); ASSERT_THAT(IsNotNull(Function)); struct FInput { int32 Value; FString ReturnValue; } Input{MIN_int32, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=-2147483648-2147483648-2147483648")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_int64")); ASSERT_THAT(IsNotNull(Function)); struct FInput { int64 Value; FString ReturnValue; } Input{MIN_int64, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=-9223372036854775808-9223372036854775808-9223372036854775808")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_uint8")); ASSERT_THAT(IsNotNull(Function)); struct FInput { uint8 Value; FString ReturnValue; } Input{255, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=255255255")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_uint16")); ASSERT_THAT(IsNotNull(Function)); struct FInput { uint16 Value; FString ReturnValue; } Input{65535, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=655356553565535")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_uint32")); ASSERT_THAT(IsNotNull(Function)); struct FInput { uint32 Value; FString ReturnValue; } Input{MAX_uint32, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=429496729542949672954294967295")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_uint64")); ASSERT_THAT(IsNotNull(Function)); struct FInput { uint64 Value; FString ReturnValue; } Input{MAX_uint64, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=184467440737095516151844674407370955161518446744073709551615")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_float32")); ASSERT_THAT(IsNotNull(Function)); struct FInput { float Value; FString ReturnValue; } Input{1.25f, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=1.251.251.25")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_float64")); ASSERT_THAT(IsNotNull(Function)); struct FInput { double Value; FString ReturnValue; } Input{-2.5, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=-2.5-2.5-2.5")),Input.ReturnValue)); }
        { UFunction* Function=Class->FindFunctionByName(TEXT("Convert_bool")); ASSERT_THAT(IsNotNull(Function)); struct FInput { bool Value; FString ReturnValue; } Input{true, {}}; Object->ProcessEvent(Function,&Input); ASSERT_THAT(AreEqual(FString(TEXT("v=truetruetrue")),Input.ReturnValue)); }
    }

    TEST_METHOD(NameConversionsPreserveBothConcatenationDirectionsAndOwnedResults)
    {
        FRuntimeStringFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT(R"AS(
class URuntimeNameStringConversions
{
    UPROPERTY() FName Name;
    UPROPERTY() FString Text;
    UFUNCTION() FString Format(const FString& Prefix,const FString& Suffix)
    {
        FString Forward=Prefix+Name; FString Reverse=Name+Suffix;
        FString Assigned=Prefix; Assigned+=Name;
        FString Appended=Prefix; Appended.Append(Name);
        FString Constructed=FString(Name); FString Direct=Name.ToString();
        Text=Forward+"|"+Reverse+"|"+Assigned+"|"+Appended+"|"+Constructed+"|"+Direct;
        return Text;
    }
}
)AS"))));
        FAngelscriptRuntime Runtime; Runtime.Start(Fixture.Request()); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("URuntimeNameStringConversions")); ASSERT_THAT(IsNotNull(Class));
        auto* Name=FindFProperty<FNameProperty>(Class,TEXT("Name")); auto* Text=FindFProperty<FStrProperty>(Class,TEXT("Text"));
        UFunction* Format=Class->FindFunctionByName(TEXT("Format")); ASSERT_THAT(IsNotNull(Name)); ASSERT_THAT(IsNotNull(Text)); ASSERT_THAT(IsNotNull(Format));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class)); TWeakObjectPtr<UObject> Weak(Object.Get());
        struct FParameters { FString Prefix; FString Suffix; FString ReturnValue; } Parameters{TEXT("prefix-\u5C3E-"),TEXT("-suffix-\u5DF4"),TEXT("replace")};
        FString Expected;
        const FName Numbered(*(FString(TEXT("OwnedCase_"))+Fixture.Id+TEXT("_7")));
        for(const FName Value : {Numbered,FName(NAME_None)})
        {
            Name->SetPropertyValue_InContainer(Object.Get(),Value); const FString Label=Value.ToString();
            Expected=Parameters.Prefix+Label+TEXT("|")+Label+Parameters.Suffix+TEXT("|")+Parameters.Prefix+Label
                +TEXT("|")+Parameters.Prefix+Label+TEXT("|")+Label+TEXT("|")+Label;
            for(int32 Index=0;Index<3;++Index)
            {
                Object->ProcessEvent(Format,&Parameters); ASSERT_THAT(AreEqual(Expected,Parameters.ReturnValue));
                ASSERT_THAT(AreEqual(Expected,Text->GetPropertyValue_InContainer(Object.Get())));
                ASSERT_THAT(AreEqual(Value,Name->GetPropertyValue_InContainer(Object.Get())));
                ASSERT_THAT(AreEqual(FString(TEXT("prefix-\u5C3E-")),Parameters.Prefix)); ASSERT_THAT(AreEqual(FString(TEXT("-suffix-\u5DF4")),Parameters.Suffix));
                Text->SetPropertyValue_InContainer(Object.Get(),TEXT("changed-owner")); ASSERT_THAT(AreEqual(Expected,Parameters.ReturnValue));
            }
        }
        Object.Reset(); CollectGarbage(RF_NoFlags,true); ASSERT_THAT(IsFalse(Weak.IsValid())); Runtime.Stop(); ASSERT_THAT(AreEqual(Expected,Parameters.ReturnValue));
    }

};
#endif
