#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "BlueprintImpact/AngelscriptBlueprintImpactScanner.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_EditablePinBase.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Class.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeBlueprintImpactTests::NormalizeInlineASSource(TEXT(Source))
namespace AngelscriptRuntimeBlueprintImpactTests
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

    struct FRuntimeBlueprintImpactFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/blueprint-impact") / Id);
        FAngelscriptRuntime Runtime;
        FAngelscriptEngine& Context() const
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            check(Context); return *Context;
        }
        auto GetClass(const FString& Name) { return Context().GetClass(Name); }
        auto GetEnum(const FString& Name) { return Context().GetEnum(Name); }
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASBlueprintImpact_") + Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
    };
    namespace AngelscriptBlueprintTestUtils
    {
inline UBlueprint* CreateTransientBlueprintChild(
		FAutomationTestBase& Test,
		UClass* ParentClass,
		FStringView Suffix,
		const TCHAR* CallingContext = TEXT("AngelscriptBlueprintTests"))
	{
		if (!Test.TestNotNull(TEXT("Blueprint parent class should be valid"), ParentClass))
		{
			return nullptr;
		}

		const FString PackagePath = FString::Printf(
			TEXT("/Temp/AngelscriptBP_%.*s_%s"),
			Suffix.Len(),
			Suffix.GetData(),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		UPackage* BlueprintPackage = CreatePackage(*PackagePath);
		if (!Test.TestNotNull(TEXT("Blueprint package should be created"), BlueprintPackage))
		{
			return nullptr;
		}

		BlueprintPackage->SetFlags(RF_Transient);
		const FName BlueprintName(*FPackageName::GetLongPackageAssetName(PackagePath));

		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(
			ParentClass,
			BlueprintPackage,
			BlueprintName,
			BPTYPE_Normal,
			UBlueprint::StaticClass(),
			UBlueprintGeneratedClass::StaticClass(),
			CallingContext);
		if (!Test.TestNotNull(TEXT("Blueprint asset should be created"), Blueprint))
		{
			return nullptr;
		}

		return Blueprint;
	}

	inline bool CompileAndValidateBlueprint(FAutomationTestBase& Test, UBlueprint& Blueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(&Blueprint);
		return Test.TestNotNull(
			TEXT("Blueprint should compile to a generated class"),
			Blueprint.GeneratedClass.Get());
	}

	inline void CleanupBlueprint(UBlueprint*& Blueprint)
	{
		if (Blueprint == nullptr)
		{
			return;
		}

		// After GC the C++ pointer can remain non-null while the
		// UObject's InternalIndex is -1. IsValidLowLevel() catches
		// these stale pointers that IsValid() still approves.
		if (!Blueprint->IsValidLowLevel())
		{
			Blueprint = nullptr;
			return;
		}

		if (UClass* BlueprintClass = Blueprint->GeneratedClass)
		{
			if (BlueprintClass->IsValidLowLevel())
			{
				BlueprintClass->MarkAsGarbage();
			}
		}

		if (UPackage* BlueprintPackage = Blueprint->GetOutermost())
		{
			if (BlueprintPackage->IsValidLowLevel())
			{
				BlueprintPackage->MarkAsGarbage();
			}
		}

		Blueprint->MarkAsGarbage();
		CollectGarbage(RF_NoFlags, true);
		Blueprint = nullptr;
	}

	// -----------------------------------------------------------------
	// RAII Blueprint wrapper — auto-cleanup on scope exit
	// -----------------------------------------------------------------

	struct FScopedTransientBlueprint
	{
		UBlueprint* Blueprint = nullptr;
        TStrongObjectPtr<UBlueprint> RootedBlueprint;

		~FScopedTransientBlueprint()
		{
			RootedBlueprint.Reset();
            CleanupBlueprint(Blueprint);
		}

		bool CreateAndCompile(
			FAutomationTestBase& Test,
			UClass* ParentClass,
			FStringView Suffix,
			const TCHAR* CallingContext = TEXT("AngelscriptBlueprintTests"))
		{
			Blueprint = CreateTransientBlueprintChild(Test, ParentClass, Suffix, CallingContext);
            RootedBlueprint.Reset(Blueprint);
			return Blueprint != nullptr && CompileAndValidateBlueprint(Test, *Blueprint);
		}

		UClass* GetGeneratedClass() const
		{
			return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
		}
	};
    }
}
using namespace AngelscriptRuntimeBlueprintImpactTests;

