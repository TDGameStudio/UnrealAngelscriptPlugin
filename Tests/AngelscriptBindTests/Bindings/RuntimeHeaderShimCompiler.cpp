#include "RuntimeHeaderShimCompiler.h"
#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_engine_compile_registration.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

int CompileHeaderShimSource(asIScriptEngine& Engine,const char* ModuleName,
    const char* SectionName,const char* Source,asIScriptModule*& Module,asIScriptFunction*& Function)
{
    Module=nullptr;Function=nullptr;
    if(!ModuleName || !SectionName || !Source)return asINVALID_ARG;
    const auto Fail=[&](const FString& Message)
    {
        Engine.WriteMessage(SectionName,1,1,asMSGTYPE_ERROR,TCHAR_TO_UTF8(*Message));
        return int(asERROR);
    };
    const FString VirtualPath=TEXT("/Angelscript/Memory/HeaderShim/")+FString(UTF8_TO_TCHAR(SectionName))+TEXT(".as");
    FAngelscriptSource Input;FString Error;
    if(!FAngelscriptSource::TryFromMemorySource(VirtualPath,FString(UTF8_TO_TCHAR(Source)),Input,&Error))return Fail(Error);
    Input.ModuleName=UTF8_TO_TCHAR(ModuleName);
    // Builder fragments use the logical source key,as the owning Runtime join does.
    Input.Path=UTF8_TO_TCHAR(ModuleName);
    TArray<TSharedRef<const FAngelscriptSource,ESPMode::ThreadSafe>> Sources;
    Sources.Add(MakeShared<FAngelscriptSource,ESPMode::ThreadSafe>(MoveTemp(Input)));
    AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;Options.StableScope=UTF8_TO_TCHAR(ModuleName);
    asCBuilder Builder(Sources,Options);
    if(!Builder.RunThrough())
    {
        FString Message=TEXT("Current Builder failed");
        for(uint8 Stage=0;Stage<uint8(AS_NAMESPACE_QUALIFIER asEBuilderStage::Failed);++Stage)
            if(const auto* Result=Builder.GetStageResult(AS_NAMESPACE_QUALIFIER asEBuilderStage(Stage));Result && !Result->Error.IsEmpty())Message+=TEXT("\n")+Result->Error;
        return Fail(Message);
    }
    const asCCompileOutput* Output=Builder.GetCompileOutput();
    if(!Output || !Builder.GetDefinitions())return Fail(TEXT("Current Builder produced no publishable output"));
    TArray<TUniquePtr<asCDefinitions>> Sets;Sets.Add(Builder.TakeDefinitions());
    asCEngineCompileRegistration Registration(static_cast<asCScriptEngine&>(Engine));
    if(Registration.Register(MoveTemp(Sets),*Output)!=asERegistrationResult::Succeeded)return Fail(TEXT("Current definition/bytecode registration failed"));
    Module=Engine.GetModule(ModuleName);
    if(!Module)return Fail(TEXT("Current registration did not publish the actual module"));
    for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
    {
        auto* Candidate=Module->GetFunctionByIndex(Index);
        if(Candidate && !Candidate->GetObjectType() && !*Candidate->GetNamespace()
            && FCStringAnsi::Strcmp(Candidate->GetName(),"Entry")==0 && Candidate->GetParamCount()==0
            && Candidate->GetReturnTypeId()==asTYPEID_INT32)
        {
            if(Function){Function=nullptr;return Fail(TEXT("Current module has multiple matching Entry functions"));}
            Function=Candidate;
        }
    }
    if(!Function)return Fail(TEXT("Current module did not publish int Entry()"));
    Function->AddRef();
    return asSUCCESS;
}
