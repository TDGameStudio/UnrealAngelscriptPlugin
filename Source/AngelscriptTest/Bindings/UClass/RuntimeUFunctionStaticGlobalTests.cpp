#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionStaticGlobalTests
{
    struct FStaticGlobalFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-static-global")/Id);
        FAngelscriptRuntime Runtime;
        bool Start(const FString& Source,const FString& Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASUFunctionStaticGlobal_")+Id;
            Runtime.Start(Request);return Runtime.IsReady();
        }
    };
    FName GetStaticsClassNameFromFilename(const FString& Filename)
    {
        FString Module=Filename.Replace(TEXT("\\"),TEXT("/"));
        Module.RemoveFromEnd(TEXT(".as"));Module=Module.Replace(TEXT("/"),TEXT("."));
        FString Identifier;
        for(TCHAR Character:Module)
            Identifier+=((Character>='A'&&Character<='Z')||(Character>='a'&&Character<='z')||(Character>='0'&&Character<='9')||Character=='_')?Character:TEXT('_');
        return FName(*FString::Printf(TEXT("UModule_%sStatics"),*Identifier));
    }
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    struct FStaticGlobalCall
    {
        FAutomationTestBase& Test;UObject* Target;UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;TArray<FProperty*> Inputs;int32 Next=0;bool Valid=false;
        FStaticGlobalCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Target)return;Function=Target->FindFunction(Name);if(!Function)return;
            Parameters=MakeUnique<FStructOnScope>(Function);if(!Parameters->GetStructMemory())return;
            for(TFieldIterator<FProperty> It(Function);It;++It)if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});Valid=true;
        }
        bool IsValid()const{return Valid;}
        template<typename T> void AddParam(T Value)
        {
            if(!Valid||!Test.TestTrue(TEXT("Static function parameter must exist"),Inputs.IsValidIndex(Next))){Valid=false;return;}
            FProperty* Property=Inputs[Next++];
            if constexpr(std::is_same_v<T,UObject*>)
            {
                const auto* Typed=CastField<FObjectProperty>(Property);
                if(!Test.TestNotNull(TEXT("UObject input requires FObjectProperty"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            }
            else
            {
                static_assert(std::is_same_v<T,int32>);const auto* Typed=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input requires FIntProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            }
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);
            if(!Valid||!Test.TestEqual(TEXT("All static function inputs must be supplied"),Next,Inputs.Num()))return Fallback;
            const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Static return requires FIntProperty"),Return))return Fallback;
            Target->ProcessEvent(Function,Parameters->GetStructMemory());
            return Return->GetPropertyValue_InContainer(Parameters->GetStructMemory());
        }
    };
TEST_CLASS_WITH_FLAGS(UFunctionStaticGlobal,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::StaticGlobalFunctionReflectionAndRuntimeCall.
TEST_METHOD(StaticGlobalFunctionReflectionAndRuntimeCall)
	{
		static const FString Filename(TEXT("ASCoverageUFunctionStaticGlobalReflection.as"));

		const FString ScriptSource = TEXT(R"AS(
			UFUNCTION(BlueprintCallable, Category="Coverage|Global", meta=(WorldContext="WorldContextObject", DisplayName="Coverage Global Add"))
			int CoverageGlobalAdd(UObject WorldContextObject, int Value)
			{
				return WorldContextObject != nullptr ? Value + 34 : -1;
			}
			)AS");
		FStaticGlobalFixture Fixture;
		const bool bCompiled = Fixture.Start(ScriptSource, Filename);
		if (!bCompiled) TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
		ASSERT_THAT(IsTrue(bCompiled, TEXT("global UFUNCTION module should compile")));
		if (!bCompiled)
		{
			return;
		}

		UClass* StaticsClass = Fixture.Runtime.FindScriptClass(GetStaticsClassNameFromFilename(Filename).ToString().RightChop(1));
		ASSERT_THAT(IsNotNull(StaticsClass, TEXT("global UFUNCTION should generate a module statics class")));
		if (StaticsClass == nullptr)
		{
			return;
		}

		TestRunner->TestEqual(TEXT("Generated statics object name must match the retained UE lookup identity"), StaticsClass->GetName(), GetStaticsClassNameFromFilename(Filename).ToString().RightChop(1));
		UFunction* CoverageGlobalAdd = FindFunctionForTest(StaticsClass, TEXT("CoverageGlobalAdd"));
		ASSERT_THAT(IsNotNull(CoverageGlobalAdd, TEXT("global UFUNCTION should be generated on the statics class")));
		if (CoverageGlobalAdd == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CoverageGlobalAdd->HasAnyFunctionFlags(FUNC_Static),
			TEXT("global UFUNCTION should set FUNC_Static")));
		ASSERT_THAT(IsTrue(CoverageGlobalAdd->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("global BlueprintCallable UFUNCTION should set FUNC_BlueprintCallable")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Global")), CoverageGlobalAdd->GetMetaData(TEXT("Category")),
			TEXT("global UFUNCTION Category metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("WorldContextObject")), CoverageGlobalAdd->GetMetaData(TEXT("WorldContext")),
			TEXT("global UFUNCTION WorldContext metadata should preserve the explicit parameter name")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Global Add")), CoverageGlobalAdd->GetMetaData(TEXT("DisplayName")),
			TEXT("global UFUNCTION DisplayName metadata should be preserved")));

		FObjectProperty* WorldContextParam = CastField<FObjectProperty>(FindParameterForTest(CoverageGlobalAdd, TEXT("WorldContextObject")));
		FIntProperty* ValueParam = CastField<FIntProperty>(FindParameterForTest(CoverageGlobalAdd, TEXT("Value")));
		FIntProperty* ReturnValue = CastField<FIntProperty>(FindParameterForTest(CoverageGlobalAdd, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(WorldContextParam, TEXT("global UFUNCTION should reflect explicit UObject world-context parameter")));
		ASSERT_THAT(IsNotNull(ValueParam, TEXT("global UFUNCTION should reflect ordinary int parameter")));
		ASSERT_THAT(IsNotNull(ReturnValue, TEXT("global UFUNCTION should reflect int return value")));
		if (WorldContextParam == nullptr || ValueParam == nullptr || ReturnValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), WorldContextParam->PropertyClass,
			TEXT("global world-context parameter should preserve UObject type")));
		ASSERT_THAT(IsTrue(ReturnValue->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("global UFUNCTION return value should carry CPF_ReturnParm")));

		UObject* StaticsDefaultObject = StaticsClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(StaticsDefaultObject, TEXT("global UFUNCTION statics class should have a default object for invocation")));
		if (StaticsDefaultObject == nullptr)
		{
			return;
		}

		FStaticGlobalCall Invoker(*TestRunner, StaticsDefaultObject, TEXT("CoverageGlobalAdd"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("global UFUNCTION should be invokable through the statics CDO")));
		if (!Invoker.IsValid())
		{
			return;
		}
		Invoker.AddParam<UObject*>(StaticsDefaultObject);
		Invoker.AddParam<int32>(8);
		ASSERT_THAT(AreEqual(42, Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("global UFUNCTION reflected invocation should execute through the generated statics class")));
	}
};
}
#endif
