#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "ClassGenerator/ASClass.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace FunctionMetadataCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FCurrentFunctionMetadataRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        FString SourceFile;
        explicit FCurrentFunctionMetadataRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("FunctionMetadataSeed"),TEXT("FunctionMetadataSeed.as"),TEXT("int FunctionMetadataSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FCurrentFunctionMetadataRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source)
    {
        auto& Test=Fixture.Runtime.Test;Fixture.SourceFile=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original function metadata module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Original function metadata source stays in Runtime scratch root"),FPaths::IsUnderDirectory(Fixture.SourceFile,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original function metadata source reaches disk"),FFileHelper::SaveStringToFile(Source,*Fixture.SourceFile)))return false;
        const bool Applied=Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        if(!Applied)Test.AddInfo(Fixture.Runtime.CompiledOwner->GetDiagnostic());return Applied;
    }
    static void DiscardOriginalModule(FCurrentFunctionMetadataRuntime& Fixture)
    {
        auto& Test=Fixture.Runtime.Test;
        if(!Test.TestTrue(TEXT("Original function metadata source is removed"),IFileManager::Get().Delete(*Fixture.SourceFile,false,true,true)))return;
        Test.TestTrue(TEXT("Current Runtime unpublishes original function metadata module"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied);
    }
    namespace AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentFunctionMetadataRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
        {
            if(!Test.TestTrue(TEXT("Original validated RPC source publishes"),CompileAnnotatedModuleFromMemory(Fixture,ModuleName,Filename,Source)))return nullptr;
            UClass* Result=Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
            Test.TestNotNull(TEXT("Original validated RPC class is published"),Result);return Result;
        }
    }

UClass* FindGeneratedClass(FAngelscriptEngine* Engine, FName ClassName)
{
	if (Engine == nullptr)
	{
		return nullptr;
	}

	UPackage* Package = Engine->GetPackageInstance();
	if (Package == nullptr)
	{
		return nullptr;
	}

	const FString ClassNameStr = ClassName.ToString();
	if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr))
	{
		if (UASClass* ScriptClass = Cast<UASClass>(Found))
		{
			return ScriptClass->GetMostUpToDateClass();
		}
		return Found;
	}

	if (ClassNameStr.Len() >= 2 && (ClassNameStr[0] == TEXT('U') || ClassNameStr[0] == TEXT('A')) && FChar::IsUpper(ClassNameStr[1]))
	{
		if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr.Mid(1)))
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Found))
			{
				return ScriptClass->GetMostUpToDateClass();
			}
			return Found;
		}
	}

	return nullptr;
}
UFunction* FindGeneratedFunction(UClass* OwnerClass, FName FuncName)
{
	if (UASClass* ScriptClass = Cast<UASClass>(OwnerClass))
	{
		OwnerClass = ScriptClass->GetMostUpToDateClass();
	}
	return OwnerClass != nullptr ? OwnerClass->FindFunctionByName(FuncName) : nullptr;
}
TEST_CLASS_WITH_FLAGS(FunctionMetadataCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
static const TCHAR* CQMessage(const TCHAR* Message)
{
	return Message;
}

static const TCHAR* CQMessage(const FString& Message)
{
	return *Message;
}

static bool CheckTrue(FAutomationTestBase& Test, const TCHAR* Message, bool bActual)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsTrue(bActual, Message);
}

static bool CheckFalse(FAutomationTestBase& Test, const TCHAR* Message, bool bActual)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsFalse(bActual, Message);
}

template <typename ActualType, typename ExpectedType>
static bool CheckEqual(FAutomationTestBase& Test, const TCHAR* Message, const ActualType& Actual, const ExpectedType& Expected)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.AreEqual(Expected, Actual, Message);
}

template <typename ActualType, typename ExpectedType>
static bool CheckEqual(FAutomationTestBase& Test, const FString& Message, const ActualType& Actual, const ExpectedType& Expected)
{
	return CheckEqual(Test, CQMessage(Message), Actual, Expected);
}

