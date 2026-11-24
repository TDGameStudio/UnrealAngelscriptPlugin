#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalMacroEnumCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(Test,Object,Name){}
};
TEST_CLASS_WITH_FLAGS(OriginalMacroEnumCoverage,"Angelscript.UnitTest.Bindings",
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
	TEST_METHOD(UEnumCustomMetadataRoundTrip)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UEnumCustomMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUEnumCustomMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UENUM(BlueprintType, meta=(CoverageEnumKey="EnumValue", CoverageEnumMode="Strict"))
			enum ECoverageMacroCustomMetadataState
			{
				Alpha UMETA(DisplayName="Alpha Visible", CoverageEntryKey="AlphaValue"),
				Beta UMETA(ToolTip="Beta tooltip", CoverageEntryKey="BetaValue"),
				Gamma UMETA(Hidden, CoverageEntryKey="GammaValue")
			}

			UCLASS()
			class ACoverageMacrosEnumCustomMetadataActor : AActor
			{
				UPROPERTY()
				ECoverageMacroCustomMetadataState State = ECoverageMacroCustomMetadataState::Beta;

				UFUNCTION()
				int GetStateIndex() const
				{
					return int(State);
				}
			}
			)AS")),
			TEXT("ACoverageMacrosEnumCustomMetadataActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Custom UENUM metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FEnumProperty* StateProperty = CastField<FEnumProperty>(FindScriptProperty(ScriptClass, TEXT("State")));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("State should be backed by a reflected enum property")));
		if (StateProperty == nullptr)
		{
			return;
		}

		UEnum* StateEnum = StateProperty->GetEnum();
		ASSERT_THAT(IsNotNull(StateEnum, TEXT("State property should expose its generated UEnum")));
		if (StateEnum == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("EnumValue")), StateEnum->GetMetaData(TEXT("CoverageEnumKey")),
			TEXT("UENUM meta custom key should round-trip on the enum")));
		ASSERT_THAT(AreEqual(FString(TEXT("Strict")), StateEnum->GetMetaData(TEXT("CoverageEnumMode")),
			TEXT("Multiple UENUM meta keys should round-trip on the enum")));
		ASSERT_THAT(IsTrue(StateEnum->HasMetaData(TEXT("BlueprintType")),
			TEXT("BlueprintType should remain present beside custom enum metadata")));

		const int32 AlphaIndex = StateEnum->GetIndexByNameString(TEXT("Alpha"));
		const int32 BetaIndex = StateEnum->GetIndexByNameString(TEXT("Beta"));
		const int32 GammaIndex = StateEnum->GetIndexByNameString(TEXT("Gamma"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, AlphaIndex, TEXT("Alpha enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, BetaIndex, TEXT("Beta enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, GammaIndex, TEXT("Gamma enumerator should exist")));
		ASSERT_THAT(AreEqual(FString(TEXT("AlphaValue")),
			AlphaIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("CoverageEntryKey"), AlphaIndex) : FString(),
			TEXT("UMETA custom key should round-trip for Alpha")));
		ASSERT_THAT(AreEqual(FString(TEXT("BetaValue")),
			BetaIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("CoverageEntryKey"), BetaIndex) : FString(),
			TEXT("UMETA custom key should round-trip for Beta")));
		ASSERT_THAT(AreEqual(FString(TEXT("GammaValue")),
			GammaIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("CoverageEntryKey"), GammaIndex) : FString(),
			TEXT("UMETA custom key should round-trip for Gamma")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Visible")),
			AlphaIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("DisplayName"), AlphaIndex) : FString(),
			TEXT("UMETA DisplayName should remain available beside custom keys")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta tooltip")),
			BetaIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("ToolTip"), BetaIndex) : FString(),
			TEXT("UMETA ToolTip should remain available beside custom keys")));
		ASSERT_THAT(IsTrue(GammaIndex != INDEX_NONE && StateEnum->HasMetaData(TEXT("Hidden"), GammaIndex),
			TEXT("UMETA Hidden should remain available beside custom keys")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Custom UENUM metadata actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker GetStateIndexInvoker(*TestRunner, Actor, TEXT("GetStateIndex"));
		ASSERT_THAT(IsTrue(GetStateIndexInvoker.IsValid(), TEXT("GetStateIndex should be invokable through reflection")));
		if (!GetStateIndexInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(1, GetStateIndexInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Custom enum metadata should not affect enum runtime value conversion")));
	}

	TEST_METHOD(UEnumBitflagMetadataAndRuntimeOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UEnumBitflagMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUEnumBitflagMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UENUM(meta=(Bitflags, BitmaskEnum="ECoverageMacroFlagState"))
			enum ECoverageMacroFlagState
			{
				None = 0,
				Read = 1,
				Write = 2,
				Execute = 4
			}

			UENUM()
			enum ECoverageMacroFlagMetadataState
			{
				NoFlags UMETA(DisplayName="No Flags", ToolTip="No flag selected"),
				ReadFlag UMETA(DisplayName="Read Flag"),
				WriteFlag UMETA(ToolTip="Write permission"),
				ExecuteFlag UMETA(Hidden)
			}

			UCLASS()
			class ACoverageMacrosEnumBitflagActor : AActor
			{
				UPROPERTY()
				ECoverageMacroFlagState ReflectedFlag = ECoverageMacroFlagState::Read;

				UPROPERTY()
				ECoverageMacroFlagMetadataState ReflectedEntry = ECoverageMacroFlagMetadataState::ReadFlag;

				UPROPERTY()
				int OrResult = 0;

				UPROPERTY()
				int AndResult = 0;

				UPROPERTY()
				int XorResult = 0;

				UPROPERTY()
				int NotResult = 0;

				UPROPERTY()
				int CompoundResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					int Flags = int(ECoverageMacroFlagState::Read) | int(ECoverageMacroFlagState::Execute);
					OrResult = Flags;
					AndResult = Flags & int(ECoverageMacroFlagState::Read);
					XorResult = Flags ^ int(ECoverageMacroFlagState::Execute);
					NotResult = ~int(ECoverageMacroFlagState::Read);

					Flags |= int(ECoverageMacroFlagState::Write);
					CompoundResult = Flags;
				}
			}
			)AS")),
			TEXT("ACoverageMacrosEnumBitflagActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Enum bitflag metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FEnumProperty* ReflectedFlagProperty = CastField<FEnumProperty>(FindScriptProperty(ScriptClass, TEXT("ReflectedFlag")));
		ASSERT_THAT(IsNotNull(ReflectedFlagProperty, TEXT("ReflectedFlag should be backed by an enum property")));
		if (ReflectedFlagProperty == nullptr)
		{
			return;
		}

		UEnum* FlagEnum = ReflectedFlagProperty->GetEnum();
		ASSERT_THAT(IsNotNull(FlagEnum, TEXT("ReflectedFlag should expose its generated UEnum")));
		if (FlagEnum == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(FlagEnum->HasMetaData(TEXT("Bitflags")),
			TEXT("UENUM meta=(Bitflags) should round-trip as enum metadata key presence")));
		ASSERT_THAT(AreEqual(FString(TEXT("ECoverageMacroFlagState")), FlagEnum->GetMetaData(TEXT("BitmaskEnum")),
			TEXT("UENUM meta=(BitmaskEnum=...) should round-trip as enum metadata")));

		const int32 NoneIndex = FlagEnum->GetIndexByNameString(TEXT("None"));
		const int32 ReadIndex = FlagEnum->GetIndexByNameString(TEXT("Read"));
		const int32 WriteIndex = FlagEnum->GetIndexByNameString(TEXT("Write"));
		const int32 ExecuteIndex = FlagEnum->GetIndexByNameString(TEXT("Execute"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, NoneIndex, TEXT("None enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ReadIndex, TEXT("Read enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, WriteIndex, TEXT("Write enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ExecuteIndex, TEXT("Execute enumerator should exist")));
		if (NoneIndex == INDEX_NONE || ReadIndex == INDEX_NONE || WriteIndex == INDEX_NONE || ExecuteIndex == INDEX_NONE)
		{
			return;
		}
		ASSERT_THAT(AreEqual(0LL, FlagEnum->GetValueByIndex(NoneIndex), TEXT("None should preserve explicit bit value 0")));
		ASSERT_THAT(AreEqual(1LL, FlagEnum->GetValueByIndex(ReadIndex), TEXT("Read should preserve explicit bit value 1")));
		ASSERT_THAT(AreEqual(2LL, FlagEnum->GetValueByIndex(WriteIndex), TEXT("Write should preserve explicit bit value 2")));
		ASSERT_THAT(AreEqual(4LL, FlagEnum->GetValueByIndex(ExecuteIndex), TEXT("Execute should preserve explicit bit value 4")));

		FEnumProperty* ReflectedEntryProperty = CastField<FEnumProperty>(FindScriptProperty(ScriptClass, TEXT("ReflectedEntry")));
		ASSERT_THAT(IsNotNull(ReflectedEntryProperty, TEXT("ReflectedEntry should be backed by an enum property")));
		if (ReflectedEntryProperty == nullptr)
		{
			return;
		}

		UEnum* MetadataEnum = ReflectedEntryProperty->GetEnum();
		ASSERT_THAT(IsNotNull(MetadataEnum, TEXT("ReflectedEntry should expose its generated UEnum")));
		if (MetadataEnum == nullptr)
		{
			return;
		}

		const int32 NoFlagsIndex = MetadataEnum->GetIndexByNameString(TEXT("NoFlags"));
		const int32 ReadFlagIndex = MetadataEnum->GetIndexByNameString(TEXT("ReadFlag"));
		const int32 WriteFlagIndex = MetadataEnum->GetIndexByNameString(TEXT("WriteFlag"));
		const int32 ExecuteFlagIndex = MetadataEnum->GetIndexByNameString(TEXT("ExecuteFlag"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, NoFlagsIndex, TEXT("NoFlags enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ReadFlagIndex, TEXT("ReadFlag enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, WriteFlagIndex, TEXT("WriteFlag enumerator should exist")));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ExecuteFlagIndex, TEXT("ExecuteFlag enumerator should exist")));
		ASSERT_THAT(AreEqual(FString(TEXT("No Flags")),
			NoFlagsIndex != INDEX_NONE ? MetadataEnum->GetMetaData(TEXT("DisplayName"), NoFlagsIndex) : FString(),
			TEXT("UMETA DisplayName should round-trip for bitflag enum entries")));
		ASSERT_THAT(AreEqual(FString(TEXT("No flag selected")),
			NoFlagsIndex != INDEX_NONE ? MetadataEnum->GetMetaData(TEXT("ToolTip"), NoFlagsIndex) : FString(),
			TEXT("UMETA ToolTip should round-trip for bitflag enum entries")));
		ASSERT_THAT(AreEqual(FString(TEXT("Read Flag")),
			ReadFlagIndex != INDEX_NONE ? MetadataEnum->GetMetaData(TEXT("DisplayName"), ReadFlagIndex) : FString(),
			TEXT("UMETA DisplayName should round-trip for non-zero bitflag entries")));
		ASSERT_THAT(AreEqual(FString(TEXT("Write permission")),
			WriteFlagIndex != INDEX_NONE ? MetadataEnum->GetMetaData(TEXT("ToolTip"), WriteFlagIndex) : FString(),
			TEXT("UMETA ToolTip should round-trip for non-zero bitflag entries")));
		ASSERT_THAT(IsTrue(ExecuteFlagIndex != INDEX_NONE && MetadataEnum->HasMetaData(TEXT("Hidden"), ExecuteFlagIndex),
			TEXT("UMETA Hidden should round-trip for bitflag enum entries")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Enum bitflag metadata actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("OrResult"), 5,
			TEXT("Bitwise OR should combine Read and Execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AndResult"), 1,
			TEXT("Bitwise AND should keep the Read flag"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("XorResult"), 1,
			TEXT("Bitwise XOR should toggle the Execute flag"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NotResult"), -2,
			TEXT("Bitwise NOT should invert the Read flag integer"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CompoundResult"), 7,
			TEXT("Compound OR assignment should add Write to existing flags"))));
	}
};
}
#endif
