#pragma once
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace AngelscriptWidgetEventTests
{
    struct FEventRuntime
    {
        FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        UClass* LoadClass(FAutomationTestBase& Test,const FString& Source,const TCHAR* ClassName)
        {
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-widget-events")/Id);
            if(!Test.TestTrue(TEXT("Write retained Widget event disk source"),IFileManager::Get().MakeDirectory(*Root,true)
                && FFileHelper::SaveStringToFile(Source,*(Root/TEXT("WidgetEvents.as")))))return nullptr;
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASWidgetEvents_")+Id;
            Runtime.Start(Request);
            if(!Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady()))return nullptr;
            return Runtime.FindScriptClass(ClassName);
        }
    };
    struct FFunctionInvoker
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FObjectPropertyBase*> Inputs;
        int32 Next=0;
        bool Valid=false;
        FFunctionInvoker(FAutomationTestBase& InTest,UObject* InTarget,const TCHAR* Name):Test(InTest),Target(InTarget)
        {
            Function=::IsValid(Target)?Target->FindFunction(FName(Name)):nullptr;
            if(!Test.TestNotNull(TEXT("Widget event UFUNCTION"),Function))return;
            Parameters=MakeUnique<FStructOnScope>(Function);
            for(TFieldIterator<FProperty> It(Function);It&&It->HasAnyPropertyFlags(CPF_Parm);++It)
            {
                if(It->HasAnyPropertyFlags(CPF_ReturnParm))return;
                auto* Property=CastField<FObjectPropertyBase>(*It);
                if(!Test.TestNotNull(TEXT("Widget event object argument"),Property))return;
                Inputs.Add(Property);
            }
            Valid=true;
        }
        bool IsValid()const{return Valid;}
        template<typename T> FFunctionInvoker& AddParam(T Value)
        {
            if(!Valid)return *this;
            if(!Test.TestTrue(TEXT("Widget event parameter index and native class"),Inputs.IsValidIndex(Next)
                && (!Value||Value->IsA(Inputs[Next]->PropertyClass)))){Valid=false;return *this;}
            Inputs[Next++]->SetObjectPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            return *this;
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Widget event complete parameter count"),Next,Inputs.Num()))return false;
            Target->ProcessEvent(Function,Parameters->GetStructMemory());return true;
        }
    };
    template<typename P,typename V>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,const V& Expected,const TCHAR* Label)
    {
        const P* Property=Object?FindFProperty<P>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Label,Property))return false;
        return Test.TestEqual(Label,V(Property->GetPropertyValue_InContainer(Object)),Expected);
    }
}
