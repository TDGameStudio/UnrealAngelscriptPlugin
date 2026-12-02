#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalMacroMetadataCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(Test,Object,Name){}
};
TEST_CLASS_WITH_FLAGS(OriginalMacroMetadataCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static UFunction* RequireGeneratedFunction(UClass* ScriptClass, const TCHAR* FunctionName)
	{
		return ScriptClass != nullptr ? FindGeneratedFunction(ScriptClass, FName(FunctionName)) : nullptr;
	}

	static TArray<FProperty*> GetOrderedParameters(UFunction* Function)
	{
		TArray<FProperty*> Parameters;
		if (Function == nullptr)
		{
			return Parameters;
		}

		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			FProperty* Property = *It;
			if (Property != nullptr
				&& Property->HasAnyPropertyFlags(CPF_Parm)
				&& !Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				Parameters.Add(Property);
			}
		}

		Parameters.Sort([](const FProperty& Left, const FProperty& Right)
		{
			return Left.GetOffset_ForUFunction() < Right.GetOffset_ForUFunction();
		});

		return Parameters;
	}

	static FProperty* GetSingleParameter(UFunction* Function)
	{
		const TArray<FProperty*> Parameters = GetOrderedParameters(Function);
		return Parameters.Num() == 1 ? Parameters[0] : nullptr;
	}

	static FProperty* FindScriptProperty(UClass* ScriptClass, const TCHAR* PropertyName)
	{
		return ScriptClass != nullptr ? ScriptClass->FindPropertyByName(FName(PropertyName)) : nullptr;
	}

	static FString GetClassMetadata(UClass* ScriptClass, const TCHAR* MetadataKey)
	{
		return ScriptClass != nullptr ? ScriptClass->GetMetaData(MetadataKey) : FString();
	}

	static FString GetParameterDisplayName(const FProperty* Parameter)
	{
		return Parameter != nullptr ? Parameter->GetMetaData(TEXT("DisplayName")) : FString();
	}

