#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/WeakObjectPtr.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ASClassMetadataCoveragePrivate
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

    struct FCurrentASClassMetadataRuntime
    {
        FAutomationTestBase& Test;
        FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/asclass-metadata")/Id);
        FAngelscriptRuntime Owner;
        TMap<FName,FString> ModuleFiles;
        explicit FCurrentASClassMetadataRuntime(FAutomationTestBase& InTest):Test(InTest){}
        bool Write(const FString& Filename,const FString& Source)
        {
            const FString Path=FPaths::ConvertRelativePathToFull(Root/Filename);
            return Test.TestTrue(TEXT("Metadata source stays under its own scratch root"),FPaths::IsUnderDirectory(Path,Root))
                &&Test.TestTrue(TEXT("Metadata source creates its actual nested directory"),IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true))
                &&Test.TestTrue(TEXT("Complete original metadata source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path));
        }
        FAngelscriptEngine* Start()
        {
            if(!Write(TEXT("ASClassMetadataSeed.as"),TEXT("int ASClassMetadataSeed(){return 1;}")))return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASClassMetadata_")+Id;Owner.Start(Request);
            if(!Test.TestTrue(TEXT("Metadata fixture starts actual Runtime"),Owner.IsReady()))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Owner.GetScriptEngine());
        }
        bool Compile(FName ModuleName,const FString& Filename,const FString& Source)
        {
            FString LogicalName=FPaths::GetBaseFilename(Filename,false);LogicalName.ReplaceInline(TEXT("/"),TEXT("."));LogicalName.ReplaceInline(TEXT("\\"),TEXT("."));
            if(!Test.TestEqual(TEXT("Original dotted module identity matches its nested path"),LogicalName,ModuleName.ToString())||!Write(Filename,Source))return false;
            ModuleFiles.Add(ModuleName,Filename);
            return Owner.ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        }
        bool DiscardModule(const TCHAR* ModuleName)
        {
            const auto* Filename=ModuleFiles.Find(FName(ModuleName));if(!Filename)return false;
            const FString Path=FPaths::ConvertRelativePathToFull(Root/ *Filename);
            if(!Test.TestTrue(TEXT("Metadata discard targets only its original fixture module"),FPaths::IsUnderDirectory(Path,Root))||!IFileManager::Get().Delete(*Path,false,true))return false;
            return Owner.ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        }
        ~FCurrentASClassMetadataRuntime(){Owner.Stop();}
    };
    static UFunction* FindGeneratedFunction(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
TEST_CLASS_WITH_FLAGS(ASClassMetadataCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	struct FDeveloperOnlyModuleCase
	{
		FName ModuleName;
		FString Filename;
		FName GeneratedClassName;
		bool bExpectedDeveloperOnly = false;
	};

	static UASClass* CompileMetadataCase(
		FAutomationTestBase& Test,
		FCurrentASClassMetadataRuntime& Runtime,
		const FDeveloperOnlyModuleCase& TestCase)
	{
		FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class __GeneratedClassName__ : AActor
			{
			}
			)AS"));
		ScriptSource.ReplaceInline(TEXT("__GeneratedClassName__"), *TestCase.GeneratedClassName.ToString());

		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsTrue(
			Runtime.Compile(TestCase.ModuleName, TestCase.Filename, ScriptSource),
			FString::Printf(TEXT("ASClass metadata case '%s' should compile"), *TestCase.ModuleName.ToString())))
		{
			return nullptr;
		}

		UASClass* GeneratedClass = Cast<UASClass>(Runtime.Owner.FindScriptClass(TestCase.GeneratedClassName.ToString()));
		if (!LocalAssert.IsNotNull(
			GeneratedClass,
			FString::Printf(TEXT("ASClass metadata case '%s' should generate '%s'"), *TestCase.ModuleName.ToString(), *TestCase.GeneratedClassName.ToString())))
		{
			return nullptr;
		}
		return GeneratedClass;
	}
