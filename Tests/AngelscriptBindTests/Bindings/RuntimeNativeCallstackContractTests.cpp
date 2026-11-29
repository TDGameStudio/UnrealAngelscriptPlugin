#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeCallstackContractTests_NativeCallstackContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        asIScriptModule* Module=nullptr;
        FString Name;
        FProgram(FAutomationTestBase& Test,const TCHAR* InName):Fixture(Test),Name(InName)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(InName),Name+TEXT(".as"),TEXT(R"AS(
                void Snapshot(TArray<FString>&out Frames,FString&out Formatted)
                {
                    Frames=GetAngelscriptCallstack();
                    Formatted=FormatAngelscriptCallstack();
                }
                void Middle(TArray<FString>&out Frames,FString&out Formatted){Snapshot(Frames,Formatted);}
                void Entry(TArray<FString>&out Frames,FString&out Formatted){Middle(Frames,Formatted);}
                int Fail(int Divisor){return 1/Divisor;}
            )AS"),Observation))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(InName));
            Test.TestNotNull(TEXT("Native callstack contract module is actually published"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(const ANSICHAR* NameToFind)
        {
            if(!Module)return nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
            {
                auto* Function=Module->GetFunctionByIndex(Index);
                if(Function && !Function->GetObjectType() && !*Function->GetNamespace() && FCStringAnsi::Strcmp(Function->GetName(),NameToFind)==0)return Function;
            }
            return nullptr;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {
            if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Real callstack VM context"),Context);}
        }
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {
            if(!Context)return false;auto* Function=Program.Find(Name);if(!Test.TestNotNull(TEXT("Real module-owned callstack function"),Function))return false;
            FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Prepare real callstack function"),Context->Prepare(Function),int32(asSUCCESS));
        }
        bool Capture(TArray<FString>& Frames,FString& Formatted)
        {
            if(!Prepare("Entry"))return false;
            FAngelscriptEngineScope Scope(*Program.Owner());
            return Test.TestEqual(TEXT("Supply actual native frame output"),Context->SetArgAddress(0,&Frames),int32(asSUCCESS))
                && Test.TestEqual(TEXT("Supply actual native formatted output"),Context->SetArgAddress(1,&Formatted),int32(asSUCCESS))
                && Test.TestEqual(TEXT("Run actual three-frame callstack"),Context->Execute(),int32(asEXECUTION_FINISHED))
                && Test.TestEqual(TEXT("Unprepare actual three-frame callstack"),Context->Unprepare(),int32(asSUCCESS));
        }
    };
    static void VerifyFrames(FAutomationTestBase& Test,const TArray<FString>& Frames,const FString& Formatted,const FString& Module)
    {
        if(!Test.TestEqual(TEXT("Native formatter emits one module and all three actual script frames"),Frames.Num(),4))return;
        Test.TestEqual(TEXT("Callstack module is the actually compiled module"),Frames[0],Module);
        TArray<FString> Lines;Formatted.ParseIntoArrayLines(Lines,false);
        if(!Test.TestEqual(TEXT("Formatted callstack preserves the module and all frames"),Lines.Num(),4))return;
        Test.TestEqual(TEXT("Formatted stack names its owning module"),Lines[0],Module);
        const TCHAR* Names[]={TEXT("Snapshot("),TEXT("Middle("),TEXT("Entry(")};
        for(int32 Index=0;Index<3;++Index)
        {
            Test.TestTrue(TEXT("Array frame order follows active callee through its callers"),Frames[Index+1].Contains(Names[Index]));
            Test.TestTrue(TEXT("Formatted frame order follows active callee through its callers"),Lines[Index+1].Contains(Names[Index]));
            const FString* ActualFrames[]={&Frames[Index+1],&Lines[Index+1]};
            for(const FString* Frame:ActualFrames)
            {
                const int32 Line=Frame->Find(TEXT(" | Line "));
                const int32 Col=Frame->Find(TEXT(" | Col "));
                Test.TestTrue(TEXT("Each actual frame includes a positive source line"),Line!=INDEX_NONE && FCString::Atoi(**Frame+Line+8)>0);
                Test.TestTrue(TEXT("Each actual frame includes a source column"),Col!=INDEX_NONE && FCString::Atoi(**Frame+Col+7)>=0);
            }
        }
    }
    static void VerifyOutside(FAutomationTestBase& Test)
    {
        const auto Native=FAngelscriptEngine::GetAngelscriptCallstack();
        Test.TestEqual(TEXT("Outside execution native stack has its documented sentinel"),Native.Num(),1);
        if(Native.Num()==1)Test.TestEqual(TEXT("Outside stack sentinel"),Native[0],FString(TEXT("No Angelscript Context")));
        Test.TestEqual(TEXT("Completed execution leaves no stale formatted script frame"),FAngelscriptEngine::FormatAngelscriptCallstack(),FString::Join(Native,TEXT("\n")));
    }
public:
    void OutsideExecutionMatchesNativeSentinelAndFormatting()
    {VerifyOutside(*TestRunner);}
    void ThreeFramesPreserveModuleOrderSourcePositionsAndOwnedCopies()
    {
        FProgram Program(*TestRunner,TEXT("ASNativeCallstackOrder"));ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;
        FCall Call(*TestRunner,Program);TArray<FString> Frames;FString Formatted;
        ASSERT_THAT(IsTrue(Call.Capture(Frames,Formatted)));VerifyFrames(*TestRunner,Frames,Formatted,Program.Name);
        const auto SavedFrames=Frames;const auto SavedFormatted=Formatted;
        Frames[0]=TEXT("mutated native copy");Formatted=TEXT("mutated native text");
        ASSERT_THAT(IsTrue(Call.Capture(Frames,Formatted)));VerifyFrames(*TestRunner,Frames,Formatted,Program.Name);
        ASSERT_THAT(IsTrue(Frames==SavedFrames));ASSERT_THAT(AreEqual(SavedFormatted,Formatted));VerifyOutside(*TestRunner);
    }
    void FaultUnwindAndIndependentRuntimesLeaveNoStaleFrames()
    {
        FProgram Alpha(*TestRunner,TEXT("ASNativeCallstackAlpha"));FProgram Beta(*TestRunner,TEXT("ASNativeCallstackBeta"));
        ASSERT_THAT(IsNotNull(Alpha.Module));ASSERT_THAT(IsNotNull(Beta.Module));if(!Alpha.Module || !Beta.Module)return;
        FCall A(*TestRunner,Alpha),B(*TestRunner,Beta);TArray<FString> Frames;FString Formatted;
        ASSERT_THAT(IsTrue(A.Capture(Frames,Formatted)));VerifyFrames(*TestRunner,Frames,Formatted,Alpha.Name);
        const auto RetainedAlphaFrames=Frames;const auto RetainedAlphaText=Formatted;
        ASSERT_THAT(IsTrue(B.Capture(Frames,Formatted)));VerifyFrames(*TestRunner,Frames,Formatted,Beta.Name);
        ASSERT_THAT(IsTrue(RetainedAlphaFrames[0]==Alpha.Name));ASSERT_THAT(IsFalse(RetainedAlphaText.Contains(Beta.Name)));VerifyOutside(*TestRunner);
        if(!A.Prepare("Fail"))return;
        {
            FAngelscriptEngineScope Scope(*Alpha.Owner());
            ASSERT_THAT(AreEqual(int32(asSUCCESS),A.Context->SetArgDWord(0,0)));
            ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),A.Context->Execute()));
            ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(A.Context->GetExceptionString())).Contains(TEXT("zero"),ESearchCase::IgnoreCase)));
            ASSERT_THAT(AreEqual(int32(asSUCCESS),A.Context->Unprepare()));
        }
        VerifyOutside(*TestRunner);ASSERT_THAT(IsTrue(A.Capture(Frames,Formatted)));VerifyFrames(*TestRunner,Frames,Formatted,Alpha.Name);
        ASSERT_THAT(IsFalse(Formatted.Contains(Beta.Name)));VerifyOutside(*TestRunner);
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeCallstackContracts.OutsideExecutionMatchesNativeSentinelAndFormatting", "[Bindings][NativeCallstackContracts]")
{
	FBindFixture_RuntimeNativeCallstackContractTests_NativeCallstackContracts_0 FixtureInstance;
	FixtureInstance.OutsideExecutionMatchesNativeSentinelAndFormatting();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCallstackContracts.ThreeFramesPreserveModuleOrderSourcePositionsAndOwnedCopies", "[Bindings][NativeCallstackContracts]")
{
	FBindFixture_RuntimeNativeCallstackContractTests_NativeCallstackContracts_0 FixtureInstance;
	FixtureInstance.ThreeFramesPreserveModuleOrderSourcePositionsAndOwnedCopies();
}
TEST_CASE("AngelscriptBind.Bindings.NativeCallstackContracts.FaultUnwindAndIndependentRuntimesLeaveNoStaleFrames", "[Bindings][NativeCallstackContracts]")
{
	FBindFixture_RuntimeNativeCallstackContractTests_NativeCallstackContracts_0 FixtureInstance;
	FixtureInstance.FaultUnwindAndIndependentRuntimesLeaveNoStaleFrames();
}

#endif