template <typename ValueType>
static bool CheckNotNull(FAutomationTestBase& Test, const TCHAR* Message, const ValueType& Value)
{
	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.IsNotNull(Value, Message);
}

inline static const FName NetValidateModuleName = FName(TEXT("ASFunctionNetValidateCache"));
inline static const FString NetValidateFilename = FString(TEXT("ASFunctionNetValidateCache.as"));
inline static const FName ClassificationModuleName = FName(TEXT("ASFunctionMetadataClassification"));
inline static const FString ClassificationFilename = FString(TEXT("ASFunctionMetadataClassification.as"));
inline static const FName ClassificationClassName = FName(TEXT("UASFunctionMetadataClassification"));
inline static const FName ClassificationStaticsClassName = FName(TEXT("UModule_ASFunctionMetadataClassificationStatics"));

static void CollectNonReturnParameters(UFunction& Function, TArray<FProperty*>& OutParameters)
{
	for (TFieldIterator<FProperty> It(&Function); It; ++It)
	{
		FProperty* Property = *It;
		if (Property->HasAnyPropertyFlags(CPF_Parm) && !Property->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			OutParameters.Add(Property);
		}
	}
}

static bool ExpectMatchingParameterSignature(
	FAutomationTestBase& Test,
	UFunction& ServerFunction,
	UFunction& ValidateFunction)
{
	TArray<FProperty*> ServerParameters;
	TArray<FProperty*> ValidateParameters;
	CollectNonReturnParameters(ServerFunction, ServerParameters);
	CollectNonReturnParameters(ValidateFunction, ValidateParameters);

	if (!CheckEqual(Test,
			TEXT("ASFunction.NetValidateCachesValidateFunction should keep the same parameter count on the _Validate function"),
			ValidateParameters.Num(),
			ServerParameters.Num()))
	{
		return false;
	}

	for (int32 Index = 0; Index < ServerParameters.Num(); ++Index)
	{
		FProperty* ServerParameter = ServerParameters[Index];
		FProperty* ValidateParameter = ValidateParameters[Index];
		const FString Context = FString::Printf(TEXT("ASFunction.NetValidateCachesValidateFunction parameter %d"), Index);
		if (!CheckEqual(Test, Context + TEXT(" should preserve the parameter name"), ValidateParameter->GetFName(), ServerParameter->GetFName())
			|| !CheckEqual(Test, Context + TEXT(" should preserve the parameter property class"), ValidateParameter->GetClass(), ServerParameter->GetClass())
			|| !CheckEqual(Test, Context + TEXT(" should preserve the parameter cpp type"), ValidateParameter->GetCPPType(), ServerParameter->GetCPPType()))
		{
			return false;
		}
	}

	return true;
}