public:
	TEST_METHOD(IsDeveloperOnlyRecognizesNestedEditorModuleNames)
	{
        FCurrentASClassMetadataRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("ASClass metadata fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		const TArray<ASClassMetadataCoverage::FDeveloperOnlyModuleCase> Cases =
		{
			{
				FName(TEXT("Game.Tools.Editor.Visualizers")),
				TEXT("Game/Tools/Editor/Visualizers.as"),
				FName(TEXT("ANestedEditorVisualizerActor")),
				true
			},
			{
				FName(TEXT("Editor.Visualizers")),
				TEXT("Editor/Visualizers.as"),
				FName(TEXT("APrefixedEditorVisualizerActor")),
				true
			},
			{
				FName(TEXT("Game.Tools.Runtime.Visualizers")),
				TEXT("Game/Tools/Runtime/Visualizers.as"),
				FName(TEXT("ARuntimeVisualizerActor")),
				false
			}
		};

		ON_SCOPE_EXIT
		{
			for (const ASClassMetadataCoverage::FDeveloperOnlyModuleCase& TestCase : Cases)
			{
				Runtime.DiscardModule(*TestCase.ModuleName.ToString());
			}
		};

		for (const ASClassMetadataCoverage::FDeveloperOnlyModuleCase& TestCase : Cases)
		{
			UASClass* GeneratedClass = ASClassMetadataCoverage::CompileMetadataCase(*TestRunner, Runtime, TestCase);
			if (GeneratedClass == nullptr)
			{
				return;
			}

			ASSERT_THAT(AreEqual(
				TestCase.bExpectedDeveloperOnly,
				GeneratedClass->IsDeveloperOnly(),
				FString::Printf(
					TEXT("ASClass metadata case '%s' should report the expected developer-only state"),
					*TestCase.ModuleName.ToString())));
		}
	}
	TEST_METHOD(IsFunctionImplementedInScriptTurnsFalseAfterDiscard)
	{
        FCurrentASClassMetadataRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("ASClass metadata fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		static const FName DiscardModuleName(TEXT("Game.Tools.Runtime.DiscardMetadata"));
		static const FName DiscardGeneratedClassName(TEXT("UMetadataDiscardCarrier"));
		bool bModuleDiscarded = false;
		ON_SCOPE_EXIT
		{
			if (!bModuleDiscarded)
			{
				Runtime.DiscardModule(*DiscardModuleName.ToString());
			}
		};

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UMetadataDiscardCarrier : UObject
			{
				UFUNCTION()
				int ComputeValue()
				{
					return 7;
				}
			}
			)AS"));

		ASSERT_THAT(IsTrue(
			Runtime.Compile(
				DiscardModuleName,
				TEXT("Game/Tools/Runtime/DiscardMetadata.as"),
				ScriptSource),
			TEXT("ASClass discard metadata case should compile")));

		UASClass* GeneratedClass = Cast<UASClass>(Runtime.Owner.FindScriptClass(DiscardGeneratedClassName.ToString()));
		ASSERT_THAT(IsNotNull(GeneratedClass, TEXT("ASClass discard metadata case should generate the script class")));

		UASFunction* GeneratedFunction = Cast<UASFunction>(FindGeneratedFunction(GeneratedClass, TEXT("ComputeValue")));
		ASSERT_THAT(IsNotNull(GeneratedFunction, TEXT("ASClass discard metadata case should resolve the generated script function")));

		const bool bImplementedBeforeDiscard = GeneratedClass->IsFunctionImplementedInScript(TEXT("ComputeValue"));
		const FString SourcePathBeforeDiscard = GeneratedFunction->GetSourceFilePath();
		const int32 SourceLineBeforeDiscard = GeneratedFunction->GetSourceLineNumber();

        TStrongObjectPtr<UASClass> ClassObservationLease(GeneratedClass);
        TStrongObjectPtr<UASFunction> FunctionObservationLease(GeneratedFunction);
        const TWeakObjectPtr<UASClass> ClassLifetime(GeneratedClass);
        const TWeakObjectPtr<UASFunction> FunctionLifetime(GeneratedFunction);
		Runtime.DiscardModule(*DiscardModuleName.ToString());
		bModuleDiscarded = true;

		// UE 5.7: post-Discard cleanup of UASClass' IsFunctionImplementedInScript
		// book-keeping + source-file metadata is driven by GC finalization rather
		// than by the DiscardModule call itself. Force one pass so the asserts
		// below observe the fully-cleaned state.
		CollectGarbage(RF_NoFlags, true);

        if(!TestRunner->TestTrue(TEXT("Old post-GC metadata observations require live UE class/function wrappers"),ClassLifetime.IsValid()&&FunctionLifetime.IsValid()))return;
		const bool bImplementedAfterDiscard = GeneratedClass->IsFunctionImplementedInScript(TEXT("ComputeValue"));
		const FString SourcePathAfterDiscard = GeneratedFunction->GetSourceFilePath();
		const int32 SourceLineAfterDiscard = GeneratedFunction->GetSourceLineNumber();

		ASSERT_THAT(IsTrue(bImplementedBeforeDiscard, TEXT("ASClass should report the function implemented before discard")));
		ASSERT_THAT(IsFalse(bImplementedAfterDiscard, TEXT("ASClass should stop reporting the function implemented after discard")));
		ASSERT_THAT(IsFalse(SourcePathBeforeDiscard.IsEmpty(), TEXT("Generated script function should expose a non-empty source path before discard")));
		ASSERT_THAT(IsTrue(SourceLineBeforeDiscard > 0, TEXT("Generated script function should expose a positive source line before discard")));
		ASSERT_THAT(IsTrue(
			SourcePathAfterDiscard.IsEmpty() || SourceLineAfterDiscard == -1,
			TEXT("Generated script function should clear its source metadata after discard")));
	}
};

