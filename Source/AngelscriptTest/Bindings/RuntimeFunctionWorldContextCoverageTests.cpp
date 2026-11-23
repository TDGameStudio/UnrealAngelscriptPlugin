#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace FunctionWorldContextCoveragePrivate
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

    struct FCurrentFunctionWorldContextRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentFunctionWorldContextRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("FunctionWorldContextSeed"),TEXT("FunctionWorldContextSeed.as"),TEXT("int FunctionWorldContextSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FCurrentFunctionWorldContextRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source)
    {
        FAutomationTestBase& Test=Fixture.Runtime.Test;
        const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original world-context module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Original world-context source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original world-context source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return false;
        return Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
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
struct FScopedTestWorldContextScope
{
	explicit FScopedTestWorldContextScope(UObject* WorldContextObject)
	{
		if (WorldContextObject != nullptr)
		{
			Scope = MakeUnique<FAngelscriptGameThreadScopeWorldContext>(WorldContextObject);
		}
	}

private:
	TUniquePtr<FAngelscriptGameThreadScopeWorldContext> Scope;
};
TEST_CLASS_WITH_FLAGS(FunctionWorldContextCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName WorldContextModuleName = FName(TEXT("ASFunctionWorldContext"));
	inline static const FString WorldContextFilename = FString(TEXT("ASFunctionWorldContext.as"));
	inline static const FName WorldContextStaticsClassName = FName(TEXT("UModule_ASFunctionWorldContextStatics"));

	struct FCheckWorldContextParams
	{
		AActor* WorldContextObject = nullptr;
		int32 Value = 0;
		int32 ReturnValue = 0;
	};

public:
	TEST_METHOD(StaticWorldContextRuntimeCallUsesValidParmOffset)
	{
        FCurrentFunctionWorldContextRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("World context fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& ContextActor = Spawner.SpawnActor<AActor>();
		AActor& PreviousContextActor = Spawner.SpawnActor<AActor>();
		UObject* PreviousContext = &PreviousContextActor;
		ASSERT_THAT(IsNotNull(&ContextActor, TEXT("World-context function test should create a test case actor")));
		ASSERT_THAT(IsNotNull(PreviousContext, TEXT("World-context function test should create a previous ambient context")));
		if (&ContextActor == nullptr || PreviousContext == nullptr)
		{ return; }

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UFUNCTION(BlueprintCallable, meta = (WorldContext = "WorldContextObject"))
			int CheckWorldContext(AActor WorldContextObject, int Value)
			{
				if (__WorldContext() != WorldContextObject)
					return -10;

				UWorld CurrentWorld = GetCurrentWorld();
				if (CurrentWorld == null)
					return -20;
				if (CurrentWorld != WorldContextObject.GetWorld())
					return -30;

				return Value;
			}
			)AS"));

		const bool bCompiled = CompileAnnotatedModuleFromMemory(Runtime, WorldContextModuleName, WorldContextFilename, ScriptSource);
		ASSERT_THAT(IsTrue(bCompiled, TEXT("World-context function test should compile the annotated static callable module")));
		if (!bCompiled) { return; }

		UClass* ScriptClass = FindGeneratedClass(&Engine, WorldContextStaticsClassName);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("World-context function test should generate the module statics class")));
		if (ScriptClass == nullptr) { return; }

		UFunction* GeneratedFunction = FindGeneratedFunction(ScriptClass, TEXT("CheckWorldContext"));
		UASFunction* ScriptFunction = Cast<UASFunction>(GeneratedFunction);
		FObjectProperty* WorldContextProperty = FindFProperty<FObjectProperty>(GeneratedFunction, TEXT("WorldContextObject"));
		FIntProperty* ValueProperty = FindFProperty<FIntProperty>(GeneratedFunction, TEXT("Value"));
		FIntProperty* ReturnProperty = FindFProperty<FIntProperty>(GeneratedFunction, TEXT("ReturnValue"));
		ASSERT_THAT(IsNotNull(GeneratedFunction, TEXT("World-context function test should expose the generated static function")));
		ASSERT_THAT(IsNotNull(ScriptFunction, TEXT("World-context function test should generate a UASFunction")));
		ASSERT_THAT(IsNotNull(WorldContextProperty, TEXT("World-context function test should expose the WorldContextObject property")));
		ASSERT_THAT(IsNotNull(ValueProperty, TEXT("World-context function test should expose the Value property")));
		ASSERT_THAT(IsNotNull(ReturnProperty, TEXT("World-context function test should expose the ReturnValue property")));
		if (GeneratedFunction == nullptr || ScriptFunction == nullptr || WorldContextProperty == nullptr || ValueProperty == nullptr || ReturnProperty == nullptr)
		{ return; }

		ASSERT_THAT(IsTrue(GeneratedFunction->HasAnyFunctionFlags(FUNC_Static), TEXT("World-context function test should compile the callable as a static UFunction")));
		ASSERT_THAT(IsFalse(ScriptFunction->bIsWorldContextGenerated, TEXT("Explicit WorldContext metadata should not generate an extra synthetic parameter")));
		ASSERT_THAT(AreEqual(0, ScriptFunction->WorldContextIndex, TEXT("WorldContext parameter should stay at argument index 0")));
		ASSERT_THAT(IsTrue(ScriptFunction->WorldContextOffsetInParms >= 0, TEXT("WorldContext parameter should record a valid parameter offset")));
		ASSERT_THAT(AreEqual(ScriptFunction->WorldContextOffsetInParms, WorldContextProperty->GetOffset_ForUFunction(), TEXT("WorldContext parameter offset should match the reflected property layout")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(WorldContextProperty), TEXT("Generated function parameters should be reported as Angelscript-generated properties")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(ValueProperty), TEXT("Generated function ordinary parameters should be reported as Angelscript-generated properties")));
		ASSERT_THAT(IsTrue(IsAngelscriptGenerated(ReturnProperty), TEXT("Generated function return parameters should be reported as Angelscript-generated properties")));
		ASSERT_THAT(IsTrue(IsAngelscriptWorldContextProperty(WorldContextProperty), TEXT("WorldContextObject parameter should be reported as an Angelscript world-context property")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(ValueProperty), TEXT("Ordinary generated parameters should not be reported as world-context properties")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(ReturnProperty), TEXT("Generated return parameters should not be reported as world-context properties")));

		UFunction* NativeFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("RequiresWorldContext"));
		FIntProperty* NativeValueProperty = NativeFunction != nullptr ? FindFProperty<FIntProperty>(NativeFunction, TEXT("Value")) : nullptr;
		ASSERT_THAT(IsNotNull(NativeFunction, TEXT("World-context function test should find a native comparison function")));
		ASSERT_THAT(IsNotNull(NativeValueProperty, TEXT("World-context function test should find a native comparison property")));
		if (NativeFunction == nullptr || NativeValueProperty == nullptr)
		{ return; }
		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(NativeValueProperty), TEXT("Native UFunction parameters should not be reported as Angelscript-generated properties")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(NativeValueProperty), TEXT("Native UFunction parameters should not be reported as Angelscript world-context properties")));

		FCheckWorldContextParams Params;
		Params.WorldContextObject = &ContextActor;
		Params.Value = 7;

		UObject* AmbientBeforeScope = FAngelscriptEngine::GetAmbientWorldContext();
		{
			FScopedTestWorldContextScope PreviousContextScope(PreviousContext);
			ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext() == PreviousContext, TEXT("Outer test scope should install the previous ambient context")));
			if (FAngelscriptEngine::GetAmbientWorldContext() != PreviousContext) { return; }

			ScriptFunction->RuntimeCallEvent(ScriptClass->GetDefaultObject(), &Params);

			ASSERT_THAT(AreEqual(7, Params.ReturnValue, TEXT("RuntimeCallEvent should route the explicit WorldContextObject through ambient world-context lookup")));
			ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext() == PreviousContext, TEXT("RuntimeCallEvent should restore the previous ambient context before leaving the outer scope")));
		}

		ASSERT_THAT(IsTrue(FAngelscriptEngine::GetAmbientWorldContext() == AmbientBeforeScope, TEXT("World-context runtime call should restore the ambient context after the scoped override exits")));
	}
};
}
#endif