public:
	TEST_METHOD(CustomMetadataKeysRoundTrip)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_CustomMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosCustomMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(meta=(CoverageClassKey="ClassValue", DisplayName="Coverage Metadata Actor"))
			class ACoverageMacrosMetadataActor : AActor
			{
				UPROPERTY(meta=(CoveragePropertyKey="PropertyValue", ClampMin="1"))
				int ReflectedValue = 7;

				UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="FunctionValue", Keywords="coverage metadata"))
				int ReadValue() const
				{
					return ReflectedValue;
				}
			}
			)AS")),
			TEXT("ACoverageMacrosMetadataActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Custom metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("ClassValue")), GetClassMetadata(ScriptClass, TEXT("CoverageClassKey")),
			TEXT("UCLASS custom metadata key should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Metadata Actor")), GetClassMetadata(ScriptClass, TEXT("DisplayName")),
			TEXT("UCLASS DisplayName metadata should round-trip with custom keys")));

		FProperty* ReflectedValueProperty = FindScriptProperty(ScriptClass, TEXT("ReflectedValue"));
		ASSERT_THAT(IsNotNull(ReflectedValueProperty, TEXT("ReflectedValue property should exist")));
		if (ReflectedValueProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("PropertyValue")),
			ReflectedValueProperty->GetMetaData(TEXT("CoveragePropertyKey")),
			TEXT("UPROPERTY custom metadata key should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("1")),
			ReflectedValueProperty->GetMetaData(TEXT("ClampMin")),
			TEXT("UPROPERTY standard metadata should remain available beside custom keys")));

		UFunction* ReadValueFunction = RequireGeneratedFunction(ScriptClass, TEXT("ReadValue"));
		ASSERT_THAT(IsNotNull(ReadValueFunction, TEXT("ReadValue UFUNCTION should exist")));
		if (ReadValueFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("FunctionValue")),
			ReadValueFunction->GetMetaData(TEXT("CoverageFunctionKey")),
			TEXT("UFUNCTION custom metadata key should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("coverage metadata")),
			ReadValueFunction->GetMetaData(TEXT("Keywords")),
			TEXT("UFUNCTION standard metadata should remain available beside custom keys")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Custom metadata actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker ReadValueInvoker(*TestRunner, Actor, TEXT("ReadValue"));
		ASSERT_THAT(IsTrue(ReadValueInvoker.IsValid(), TEXT("ReadValue should be invokable through reflection")));
		if (!ReadValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(7, ReadValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Custom metadata should not affect reflected function execution")));
	}

	TEST_METHOD(EditorConditionActiveBranchReflects)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);
		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, true);

		static const FName ModuleName(TEXT("ASCoverageMacros_EditorConditionBranch"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosEditorConditionBranch.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosEditorConditionActor : AActor
			{
				#if EDITOR
				UPROPERTY()
				int ActiveBranchValue = 57;

				UFUNCTION()
				int GetBranchValue() const
				{
					return ActiveBranchValue;
				}
				#else
				UPROPERTY()
				int InactiveBranchValue = -1;

				UFUNCTION()
				int GetBranchValue() const
				{
					return InactiveBranchValue;
				}
				#endif
			}
			)AS")),
			TEXT("ACoverageMacrosEditorConditionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("EDITOR condition actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FProperty* ActiveBranchProperty = FindScriptProperty(ScriptClass, TEXT("ActiveBranchValue"));
		ASSERT_THAT(IsNotNull(ActiveBranchProperty, TEXT("EDITOR active branch property should be reflected")));
		FProperty* InactiveBranchProperty = FindScriptProperty(ScriptClass, TEXT("InactiveBranchValue"));
		ASSERT_THAT(IsNull(InactiveBranchProperty, TEXT("EDITOR inactive branch property should not be reflected")));

		UFunction* GetBranchValueFunction = RequireGeneratedFunction(ScriptClass, TEXT("GetBranchValue"));
		ASSERT_THAT(IsNotNull(GetBranchValueFunction, TEXT("EDITOR active branch function should be reflected")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("EDITOR condition actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker GetBranchValueInvoker(*TestRunner, Actor, TEXT("GetBranchValue"));
		ASSERT_THAT(IsTrue(GetBranchValueInvoker.IsValid(), TEXT("GetBranchValue should be invokable through reflection")));
		if (!GetBranchValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(57, GetBranchValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("EDITOR active branch function should execute the reflected active branch")));
	}

	TEST_METHOD(MacroExpansionIgnoresCommentsStringsAndInactiveBranches)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_ExpansionBoundaries"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosExpansionBoundaries.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosExpansionBoundaryActor : AActor
			{
				// UPROPERTY()
				// int CommentOnlyProperty = -1;

				UPROPERTY()
				FString LiteralMacroText = "UFUNCTION() int ShouldNotExist()";

				#if COOK_COMMANDLET
				UPROPERTY()
				int CookOnlyProperty = -2;
				#endif

				UFUNCTION()
				int GetLiteralLength() const
				{
					return LiteralMacroText.Len();
				}
			}
			)AS")),
			TEXT("ACoverageMacrosExpansionBoundaryActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Macro expansion boundary actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNull(FindScriptProperty(ScriptClass, TEXT("CommentOnlyProperty")),
			TEXT("UPROPERTY token in a comment should not create a reflected property")));
		ASSERT_THAT(IsNull(RequireGeneratedFunction(ScriptClass, TEXT("ShouldNotExist")),
			TEXT("UFUNCTION token in a string literal should not create a reflected function")));
		ASSERT_THAT(IsNull(FindScriptProperty(ScriptClass, TEXT("CookOnlyProperty")),
			TEXT("Reflection macro in inactive commandlet branch should not be reflected in editor tests")));
		ASSERT_THAT(IsNotNull(FindScriptProperty(ScriptClass, TEXT("LiteralMacroText")),
			TEXT("Real property after comment/string macro tokens should still reflect")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Macro expansion boundary actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker GetLiteralLengthInvoker(*TestRunner, Actor, TEXT("GetLiteralLength"));
		ASSERT_THAT(IsTrue(GetLiteralLengthInvoker.IsValid(), TEXT("Boundary function should be invokable through reflection")));
		if (!GetLiteralLengthInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(32, GetLiteralLengthInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Macro-looking string literal should remain runtime string data")));
	}

	TEST_METHOD(UEnumAdvancedDeclaration)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UEnumAdvanced"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUEnum.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// UENUM with BlueprintType specifier
			UENUM(BlueprintType)
			enum EAdvancedEnum
			{
				Option_A UMETA(DisplayName="First Option", ToolTip="This is the first option"),
				Option_B UMETA(DisplayName="Second Option", ToolTip="This is the second option"),
				Option_C UMETA(DisplayName="Third Option", Hidden),
				Option_MAX UMETA(Hidden)
			}

			// UENUM with category and display customization
			UENUM(BlueprintType)
			enum EDisplayEnum
			{
				Low UMETA(DisplayName="Low Priority"),
				Medium UMETA(DisplayName="Medium Priority"),
				High UMETA(DisplayName="High Priority")
			}

			UCLASS()
			class ACoverageMacrosUEnumActor : AActor
			{
				UPROPERTY(BlueprintReadWrite, Category="Enums")
				EAdvancedEnum AdvancedValue = EAdvancedEnum::Option_A;

				UPROPERTY(BlueprintReadWrite, Category="Enums")
				EDisplayEnum DisplayValue = EDisplayEnum::Medium;

				UPROPERTY()
				int TestResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test enum assignment and comparison
					AdvancedValue = EAdvancedEnum::Option_B;
					check(AdvancedValue == EAdvancedEnum::Option_B);

					// Test enum in switch statement
					switch (AdvancedValue)
					{
						case EAdvancedEnum::Option_A:
							TestResult = 1;
							break;
						case EAdvancedEnum::Option_B:
							TestResult = 2;
							break;
						case EAdvancedEnum::Option_C:
							TestResult = 3;
							break;
						default:
							TestResult = 0;
					}

					// Test display enum
					DisplayValue = EDisplayEnum::High;
					check(int(DisplayValue) == 2);
				}
			}
			)AS")),
			TEXT("ACoverageMacrosUEnumActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Advanced UENUM actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Advanced UENUM actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify enum values were set correctly
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TestResult"), 2,
			TEXT("Switch statement should set TestResult to 2 for Option_B")),
			TEXT("Advanced UENUM runtime result should verify")));

		// Verify UENUM property has correct metadata
		FProperty* EnumProp = FindScriptProperty(ScriptClass, TEXT("AdvancedValue"));
		ASSERT_THAT(IsNotNull(EnumProp, TEXT("AdvancedValue property should exist")));
		if (EnumProp == nullptr)
		{
			return;
		}

		FEnumProperty* EnumProperty = CastField<FEnumProperty>(EnumProp);
		ASSERT_THAT(IsNotNull(EnumProperty, TEXT("AdvancedValue should be backed by an enum property")));
		if (EnumProperty == nullptr)
		{
			return;
		}

		UEnum* EnumType = EnumProperty->GetEnum();
		ASSERT_THAT(IsNotNull(EnumType, TEXT("Enum type should be accessible")));
		if (EnumType == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EnumType->HasMetaData(TEXT("BlueprintType")),
			TEXT("Enum should have BlueprintType metadata")));

		const int32 OptionAIndex = EnumType->GetIndexByNameString(TEXT("Option_A"));
		const int32 OptionBIndex = EnumType->GetIndexByNameString(TEXT("Option_B"));
		const int32 OptionCIndex = EnumType->GetIndexByNameString(TEXT("Option_C"));
		const int32 OptionMaxIndex = EnumType->GetIndexByNameString(TEXT("Option_MAX"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, OptionAIndex, TEXT("Option_A should exist in reflected UEnum")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, OptionBIndex, TEXT("Option_B should exist in reflected UEnum")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, OptionCIndex, TEXT("Option_C should exist in reflected UEnum")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, OptionMaxIndex, TEXT("Option_MAX should exist in reflected UEnum")));
		ASSERT_THAT(AreEqual(FString(TEXT("First Option")),
			OptionAIndex != INDEX_NONE ? EnumType->GetMetaData(TEXT("DisplayName"), OptionAIndex) : FString(),
			TEXT("UMETA DisplayName should round-trip for Option_A")));
		ASSERT_THAT(AreEqual(FString(TEXT("This is the first option")),
			OptionAIndex != INDEX_NONE ? EnumType->GetMetaData(TEXT("ToolTip"), OptionAIndex) : FString(),
			TEXT("UMETA ToolTip should round-trip for Option_A")));
		ASSERT_THAT(AreEqual(FString(TEXT("Second Option")),
			OptionBIndex != INDEX_NONE ? EnumType->GetMetaData(TEXT("DisplayName"), OptionBIndex) : FString(),
			TEXT("UMETA DisplayName should round-trip for Option_B")));
		ASSERT_THAT(IsTrue(OptionCIndex != INDEX_NONE && EnumType->HasMetaData(TEXT("Hidden"), OptionCIndex),
			TEXT("UMETA Hidden should round-trip for Option_C")));
		ASSERT_THAT(IsTrue(OptionMaxIndex != INDEX_NONE && EnumType->HasMetaData(TEXT("Hidden"), OptionMaxIndex),
			TEXT("UMETA Hidden should round-trip for Option_MAX")));
	}
};
}
#endif