public:
	TEST_METHOD(NetValidateCachesValidateFunction)
	{
        FCurrentFunctionMetadataRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Function metadata fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		UClass* ScriptClass = AngelscriptFunctionalTestUtils::CompileScriptModule(*TestRunner, Runtime, NetValidateModuleName, NetValidateFilename,
			NormalizeInlineASSource(TEXT(R"AS(
				UCLASS()
				class AASFunctionNetValidateCache : AActor
				{
					UFUNCTION(Server, WithValidation)
					void Server_SetValue(int Value)
					{
					}

					UFUNCTION()
					bool Server_SetValue_Validate(int Value)
					{
						return Value >= 0;
					}
				}
				)AS")),
			TEXT("AASFunctionNetValidateCache"));
		if (ScriptClass == nullptr) { return; }

		UFunction* ServerFunction = FindGeneratedFunction(ScriptClass, TEXT("Server_SetValue"));
		UFunction* ValidateFunction = FindGeneratedFunction(ScriptClass, TEXT("Server_SetValue_Validate"));
		UASFunction* GeneratedServerFunction = Cast<UASFunction>(ServerFunction);
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should generate the server RPC"), ServerFunction)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should generate the _Validate companion function"), ValidateFunction)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should expose the server RPC as UASFunction"), GeneratedServerFunction))
		{ return; }

		ASSERT_THAT(IsTrue(ServerFunction->HasAnyFunctionFlags(FUNC_Net), TEXT("ASFunction.NetValidateCachesValidateFunction should mark the server RPC as net")));
		ASSERT_THAT(IsTrue(ServerFunction->HasAnyFunctionFlags(FUNC_NetValidate), TEXT("ASFunction.NetValidateCachesValidateFunction should mark the server RPC as requiring validation")));

		UFunction* CachedValidateFunction = GeneratedServerFunction->GetRuntimeValidateFunction();
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should cache the _Validate function on the generated RPC"), CachedValidateFunction))
		{ return; }

		if (!CheckTrue(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should return the reflected _Validate function"), CachedValidateFunction == ValidateFunction)
			|| !CheckTrue(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should return the same cached pointer on repeated lookups"), GeneratedServerFunction->GetRuntimeValidateFunction() == CachedValidateFunction))
		{ return; }

		FProperty* ReturnProperty = nullptr;
		for (TFieldIterator<FProperty> It(ValidateFunction); It; ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				ReturnProperty = *It;
				break;
			}
		}

		if (!CheckNotNull(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should expose a return property on the _Validate function"), ReturnProperty)
			|| !CheckTrue(*TestRunner, TEXT("ASFunction.NetValidateCachesValidateFunction should keep the _Validate return type as bool"), ReturnProperty->IsA<FBoolProperty>()))
		{ return; }

		if (!ExpectMatchingParameterSignature(*TestRunner, *ServerFunction, *ValidateFunction))
		{ return; }

	}
	TEST_METHOD(GeneratedNativeAndStaleMetadataAreClassified)
	{
        FCurrentFunctionMetadataRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Function metadata fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		bool bModuleDiscarded = false;
		ON_SCOPE_EXIT
		{
			if (!bModuleDiscarded)
			{
				DiscardOriginalModule(Runtime);
			}
		};

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UASFunctionMetadataClassification : UObject
			{
				UPROPERTY()
				int StoredValue = 12;

				UFUNCTION()
				int ComputeValue(int Value)
				{
					return Value + StoredValue;
				}
			}

			UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject"))
			int CheckMetadataWorldContext(UObject WorldContextObject, int Value)
			{
				return Value;
			}
			)AS"));

		if (!CheckTrue(*TestRunner,
				TEXT("ASFunction metadata classification test should compile"),
				CompileAnnotatedModuleFromMemory(Runtime, ClassificationModuleName, ClassificationFilename, ScriptSource)))
		{
			return;
		}

		UClass* ScriptClass = FindGeneratedClass(&Engine, ClassificationClassName);
		UClass* StaticsClass = FindGeneratedClass(&Engine, ClassificationStaticsClassName);
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should generate the UObject class"), ScriptClass)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should generate the module statics class"), StaticsClass))
		{
			return;
		}

		UASFunction* GeneratedFunction = Cast<UASFunction>(FindGeneratedFunction(ScriptClass, TEXT("ComputeValue")));
		FIntProperty* GeneratedClassProperty = FindFProperty<FIntProperty>(ScriptClass, TEXT("StoredValue"));
		FIntProperty* GeneratedParamProperty = GeneratedFunction != nullptr ? FindFProperty<FIntProperty>(GeneratedFunction, TEXT("Value")) : nullptr;
		FIntProperty* GeneratedReturnProperty = GeneratedFunction != nullptr ? FindFProperty<FIntProperty>(GeneratedFunction, TEXT("ReturnValue")) : nullptr;
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose ComputeValue as a UASFunction"), GeneratedFunction)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose a generated class property"), GeneratedClassProperty)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose a generated parameter property"), GeneratedParamProperty)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose a generated return property"), GeneratedReturnProperty))
		{
			return;
		}

		UASFunction* WorldContextFunction = Cast<UASFunction>(FindGeneratedFunction(StaticsClass, TEXT("CheckMetadataWorldContext")));
		FObjectProperty* WorldContextProperty = WorldContextFunction != nullptr ? FindFProperty<FObjectProperty>(WorldContextFunction, TEXT("WorldContextObject")) : nullptr;
		FIntProperty* WorldContextValueProperty = WorldContextFunction != nullptr ? FindFProperty<FIntProperty>(WorldContextFunction, TEXT("Value")) : nullptr;
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose the world-context UASFunction"), WorldContextFunction)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose the WorldContextObject property"), WorldContextProperty)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should expose the ordinary world-context function property"), WorldContextValueProperty))
		{
			return;
		}

		UFunction* NativeFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("RequiresWorldContext"));
		FIntProperty* NativeValueProperty = NativeFunction != nullptr ? FindFProperty<FIntProperty>(NativeFunction, TEXT("Value")) : nullptr;
		if (!CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should find a native comparison function"), NativeFunction)
			|| !CheckNotNull(*TestRunner, TEXT("ASFunction metadata classification test should find a native comparison property"), NativeValueProperty))
		{
			return;
		}

		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(static_cast<const UFunction*>(nullptr)), TEXT("Null UFunction should not be classified as Angelscript-generated")));
		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(static_cast<const FProperty*>(nullptr)), TEXT("Null FProperty should not be classified as Angelscript-generated")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(static_cast<const FProperty*>(nullptr)), TEXT("Null FProperty should not be classified as an Angelscript world-context property")));

		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(GeneratedFunction), TEXT("Generated UASFunction should be classified as Angelscript-generated")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(GeneratedClassProperty), TEXT("Generated class property should be classified as Angelscript-generated")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(GeneratedParamProperty), TEXT("Generated parameter property should be classified as Angelscript-generated")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(GeneratedReturnProperty), TEXT("Generated return property should be classified as Angelscript-generated")));

		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(NativeFunction), TEXT("Native UFunction should not be classified as Angelscript-generated")));
		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(NativeValueProperty), TEXT("Native UFunction property should not be classified as Angelscript-generated")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(NativeValueProperty), TEXT("Native UFunction property should not be classified as an Angelscript world-context property")));

		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(WorldContextProperty), TEXT("Generated world-context parameter should be classified as Angelscript-generated")));
		ASSERT_THAT(IsTrue(IsAngelscriptWorldContextProperty(WorldContextProperty), TEXT("Generated world-context parameter should be classified as an Angelscript world-context property")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(WorldContextValueProperty), TEXT("Generated ordinary world-context function parameter should be classified as Angelscript-generated")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(WorldContextValueProperty), TEXT("Generated ordinary world-context function parameter should not be classified as a world-context property")));

        TStrongObjectPtr<UClass> ClassObservationLease(ScriptClass),StaticsObservationLease(StaticsClass);
        TStrongObjectPtr<UASFunction> FunctionObservationLease(GeneratedFunction);
		const FString SourcePathBeforeDiscard = GeneratedFunction->GetSourceFilePath();
		const int32 SourceLineBeforeDiscard = GeneratedFunction->GetSourceLineNumber();
		if (!CheckFalse(*TestRunner, TEXT("Generated UASFunction should expose non-empty source path before discard"), SourcePathBeforeDiscard.IsEmpty())
			|| !CheckTrue(*TestRunner, TEXT("Generated UASFunction should expose positive source line before discard"), SourceLineBeforeDiscard > 0))
		{
			return;
		}

		DiscardOriginalModule(Runtime);
		bModuleDiscarded = true;
		CollectGarbage(RF_NoFlags, true);

		const FString SourcePathAfterDiscard = GeneratedFunction->GetSourceFilePath();
		const int32 SourceLineAfterDiscard = GeneratedFunction->GetSourceLineNumber();

		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(GeneratedFunction), TEXT("Stale generated UASFunction should remain classified as Angelscript-generated")));
		ASSERT_THAT(IsTrue(
			SourcePathAfterDiscard.IsEmpty() || SourceLineAfterDiscard == -1,
			TEXT("Stale generated UASFunction should clear or invalidate source metadata after discard")));

	}
};
}
#endif
