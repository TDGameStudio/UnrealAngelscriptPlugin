#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) TEXT(Source)
namespace AngelscriptRuntimeSourceReloadTests
{
    // Adapts retired in-memory helpers to this explicit Runtime and real files.
    struct FRuntimeReloadFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-reload") / Id);
        FString Package = TEXT("/Script/ASSourceReload_") + Id;
        FAngelscriptEngine Runtime;
        bool Write(const FString& Filename, const FString& Code)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Code, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptEngineStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=Package;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
        TSharedPtr<FAngelscriptModuleDesc> GetModuleByModuleName(const FString& Name) const
        { return Context() ? Context()->GetModuleByModuleName(Name) : nullptr; }
        bool DiscardModule(const TCHAR* Name)
        {
            if (!Context()) return false;
            FAngelscriptEngineScope Scope(*Context());
            return Context()->DiscardModule(Name);
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FRuntimeReloadFixture* Fixture, FName Module, const FString& Filename, const FString& Code)
    { return FPaths::GetBaseFilename(Filename)==Module.ToString() && Fixture->Write(Filename,Code) && Fixture->Start(); }
    static bool CompileModuleWithResult(FRuntimeReloadFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Code, ECompileResult& Result)
    {
        if (Type!=ECompileType::SoftReloadOnly || FPaths::GetBaseFilename(Filename)!=Module.ToString() || !Fixture->Write(Filename,Code))
        { Result=ECompileResult::Error; return false; }
        const auto Reload=Fixture->Runtime.ReloadSources();
        Result=Reload==EAngelscriptSourceReloadResult::Applied || Reload==EAngelscriptSourceReloadResult::NoChanges
            ? ECompileResult::FullyHandled : Reload==EAngelscriptSourceReloadResult::RequiresStructuralReload
            ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
        return Result==ECompileResult::FullyHandled;
    }
    static UClass* FindGeneratedClass(FRuntimeReloadFixture* Fixture, const TCHAR* Name) { return Fixture->Runtime.FindScriptClass(Name); }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name) { return Class ? Class->FindFunctionByName(Name) : nullptr; }
    static bool ExecuteGeneratedIntEventOnGameThread(FRuntimeReloadFixture*, UObject* Object, UFunction* Function, int32& Result)
    { if (!IsInGameThread() || !Object || !Function) return false; Object->ProcessEvent(Function,&Result); return true; }
    struct FAngelscriptHotReloadTestAccess
    {
        static int32 GetDiagnosticsCount(FRuntimeReloadFixture& Fixture, const FString& Filename)
        { const auto* D=Fixture.Context() ? Fixture.Context()->Diagnostics.Find(Filename) : nullptr; return D ? D->Diagnostics.Num() : 0; }
    };
    static FString ControlCode(const FString& Expression, const FString& Extra=TEXT(""))
    {
        return TEXT("class URuntimeReloadControl : UObject { UPROPERTY() int Counter = 0; ")+Extra
            +TEXT(" UFUNCTION() int GetValue() { return ")+Expression+TEXT("; } }\n");
    }
    static int32 Value(UObject* Object)
    {
        int32 Result=-99;
        if (Object) if (UFunction* Function=Object->FindFunction(TEXT("GetValue"))) Object->ProcessEvent(Function,&Result);
        return Result;
    }

