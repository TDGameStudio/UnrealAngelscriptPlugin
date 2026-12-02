#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Net/UnrealNetwork.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptReflectionMetadataReloadFile
{
namespace AngelscriptRuntimeReflectionReloadTests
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


    struct FRuntimeReflectionReloadFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/reflection-metadata-reload") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename;
        FString SourceFile;
        UClass* ActiveClass = nullptr;
        TArray<TStrongObjectPtr<UObject>> Pins;
        bool bStopped = false;
        explicit FRuntimeReflectionReloadFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        TSharedPtr<FAngelscriptEnumDesc> GetEnum(const FString& Name)
        {
            auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            auto Result = Context ? Context->GetEnum(Name) : TSharedPtr<FAngelscriptEnumDesc>();
            if (Result.IsValid() && Result->Enum) Pins.Emplace(Result->Enum);
            return Result;
        }
        bool Write(FName Module, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != Module.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename); FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("Reflection metadata reload keeps one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Reflection metadata source count"), Runtime.GetDiscoveredSourceCount(), 1)
                && Test.TestEqual(TEXT("Reflection metadata module count"), Runtime.GetPublishedModuleCount(), 1)
                && Test.TestEqual(TEXT("Reflection metadata SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Reflection metadata SDK stays alive"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime stays dormant"), FAngelscriptEngine::IsInitialized());
        }
        void RetainOldMetadata()
        {
            if (!ActiveClass) return;
            Pins.Emplace(ActiveClass);
            if (UObject* CDO = ActiveClass->GetDefaultObject(false)) Pins.Emplace(CDO);
            for (TFieldIterator<UFunction> It(ActiveClass, EFieldIteratorFlags::ExcludeSuper); It; ++It) Pins.Emplace(*It);
        }
        void DiscardModule(const TCHAR*)
        {
            if (bStopped) return;
            bStopped = true; Pins.Reset(); Runtime.Stop();
            Test.TestEqual(TEXT("Reflection metadata owner releases every SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("ReflectionReloadStopped File=%s Creates=%u Releases=%u"), *Filename, Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeReflectionReloadFixture() { DiscardModule(nullptr); }
    };
    static UClass* FindGeneratedClass(FRuntimeReflectionReloadFixture* Fixture, FName Name)
    { Fixture->ActiveClass = Fixture->Runtime.FindScriptClass(Name.ToString()); return Fixture->ActiveClass; }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(FName(Name)) : nullptr; }
    static bool CompileAnnotatedModuleFromMemory(FRuntimeReflectionReloadFixture* Fixture, FName Module, const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASReflectionReload_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("ReflectionReloadStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        Fixture->Test.AddInfo(FString::Printf(TEXT("ReflectionReloadInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture->SourceFile));
        return Fixture->SameOwner();
    }
    static bool CompileModuleWithResult(FRuntimeReflectionReloadFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::FullReload || !Fixture->Write(Module, Filename, Source)) return false;
        Fixture->RetainOldMetadata();
        if (Fixture->Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural) != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("ReflectionReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled;
        Fixture->Test.AddInfo(FString::Printf(TEXT("ReflectionReloadApplied File=%s Structural=1 SameSDK=1"), *Filename)); return true;
    }
}
using namespace AngelscriptRuntimeReflectionReloadTests;
#define ASTEST_AS(SourceLiteral) AngelscriptRuntimeReflectionReloadTests::NormalizeInlineASSource(TEXT(SourceLiteral))

