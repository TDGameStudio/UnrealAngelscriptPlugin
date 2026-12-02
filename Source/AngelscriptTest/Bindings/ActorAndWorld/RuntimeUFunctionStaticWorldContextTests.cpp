#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionStaticWorldContextTests
{
    struct FStaticWorldContextFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-static-world-context")/Id);
        FAngelscriptRuntime Runtime;
        bool Start(const FString& Source,const FString& Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASUFunctionStaticWorldContext_")+Id;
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
    struct FStaticWorldContextCall
    {
        FAutomationTestBase& Test;UObject* Target;UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;TArray<FProperty*> Inputs;int32 Next=0;bool Valid=false;
        FStaticWorldContextCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
            if constexpr(std::is_same_v<T,UObject*>||std::is_same_v<T,AActor*>)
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

    struct FStaticContextWorld
    {
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        bool Create()
        {
            if(!GEngine)return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASStaticWorld_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))),GetTransientPackage());
            World=Instance->GetWorld();if(!World)return false;
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL))return false;
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        ~FStaticContextWorld()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            Instance->Shutdown();GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };
TEST_CLASS_WITH_FLAGS(UFunctionStaticWorldContext,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::StaticWorldContextGenerationMatrix.
TEST_METHOD(StaticWorldContextGenerationMatrix)
	{
		static const FString Filename(TEXT("ASCoverageUFunctionStaticWorldContextGeneration.as"));

		const FString ScriptSource = TEXT(R"AS(
			UFUNCTION(BlueprintCallable, Category="Coverage|StaticWorld")
			int StaticNeedsGeneratedWorldContext(int Value)
			{
				return __WorldContext() != nullptr ? Value + 10 : -10;
			}

			UFUNCTION(BlueprintCallable, Category="Coverage|StaticWorld", meta=(WorldContext="WorldContextObject"))
			int StaticUsesExplicitWorldContext(AActor WorldContextObject, int Value)
			{
				if (__WorldContext() != WorldContextObject)
				{
					return -20;
				}

				UWorld CurrentWorld = GetCurrentWorld();
				if (CurrentWorld == nullptr || CurrentWorld != WorldContextObject.GetWorld())
				{
					return -30;
				}

				return Value + 20;
			}
			)AS");
		FStaticWorldContextFixture Fixture;
		const bool bCompiled = Fixture.Start(ScriptSource, Filename);
		if (!bCompiled) TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
		ASSERT_THAT(IsTrue(bCompiled, TEXT("static world-context UFUNCTION module should compile")));
		if (!bCompiled)
		{
			return;
		}

		UClass* StaticsClass = Fixture.Runtime.FindScriptClass(GetStaticsClassNameFromFilename(Filename).ToString().RightChop(1));
		ASSERT_THAT(IsNotNull(StaticsClass, TEXT("static world-context UFUNCTIONs should generate a statics class")));
		if (StaticsClass == nullptr)
		{
			return;
		}

		UASFunction* GeneratedWorldFunction = Cast<UASFunction>(FindFunctionForTest(StaticsClass, TEXT("StaticNeedsGeneratedWorldContext")));
		UASFunction* ExplicitWorldFunction = Cast<UASFunction>(FindFunctionForTest(StaticsClass, TEXT("StaticUsesExplicitWorldContext")));
		ASSERT_THAT(IsNotNull(GeneratedWorldFunction, TEXT("static UFUNCTION without explicit WorldContext should generate a UASFunction")));
		ASSERT_THAT(IsNotNull(ExplicitWorldFunction, TEXT("static UFUNCTION with explicit WorldContext should generate a UASFunction")));
		if (GeneratedWorldFunction == nullptr || ExplicitWorldFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(GeneratedWorldFunction->HasAnyFunctionFlags(FUNC_Static),
			TEXT("generated-world-context UFUNCTION should be static")));
		ASSERT_THAT(IsTrue(ExplicitWorldFunction->HasAnyFunctionFlags(FUNC_Static),
			TEXT("explicit-world-context UFUNCTION should be static")));
		ASSERT_THAT(IsTrue(GeneratedWorldFunction->bIsWorldContextGenerated,
			TEXT("static UFUNCTION without WorldContext metadata should synthesize a world-context parameter")));
		ASSERT_THAT(IsFalse(ExplicitWorldFunction->bIsWorldContextGenerated,
			TEXT("static UFUNCTION with WorldContext metadata should not synthesize an extra parameter")));
		ASSERT_THAT(AreEqual(FString(TEXT("_World_Context")), GeneratedWorldFunction->GetMetaData(TEXT("WorldContext")),
			TEXT("generated world-context metadata should point at the synthetic parameter")));
		ASSERT_THAT(AreEqual(FString(TEXT("WorldContextObject")), ExplicitWorldFunction->GetMetaData(TEXT("WorldContext")),
			TEXT("explicit world-context metadata should preserve the declared parameter")));
		ASSERT_THAT(AreEqual(1, GeneratedWorldFunction->WorldContextIndex,
			TEXT("generated world-context argument should be appended after declared parameters")));
		ASSERT_THAT(AreEqual(0, ExplicitWorldFunction->WorldContextIndex,
			TEXT("explicit world-context argument should retain declared argument index")));

		FIntProperty* GeneratedValueParam = CastField<FIntProperty>(FindParameterForTest(GeneratedWorldFunction, TEXT("Value")));
		FObjectProperty* GeneratedWorldParam = CastField<FObjectProperty>(FindParameterForTest(GeneratedWorldFunction, TEXT("_World_Context")));
		FIntProperty* GeneratedReturn = CastField<FIntProperty>(FindParameterForTest(GeneratedWorldFunction, TEXT("ReturnValue")));
		FObjectProperty* ExplicitWorldParam = CastField<FObjectProperty>(FindParameterForTest(ExplicitWorldFunction, TEXT("WorldContextObject")));
		FIntProperty* ExplicitValueParam = CastField<FIntProperty>(FindParameterForTest(ExplicitWorldFunction, TEXT("Value")));
		FIntProperty* ExplicitReturn = CastField<FIntProperty>(FindParameterForTest(ExplicitWorldFunction, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(GeneratedValueParam, TEXT("generated-world-context UFUNCTION should reflect its declared value parameter")));
		ASSERT_THAT(IsNotNull(GeneratedWorldParam, TEXT("generated-world-context UFUNCTION should reflect the synthetic world-context parameter")));
		ASSERT_THAT(IsNotNull(GeneratedReturn, TEXT("generated-world-context UFUNCTION should reflect its return parameter")));
		ASSERT_THAT(IsNotNull(ExplicitWorldParam, TEXT("explicit-world-context UFUNCTION should reflect the declared world-context parameter")));
		ASSERT_THAT(IsNotNull(ExplicitValueParam, TEXT("explicit-world-context UFUNCTION should reflect its value parameter")));
		ASSERT_THAT(IsNotNull(ExplicitReturn, TEXT("explicit-world-context UFUNCTION should reflect its return parameter")));
		if (GeneratedValueParam == nullptr || GeneratedWorldParam == nullptr || GeneratedReturn == nullptr
			|| ExplicitWorldParam == nullptr || ExplicitValueParam == nullptr || ExplicitReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), GeneratedWorldParam->PropertyClass,
			TEXT("synthetic world-context parameter should be UObject")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ExplicitWorldParam->PropertyClass,
			TEXT("explicit world-context parameter should preserve AActor type")));
		ASSERT_THAT(AreEqual(GeneratedWorldFunction->WorldContextOffsetInParms, GeneratedWorldParam->GetOffset_ForUFunction(),
			TEXT("generated world-context offset should match the reflected property offset")));
		ASSERT_THAT(AreEqual(ExplicitWorldFunction->WorldContextOffsetInParms, ExplicitWorldParam->GetOffset_ForUFunction(),
			TEXT("explicit world-context offset should match the reflected property offset")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(GeneratedWorldFunction), GeneratedWorldParam->GetOwner<UObject>(),
			TEXT("synthetic world-context parameter should still be owned by the generated UASFunction")));
		ASSERT_THAT(IsFalse(IsAngelscriptGenerated(GeneratedWorldParam),
			TEXT("synthetic world-context parameter is intentionally not part of the public generated-argument list")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(GeneratedWorldParam),
			TEXT("synthetic world-context parameter currently remains outside IsAngelscriptWorldContextProperty classification")));
		ASSERT_THAT(IsTrue(IsAngelscriptWorldContextProperty(ExplicitWorldParam),
			TEXT("explicit world-context parameter should be classified as a world-context property")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(GeneratedValueParam),
			TEXT("ordinary static parameter should not be classified as a world-context property")));
		ASSERT_THAT(IsFalse(IsAngelscriptWorldContextProperty(GeneratedReturn),
			TEXT("static return parameter should not be classified as a world-context property")));

		FStaticContextWorld ContextWorld;
		if (!TestRunner->TestTrue(TEXT("Static context requires an initialized World"), ContextWorld.Create())) return;
		AActor* ContextActorPointer = ContextWorld.World->SpawnActor<AActor>();
		if (!TestRunner->TestNotNull(TEXT("Static context requires a real native Actor"), ContextActorPointer)) return;
		ContextWorld.World->BeginPlay();
		AActor& ContextActor = *ContextActorPointer;
		UObject* StaticsDefaultObject = StaticsClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(StaticsDefaultObject, TEXT("statics class CDO should be available for static invocation")));
		if (StaticsDefaultObject == nullptr)
		{
			return;
		}

		FStaticWorldContextCall GeneratedInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticNeedsGeneratedWorldContext"));
		ASSERT_THAT(IsTrue(GeneratedInvoker.IsValid(), TEXT("generated-world-context UFUNCTION should be invokable")));
		if (!GeneratedInvoker.IsValid())
		{
			return;
		}
		GeneratedInvoker.AddParam<int32>(32);
		GeneratedInvoker.AddParam<UObject*>(&ContextActor);
		ASSERT_THAT(AreEqual(42, GeneratedInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("generated world-context parameter should be consumed by the static UFUNCTION thunk")));

		FStaticWorldContextCall ExplicitInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticUsesExplicitWorldContext"));
		ASSERT_THAT(IsTrue(ExplicitInvoker.IsValid(), TEXT("explicit-world-context UFUNCTION should be invokable")));
		if (!ExplicitInvoker.IsValid())
		{
			return;
		}
		ExplicitInvoker.AddParam<AActor*>(&ContextActor);
		ExplicitInvoker.AddParam<int32>(22);
		ASSERT_THAT(AreEqual(42, ExplicitInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("explicit world-context parameter should drive __WorldContext and GetCurrentWorld")));
	}
};
}
#endif
