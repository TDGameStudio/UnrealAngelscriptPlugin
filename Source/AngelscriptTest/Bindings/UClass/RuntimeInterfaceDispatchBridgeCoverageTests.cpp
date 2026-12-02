#include "CQTest.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Framework/RuntimeReloadNativeInterfaceTestTypes.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "angelscript/as_typeinfo.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace InterfaceDispatchBridgeCoveragePrivate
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

    struct FCurrentInterfaceBridgeRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentInterfaceBridgeRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            UAngelscriptNativeParentInterface::StaticClass();
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("InterfaceBridgeSeed"),TEXT("InterfaceBridgeSeed.as"),TEXT("int InterfaceBridgeSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    namespace AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentInterfaceBridgeRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
        {
            const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
            if(!Test.TestEqual(TEXT("Original interface module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                ||!Test.TestTrue(TEXT("Original interface source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original interface source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
            if(!Test.TestTrue(TEXT("Current Runtime publishes the original native-interface carrier"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
            UClass* Result=Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
            Test.TestNotNull(TEXT("Original native-interface carrier class is published"),Result);
            return Result;
        }
	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}
	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}
	template <typename PropertyType, typename ValueType>
	inline bool ReadPropertyValue(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		ValueType& OutValue)
	{
		if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object))
		{
			return false;
		}

		PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
		if (!Test.TestNotNull(
			*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()),
			Property))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}
    }
TEST_CLASS_WITH_FLAGS(InterfaceDispatchBridgeCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ModuleName = FName(TEXT("ASInterfaceDispatchBridge"));
	inline static const FString ScriptFilename = FString(TEXT("ASInterfaceDispatchBridge.as"));
	inline static const FName GeneratedClassName = FName(TEXT("AInterfaceDispatchBridgeCarrier"));

	static void BindProductionInterfaceMethod(FAngelscriptBinds& Binds, const TCHAR* Declaration, const TCHAR* FunctionName)
	{
		FInterfaceMethodSignature* Signature =
			Binds.GetTargetEngine().RegisterInterfaceMethodSignature(FName(FunctionName));
		Binds.GenericMethod(FString(Declaration), CallInterfaceMethod, Signature);
	}

	static void EnsureProductionNativeInterfaceBound(FAngelscriptEngine& Engine, UClass* InterfaceClass)
	{
		if (InterfaceClass == nullptr)
		{
			return;
		}

		asIScriptEngine* ScriptEngine = Engine.Engine;
		if (ScriptEngine == nullptr)
		{
			return;
		}

		const FString TypeName = FAngelscriptType::GetBoundClassName(InterfaceClass);
		if (ScriptEngine->GetTypeInfoByName(TCHAR_TO_ANSI(*TypeName)) != nullptr)
		{
			return;
		}

		FAngelscriptBinds Binds(Engine);
		FAngelscriptBinds InterfaceBinds = Binds.ReferenceClassForTarget(TypeName, InterfaceClass);
		asCTypeInfo* TypeInfo = static_cast<asCTypeInfo*>(InterfaceBinds.GetTypeInfo());
		if (TypeInfo != nullptr)
		{
			TypeInfo->plainUserData = reinterpret_cast<SIZE_T>(InterfaceClass);
		}

		BindProductionInterfaceMethod(InterfaceBinds, TEXT("int GetNativeValue() const"), TEXT("GetNativeValue"));
		BindProductionInterfaceMethod(InterfaceBinds, TEXT("void SetNativeMarker(FName Marker)"), TEXT("SetNativeMarker"));
		BindProductionInterfaceMethod(
			InterfaceBinds,
			TEXT("void AdjustNativeValue(int Delta, int& Value)"),
			TEXT("AdjustNativeValue"));
	}

	static void EnsureFixturesBound(FAngelscriptEngine& Engine)
	{
		EnsureProductionNativeInterfaceBound(Engine, UAngelscriptNativeParentInterface::StaticClass());
	}

public:
	TEST_METHOD(CallInterfaceMethodDispatchesToImplementingUFunction)
	{
        FCurrentInterfaceBridgeRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Interface bridge fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
        const FString BoundInterfaceName=FAngelscriptType::GetBoundClassName(UAngelscriptNativeParentInterface::StaticClass());
        ASSERT_THAT(IsNotNull(Engine.Engine->GetTypeInfoByName(TCHAR_TO_ANSI(*BoundInterfaceName)),TEXT("Frozen production Host already contains the native interface;no per-engine binding replay")));
		FAngelscriptEngineScope EngineScope(Engine);

		InterfaceDispatchBridgeCoverage::EnsureFixturesBound(Engine);



		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AInterfaceDispatchBridgeCarrier : AActor, UAngelscriptNativeParentInterface
			{
				UPROPERTY()
				int ScriptObservedValue = 0;

				UPROPERTY()
				int ScriptAdjustedValue = 0;

				UPROPERTY()
				FName ScriptObservedMarker = NAME_None;

				UFUNCTION()
				int GetNativeValue() const
				{
					return 55;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					ScriptObservedMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UObject Self = this;
					UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
					if (ParentRef == nullptr)
						return;

					ScriptObservedValue = ParentRef.GetNativeValue();

					int Value = 10;
					ParentRef.AdjustNativeValue(5, Value);
					ScriptAdjustedValue = Value;

					ParentRef.SetNativeMarker(n"BridgeHit");
				}
			}
			)AS"));

		UClass* ScriptClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner,
			Runtime,
			InterfaceDispatchBridgeCoverage::ModuleName,
			InterfaceDispatchBridgeCoverage::ScriptFilename,
			ScriptSource,
			InterfaceDispatchBridgeCoverage::GeneratedClassName);
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			ScriptClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()),
			TEXT("Production bridge test case should generate a class that implements the native parent interface")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		AActor* Actor = AngelscriptFunctionalTestUtils::SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		if (Actor == nullptr)
		{
			return;
		}

		AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, *Actor);

		int32 ScriptObservedValue = INDEX_NONE;
		int32 ScriptAdjustedValue = INDEX_NONE;
		FName ScriptObservedMarker = NAME_None;
		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("ScriptObservedValue"), ScriptObservedValue)
			|| !AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("ScriptAdjustedValue"), ScriptAdjustedValue)
			|| !AngelscriptFunctionalTestUtils::ReadPropertyValue<FNameProperty>(*TestRunner, Actor, TEXT("ScriptObservedMarker"), ScriptObservedMarker))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			55,
			ScriptObservedValue,
			TEXT("Production bridge should dispatch GetNativeValue through the implementing UFunction")));
		ASSERT_THAT(AreEqual(
			15,
			ScriptAdjustedValue,
			TEXT("Production bridge should round-trip ref parameters through the implementing UFunction")));
		ASSERT_THAT(AreEqual(
			FName(TEXT("BridgeHit")),
			ScriptObservedMarker,
			TEXT("Production bridge should route void calls with payload arguments through the implementing UFunction")));
	}
};
}
#endif