// Retained Editor metadata checks use the owning Runtime and native reflection.
TEST_CLASS_WITH_FLAGS(ReflectionMetadataReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName FunctionMetadataModuleName = FName(TEXT("HotReloadReflectionFunctionMetadata"));
	inline static const FString FunctionMetadataFilename = FString(TEXT("HotReloadReflectionFunctionMetadata.as"));
	inline static const FName FunctionMetadataClassName = FName(TEXT("UHotReloadReflectionFunctionCarrier"));

	inline static const FName ClassAndEnumMetadataModuleName = FName(TEXT("HotReloadReflectionClassEnumMetadata"));
	inline static const FString ClassAndEnumMetadataFilename = FString(TEXT("HotReloadReflectionClassEnumMetadata.as"));
	inline static const FName ClassMetadataClassName = FName(TEXT("AHotReloadReflectionMetadataActor"));
	inline static const FString EnumMetadataName = FString(TEXT("EHotReloadReflectionMetadataState"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static UEnum* FindScriptEnum(FRuntimeReflectionReloadFixture& Engine, const FString& EnumName)
	{
		const TSharedPtr<FAngelscriptEnumDesc> EnumDesc = Engine.GetEnum(EnumName);
		return EnumDesc.IsValid() ? EnumDesc->Enum : nullptr;
	}

public:
	TEST_METHOD(FunctionMetadataAndDefaultsUpdateAfterFullReload)
	{
		FRuntimeReflectionReloadFixture Engine(*TestRunner);

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FunctionMetadataModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadReflectionFunctionCarrier : UObject
			{
				UFUNCTION(meta=(DisplayName="Alpha Function", ToolTip="Alpha tooltip"))
				int ComputeValue(int Value = 3)
				{
					return Value;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, FunctionMetadataModuleName, FunctionMetadataFilename, ReloadV1Source),
			TEXT("Initial reflection metadata function module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, FunctionMetadataClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Function metadata carrier should exist before reload")));

		UFunction* FunctionBeforeReload = FindGeneratedFunction(ClassBeforeReload, TEXT("ComputeValue"));
		ASSERT_THAT(IsNotNull(FunctionBeforeReload, TEXT("ComputeValue should exist before metadata reload")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Function")), FunctionBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Initial function DisplayName metadata should be reflected")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha tooltip")), FunctionBeforeReload->GetMetaData(TEXT("ToolTip")), TEXT("Initial function ToolTip metadata should be reflected")));
		ASSERT_THAT(AreEqual(FString(TEXT("3")), FunctionBeforeReload->GetMetaData(TEXT("CPP_Default_Value")), TEXT("Initial default argument metadata should be reflected")));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadReflectionFunctionCarrier : UObject
			{
				UFUNCTION(BlueprintCallable, meta=(DisplayName="Beta Function", ToolTip="Beta tooltip"))
				int ComputeValue(int Value = 7)
				{
					return Value + 1;
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, FunctionMetadataModuleName, FunctionMetadataFilename, ReloadV2Source, ReloadResult),
			TEXT("Function metadata full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Function metadata full reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, FunctionMetadataClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Function metadata carrier should exist after reload")));
		ASSERT_THAT(AreNotEqual(ClassBeforeReload, ClassAfterReload, TEXT("Full reload should replace the function metadata carrier class")));

		UFunction* FunctionAfterReload = FindGeneratedFunction(ClassAfterReload, TEXT("ComputeValue"));
		ASSERT_THAT(IsNotNull(FunctionAfterReload, TEXT("ComputeValue should exist after metadata reload")));
		ASSERT_THAT(AreNotEqual(FunctionBeforeReload, FunctionAfterReload, TEXT("Full reload should replace the reflected UFunction")));

		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Function")), FunctionBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Old function should keep its original DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("3")), FunctionBeforeReload->GetMetaData(TEXT("CPP_Default_Value")), TEXT("Old function should keep its original default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta Function")), FunctionAfterReload->GetMetaData(TEXT("DisplayName")), TEXT("Reloaded function should expose the new DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta tooltip")), FunctionAfterReload->GetMetaData(TEXT("ToolTip")), TEXT("Reloaded function should expose the new ToolTip metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("7")), FunctionAfterReload->GetMetaData(TEXT("CPP_Default_Value")), TEXT("Reloaded function should expose the new default argument metadata")));
		ASSERT_THAT(IsTrue(FunctionAfterReload->HasAnyFunctionFlags(FUNC_BlueprintCallable), TEXT("Reloaded function should reflect the BlueprintCallable specifier")));
		if (FunctionBeforeReload && FunctionAfterReload) TestRunner->AddInfo(FString::Printf(TEXT("ReflectionReloadFunction NewClass=%d NewFunction=%d OldDisplayAlpha=%d OldDefault3=%d NewDisplayBeta=%d NewTipBeta=%d NewDefault7=%d Callable=%d"), ClassAfterReload != ClassBeforeReload, FunctionAfterReload != FunctionBeforeReload, FunctionBeforeReload->GetMetaData(TEXT("DisplayName")) == TEXT("Alpha Function"), FunctionBeforeReload->GetMetaData(TEXT("CPP_Default_Value")) == TEXT("3"), FunctionAfterReload->GetMetaData(TEXT("DisplayName")) == TEXT("Beta Function"), FunctionAfterReload->GetMetaData(TEXT("ToolTip")) == TEXT("Beta tooltip"), FunctionAfterReload->GetMetaData(TEXT("CPP_Default_Value")) == TEXT("7"), FunctionAfterReload->HasAnyFunctionFlags(FUNC_BlueprintCallable)));
	}

	TEST_METHOD(ClassAndEnumMetadataUpdateAfterFullReload)
	{
		FRuntimeReflectionReloadFixture Engine(*TestRunner);

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ClassAndEnumMetadataModuleName.ToString());
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UENUM(meta=(ToolTip="Alpha enum tooltip"))
			enum class EHotReloadReflectionMetadataState : uint8
			{
				Alpha UMETA(DisplayName="Alpha State", ToolTip="Alpha state tooltip"),
				Beta
			}

			UCLASS(meta=(DisplayName="Alpha Actor", ToolTip="Alpha class tooltip"))
			class AHotReloadReflectionMetadataActor : AActor
			{
				UPROPERTY(meta=(DisplayName="Alpha Value", ToolTip="Alpha value tooltip"))
				int Value = 1;
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, ClassAndEnumMetadataModuleName, ClassAndEnumMetadataFilename, ReloadV1Source),
			TEXT("Initial class/enum reflection metadata module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, ClassMetadataClassName);
		UEnum* EnumBeforeReload = FindScriptEnum(Engine, EnumMetadataName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Class metadata carrier should exist before reload")));
		ASSERT_THAT(IsNotNull(EnumBeforeReload, TEXT("Enum metadata object should exist before reload")));

		FProperty* PropertyBeforeReload = FindFProperty<FProperty>(ClassBeforeReload, TEXT("Value"));
		ASSERT_THAT(IsNotNull(PropertyBeforeReload, TEXT("Value property should exist before reload")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Actor")), ClassBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Initial class DisplayName metadata should be reflected")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Value")), PropertyBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Initial property DisplayName metadata should be reflected")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha State")), EnumBeforeReload->GetMetaData(TEXT("DisplayName"), 0), TEXT("Initial enum value DisplayName metadata should be reflected")));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UENUM(meta=(ToolTip="Beta enum tooltip"))
			enum class EHotReloadReflectionMetadataState : uint8
			{
				Alpha UMETA(DisplayName="Beta State", ToolTip="Beta state tooltip"),
				Beta
			}

			UCLASS(Abstract, meta=(DisplayName="Beta Actor", ToolTip="Beta class tooltip"))
			class AHotReloadReflectionMetadataActor : AActor
			{
				UPROPERTY(EditAnywhere, meta=(DisplayName="Beta Value", ToolTip="Beta value tooltip"))
				int Value = 2;
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, ClassAndEnumMetadataModuleName, ClassAndEnumMetadataFilename, ReloadV2Source, ReloadResult),
			TEXT("Class/enum metadata full reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Class/enum metadata full reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, ClassMetadataClassName);
		UEnum* EnumAfterReload = FindScriptEnum(Engine, EnumMetadataName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Class metadata carrier should exist after reload")));
		ASSERT_THAT(IsNotNull(EnumAfterReload, TEXT("Enum metadata object should exist after reload")));
		ASSERT_THAT(AreNotEqual(ClassBeforeReload, ClassAfterReload, TEXT("Full reload should replace the metadata class")));

		FProperty* PropertyAfterReload = FindFProperty<FProperty>(ClassAfterReload, TEXT("Value"));
		ASSERT_THAT(IsNotNull(PropertyAfterReload, TEXT("Value property should exist after reload")));

		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Actor")), ClassBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Old class should keep original DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Alpha Value")), PropertyBeforeReload->GetMetaData(TEXT("DisplayName")), TEXT("Old property should keep original DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta Actor")), ClassAfterReload->GetMetaData(TEXT("DisplayName")), TEXT("Reloaded class should expose new DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta class tooltip")), ClassAfterReload->GetMetaData(TEXT("ToolTip")), TEXT("Reloaded class should expose new ToolTip metadata")));
		ASSERT_THAT(IsTrue(ClassAfterReload->HasAnyClassFlags(CLASS_Abstract), TEXT("Reloaded class should reflect the Abstract specifier")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta Value")), PropertyAfterReload->GetMetaData(TEXT("DisplayName")), TEXT("Reloaded property should expose new DisplayName metadata")));
		ASSERT_THAT(IsTrue(PropertyAfterReload->HasAnyPropertyFlags(CPF_Edit), TEXT("Reloaded property should reflect EditAnywhere")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta enum tooltip")), EnumAfterReload->GetMetaData(TEXT("ToolTip")), TEXT("Reloaded enum should expose new ToolTip metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta State")), EnumAfterReload->GetMetaData(TEXT("DisplayName"), 0), TEXT("Reloaded enum value should expose new DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Beta State")), EnumAfterReload->GetDisplayNameTextByIndex(0).ToString(), TEXT("Reloaded enum display text should use the new DisplayName metadata")));
		if (ClassBeforeReload && ClassAfterReload && PropertyBeforeReload && PropertyAfterReload && EnumAfterReload) TestRunner->AddInfo(FString::Printf(TEXT("ReflectionReloadClassEnum NewClass=%d OldClassAlpha=%d OldPropertyAlpha=%d ClassBeta=%d ClassTipBeta=%d Abstract=%d PropertyBeta=%d Edit=%d EnumTipBeta=%d EnumValueBeta=%d EnumTextBeta=%d"), ClassAfterReload != ClassBeforeReload, ClassBeforeReload->GetMetaData(TEXT("DisplayName")) == TEXT("Alpha Actor"), PropertyBeforeReload->GetMetaData(TEXT("DisplayName")) == TEXT("Alpha Value"), ClassAfterReload->GetMetaData(TEXT("DisplayName")) == TEXT("Beta Actor"), ClassAfterReload->GetMetaData(TEXT("ToolTip")) == TEXT("Beta class tooltip"), ClassAfterReload->HasAnyClassFlags(CLASS_Abstract), PropertyAfterReload->GetMetaData(TEXT("DisplayName")) == TEXT("Beta Value"), PropertyAfterReload->HasAnyPropertyFlags(CPF_Edit), EnumAfterReload->GetMetaData(TEXT("ToolTip")) == TEXT("Beta enum tooltip"), EnumAfterReload->GetMetaData(TEXT("DisplayName"), 0) == TEXT("Beta State"), EnumAfterReload->GetDisplayNameTextByIndex(0).ToString() == TEXT("Beta State")));
	}
};

#undef ASTEST_AS
}
#endif