TEST_CLASS_WITH_FLAGS(ASClassMetadataContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(SourceQueriesUseOwningRuntimeInsideForeignScopeAndWithoutAmbientEngine)
    {
        FCurrentASClassMetadataRuntime A(*TestRunner),B(*TestRunner);
        auto* ContextA=A.Start();auto* ContextB=B.Start();ASSERT_THAT(IsNotNull(ContextA));ASSERT_THAT(IsNotNull(ContextB));
        const FString Source=TEXT("class UMetadataOwnerProbe : UObject { UFUNCTION() int ComputeValue(){return 7;} } int GlobalValue(){return 9;}");
        const FString FileA=TEXT("Game/Tools/Editor/SourceInfo.as"),FileB=TEXT("Game/Tools/Runtime/SourceInfo.as");
        ASSERT_THAT(IsTrue(A.Compile(TEXT("Game.Tools.Editor.SourceInfo"),FileA,Source)));
        ASSERT_THAT(IsTrue(B.Compile(TEXT("Game.Tools.Runtime.SourceInfo"),FileB,Source)));
        TStrongObjectPtr<UASClass> ClassA(Cast<UASClass>(A.Owner.FindScriptClass(TEXT("UMetadataOwnerProbe"))));
        TStrongObjectPtr<UASClass> ClassB(Cast<UASClass>(B.Owner.FindScriptClass(TEXT("UMetadataOwnerProbe"))));
        ASSERT_THAT(IsNotNull(ClassA.Get()));ASSERT_THAT(IsNotNull(ClassB.Get()));
        TStrongObjectPtr<UASFunction> FunctionA(Cast<UASFunction>(ClassA->FindFunctionByName(TEXT("ComputeValue"))));
        TStrongObjectPtr<UASFunction> FunctionB(Cast<UASFunction>(ClassB->FindFunctionByName(TEXT("ComputeValue"))));
        ASSERT_THAT(IsNotNull(FunctionA.Get()));ASSERT_THAT(IsNotNull(FunctionB.Get()));
        const auto ModuleA=ContextA->GetModuleByModuleName(TEXT("Game.Tools.Editor.SourceInfo"));
        ASSERT_THAT(IsTrue(ModuleA.IsValid()&&ModuleA->ScriptModule!=nullptr));
        asIScriptFunction* GlobalA=nullptr;
        for(asUINT Index=0;Index<ModuleA->ScriptModule->GetFunctionCount();++Index)
        {
            auto* Candidate=ModuleA->ScriptModule->GetFunctionByIndex(Index);
            if(Candidate&&!Candidate->GetObjectType()&&FCStringAnsi::Strcmp(Candidate->GetName(),"GlobalValue")==0)GlobalA=Candidate;
        }
        ASSERT_THAT(IsNotNull(GlobalA));
        TestRunner->TestTrue(TEXT("Owning module query resolves ordinary global function metadata"),ContextA->GetModuleForFunction(GlobalA)==ModuleA);
        TestRunner->TestFalse(TEXT("A different Runtime cannot resolve foreign global function ownership"),ContextB->GetModuleForFunction(GlobalA).IsValid());
        TestRunner->TestTrue(TEXT("Owning module query resolves reflected member metadata"),ContextA->GetModuleForFunction(FunctionA->ScriptFunction)==ModuleA);
        TestRunner->TestFalse(TEXT("A different Runtime cannot resolve foreign member ownership"),ContextB->GetModuleForFunction(FunctionA->ScriptFunction).IsValid());
        bool bScopedQueriesPass=true;
        for(auto* Ambient:{ContextA,ContextB})
        {
            FAngelscriptEngineScope Scope(*Ambient);
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Function A reports its exact owning source inside either Engine scope"),FPaths::IsSamePath(FunctionA->GetSourceFilePath(),A.Root/FileA));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Function B reports its own distinct source inside either Engine scope"),FPaths::IsSamePath(FunctionB->GetSourceFilePath(),B.Root/FileB));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Class A reports its owning source inside either Engine scope"),FPaths::IsSamePath(ClassA->GetSourceFilePath(),A.Root/FileA));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Class B reports its owning source inside either Engine scope"),FPaths::IsSamePath(ClassB->GetSourceFilePath(),B.Root/FileB));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Class A keeps its original relative Editor path"),FPaths::IsSamePath(ClassA->GetRelativeSourceFilePath(),FileA));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Class B keeps its original relative Runtime path"),FPaths::IsSamePath(ClassB->GetRelativeSourceFilePath(),FileB));
            bScopedQueriesPass&=TestRunner->TestTrue(TEXT("Editor-only classification belongs to Runtime A"),ClassA->IsDeveloperOnly());
            bScopedQueriesPass&=TestRunner->TestFalse(TEXT("Runtime B classification stays non-editor"),ClassB->IsDeveloperOnly());
        }
        // The old ambient-only getters assert without a checked scope. Reach
        // this public no-ambient contract only after scoped ownership works.
        if(bScopedQueriesPass)
        {
            FScopedAngelscriptEngineResolutionSuppressionForTesting NoAmbient;
            ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
            TestRunner->TestTrue(TEXT("Function source query needs no ambient Engine"),FPaths::IsSamePath(FunctionA->GetSourceFilePath(),A.Root/FileA));
            TestRunner->TestTrue(TEXT("Class source query needs no ambient Engine"),FPaths::IsSamePath(ClassB->GetSourceFilePath(),B.Root/FileB));
            TestRunner->TestTrue(TEXT("Developer-only query needs no ambient Engine"),ClassA->IsDeveloperOnly());
            TestRunner->AddInfo(TEXT("OwnerSourceQueriesWithoutAmbientEngineCompleted"));
        }
        A.Owner.Stop();
        {
            FAngelscriptEngineScope Scope(*ContextB);
            TestRunner->TestTrue(TEXT("Stopped owner clears retained function source metadata"),FunctionA->GetSourceFilePath().IsEmpty());
            TestRunner->TestEqual(TEXT("Stopped owner clears retained function line"),FunctionA->GetSourceLineNumber(),-1);
            TestRunner->TestTrue(TEXT("Stopped owner clears retained class source metadata"),ClassA->GetSourceFilePath().IsEmpty());
            TestRunner->TestFalse(TEXT("Stopped owner no longer classifies a live script module"),ClassA->IsDeveloperOnly());
            TestRunner->TestTrue(TEXT("Surviving owner source metadata remains correct"),FPaths::IsSamePath(FunctionB->GetSourceFilePath(),B.Root/FileB));
        }
    }
    TEST_METHOD(RetainedWrappersAreInertAfterRemovalAndCollectAfterObservationLeasesRelease)
    {
        FCurrentASClassMetadataRuntime Runtime(*TestRunner);auto* Context=Runtime.Start();ASSERT_THAT(IsNotNull(Context));
        const FName Module(TEXT("Game.Tools.Runtime.MetadataLifetime"));
        ASSERT_THAT(IsTrue(Runtime.Compile(Module,TEXT("Game/Tools/Runtime/MetadataLifetime.as"),TEXT("class UMetadataLifetimeProbe : UObject { UFUNCTION() int ComputeValue(){return 7;} }"))));
        TStrongObjectPtr<UASClass> ClassLease(Cast<UASClass>(Runtime.Owner.FindScriptClass(TEXT("UMetadataLifetimeProbe"))));
        ASSERT_THAT(IsNotNull(ClassLease.Get()));
        TStrongObjectPtr<UASFunction> FunctionLease(Cast<UASFunction>(ClassLease->FindFunctionByName(TEXT("ComputeValue"))));ASSERT_THAT(IsNotNull(FunctionLease.Get()));
        const TWeakObjectPtr<UASClass> WeakClass(ClassLease.Get());const TWeakObjectPtr<UASFunction> WeakFunction(FunctionLease.Get());
        FAngelscriptEngineScope Scope(*Context);
        {
            TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(),ClassLease.Get()));ASSERT_THAT(IsNotNull(Instance.Get()));
            FStructOnScope Parameters(FunctionLease.Get());auto* Return=CastField<FIntProperty>(FunctionLease->GetReturnProperty());ASSERT_THAT(IsNotNull(Return));
            FunctionLease->RuntimeCallEvent(Instance.Get(),Parameters.GetStructMemory());
            TestRunner->TestEqual(TEXT("Published function executes real source before module removal"),Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()),7);
            TestRunner->TestTrue(TEXT("Published function has real source metadata"),!FunctionLease->GetSourceFilePath().IsEmpty());
            ASSERT_THAT(IsTrue(Runtime.DiscardModule(*Module.ToString())));
            TestRunner->TestNull(TEXT("Removed type is unavailable through the Runtime"),Runtime.Owner.FindScriptClass(TEXT("UMetadataLifetimeProbe")));
            TestRunner->TestFalse(TEXT("Removed module descriptor is unavailable"),Context->GetModuleByModuleName(Module.ToString()).IsValid());
            CollectGarbage(RF_NoFlags,true);
            ASSERT_THAT(IsTrue(WeakClass.IsValid()&&WeakFunction.IsValid()));
            TestRunner->TestFalse(TEXT("Retained reflection wrapper has no script implementation after removal"),ClassLease->IsFunctionImplementedInScript(TEXT("ComputeValue")));
            TestRunner->TestNull(TEXT("Retained function loses its executable script pointer"),FunctionLease->ScriptFunction);
            TestRunner->TestNull(TEXT("Retained class loses its script type pointer"),ClassLease->ScriptTypePtr);
            TestRunner->TestTrue(TEXT("Retained function loses published source path"),FunctionLease->GetSourceFilePath().IsEmpty());
            TestRunner->TestEqual(TEXT("Retained function loses published source line"),FunctionLease->GetSourceLineNumber(),-1);
            Return->SetPropertyValue_InContainer(Parameters.GetStructMemory(),99);
            FunctionLease->RuntimeCallEvent(Instance.Get(),Parameters.GetStructMemory());
            TestRunner->TestEqual(TEXT("Retired reflected call uses existing empty-result default without stale execution"),Return->GetPropertyValue_InContainer(Parameters.GetStructMemory()),0);
        }
        FunctionLease.Reset();ClassLease.Reset();CollectGarbage(RF_NoFlags,true);
        TestRunner->TestFalse(TEXT("Class wrapper collects after final observation lease release"),WeakClass.IsValid());
        TestRunner->TestFalse(TEXT("Function wrapper collects after final observation lease release"),WeakFunction.IsValid());
        TestRunner->TestTrue(TEXT("Runtime remains ready for its seed module"),Runtime.Owner.IsReady());
    }
};

}
#endif
