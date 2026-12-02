#pragma once
#include "CQTest.h"
#include "AngelscriptInclude.h"
#include "Core/AngelscriptEngine.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"

namespace AngelscriptWidgetListTests
{
    struct FScopedRootedObject
    {
        TStrongObjectPtr<UObject> Object;
        explicit FScopedRootedObject(UObject* In) : Object(In) {}
    };

    struct FListRuntime
    {
        FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-widget-list")/Id);
            if(!Test.TestTrue(TEXT("Write actual Widget list source"),IFileManager::Get().MakeDirectory(*Root,true)
                && FFileHelper::SaveStringToFile(Source,*(Root/TEXT("WidgetList.as"))))) return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASWidgetList_")+Id;
            Runtime.Start(Request);
            return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };

    inline asIScriptFunction* Find(FAutomationTestBase& Test,FListRuntime& Program,
        const TCHAR* Name,TArrayView<const TCHAR* const> ParameterNames)
    {
        asIScriptEngine* Engine=Program.Runtime.GetScriptEngine();
        if(!Test.TestNotNull(TEXT("Owned list SDK"),Engine))return nullptr;
        asIScriptFunction* Found=nullptr;
        for(asUINT M=0;M<Engine->GetModuleCount();++M)
        {
            asIScriptModule* Module=Engine->GetModuleByIndex(M); if(!Module)continue;
            for(asUINT I=0;I<Module->GetFunctionCount();++I)
            {
                asIScriptFunction* Candidate=Module->GetFunctionByIndex(I); asDWORD ReturnFlags=0;
                if(!Candidate||Candidate->GetObjectType()||FCStringAnsi::Strlen(Candidate->GetNamespace())
                    ||FString(Name)!=UTF8_TO_TCHAR(Candidate->GetName())||Candidate->GetParamCount()!=asUINT(ParameterNames.Num())
                    ||Candidate->GetReturnTypeId(&ReturnFlags)!=asTYPEID_INT32||ReturnFlags!=0)continue;
                bool Matches=true;
                for(int32 P=0;P<ParameterNames.Num();++P)
                {
                    int TypeId=0;asDWORD Flags=0;
                    if(Candidate->GetParam(P,&TypeId,&Flags)<0){Matches=false;break;}
                    if(FString(ParameterNames[P])==TEXT("bool")){Matches&=TypeId==asTYPEID_BOOL&&Flags==asTM_CONST;continue;}
                    asITypeInfo* Type=Engine->GetTypeInfoById(TypeId);
                    Matches&=Type&&Flags==0&&FString(ParameterNames[P])==UTF8_TO_TCHAR(Type->GetName());
                }
                if(!Matches)continue;
                if(Found){Test.AddError(TEXT("Ambiguous exact list export"));return nullptr;}
                Found=Candidate;
            }
        }
        Test.TestNotNull(*FString::Printf(TEXT("Exact list export %s"),Name),Found);return Found;
    }

    inline bool Call(FAutomationTestBase& Test,FListRuntime& Program,const TCHAR* Name,
        TArrayView<const TCHAR* const> Types,TArrayView<UObject* const> Objects,UObject* WorldContext=nullptr,TOptional<bool> Bool={})
    {
        asIScriptFunction* Function=Find(Test,Program,Name,Types);if(!Function)return false;
        asIScriptEngine* Engine=Program.Runtime.GetScriptEngine();
        FAngelscriptEngine* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);
        if(!Test.TestNotNull(TEXT("Exact list Runtime owner"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner,WorldContext);
        asIScriptContext* Context=Engine->CreateContext();
        if(!Test.TestNotNull(TEXT("Owned list execution context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare list export"),Context->Prepare(Function),int(asSUCCESS)))return false;
        for(int32 P=0;P<Objects.Num();++P)
        {
            if(!Test.TestEqual(TEXT("Actual list argument"),Context->SetArgObject(P,Objects[P]),int(asSUCCESS)))return false;
        }
        if(Bool.IsSet()&&!Test.TestEqual(TEXT("List boolean argument"),Context->SetArgByte(Objects.Num(),Bool.GetValue()?1:0),int(asSUCCESS)))return false;
        const int32 State=Context->Execute();
        const FString Exception=UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"");
        if(!Test.TestEqual(*Exception,State,int32(asEXECUTION_FINISHED)))return false;
        const int32 Result=int32(Context->GetReturnDWord());
        Test.AddInfo(FString::Printf(TEXT("Widget list helper [%s] Result=%d Expected=1"),Name,Result));
        return Test.TestEqual(*FString::Printf(TEXT("List result %s"),Name),Result,1);
    }
}