TEST_CLASS_WITH_FLAGS(SourceReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    using FAngelscriptHotReloadTestAccess=AngelscriptRuntimeSourceReloadTests::FAngelscriptHotReloadTestAccess;
    inline static const FName ModifyLookupModuleName=FName(TEXT("HotReloadModifyLookupFlow"));
    inline static const FName FailureFallbackModuleName=FName(TEXT("HotReloadFailureKeepsOldCode"));
    static bool IsHandledReloadResult(ECompileResult Result)
    { return Result==ECompileResult::FullyHandled || Result==ECompileResult::PartiallyHandled; }
public:
	TEST_METHOD(AddModifyLookupFlow)
	{
		FRuntimeReloadFixture Engine;

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModifyLookupModuleName.ToString());
			Engine.Runtime.Stop();
		};

		const FString ModifyLookupV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadModifyLookupFlow : UObject
			{
				UFUNCTION()
				int GetValue()
				{
					return 1;
				}
			}
			)AS");

		const FString ModifyLookupV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadModifyLookupFlow : UObject
			{
				UFUNCTION()
				int GetValue()
				{
					return 2;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, ModifyLookupModuleName, TEXT("HotReloadModifyLookupFlow.as"), ModifyLookupV1Source),
			TEXT("Modify/lookup flow should compile the initial module")));

		ASSERT_THAT(IsTrue(Engine.GetModuleByModuleName(ModifyLookupModuleName.ToString()).IsValid(), TEXT("Modify/lookup flow should register the module after initial compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, TEXT("UHotReloadModifyLookupFlow"));
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Modify/lookup flow should expose the generated class before reload")));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, ModifyLookupModuleName, TEXT("HotReloadModifyLookupFlow.as"), ModifyLookupV2Source, ReloadResult),
			TEXT("Modify/lookup flow should compile the body-only update on the soft reload path")));

		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Modify/lookup flow should stay on a handled reload path")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, TEXT("UHotReloadModifyLookupFlow"));
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Modify/lookup flow should keep the generated class visible after reload")));

		UFunction* GetValueFunction = FindGeneratedFunction(ClassAfterReload, TEXT("GetValue"));
		ASSERT_THAT(IsNotNull(GetValueFunction, TEXT("Modify/lookup flow should keep the generated function visible after reload")));

		UObject* TestObject = NewObject<UObject>(GetTransientPackage(), ClassAfterReload);
		ASSERT_THAT(IsNotNull(TestObject, TEXT("Modify/lookup flow should instantiate the reloaded generated class")));

		int32 Result = 0;
		ASSERT_THAT(IsTrue(
			ExecuteGeneratedIntEventOnGameThread(&Engine, TestObject, GetValueFunction, Result),
			TEXT("Modify/lookup flow should execute the reloaded generated function")));

		ASSERT_THAT(AreEqual(2, Result, TEXT("Modify/lookup flow should surface the modified function body result after reload")));
		ASSERT_THAT(IsTrue(Engine.DiscardModule(*ModifyLookupModuleName.ToString()), TEXT("Modify/lookup flow should discard the module after execution")));
		ASSERT_THAT(IsFalse(Engine.GetModuleByModuleName(ModifyLookupModuleName.ToString()).IsValid(), TEXT("Modify/lookup flow should clear the module lookup after discard")));
		TestRunner->AddInfo(TEXT("Retained Runtime source reload: AddModifyLookupFlow originalAssertions=12 originalScripts=2"));
	}

	TEST_METHOD(FailureKeepsOldCodeAndDiagnostics)
	{
		TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);

		FRuntimeReloadFixture Engine;

		const FString AbsoluteFilename = Engine.Root / TEXT("HotReloadFailureKeepsOldCode.as");

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*FailureFallbackModuleName.ToString());
			Engine.Runtime.Stop();
		};

		const FString FailureFallbackV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadFailureKeepsOldCode : UObject
			{
				UFUNCTION()
				int GetValue()
				{
					return 5;
				}
			}
			)AS");

		const FString FailureFallbackBrokenSource = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadFailureKeepsOldCode : UObject
			{
				UFUNCTION()
				MissingType GetValue()
				{
					MissingType Value;
					return Value;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, FailureFallbackModuleName, TEXT("HotReloadFailureKeepsOldCode.as"), FailureFallbackV1Source),
			TEXT("Failure fallback test should compile the initial module")));

		UClass* ClassBeforeFailure = FindGeneratedClass(&Engine, TEXT("UHotReloadFailureKeepsOldCode"));
		ASSERT_THAT(IsNotNull(ClassBeforeFailure, TEXT("Failure fallback test should expose the generated class before reload failure")));

		UFunction* GetValueBeforeFailure = FindGeneratedFunction(ClassBeforeFailure, TEXT("GetValue"));
		ASSERT_THAT(IsNotNull(GetValueBeforeFailure, TEXT("Failure fallback test should expose the generated function before reload failure")));

		UObject* TestObject = NewObject<UObject>(GetTransientPackage(), ClassBeforeFailure);
		ASSERT_THAT(IsNotNull(TestObject, TEXT("Failure fallback test should instantiate the pre-failure generated class")));

		int32 ResultBeforeFailure = 0;
		ASSERT_THAT(IsTrue(
			ExecuteGeneratedIntEventOnGameThread(&Engine, TestObject, GetValueBeforeFailure, ResultBeforeFailure),
			TEXT("Failure fallback test should execute the initial generated function")));
		ASSERT_THAT(AreEqual(5, ResultBeforeFailure, TEXT("Failure fallback test should observe the old code result before reload failure")));

		ECompileResult ReloadResult = ECompileResult::FullyHandled;
		const bool bCompiled = CompileModuleWithResult(
			&Engine,
			ECompileType::SoftReloadOnly,
			FailureFallbackModuleName,
			TEXT("HotReloadFailureKeepsOldCode.as"),
			FailureFallbackBrokenSource,
			ReloadResult);
		ASSERT_THAT(IsFalse(bCompiled, TEXT("Failure fallback test should fail the broken hot reload compile")));
		ASSERT_THAT(IsTrue(
			ReloadResult == ECompileResult::Error || ReloadResult == ECompileResult::ErrorNeedFullReload,
			TEXT("Failure fallback test should report an error reload state")));
		ASSERT_THAT(IsTrue(
			FAngelscriptHotReloadTestAccess::GetDiagnosticsCount(Engine, AbsoluteFilename) > 0,
			TEXT("Failure fallback test should collect diagnostics for the broken file")));

		int32 ResultAfterFailure = 0;
		ASSERT_THAT(IsTrue(
			ExecuteGeneratedIntEventOnGameThread(&Engine, TestObject, GetValueBeforeFailure, ResultAfterFailure),
			TEXT("Failure fallback test should still execute the old generated function after reload failure")));

		ASSERT_THAT(AreEqual(5, ResultAfterFailure, TEXT("Failure fallback test should keep the old code active after the broken reload")));
		TestRunner->AddInfo(TEXT("Retained Runtime source reload: FailureKeepsOldCodeAndDiagnostics originalAssertions=11 originalScripts=2"));
	}

    TEST_METHOD(ExistingInstanceAndBlueprintChildKeepValuesAndCallNewBody)
    {
        FRuntimeReloadFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 1")))));
        ASSERT_THAT(IsTrue(Fixture.Start(),*Fixture.Runtime.GetDiagnostic()));
        auto* Engine=Fixture.Runtime.GetScriptEngine();
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"));
        ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(),Class));
        auto* Property=FindFProperty<FIntProperty>(Class,TEXT("Counter"));
        ASSERT_THAT(IsNotNull(Property));
        Property->SetPropertyValue_InContainer(Instance.Get(),42);
        UFunction* Function=Class->FindFunctionByName(TEXT("GetValue"));
        TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class,GetTransientPackage(),
            FName(*(TEXT("BP_Reload_")+Fixture.Id)),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass()));
        ASSERT_THAT(IsNotNull(Blueprint.Get()));
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));
        TStrongObjectPtr<UObject> Child(NewObject<UObject>(GetTransientPackage(),Blueprint->GeneratedClass));
        Property->SetPropertyValue_InContainer(Child.Get(),7);
        ASSERT_THAT(AreEqual(43,Value(Instance.Get())));
        ASSERT_THAT(AreEqual(8,Value(Child.Get())));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 100")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Engine==Fixture.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Class==Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"))));
        ASSERT_THAT(IsTrue(Function==Class->FindFunctionByName(TEXT("GetValue"))));
        ASSERT_THAT(AreEqual(42,Property->GetPropertyValue_InContainer(Instance.Get())));
        ASSERT_THAT(AreEqual(7,Property->GetPropertyValue_InContainer(Child.Get())));
        ASSERT_THAT(AreEqual(142,Value(Instance.Get())));
        ASSERT_THAT(AreEqual(107,Value(Child.Get())));
        ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
        Fixture.Runtime.Stop();
        ASSERT_THAT(IsNull(Cast<UASFunction>(Function)->ScriptFunction));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineReleaseCount()));
        TestRunner->AddInfo(TEXT("Source reload control: existingObject=1 blueprintChild=1 sameClass=1 sameFunction=1 fieldsPreserved=1 currentBody=1 ambientEngine=0 retiredRoutes=1"));
    }

    TEST_METHOD(PreprocessFailureRetainsCallsAndCorrectedFileCanRetry)
    {
        TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."), EAutomationExpectedErrorFlags::Contains, 1);
        FRuntimeReloadFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 5")))));
        ASSERT_THAT(IsTrue(Fixture.Start(),*Fixture.Runtime.GetDiagnostic()));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),TEXT("class URuntimeReloadControl : UNoSuchNativeBase {}"))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Control.as"))));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Class==Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"))));
        ASSERT_THAT(AreEqual(5,Value(Object.Get())));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 9")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(9,Value(Object.Get())));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().IsEmpty()));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineCreateCount()));
    }

    TEST_METHOD(UnchangedTextDoesNotSwapAndStoppedRuntimeRejectsReload)
    {
        FRuntimeReloadFixture Fixture;
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::NotReady,Fixture.Runtime.ReloadSources()));
        const auto Code=ControlCode(TEXT("Counter + 11"));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),Code)));
        ASSERT_THAT(IsTrue(Fixture.Start(),*Fixture.Runtime.GetDiagnostic()));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"));
        auto* Function=Cast<UASFunction>(Class->FindFunctionByName(TEXT("GetValue")));
        auto* ScriptFunction=Function->ScriptFunction;
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),Code)));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::NoChanges,Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(IsTrue(ScriptFunction==Function->ScriptFunction));
        ASSERT_THAT(AreEqual(11,Value(Object.Get())));
        Fixture.Runtime.Stop();
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::NotReady,Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineCreateCount()));
        ASSERT_THAT(AreEqual(uint32(1),Fixture.Runtime.GetNativeEngineReleaseCount()));
    }

    TEST_METHOD(BrokenModuleKeepsWholeGenerationAndRepairAppliesAllFiles)
    {
        TestRunner->AddExpectedError(TEXT("Hot reload failed due to script compile errors. Keeping all old script code."),EAutomationExpectedErrorFlags::Contains,1);
        FRuntimeReloadFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 1")))));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Other.as"),TEXT("class UOtherReload : UObject { UFUNCTION() int GetValue() { return 2; } }"))));
        ASSERT_THAT(IsTrue(Fixture.Start(),*Fixture.Runtime.GetDiagnostic()));
        UClass* First=Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"));
        UClass* Second=Fixture.Runtime.FindScriptClass(TEXT("UOtherReload"));
        TStrongObjectPtr<UObject> A(NewObject<UObject>(GetTransientPackage(),First));
        TStrongObjectPtr<UObject> B(NewObject<UObject>(GetTransientPackage(),Second));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 10")))));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Other.as"),TEXT("class UOtherReload : UObject { UFUNCTION() int GetValue() { return MissingFunction(); } }"))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Failed,Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(AreEqual(1,Value(A.Get())));
        ASSERT_THAT(AreEqual(2,Value(B.Get())));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Other.as"))));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Other.as"),TEXT("class UOtherReload : UObject { UFUNCTION() int GetValue() { return 20; } }"))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(First==Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"))));
        ASSERT_THAT(IsTrue(Second==Fixture.Runtime.FindScriptClass(TEXT("UOtherReload"))));
        ASSERT_THAT(AreEqual(10,Value(A.Get())));
        ASSERT_THAT(AreEqual(20,Value(B.Get())));
        ASSERT_THAT(AreEqual(2,Fixture.Runtime.GetPublishedModuleCount()));
    }

    TEST_METHOD(StructuralChangeDoesNotPartiallyApplyBody)
    {
        TestRunner->AddExpectedError(TEXT("Packaged Runtime reload rejected a structural UPROPERTY/UFUNCTION change."),EAutomationExpectedErrorFlags::Contains,1);
        FRuntimeReloadFixture Fixture;
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 1")))));
        ASSERT_THAT(IsTrue(Fixture.Start(),*Fixture.Runtime.GetDiagnostic()));
        UClass* Class=Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 100"),TEXT("UPROPERTY() int Extra = 7;")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::RequiresStructuralReload,Fixture.Runtime.ReloadSources()));
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Class==Fixture.Runtime.FindScriptClass(TEXT("URuntimeReloadControl"))));
        ASSERT_THAT(IsNull(FindFProperty<FIntProperty>(Class,TEXT("Extra"))));
        ASSERT_THAT(AreEqual(1,Value(Object.Get())));
        ASSERT_THAT(IsTrue(Fixture.Write(TEXT("Control.as"),ControlCode(TEXT("Counter + 3")))));
        ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::Applied,Fixture.Runtime.ReloadSources(),*Fixture.Runtime.GetDiagnostic()));
        ASSERT_THAT(AreEqual(3,Value(Object.Get())));
    }
};
}
#undef ASTEST_AS
#endif
