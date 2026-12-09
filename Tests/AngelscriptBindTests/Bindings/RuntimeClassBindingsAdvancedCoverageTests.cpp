#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "ClassGenerator/ASFunction.h"
#include "Camera/CameraActor.h"
#include "GameFramework/Actor.h"
#include "UObject/Package.h"
#include "UObject/StructOnScope.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "as_callfunc.h"
#include "as_namespace.h"
#include "as_objecttype.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }
    struct FClassAssertions
    {
        FAutomationTestBase& Test;
        explicit FClassAssertions(FAutomationTestBase& InTest) : Test(InTest) {}
        bool IsTrue(bool Value, const TCHAR* Label) { return Test.TestTrue(Label, Value); }
        bool IsFalse(bool Value, const TCHAR* Label) { return Test.TestFalse(Label, Value); }
        template<typename T> bool IsNull(T* Value, const TCHAR* Label) { return Test.TestNull(Label, Value); }
        template<typename T> bool IsNotNull(T* Value, const TCHAR* Label) { return Test.TestNotNull(Label, Value); }
        template<typename T> bool AreEqual(const T& Expected, const T& Actual, const TCHAR* Label) { return Test.TestEqual(Label, Actual, Expected); }
    };
    class FClassVmInvoker
    {
        FAutomationTestBase& Test;
        asIScriptEngine& SDK;
        FAngelscriptEngine* Owner = nullptr;
        asCScriptFunction* Function = nullptr;
        asIScriptContext* Context = nullptr;
        asUINT Next = 0;
        bool Valid = false;
    public:
        FString LastException;
        int32 LastStatus = asEXECUTION_UNINITIALIZED;
        FClassVmInvoker(FAutomationTestBase& InTest, asIScriptModule& Module, const TCHAR* Declaration)
            : Test(InTest), SDK(*Module.GetEngine()), Owner(FAngelscriptEngine::TryGetByScriptEngine(&SDK))
        {
            FString Signature(Declaration); int32 Open = INDEX_NONE, Space = INDEX_NONE;
            if (!Signature.FindChar(TEXT('('), Open)) return;
            FString Prefix = Signature.Left(Open); if (!Prefix.FindLastChar(TEXT(' '), Space)) return;
            const FString Name = Prefix.Mid(Space+1), Return = Prefix.Left(Space);
            const asUINT Count = Name == TEXT("AssignClass") ? 2u : Name == TEXT("AssignSoft") ? 1u : 0u;
            for (asUINT Index=0; Index<Module.GetFunctionCount(); ++Index)
            {
                auto* Candidate = static_cast<asCScriptFunction*>(Module.GetFunctionByIndex(Index));
                if (!Candidate || Name != UTF8_TO_TCHAR(Candidate->GetName()) || Candidate->GetParamCount() != Count) continue;
                if (Candidate->GetReturnTypeId() != (Return==TEXT("int")?asTYPEID_INT32:asTYPEID_VOID)) continue;
                if (Function) { Test.AddError(TEXT("Original class declaration must resolve uniquely")); Function=nullptr; return; }
                Function=Candidate;
            }
            if (!Test.TestNotNull(Declaration, Function) || !Test.TestNotNull(TEXT("Class invocation Runtime owner exists"), Owner)) return;
            FAngelscriptEngineScope Scope(*Owner); Context=SDK.CreateContext();
            Valid=Test.TestNotNull(TEXT("Class invocation context exists"),Context) && Test.TestEqual(TEXT("Prepare original class function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        ~FClassVmInvoker() { if(Context){FAngelscriptEngineScope Scope(*Owner);Context->Release();} }
        FClassVmInvoker(const FClassVmInvoker&)=delete;
        FClassVmInvoker& operator=(const FClassVmInvoker&)=delete;
        bool IsValid() const { return Valid; }
        void AddArgRef(TSubclassOf<AActor>& Value)
        {
            if(!Valid)return;
            int32 Id=0;asDWORD Flags=0;
            Valid=Test.TestTrue(TEXT("Original subclass out-reference metadata"),Function->GetParam(Next,&Id,&Flags)>=0 && (Flags&asTM_INOUTREF));
            auto* Info=Valid?SDK.GetTypeInfoById(Id):nullptr;
            auto* Type=Info && FCStringAnsi::Strcmp(Info->GetName(),"TSubclassOf")==0
                ? static_cast<asCObjectType*>(Info):nullptr;
            Valid=Valid && Test.TestTrue(TEXT("Original argument is TSubclassOf<AActor>"),Type && Type->GetTemplateDefinition()
                && Type->GetTemplateDefinition()->name=="TSubclassOf" && Type->templateSubTypes.GetLength()==1
                && Type->templateSubTypes[0].GetTypeInfo()->GetUserData()==AActor::StaticClass());
            if(!Valid)return;
            FAngelscriptEngineScope Scope(*Owner);Valid=Test.TestEqual(TEXT("Pass original subclass reference"),Context->SetArgAddress(Next++,&Value),int32(asSUCCESS));
        }
        void AddArgObject(UClass* Value)
        {
            if(!Valid)return;
            int32 Id=0;asDWORD Flags=0;
            Valid=Test.TestTrue(TEXT("Original UClass input metadata"),Function->GetParam(Next,&Id,&Flags)>=0 && !(Flags&asTM_INOUTREF));
            auto* Type=Valid?SDK.GetTypeInfoById(Id):nullptr;
            Valid=Valid && Test.TestTrue(TEXT("Original object argument is UClass"),Type && FCStringAnsi::Strcmp(Type->GetName(),"UClass")==0);
            if(!Valid)return;
            FAngelscriptEngineScope Scope(*Owner);Valid=Test.TestEqual(TEXT("Pass original native class pointer"),Context->SetArgObject(Next++,Value),int32(asSUCCESS));
        }
        bool Call()
        {
            if(!Valid || !Test.TestEqual(TEXT("Supply all original class arguments"),Next,Function->GetParamCount()))return false;
            FAngelscriptEngineScope Scope(*Owner);LastStatus=Context->Execute();
            LastException=Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("");
            if(LastStatus!=asEXECUTION_FINISHED && LastStatus!=asEXECUTION_EXCEPTION)Test.AddError(FString::Printf(TEXT("Unexpected class execution state %d"),LastStatus));
            return LastStatus==asEXECUTION_FINISHED;
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);
            if(!Valid || !Test.TestEqual(TEXT("Original scalar class return is int32"),Function->GetReturnTypeId(),int32(asTYPEID_INT32)) || !Call())return Fallback;
            return static_cast<T>(Context->GetReturnDWord());
        }
    };
    static bool ExecuteFunctionExpectingScriptException(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration,const TCHAR* Label,const FString& Expected)
    {
        FClassVmInvoker Invoke(Test,Module,Declaration);
        return Invoke.IsValid() && Test.TestFalse(Label,Invoke.Call())
            && Test.TestEqual(TEXT("Original class rejection is a script exception"),Invoke.LastStatus,int32(asEXECUTION_EXCEPTION))
            && Test.TestTrue(TEXT("Original class rejection diagnostic is retained"),Invoke.LastException.Contains(Expected));
    }
    static bool InvokeReflectedIntEvent(FAutomationTestBase& Test,UObject* Object,UFunction* Function,int32& Out)
    {
        if(!Test.TestTrue(TEXT("Reflected class call executes on game thread"),IsInGameThread()))return false;
        auto* Script=Cast<UASFunction>(Function); auto* Result=Function?CastField<FIntProperty>(Function->GetReturnProperty()):nullptr;
        if(!Test.TestNotNull(TEXT("Original reflected class event is a script UFUNCTION"),Script)
            || !Test.TestNotNull(TEXT("Original reflected class return is int32"),Result))return false;
        FStructOnScope Parameters(Function); Script->RuntimeCallEvent(Object,Parameters.GetStructMemory());
        Out=Result->GetPropertyValue_InContainer(Parameters.GetStructMemory());return true;
    }
    static asIScriptFunction* FindFrozenStaticClass(asCScriptEngine& SDK)
    {
        asCScriptFunction* Found=nullptr; TSet<asSStableKey> Seen;
        for(const auto* Set:SDK.GetRegisteredDefinitions()) for(auto* Function:Set->GetFunctions())
        {
            if(!Function || Seen.Contains(Function->GetStableKey()))continue;Seen.Add(Function->GetStableKey());
            if(Function->objectType || Function->funcType!=asFUNC_SYSTEM || Function->name!="StaticClass"
                || FCStringAnsi::Strcmp(Function->GetNamespace(),SDK.GetDefaultNamespace())!=0 || Function->GetParamCount()!=0
                || !Function->returnType.IsObjectHandle() || !Function->returnType.GetTypeInfo()
                || FCStringAnsi::Strcmp(Function->returnType.GetTypeInfo()->GetName(),"UClass")!=0)continue;
            if(Found)return nullptr;Found=Function;
        }
        return Found;
    }
    static void* FrozenFunctionUserData(asIScriptFunction* Function)
    {
        const auto Interface=static_cast<asCScriptFunction*>(Function)->GetProcessInterface();
        return Interface?Interface->auxiliary:nullptr;
    }

	bool VerifyTSubclassOfReject(
		FAutomationTestBase& Test)
	{
		// Register all expected error patterns up front. The AS engine logs
		// the diagnostic + the call-stack frame, so cover both.
		const FString DiagnosticText(TEXT("Class set to TSubclassOf<> was not a child of templated class."));





		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_Reject"), TEXT(R"AS(
			void TriggerInvalidImplicitCtor()
			{
				TSubclassOf<AActor> Invalid = UPackage::StaticClass();
			}

			void AssignClass(TSubclassOf<AActor>& OutValue, UClass NewClass)
			{
				OutValue = NewClass;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		bool bPassed = true;
		FClassAssertions LocalAssert(Test);

		// (3) Positive sanity: null assignment via the AssignClass(out, null) path.
		// Drive AssignClass directly with FClassVmInvoker so we can pass
		// a TSubclassOf& out-ref + a UClass* arg.
		{
			TSubclassOf<AActor> ResetTarget = AActor::StaticClass();

			FClassVmInvoker NullInvoker(
				Test, Module,
				TEXT("void AssignClass(TSubclassOf<AActor>& OutValue, UClass NewClass)"));
			if (NullInvoker.IsValid())
			{
				NullInvoker.AddArgRef(ResetTarget);
				NullInvoker.AddArgObject(nullptr);
				bPassed &= LocalAssert.IsTrue(
					NullInvoker.Call(),
					TEXT("[Class] AssignClass(out, null) should execute"));

				bPassed &= LocalAssert.IsNull(
					ResetTarget.Get(),
					TEXT("[Class] AssignClass(null) should clear stored class pointer"));
				bPassed &= LocalAssert.IsNull(
					ResetTarget.GetDefaultObject(),
					TEXT("[Class] AssignClass(null) should clear default object path"));
			}
			else
			{
				bPassed = false;
			}
		}

		// (1) Negative: implicit ctor with unrelated UClass should throw.
		bPassed &= ExecuteFunctionExpectingScriptException(
			Test, Module,
			TEXT("void TriggerInvalidImplicitCtor()"),
			TEXT("Implicit ctor from unrelated UClass should raise script exception"),
			DiagnosticText);

		// (2) Negative: AssignClass with unrelated class should throw + reset dest.
		// We must drive the call manually because we need to pass arguments and
		// inspect post-state — ExecuteFunctionExpectingScriptException is the
		// no-arg shortcut. Use the lower-level invoker.
		{
			TSubclassOf<AActor> AssignmentTarget = AActor::StaticClass();

			FClassVmInvoker BadInvoker(
				Test, Module,
				TEXT("void AssignClass(TSubclassOf<AActor>& OutValue, UClass NewClass)"));
			if (BadInvoker.IsValid())
			{
				BadInvoker.AddArgRef(AssignmentTarget);
				BadInvoker.AddArgObject(UPackage::StaticClass());
				const bool bCalled = BadInvoker.Call();
				// Call() returns false on script exception — that's the desired
				// outcome here. Don't TestTrue it.
				(void)bCalled;
				bPassed &= LocalAssert.IsFalse(bCalled, TEXT("Unrelated assignment must report a script exception"));
				bPassed &= LocalAssert.IsTrue(BadInvoker.LastException.Contains(DiagnosticText), TEXT("Unrelated assignment keeps the original diagnostic"));

				bPassed &= LocalAssert.IsNull(
					AssignmentTarget.Get(),
					TEXT("[Class] AssignClass(unrelated) should clear stored class pointer"));
				bPassed &= LocalAssert.IsNull(
					AssignmentTarget.GetDefaultObject(),
					TEXT("[Class] AssignClass(unrelated) should clear default object path"));
			}
			else
			{
				bPassed = false;
			}
		}

		return bPassed;
	}

	bool VerifyStaticClass(
		FAutomationTestBase& Test)
	{
		bool bPassed = true;
		FClassAssertions LocalAssert(Test);
		FRuntimeLiteralFixture Published(Test);
		FCompileObservation PublishedObservation;

		// (a) Plain native StaticClass module.
		{
			FScopedAngelscriptModule PlainScope(Test, TEXT("ASClass_StaticClassPlain"), TEXT(R"AS(
				int Plain_ActorIsValid()
				{
					UClass C = AActor::StaticClass();
					return IsValid(C) ? 1 : 0;
				}

				int Plain_TSubclassOfIsValid()
				{
					TSubclassOf<AActor> S = AActor::StaticClass();
					return S.IsValid() ? 1 : 0;
				}

				int Plain_IsChildOfSelfBoth()
				{
					UClass C = AActor::StaticClass();
					TSubclassOf<AActor> S = AActor::StaticClass();
					return (C.IsChildOf(S) && S.IsChildOf(C)) ? 1 : 0;
				}

				int Plain_DefaultObjectIsValid()
				{
					UClass C = AActor::StaticClass();
					return IsValid(C.GetDefaultObject()) ? 1 : 0;
				}
				)AS"));
			if (!PlainScope.IsValid()) return false;
			asIScriptModule& PlainModule = PlainScope.GetModule();

			const FExpectedGlobalInt PlainCases[] = {
				{ TEXT("int Plain_ActorIsValid()"),         TEXT("Plain native StaticClass should produce a valid UClass"), 1 },
				{ TEXT("int Plain_TSubclassOfIsValid()"),    TEXT("Plain TSubclassOf from StaticClass should be valid"),     1 },
				{ TEXT("int Plain_IsChildOfSelfBoth()"),     TEXT("UClass <-> TSubclassOf IsChildOf should be reflexive"),   1 },
				{ TEXT("int Plain_DefaultObjectIsValid()"),  TEXT("StaticClass GetDefaultObject should be valid"),           1 },
			};
			bPassed &= ExpectGlobalInts(Test, PlainModule,  PlainCases);
		}

		// (b) Annotated ASClass + reflective UFUNCTION call.
		// CompileAnnotatedModuleFromMemory bypasses our coverage scope; do
		// the cleanup manually after invocation.
		{
			const TCHAR* AnnotatedModuleName = TEXT("ASAnnotatedStaticClassCompat");
			const bool bAnnotatedCompiled = Published.Compile(
				FName(AnnotatedModuleName),
				TEXT("ASAnnotatedStaticClassCompat.as"),
				TEXT(R"AS(
					UCLASS()
					class ABindingStaticClassActor : AActor
					{
						UFUNCTION()
						int ReadStaticClassCompat()
						{
							UClass SelfClass = ABindingStaticClassActor::StaticClass();
							TSubclassOf<ABindingStaticClassActor> CompatClass = ABindingStaticClassActor::StaticClass();

							if (!IsValid(SelfClass) || !CompatClass.IsValid())
							{
								return 10;
							}
							if (!SelfClass.IsChildOf(GetClass()) || !GetClass().IsChildOf(SelfClass))
							{
								return 20;
							}
							if (!CompatClass.IsChildOf(SelfClass) || !SelfClass.IsChildOf(CompatClass))
							{
								return 30;
							}

							return IsValid(SelfClass.GetDefaultObject()) ? 1 : 40;
						}
					}
					)AS"), PublishedObservation);

			bPassed &= LocalAssert.IsTrue(
				bAnnotatedCompiled,
				TEXT("[Class] Annotated StaticClass compat module should compile"));

			if (bAnnotatedCompiled)
			{
				UClass* RuntimeActorClass = Published.CompiledOwner->FindScriptClass(TEXT("ABindingStaticClassActor"));
				bPassed &= LocalAssert.IsNotNull(
					RuntimeActorClass,
					TEXT("[Class] Generated actor class for StaticClass compat should exist"));

				UFunction* ReadStaticClassCompatFunction = RuntimeActorClass != nullptr
					? RuntimeActorClass->FindFunctionByName(TEXT("ReadStaticClassCompat"))
					: nullptr;
				bPassed &= LocalAssert.IsNotNull(
					ReadStaticClassCompatFunction,
					TEXT("[Class] StaticClass compat function should exist"));

				if (RuntimeActorClass != nullptr && ReadStaticClassCompatFunction != nullptr)
				{
					AActor* RuntimeActor = NewObject<AActor>(GetTransientPackage(), RuntimeActorClass);
					TStrongObjectPtr<AActor> ActorLifetime(RuntimeActor);
					bPassed &= LocalAssert.IsNotNull(
						RuntimeActor,
						TEXT("[Class] Generated actor for StaticClass compat should instantiate"));

					if (RuntimeActor != nullptr)
					{
						int32 AnnotatedResult = 0;
						const bool bExecuted = InvokeReflectedIntEvent(
							Test, RuntimeActor, ReadStaticClassCompatFunction, AnnotatedResult);
						bPassed &= LocalAssert.IsTrue(
							bExecuted,
							TEXT("[Class] Reflected call should execute on game thread"));
						bPassed &= LocalAssert.AreEqual(
							1,
							AnnotatedResult,
							TEXT("[Class] Annotated module StaticClass should report success (1)"));
					}
				}
			}
		}

		// (c) Follow-up plain module resolves the generated class.
		{
			FScopedAngelscriptModule QueryScope(Test, TEXT("ASClass_StaticClassQuery"), TEXT(R"AS(
				int Query_FindGeneratedIsValid()
				{
					UClass C = FindClass("ABindingStaticClassActor");
					return IsValid(C) ? 1 : 0;
				}

				int Query_TSubclassOfFromFindIsValid()
				{
					TSubclassOf<AActor> S = FindClass("ABindingStaticClassActor");
					return S.IsValid() ? 1 : 0;
				}

				int Query_IsChildOfActor()
				{
					UClass C = FindClass("ABindingStaticClassActor");
					return C.IsChildOf(AActor::StaticClass()) ? 1 : 0;
				}

				int Query_TSubclassOf_IsChildOfBoth()
				{
					UClass C = FindClass("ABindingStaticClassActor");
					TSubclassOf<AActor> S = FindClass("ABindingStaticClassActor");
					return (C.IsChildOf(S) && S.IsChildOf(C)) ? 1 : 0;
				}
				)AS"));
			if (!QueryScope.IsValid()) return false;
			asIScriptModule& QueryModule = QueryScope.GetModule();

			const FExpectedGlobalInt QueryCases[] = {
				{ TEXT("int Query_FindGeneratedIsValid()"),       TEXT("FindClass on generated class should be valid"),   1 },
				{ TEXT("int Query_TSubclassOfFromFindIsValid()"), TEXT("TSubclassOf from FindClass should be valid"),     1 },
				{ TEXT("int Query_IsChildOfActor()"),             TEXT("Generated class should be child of AActor"),      1 },
				{ TEXT("int Query_TSubclassOf_IsChildOfBoth()"),  TEXT("Generated class TSubclassOf round-trip"),         1 },
			};
			bPassed &= ExpectGlobalInts(Test, QueryModule,  QueryCases);
		}

		return bPassed;
	}

	bool VerifyNativeStaticClassNamespace(
		FAutomationTestBase& Test)
	{
		Test.AddInfo(FString(TEXT("Probe AActor::StaticClass via default namespace")));

		FRuntimeLiteralFixture Bootstrap(Test); FCompileObservation Observation;
		if (!Bootstrap.Compile(TEXT("NativeClassNamespace"), TEXT("NativeClassNamespace.as"), TEXT("int BootstrapValue() { return 1; }"), Observation)) return false;
		asIScriptEngine* ScriptEngine = Bootstrap.CompiledOwner->GetScriptEngine();
		FClassAssertions LocalAssert(Test);
		if (!LocalAssert.IsNotNull(ScriptEngine, TEXT("[Class] AS engine pointer should exist")))
		{
			return false;
		}

		bool bPassed = true;
		bPassed &= LocalAssert.IsTrue(
			ScriptEngine->SetDefaultNamespace("AActor") >= 0,
			TEXT("[Class] Set namespace to AActor should succeed"));

		asIScriptFunction* StaticClassFunction = FindFrozenStaticClass(*static_cast<asCScriptEngine*>(ScriptEngine));
		bPassed &= LocalAssert.IsNotNull(
			StaticClassFunction,
			TEXT("[Class] Native AActor namespace should expose StaticClass"));

		if (StaticClassFunction != nullptr)
		{
			bPassed &= LocalAssert.AreEqual(
				AActor::StaticClass(),
				static_cast<UClass*>(FrozenFunctionUserData(StaticClassFunction)),
				TEXT("[Class] StaticClass userdata should equal AActor::StaticClass()"));
		}

		bPassed &= LocalAssert.IsTrue(
			ScriptEngine->SetDefaultNamespace("") >= 0,
			TEXT("[Class] Restoring global namespace should succeed"));

		return bPassed;
	}

	bool VerifyUClassReflection(
		FAutomationTestBase& Test)
	{
		bool bPassed = true;
		FClassAssertions LocalAssert(Test);
		FRuntimeLiteralFixture Published(Test);
		FCompileObservation PublishedObservation;

		// (a) Annotated ASClass — reflection queries that require a script class.
		{
			const TCHAR* ReflModuleName = TEXT("ASAnnotatedReflectionCompat");
			const bool bCompiled = Published.Compile(
				FName(ReflModuleName),
				TEXT("ASAnnotatedReflectionCompat.as"),
				TEXT(R"AS(
					UCLASS()
					class ABindingReflectionActor : AActor
					{
						UFUNCTION()
						int ReadReflection()
						{
							UClass SelfClass = ABindingReflectionActor::StaticClass();

							// GetSourceFilePath — for script classes should be non-empty
							FString SourcePath = SelfClass.GetSourceFilePath();
							if (SourcePath.IsEmpty())
							{
								return 10;
							}

							// GetScriptModuleName — should be non-empty
							FString ModName = SelfClass.GetScriptModuleName();
							if (ModName.IsEmpty())
							{
								return 20;
							}

							// GetScriptTypeDeclaration — should contain class name
							FString TypeDecl = SelfClass.GetScriptTypeDeclaration();
							if (!TypeDecl.Contains("BindingReflectionActor"))
							{
								return 30;
							}

							// IsFunctionImplementedInScript — ReadReflection should be true
							if (!SelfClass.IsFunctionImplementedInScript(FName("ReadReflection")))
							{
								return 40;
							}

							// FindFunctionByName — ReadReflection should not be null
							UFunction Func = SelfClass.FindFunctionByName(FName("ReadReflection"));
							if (Func == null)
							{
								return 50;
							}

							return 1;
						}
					}
					)AS"), PublishedObservation);

			bPassed &= LocalAssert.IsTrue(
				bCompiled,
				TEXT("[Class] Reflection compat module should compile"));

			if (bCompiled)
			{
				UClass* ReflActorClass = Published.CompiledOwner->FindScriptClass(TEXT("ABindingReflectionActor"));
				bPassed &= LocalAssert.IsNotNull(
					ReflActorClass,
					TEXT("[Class] Generated reflection actor class should exist"));

				UFunction* ReadReflectionFunc = ReflActorClass != nullptr
					? ReflActorClass->FindFunctionByName(TEXT("ReadReflection"))
					: nullptr;
				bPassed &= LocalAssert.IsNotNull(
					ReadReflectionFunc,
					TEXT("[Class] ReadReflection function should exist"));

				if (ReflActorClass != nullptr && ReadReflectionFunc != nullptr)
				{
					AActor* ReflActor = NewObject<AActor>(GetTransientPackage(), ReflActorClass);
					TStrongObjectPtr<AActor> ActorLifetime(ReflActor);
					bPassed &= LocalAssert.IsNotNull(
						ReflActor,
						TEXT("[Class] Reflection actor should instantiate"));

					if (ReflActor != nullptr)
					{
						int32 Result = 0;
						const bool bExecuted = InvokeReflectedIntEvent(
							Test, ReflActor, ReadReflectionFunc, Result);
						bPassed &= LocalAssert.IsTrue(
							bExecuted,
							TEXT("[Class] Reflection call should execute"));
						bPassed &= LocalAssert.AreEqual(
							1,
							Result,
							TEXT("[Class] Reflection queries should all pass (1)"));
					}
				}
			}
		}

		// (b) Plain module — IsAbstract on native classes.
		{
			FScopedAngelscriptModule AbstractScope(Test, TEXT("ASClass_IsAbstract"), TEXT(R"AS(
				int IsAbstract_AActor_False()
				{
					UClass C = AActor::StaticClass();
					return C.IsAbstract() ? 1 : 0;
				}

				int IsAbstract_FindAbstract()
				{
					// UNavigationData is abstract in most UE builds
					UClass C = FindClass("ANavigationData");
					if (C == null)
					{
						return -1;
					}
					return C.IsAbstract() ? 1 : 0;
				}
				)AS"));
			if (!AbstractScope.IsValid()) return false;
			asIScriptModule& AbstractModule = AbstractScope.GetModule();

			bPassed &= ExpectGlobalInt(Test, AbstractModule,
				TEXT("int IsAbstract_AActor_False()"),
				TEXT("AActor should NOT be abstract"),
				0);
			// IsAbstract_FindAbstract may return -1 if ANavigationData not found;
			// just verify execution succeeds (non-crash). Skip value check if -1.
			{
				FClassVmInvoker Invoker(
					Test, AbstractModule,
					TEXT("int IsAbstract_FindAbstract()"));
				if (Invoker.IsValid())
				{
					const int32 Val = Invoker.CallAndReturn<int32>(INDEX_NONE);
					if (Val >= 0)
					{
						bPassed &= LocalAssert.AreEqual(
							1,
							Val,
							TEXT("[Class] ANavigationData should be abstract"));
					}
					else
					{
						Test.AddInfo(TEXT("[Class] ANavigationData not found — skipping IsAbstract positive test"));
					}
				}
			}
		}

		return bPassed;
	}

	bool VerifyTSoftClassPtrReject(
		FAutomationTestBase& Test)
	{
		const FString DiagnosticText(TEXT("Provided class is does not inherit from TSoftClassPtr subtype."));




		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASClass_SoftClassReject"), TEXT(R"AS(
			void TriggerBadSoftAssign()
			{
				TSoftClassPtr<AActor> S;
				S = UPackage::StaticClass();
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		return ExecuteFunctionExpectingScriptException(
			Test, Module,
			TEXT("void TriggerBadSoftAssign()"),
			TEXT("TSoftClassPtr opAssign with unrelated class should raise exception"),
			DiagnosticText);
	}
public:
	void TSubclassOfRejectsUnrelatedClass()
	{
		ASSERT_THAT(IsTrue(
			VerifyTSubclassOfReject(*TestRunner),
			TEXT("VerifyTSubclassOfReject should pass")));
	}

	void StaticClassAccess()
	{
		ASSERT_THAT(IsTrue(
			VerifyStaticClass(*TestRunner),
			TEXT("VerifyStaticClass should pass")));
	}

	void NativeStaticClassNamespace()
	{
		ASSERT_THAT(IsTrue(
			VerifyNativeStaticClassNamespace(*TestRunner),
			TEXT("VerifyNativeStaticClassNamespace should pass")));
	}

	void UClassReflection()
	{
		ASSERT_THAT(IsTrue(
			VerifyUClassReflection(*TestRunner),
			TEXT("VerifyUClassReflection should pass")));
	}

	void TSoftClassPtrRejectsUnrelatedClass()
	{
		ASSERT_THAT(IsTrue(
			VerifyTSoftClassPtrReject(*TestRunner),
			TEXT("VerifyTSoftClassPtrReject should pass")));
	}
	void ValidSubclassAssignmentUpdatesTheActualClassAndCDO()
	{
		FScopedAngelscriptModule Program(*TestRunner, TEXT("ASClass_ValidAssignmentControl"), TEXT(R"AS(
			void AssignClass(TSubclassOf<AActor>& OutValue, UClass NewClass) { OutValue = NewClass; }
		)AS"));
		if (!Program.IsValid()) return;
		TSubclassOf<AActor> Target = AActor::StaticClass();
		FClassVmInvoker Invoke(*TestRunner, Program.GetModule(), TEXT("void AssignClass(TSubclassOf<AActor>& OutValue, UClass NewClass)"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		Invoke.AddArgRef(Target); Invoke.AddArgObject(ACameraActor::StaticClass());
		ASSERT_THAT(IsTrue(Invoke.Call()));
		ASSERT_THAT(IsTrue(Target.Get() == ACameraActor::StaticClass()));
		ASSERT_THAT(IsTrue(Target.GetDefaultObject() == ACameraActor::StaticClass()->GetDefaultObject()));
	}
	void SoftClassFailurePreservesLastValidValueAndNullClearsIt()
	{
		FScopedAngelscriptModule Program(*TestRunner, TEXT("ASClass_SoftAssignmentControl"), TEXT(R"AS(
			TSoftClassPtr<AActor> Stored = AActor::StaticClass();
			void AssignSoft(UClass NewClass) { Stored = NewClass; }
			int IsCamera() { return Stored.Get().Get() == ACameraActor::StaticClass() ? 1 : 0; }
			int IsNull() { return Stored.IsNull() ? 1 : 0; }
		)AS"));
		if (!Program.IsValid()) return;
		auto& Module = Program.GetModule();
		{
			FClassVmInvoker Invoke(*TestRunner, Module, TEXT("void AssignSoft(UClass NewClass)"));
			ASSERT_THAT(IsTrue(Invoke.IsValid())); Invoke.AddArgObject(ACameraActor::StaticClass());
			ASSERT_THAT(IsTrue(Invoke.Call()));
		}
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, Module, TEXT("int IsCamera()"), TEXT("Compatible soft-class assignment stores requested class"), 1)));
		{
			FClassVmInvoker Invoke(*TestRunner, Module, TEXT("void AssignSoft(UClass NewClass)"));
			ASSERT_THAT(IsTrue(Invoke.IsValid())); Invoke.AddArgObject(UPackage::StaticClass());
			ASSERT_THAT(IsFalse(Invoke.Call()));
			ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION), Invoke.LastStatus));
			ASSERT_THAT(IsTrue(Invoke.LastException.Contains(TEXT("Provided class is does not inherit from TSoftClassPtr subtype."))));
		}
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, Module, TEXT("int IsCamera()"), TEXT("Rejected soft-class assignment preserves previous valid value"), 1)));
		{
			FClassVmInvoker Invoke(*TestRunner, Module, TEXT("void AssignSoft(UClass NewClass)"));
			ASSERT_THAT(IsTrue(Invoke.IsValid())); Invoke.AddArgObject(nullptr);
			ASSERT_THAT(IsTrue(Invoke.Call()));
		}
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, Module, TEXT("int IsNull()"), TEXT("Null soft-class assignment clears previous value"), 1)));
	}

};

TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.TSubclassOfRejectsUnrelatedClass", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfRejectsUnrelatedClass();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.StaticClassAccess", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.StaticClassAccess();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.NativeStaticClassNamespace", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.NativeStaticClassNamespace();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.UClassReflection", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.UClassReflection();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.TSoftClassPtrRejectsUnrelatedClass", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.TSoftClassPtrRejectsUnrelatedClass();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.ValidSubclassAssignmentUpdatesTheActualClassAndCDO", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.ValidSubclassAssignmentUpdatesTheActualClassAndCDO();
}
TEST_CASE("AngelscriptBind.Bindings.ClassBindingsAdvancedCoverage.SoftClassFailurePreservesLastValidValueAndNullClearsIt", "[Bindings][ClassBindingsAdvancedCoverage]")
{
	FBindFixture_RuntimeClassBindingsAdvancedCoverageTests_ClassBindingsAdvancedCoverage_0 FixtureInstance;
	FixtureInstance.SoftClassFailurePreservesLastValidValueAndNullClearsIt();
}

#endif
