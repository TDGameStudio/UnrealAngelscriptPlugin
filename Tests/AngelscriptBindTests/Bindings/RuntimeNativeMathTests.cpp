#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "as_definitions.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptNativeIntegerDivisionTests
{
    struct FIntegerDivisionSource
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/integer-division-host")/Id);
        FAngelscriptRuntime Runtime;
        bool Start()
        {
            const FString Source=TEXT(R"AS(
int32 MathSigned32(int32 Value,int32 Divisor) { return Math::IntegerDivisionTrunc(Value,Divisor); }
int64 MathSigned64(int64 Value,int64 Divisor) { return Math::IntegerDivisionTrunc(Value,Divisor); }
uint32 MathUnsigned32(uint32 Value,uint32 Divisor) { return Math::IntegerDivisionTrunc(Value,Divisor); }
uint64 MathUnsigned64(uint64 Value,uint64 Divisor) { return Math::IntegerDivisionTrunc(Value,Divisor); }
)AS");
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/TEXT("NativeIntegerDivision.as")))) return false;
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASIntegerDivision_")+Id;
            Runtime.Start(Request); return Runtime.IsReady();
        }
    };
    asCScriptFunction* FindPublishedMathFunction(asCScriptEngine& Engine,const char* Name)
    {
        asCScriptFunction* Result=nullptr;
        for(const asCDefinitions* Definitions:Engine.GetRegisteredDefinitions())
            for(asCScriptFunction* Function:Definitions->GetFunctions())
                if(Function&&!Function->objectType&&Function->name==Name&&Engine.FindPublishedExecutable(Function->GetStableKey()))
                {if(Result&&Result!=Function)return nullptr;Result=Function;}
        return Result;
    }
    bool PrepareMathCall(FAutomationTestBase& Test,asCScriptEngine& Engine,asIScriptContext& Context,const char* Name,bool Wide,asQWORD Value,asQWORD Divisor)
    {
        auto* Function=FindPublishedMathFunction(Engine,Name);
        if(!Test.TestNotNull(TEXT("Published math wrapper must exist"),Function))return false;
        if(!Test.TestEqual(TEXT("Prepare published math wrapper"),Context.Prepare(Function),0))return false;
        const int Left=Wide?Context.SetArgQWord(0,Value):Context.SetArgDWord(0,static_cast<asDWORD>(Value));
        const int Right=Wide?Context.SetArgQWord(1,Divisor):Context.SetArgDWord(1,static_cast<asDWORD>(Divisor));
        return Test.TestEqual(TEXT("Set integer value"),Left,0)&&Test.TestEqual(TEXT("Set integer divisor"),Right,0);
    }

struct FBindFixture_RuntimeNativeMathTests_NativeMath_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void IntegerDivisionTruncPreservesWidthsAndSignedTruncation()
    {
        FIntegerDivisionSource Fixture;const bool Started=Fixture.Start();
        ASSERT_THAT(IsTrue(Started,*Fixture.Runtime.GetDiagnostic()));
        auto* Engine=static_cast<asCScriptEngine*>(Fixture.Runtime.GetScriptEngine());ASSERT_THAT(IsNotNull(Engine));
        asIScriptContext* Context=Engine->CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        struct FCase{const char* Name;bool Wide;asQWORD Value;asQWORD Divisor;asQWORD Expected;};
        const FCase Cases[]={
            {"MathSigned32",false,41,2,20},
            {"MathSigned32",false,static_cast<asDWORD>(-41),2,static_cast<asDWORD>(-20)},
            {"MathSigned32",false,41,static_cast<asDWORD>(-2),static_cast<asDWORD>(-20)},
            {"MathSigned32",false,static_cast<asDWORD>(-41),static_cast<asDWORD>(-2),20},
            {"MathSigned64",true,(asQWORD(1)<<40)+3,2,(asQWORD(1)<<39)+1},
            {"MathSigned64",true,static_cast<asQWORD>(-((asINT64(1)<<40)+3)),2,static_cast<asQWORD>(-((asINT64(1)<<39)+1))},
            {"MathUnsigned32",false,0xfffffffdU,2,0x7ffffffeU},
            {"MathUnsigned64",true,(asQWORD(1)<<60)+7,2,(asQWORD(1)<<59)+3},
        };
        for(const FCase& Case:Cases)
        {
            ASSERT_THAT(IsTrue(PrepareMathCall(*TestRunner,*Engine,*Context,Case.Name,Case.Wide,Case.Value,Case.Divisor)));
            ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Context->Execute()));
            const asQWORD Actual=Case.Wide?Context->GetReturnQWord():Context->GetReturnDWord();
            ASSERT_THAT(AreEqual(Case.Expected,Actual,UTF8_TO_TCHAR(Case.Name)));
        }
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
    }
    void IntegerDivisionTruncRaisesDivisionErrorsThroughNativeContext()
    {
        FIntegerDivisionSource Fixture;const bool Started=Fixture.Start();
        ASSERT_THAT(IsTrue(Started,*Fixture.Runtime.GetDiagnostic()));
        auto* Engine=static_cast<asCScriptEngine*>(Fixture.Runtime.GetScriptEngine());ASSERT_THAT(IsNotNull(Engine));
        asIScriptContext* Context=Engine->CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        struct FCase{const char* Name;bool Wide;asQWORD Value;asQWORD Divisor;const TCHAR* Error;};
        const FCase Cases[]={
            {"MathSigned32",false,41,0,TEXT("Division by zero")},
            {"MathSigned64",true,(asQWORD(1)<<40)+3,0,TEXT("Division by zero")},
            {"MathUnsigned32",false,41,0,TEXT("Division by zero")},
            {"MathUnsigned64",true,(asQWORD(1)<<60)+7,0,TEXT("Division by zero")},
            {"MathSigned32",false,0x80000000U,0xffffffffU,TEXT("Overflow in integer division")},
            {"MathSigned64",true,asQWORD(1)<<63,~asQWORD(0),TEXT("Overflow in integer division")},
        };
        for(const FCase& Case:Cases)
        {
            ASSERT_THAT(IsTrue(PrepareMathCall(*TestRunner,*Engine,*Context,Case.Name,Case.Wide,Case.Value,Case.Divisor)));
            ASSERT_THAT(AreEqual(asEXECUTION_EXCEPTION,Context->Execute()));
            ASSERT_THAT(AreEqual(FString(Case.Error),FString(UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():""))));
            ASSERT_THAT(IsNotNull(Context->GetExceptionFunction()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
        }
        ASSERT_THAT(IsTrue(PrepareMathCall(*TestRunner,*Engine,*Context,"MathSigned32",false,41,2)));
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Context->Execute()));
        ASSERT_THAT(AreEqual(asDWORD(20),Context->GetReturnDWord()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeMath.IntegerDivisionTruncPreservesWidthsAndSignedTruncation", "[Bindings][NativeMath]")
{
	FBindFixture_RuntimeNativeMathTests_NativeMath_0 FixtureInstance;
	FixtureInstance.IntegerDivisionTruncPreservesWidthsAndSignedTruncation();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMath.IntegerDivisionTruncRaisesDivisionErrorsThroughNativeContext", "[Bindings][NativeMath]")
{
	FBindFixture_RuntimeNativeMathTests_NativeMath_0 FixtureInstance;
	FixtureInstance.IntegerDivisionTruncRaisesDivisionErrorsThroughNativeContext();
}

}
#endif