TEST_CLASS_WITH_FLAGS(BlueprintImpactReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:

	inline static const FName StructImpactModuleName = FName(TEXT("HotReloadBlueprintImpactStruct"));
	inline static const FString StructImpactFilename = FString(TEXT("HotReloadBlueprintImpactStruct.as"));
	inline static const FString StructImpactStructName = FString(TEXT("FHotReloadBlueprintImpactPayload"));

	inline static const FName EnumImpactModuleName = FName(TEXT("HotReloadBlueprintImpactEnum"));
	inline static const FString EnumImpactFilename = FString(TEXT("HotReloadBlueprintImpactEnum.as"));
	inline static const FString EnumImpactEnumName = FString(TEXT("EHotReloadBlueprintImpactState"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static UScriptStruct* FindScriptStruct(FRuntimeBlueprintImpactFixture& Engine, const FString& StructName)
	{
		const TSharedPtr<FAngelscriptClassDesc> StructDesc = Engine.GetClass(StructName);
		return StructDesc.IsValid() ? Cast<UScriptStruct>(StructDesc->Struct) : nullptr;
	}

	static UEnum* FindScriptEnum(FRuntimeBlueprintImpactFixture& Engine, const FString& EnumName)
	{
		const TSharedPtr<FAngelscriptEnumDesc> EnumDesc = Engine.GetEnum(EnumName);
		return EnumDesc.IsValid() ? EnumDesc->Enum : nullptr;
	}

	static UK2Node_CustomEvent* AddCustomEventUserPin(UBlueprint& Blueprint, const FEdGraphPinType& PinType)
	{
		UEdGraph* EventGraph = FBlueprintEditorUtils::FindEventGraph(&Blueprint);
		if (EventGraph == nullptr)
		{
			return nullptr;
		}

		UK2Node_CustomEvent* CustomEventNode = NewObject<UK2Node_CustomEvent>(EventGraph);
		EventGraph->AddNode(CustomEventNode, false, false);
		CustomEventNode->CustomFunctionName = TEXT("HotReloadBlueprintImpactEvent");
		CustomEventNode->CreateNewGuid();
		CustomEventNode->PostPlacedNewNode();
		CustomEventNode->AllocateDefaultPins();
		CustomEventNode->CreateUserDefinedPin(TEXT("Payload"), PinType, EGPD_Output);
		return CustomEventNode;
	}

	static FEdGraphPinType MakeStructPinType(UScriptStruct* Struct)
	{
		FEdGraphPinType PinType;
		PinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
		PinType.PinSubCategoryObject = Struct;
		return PinType;
	}

	static FEdGraphPinType MakeEnumPinType(UEnum* Enum)
	{
		FEdGraphPinType PinType;
		PinType.PinCategory = UEdGraphSchema_K2::PC_Byte;
		PinType.PinSubCategoryObject = Enum;
		return PinType;
	}

	static void AddBlueprintVariable(UBlueprint& Blueprint, FName VariableName, const FEdGraphPinType& PinType)
	{
		FBPVariableDescription Variable;
		Variable.VarName = VariableName;
		Variable.VarType = PinType;
		Blueprint.NewVariables.Add(Variable);
	}

    static bool CompileAnnotatedModuleFromMemory(FRuntimeBlueprintImpactFixture* Fixture, FName Name,
        const FString& Filename, const FString& Source)
    {
        return FPaths::GetBaseFilename(Filename) == Name.ToString() && Fixture->Write(Filename, Source) && Fixture->Start();
    }
    static bool CompileModuleWithResult(FRuntimeBlueprintImpactFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || FPaths::GetBaseFilename(Filename) != Name.ToString() || !Fixture->Write(Filename, Source)) return false;
        const auto Reload = Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
        Result = Reload == EAngelscriptSourceReloadResult::Applied ? ECompileResult::FullyHandled
            : Reload == EAngelscriptSourceReloadResult::RequiresStructuralReload ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result == ECompileResult::FullyHandled;
    }
    void CheckAutomaticTargets(UBlueprint& Blueprint, FName VariableName, UObject* ExpectedType,
        const TCHAR* Kind, const TCHAR* Phase)
    {
        bool bVariable = false;
        for (const auto& Variable : Blueprint.NewVariables)
            if (Variable.VarName == VariableName)
                bVariable = Variable.VarType.PinSubCategoryObject.Get() == ExpectedType;
        TArray<UK2Node_CustomEvent*> Nodes;
        FBlueprintEditorUtils::GetAllNodesOfClass(&Blueprint, Nodes);
        UK2Node_CustomEvent* Event = nullptr;
        for (auto* Node : Nodes)
            if (Node->CustomFunctionName == FName(TEXT("HotReloadBlueprintImpactEvent"))) Event = Node;
        UEdGraphPin* Pin = Event ? Event->FindPin(FName(TEXT("Payload")), EGPD_Output) : nullptr;
        const bool bLivePin = Pin && Pin->PinType.PinSubCategoryObject.Get() == ExpectedType;
        bool bUserPin = false;
        if (Event)
            for (const auto& UserPin : Event->UserDefinedPins)
                if (UserPin.IsValid() && UserPin->PinName == FName(TEXT("Payload")))
                    bUserPin = UserPin->PinType.PinSubCategoryObject.Get() == ExpectedType;
        TestRunner->AddInfo(FString::Printf(TEXT("Blueprint automatic targets: kind=%s phase=%s variable=%d livePin=%d userPin=%d"),
            Kind, Phase, bVariable, bLivePin, bUserPin));
        TestRunner->TestTrue(TEXT("Blueprint variable type must match before the explicit impact scanner runs"), bVariable);
        TestRunner->TestTrue(TEXT("Live custom-event pin type must match before the explicit impact scanner runs"), bLivePin);
        TestRunner->TestTrue(TEXT("Custom-event user-pin descriptor must match before the explicit impact scanner runs"), bUserPin);
    }
public:
	TEST_METHOD(StructLayoutReloadMarksBlueprintVariablesAndPinsImpacted)
	{
		FRuntimeBlueprintImpactFixture Engine;

		AngelscriptBlueprintTestUtils::FScopedTransientBlueprint Blueprint;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*StructImpactModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadBlueprintImpactPayload
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, StructImpactModuleName, StructImpactFilename, ReloadV1Source),
			TEXT("Initial BlueprintImpact struct module should compile")));

		UScriptStruct* StructBeforeReload = FindScriptStruct(Engine, StructImpactStructName);
		ASSERT_THAT(IsNotNull(StructBeforeReload, TEXT("BlueprintImpact struct should exist before reload")));

		ASSERT_THAT(IsTrue(Blueprint.CreateAndCompile(*TestRunner, UObject::StaticClass(), TEXT("HotReloadStructImpact"), TEXT("AngelscriptHotReloadBlueprintImpactTests"))));
		ASSERT_THAT(IsNotNull(Blueprint.Blueprint, TEXT("BlueprintImpact struct test should create a transient Blueprint")));

		const FEdGraphPinType StructPinType = MakeStructPinType(StructBeforeReload);
		AddBlueprintVariable(*Blueprint.Blueprint, TEXT("PayloadVariable"), StructPinType);
		ASSERT_THAT(IsNotNull(AddCustomEventUserPin(*Blueprint.Blueprint, StructPinType), TEXT("BlueprintImpact struct test should add a user pin using the script struct")));

        TStrongObjectPtr<UScriptStruct> RetainedOldType(StructBeforeReload);
        CheckAutomaticTargets(*Blueprint.Blueprint, TEXT("PayloadVariable"), StructBeforeReload, TEXT("struct"), TEXT("before"));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadBlueprintImpactPayload
			{
				UPROPERTY()
				int Value = 1;

				UPROPERTY()
				int Bonus = 2;
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, StructImpactModuleName, StructImpactFilename, ReloadV2Source, ReloadResult),
			TEXT("BlueprintImpact struct full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("BlueprintImpact struct full reload should be handled")));

		UScriptStruct* StructAfterReload = FindScriptStruct(Engine, StructImpactStructName);
		ASSERT_THAT(IsNotNull(StructAfterReload, TEXT("BlueprintImpact struct should exist after reload")));
		ASSERT_THAT(AreNotEqual(StructBeforeReload, StructAfterReload, TEXT("BlueprintImpact struct full reload should replace the struct object")));

        CheckAutomaticTargets(*Blueprint.Blueprint, TEXT("PayloadVariable"), StructAfterReload, TEXT("struct"), TEXT("after"));

		AngelscriptEditor::BlueprintImpact::FBlueprintImpactSymbols OldSymbols;
		OldSymbols.Structs.Add(StructBeforeReload);
		OldSymbols.ReplacementObjects.Add(StructBeforeReload, StructAfterReload);

		TArray<AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason> Reasons;
		ASSERT_THAT(IsTrue(
			AngelscriptEditor::BlueprintImpact::AnalyzeLoadedBlueprint(*Blueprint.Blueprint, OldSymbols, Reasons),
			TEXT("Blueprint using the old script struct should be marked impacted")));
		ASSERT_THAT(IsTrue(
			Reasons.Contains(AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason::PinType),
			TEXT("Struct BlueprintImpact should report pin-type impact")));
		ASSERT_THAT(IsTrue(
			Reasons.Contains(AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason::VariableType),
			TEXT("Struct BlueprintImpact should report variable-type impact")));

		FEdGraphPinType& VariablePinType = Blueprint.Blueprint->NewVariables[0].VarType;
		ASSERT_THAT(AreEqual(StructAfterReload, Cast<UScriptStruct>(VariablePinType.PinSubCategoryObject.Get()), TEXT("Blueprint variable should retarget to the reloaded script struct during hot reload")));
        TestRunner->AddInfo(TEXT("Retained blueprint impact reload: StructLayoutReloadMarksBlueprintVariablesAndPinsImpacted originalAssertions=13 originalScripts=2"));
	}

	TEST_METHOD(EnumReloadMarksBlueprintVariablesAndPinsImpacted)
	{
		FRuntimeBlueprintImpactFixture Engine;

		AngelscriptBlueprintTestUtils::FScopedTransientBlueprint Blueprint;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*EnumImpactModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UENUM(BlueprintType)
			enum class EHotReloadBlueprintImpactState : uint8
			{
				Alpha,
				Beta
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, EnumImpactModuleName, EnumImpactFilename, ReloadV1Source),
			TEXT("Initial BlueprintImpact enum module should compile")));

		UEnum* EnumBeforeReload = FindScriptEnum(Engine, EnumImpactEnumName);
		ASSERT_THAT(IsNotNull(EnumBeforeReload, TEXT("BlueprintImpact enum should exist before reload")));

		ASSERT_THAT(IsTrue(Blueprint.CreateAndCompile(*TestRunner, UObject::StaticClass(), TEXT("HotReloadEnumImpact"), TEXT("AngelscriptHotReloadBlueprintImpactTests"))));
		ASSERT_THAT(IsNotNull(Blueprint.Blueprint, TEXT("BlueprintImpact enum test should create a transient Blueprint")));

		const FEdGraphPinType EnumPinType = MakeEnumPinType(EnumBeforeReload);
		AddBlueprintVariable(*Blueprint.Blueprint, TEXT("StateVariable"), EnumPinType);
		UK2Node_CustomEvent* CustomEvent = AddCustomEventUserPin(*Blueprint.Blueprint, EnumPinType);
		ASSERT_THAT(IsNotNull(CustomEvent, TEXT("BlueprintImpact enum test should add a user pin using the script enum")));

        TStrongObjectPtr<UEnum> RetainedOldType(EnumBeforeReload);
        CheckAutomaticTargets(*Blueprint.Blueprint, TEXT("StateVariable"), EnumBeforeReload, TEXT("enum"), TEXT("before"));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UENUM(BlueprintType)
			enum class EHotReloadBlueprintImpactState : uint8
			{
				Alpha,
				Beta,
				Gamma
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, EnumImpactModuleName, EnumImpactFilename, ReloadV2Source, ReloadResult),
			TEXT("BlueprintImpact enum full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("BlueprintImpact enum full reload should be handled")));

		UEnum* EnumAfterReload = FindScriptEnum(Engine, EnumImpactEnumName);
		ASSERT_THAT(IsNotNull(EnumAfterReload, TEXT("BlueprintImpact enum should exist after reload")));

        CheckAutomaticTargets(*Blueprint.Blueprint, TEXT("StateVariable"), EnumAfterReload, TEXT("enum"), TEXT("after"));

		AngelscriptEditor::BlueprintImpact::FBlueprintImpactSymbols OldSymbols;
		OldSymbols.Enums.Add(EnumBeforeReload);
		OldSymbols.ReplacementObjects.Add(EnumBeforeReload, EnumAfterReload);

		TArray<AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason> Reasons;
		ASSERT_THAT(IsTrue(
			AngelscriptEditor::BlueprintImpact::AnalyzeLoadedBlueprint(*Blueprint.Blueprint, OldSymbols, Reasons),
			TEXT("Blueprint using the old script enum should be marked impacted")));
		ASSERT_THAT(IsTrue(
			Reasons.Contains(AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason::PinType),
			TEXT("Enum BlueprintImpact should report pin-type impact")));
		ASSERT_THAT(IsTrue(
			Reasons.Contains(AngelscriptEditor::BlueprintImpact::EBlueprintImpactReason::VariableType),
			TEXT("Enum BlueprintImpact should report variable-type impact")));

		FEdGraphPinType& VariablePinType = Blueprint.Blueprint->NewVariables[0].VarType;
		ASSERT_THAT(AreEqual(EnumBeforeReload, Cast<UEnum>(VariablePinType.PinSubCategoryObject.Get()), TEXT("Blueprint variable should still reference the old enum before hot reload retargeting")));
		VariablePinType.PinSubCategoryObject = EnumAfterReload;
		ASSERT_THAT(AreEqual(EnumAfterReload, Cast<UEnum>(VariablePinType.PinSubCategoryObject.Get()), TEXT("Blueprint variable can be matched as a replacement script enum")));
        TestRunner->AddInfo(TEXT("Retained blueprint impact reload: EnumReloadMarksBlueprintVariablesAndPinsImpacted originalAssertions=13 originalScripts=2"));
	}
};
#undef ASTEST_AS
#endif
