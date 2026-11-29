#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptUFunctionOverrideTests
{
    struct FUFunctionOverrideFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-override")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        TStrongObjectPtr<AActor> ActorOwner;
        FString Error;
        bool Compile(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction override script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionOverride_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            return true;
        }
        bool Spawn(UClass* Class)
        {
            if(!Class)return false;
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASUFunctionOverride_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction override World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction override GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            ActorOwner.Reset(Actor); World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionOverrideFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedOverrideCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedOverrideCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected call requires a UObject"),Target)) return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"),*Name.ToString()),Function)) return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Reflected call requires initialized parameter storage"),Parameters->GetStructMemory())) return;
            }
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
            Valid=true;
        }
        bool IsValid() const {return Valid;}
        void* GetParamsMemory() const {return Parameters?Parameters->GetStructMemory():nullptr;}
        template<typename ValueType> void AddParam(ValueType Value)
        {
            if(!Valid||!Test.TestTrue(TEXT("Reflected int input must exist"),Inputs.IsValidIndex(NextInput))) {Valid=false; return;}
            FProperty* Parameter=Inputs[NextInput++];
            if constexpr(std::is_same_v<ValueType,FTransform>)
            {
                const auto* Property=CastField<FStructProperty>(Parameter);
                if(!Test.TestNotNull(TEXT("Transform input requires FStructProperty"),Property)||!Test.TestEqual(TEXT("Transform input preserves native struct identity"),Property->Struct.Get(),TBaseStructure<FTransform>::Get())) {Valid=false;return;}
                Property->CopyCompleteValue(Property->ContainerPtrToValuePtr<void>(GetParamsMemory()),&Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,int32>);
                const auto* Property=CastField<FIntProperty>(Parameter);
                if(!Test.TestNotNull(TEXT("Reflected int input must have an int property"),Property)) {Valid=false;return;}
                Property->SetPropertyValue_InContainer(GetParamsMemory(),Value);
            }
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected input must have a value"),NextInput,Inputs.Num())) return false;
            Target->ProcessEvent(Function,GetParamsMemory()); return true;
        }
        template<typename ReturnType> ReturnType CallAndReturn(ReturnType Fallback=ReturnType{})
        {
            if(!Call()) return Fallback;
            const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Reflected int return property must exist"),Return)) return Fallback;
            return ReturnType(Return->GetPropertyValue_InContainer(GetParamsMemory()));
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags RequiredFlags){return Function&&Function->HasAllFunctionFlags(RequiredFlags);}

    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    bool ReadIntProperty(FAutomationTestBase& Test,UObject* Object,FName Name,int32& Out)
    {
        const auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(*Name.ToString(),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
struct FBindFixture_RuntimeUFunctionOverrideTests_UFunctionOverride_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UFunctionOverride = FBindFixture_RuntimeUFunctionOverrideTests_UFunctionOverride_0;

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintOverrideBeginPlayTickAndSuperExecute.
    void BlueprintOverrideBeginPlayTickAndSuperExecute()
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionOverrideBase : AActor
			{
				UPROPERTY()
				int BeginPlayCount = 0;

				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				int LastDeltaMillis = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					TickCount += 1;
				}
			}

			UCLASS()
			class ACoverageUFunctionOverrideChild : ACoverageUFunctionOverrideBase
			{
				UPROPERTY()
				int ChildBeginPlayCount = 0;

				UPROPERTY()
				int ChildTickCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();
					ChildBeginPlayCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					Super::Tick(DeltaSeconds);
					ChildTickCount += 1;
					LastDeltaMillis = int(DeltaSeconds * 1000.0f);
				}
			}
			)AS");
        FUFunctionOverrideFixture Fixture;
        const bool Started=Fixture.Compile(ScriptSource,TEXT("ASCoverageUFunctionBlueprintOverrideLifecycle.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionOverrideBase")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintOverride lifecycle base actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionOverrideChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("BlueprintOverride lifecycle child actor should be generated")));
		if (ChildClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildClass->IsChildOf(ScriptClass), TEXT("BlueprintOverride lifecycle child should inherit from base actor")));

		UFunction* BeginPlayFunction = FindFunctionForTest(ChildClass, TEXT("ReceiveBeginPlay"));
		UFunction* TickFunction = FindFunctionForTest(ChildClass, TEXT("ReceiveTick"));
		ASSERT_THAT(IsNotNull(BeginPlayFunction, TEXT("BeginPlay BlueprintOverride should materialize the native ReceiveBeginPlay event wrapper")));
		ASSERT_THAT(IsNotNull(TickFunction, TEXT("Tick BlueprintOverride should materialize the native ReceiveTick event wrapper")));
		if (BeginPlayFunction == nullptr || TickFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(BeginPlayFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintOverride BeginPlay should surface through the native BlueprintEvent wrapper")));
		ASSERT_THAT(IsTrue(TickFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintOverride Tick should surface through the native BlueprintEvent wrapper")));
		ASSERT_THAT(IsNotNull(FindParameterForTest(TickFunction, TEXT("DeltaSeconds")),
			TEXT("Tick override should expose DeltaSeconds parameter")));

		AActor* Actor = Fixture.Spawn(ChildClass) ? Fixture.Actor : nullptr;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintOverride lifecycle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		{
			Actor->Tick(0.025f);
			Actor->Tick(0.025f);
		}

		int32 BeginPlayCount = 0;
		int32 TickCount = 0;
		int32 ChildBeginPlayCount = 0;
		int32 ChildTickCount = 0;
		int32 LastDeltaMillis = 0;
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("BeginPlayCount"), BeginPlayCount),
			TEXT("BeginPlayCount property should be readable")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("TickCount"), TickCount),
			TEXT("TickCount property should be readable")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("ChildBeginPlayCount"), ChildBeginPlayCount),
			TEXT("ChildBeginPlayCount property should be readable")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("ChildTickCount"), ChildTickCount),
			TEXT("ChildTickCount property should be readable")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("LastDeltaMillis"), LastDeltaMillis),
			TEXT("LastDeltaMillis property should be readable")));
		ASSERT_THAT(AreEqual(1, BeginPlayCount, TEXT("Super::BeginPlay should execute the parent BlueprintOverride once")));
		ASSERT_THAT(AreEqual(2, TickCount, TEXT("Super::Tick should execute the parent BlueprintOverride through actor tick dispatch")));
		ASSERT_THAT(AreEqual(1, ChildBeginPlayCount, TEXT("Child BeginPlay BlueprintOverride should execute once")));
		ASSERT_THAT(AreEqual(2, ChildTickCount, TEXT("Child Tick BlueprintOverride should execute through actor tick dispatch")));
		ASSERT_THAT(AreEqual(25, LastDeltaMillis, TEXT("Child Tick BlueprintOverride should receive DeltaSeconds")));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintOverrideNativeActorEventParameterMatrix.
    void BlueprintOverrideNativeActorEventParameterMatrix()
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionNativeEventActor : AActor
			{
				UPROPERTY()
				int ConstructionCount = 0;

				UPROPERTY()
				int DestroyedCount = 0;

				UPROPERTY()
				int EndPlayCount = 0;

				UPROPERTY()
				int ResetCount = 0;

				UPROPERTY()
				int LastReason = -1;

				UPROPERTY()
				int LastTransformScore = 0;

				UFUNCTION(BlueprintOverride)
				void UserConstructionScript()
				{
					ConstructionCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void ActorBeginOverlap(AActor OtherActor)
				{
					LastReason = OtherActor == this ? 11 : -11;
				}

				UFUNCTION(BlueprintOverride)
				void ActorEndOverlap(AActor OtherActor)
				{
					LastReason = OtherActor == this ? 22 : -22;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					EndPlayCount += 1;
					LastReason = int(EndPlayReason);
				}

				UFUNCTION(BlueprintOverride)
				void Destroyed()
				{
					DestroyedCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void OnReset()
				{
					ResetCount += 1;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|NativeEvents")
				void ReadTransformByConstRef(const FTransform&in Transform)
				{
					FVector Location = Transform.GetLocation();
					LastTransformScore = int(Location.X + Location.Y + Location.Z);
				}
			}
			)AS");
        FUFunctionOverrideFixture Fixture;
        const bool Started=Fixture.Compile(ScriptSource,TEXT("ASCoverageUFunctionNativeActorEventParameters.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionNativeEventActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("native actor event override actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* UserConstructionScript = FindFunctionForTest(ScriptClass, TEXT("UserConstructionScript"));
		UFunction* ActorBeginOverlap = FindFunctionForTest(ScriptClass, TEXT("ReceiveActorBeginOverlap"));
		UFunction* ActorEndOverlap = FindFunctionForTest(ScriptClass, TEXT("ReceiveActorEndOverlap"));
		UFunction* EndPlay = FindFunctionForTest(ScriptClass, TEXT("ReceiveEndPlay"));
		UFunction* Destroyed = FindFunctionForTest(ScriptClass, TEXT("ReceiveDestroyed"));
		UFunction* OnReset = FindFunctionForTest(ScriptClass, TEXT("K2_OnReset"));
		UFunction* ReadTransformByConstRef = FindFunctionForTest(ScriptClass, TEXT("ReadTransformByConstRef"));
		ASSERT_THAT(IsNotNull(UserConstructionScript, TEXT("UserConstructionScript BlueprintOverride should be generated")));
		ASSERT_THAT(IsNotNull(ActorBeginOverlap, TEXT("ActorBeginOverlap BlueprintOverride should materialize the native ReceiveActorBeginOverlap event wrapper")));
		ASSERT_THAT(IsNotNull(ActorEndOverlap, TEXT("ActorEndOverlap BlueprintOverride should materialize the native ReceiveActorEndOverlap event wrapper")));
		ASSERT_THAT(IsNotNull(EndPlay, TEXT("EndPlay BlueprintOverride should materialize the native ReceiveEndPlay event wrapper")));
		ASSERT_THAT(IsNotNull(Destroyed, TEXT("Destroyed BlueprintOverride should materialize the native ReceiveDestroyed event wrapper")));
		ASSERT_THAT(IsNotNull(OnReset, TEXT("OnReset BlueprintOverride should materialize the native K2_OnReset event wrapper")));
		ASSERT_THAT(IsNotNull(ReadTransformByConstRef, TEXT("ReadTransformByConstRef helper should be generated")));
		if (UserConstructionScript == nullptr || ActorBeginOverlap == nullptr || ActorEndOverlap == nullptr || EndPlay == nullptr
			|| Destroyed == nullptr || OnReset == nullptr || ReadTransformByConstRef == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(UserConstructionScript->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("UserConstructionScript override should surface as BlueprintEvent")));
		ASSERT_THAT(IsTrue(ActorBeginOverlap->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("ActorBeginOverlap override should surface as BlueprintEvent")));
		ASSERT_THAT(IsTrue(ActorEndOverlap->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("ActorEndOverlap override should surface as BlueprintEvent")));
		ASSERT_THAT(IsTrue(EndPlay->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("EndPlay override should surface as BlueprintEvent")));
		ASSERT_THAT(IsTrue(Destroyed->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("Destroyed override should surface as BlueprintEvent")));
		ASSERT_THAT(IsTrue(OnReset->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("OnReset override should surface as BlueprintEvent")));

		FObjectProperty* BeginOverlapOtherActor = CastField<FObjectProperty>(FindParameterForTest(ActorBeginOverlap, TEXT("OtherActor")));
		FObjectProperty* EndOverlapOtherActor = CastField<FObjectProperty>(FindParameterForTest(ActorEndOverlap, TEXT("OtherActor")));
		FProperty* EndPlayReason = FindParameterForTest(EndPlay, TEXT("EndPlayReason"));
		FStructProperty* TransformParam = CastField<FStructProperty>(FindParameterForTest(ReadTransformByConstRef, TEXT("Transform")));
		ASSERT_THAT(IsNotNull(BeginOverlapOtherActor, TEXT("ActorBeginOverlap OtherActor should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(EndOverlapOtherActor, TEXT("ActorEndOverlap OtherActor should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(EndPlayReason, TEXT("EndPlay reason should reflect as an enum-compatible property")));
		ASSERT_THAT(IsNotNull(TransformParam, TEXT("const FTransform&in should reflect as FStructProperty")));
		if (BeginOverlapOtherActor == nullptr || EndOverlapOtherActor == nullptr || EndPlayReason == nullptr || TransformParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EndPlayReason->IsA<FByteProperty>() || EndPlayReason->IsA<FEnumProperty>(),
			TEXT("EndPlay reason should reflect as FByteProperty or FEnumProperty")));

		ASSERT_THAT(AreEqual(AActor::StaticClass(), BeginOverlapOtherActor->PropertyClass,
			TEXT("ActorBeginOverlap OtherActor should preserve AActor type")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), EndOverlapOtherActor->PropertyClass,
			TEXT("ActorEndOverlap OtherActor should preserve AActor type")));
		ASSERT_THAT(AreEqual(TBaseStructure<FTransform>::Get(), TransformParam->Struct,
			TEXT("const FTransform&in should preserve native struct type")));
		ASSERT_THAT(IsTrue(TransformParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("const FTransform&in should carry reference out-parm layout")));
		ASSERT_THAT(IsTrue(TransformParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("const FTransform&in should carry CPF_ConstParm")));

		AActor* Actor = Fixture.Spawn(ScriptClass) ? Fixture.Actor : nullptr;
		ASSERT_THAT(IsNotNull(Actor, TEXT("native actor event override actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		{
			Actor->NotifyActorBeginOverlap(Actor);
			Actor->NotifyActorEndOverlap(Actor);
			Actor->Reset();
		}
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ResetCount"), 1,
			TEXT("OnReset override should execute through AActor::Reset"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastReason"), 22,
			TEXT("ActorEndOverlap native notification should route the AActor parameter to script"))));

		FReflectedOverrideCall TransformInvoker(*TestRunner, Actor, TEXT("ReadTransformByConstRef"));
		ASSERT_THAT(IsTrue(TransformInvoker.IsValid(), TEXT("ReadTransformByConstRef should be invokable")));
		if (!TransformInvoker.IsValid())
		{
			return;
		}
		TransformInvoker.AddParam<FTransform>(FTransform(FRotator::ZeroRotator, FVector(10.0, 20.0, 12.0), FVector::OneVector));
		ASSERT_THAT(IsTrue(TransformInvoker.Call(), TEXT("ReadTransformByConstRef should consume const-ref FTransform")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastTransformScore"), 42,
			TEXT("const-ref FTransform parameter should reach script code"))));

		{
			Actor->Destroy();
		}
		++GFrameCounter;
		Fixture.World->Tick(LEVELTICK_All, 0.0f);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EndPlayCount"), 1,
			TEXT("EndPlay override should execute through AActor::Destroy"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DestroyedCount"), 1,
			TEXT("Destroyed override should execute through AActor::Destroy"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastReason"), static_cast<int32>(EEndPlayReason::Destroyed),
			TEXT("EndPlay enum parameter should cross the UFUNCTION wrapper"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UFunctionOverride.BlueprintOverrideBeginPlayTickAndSuperExecute", "[Game][UFunctionOverride]")
{
	FBindFixture_RuntimeUFunctionOverrideTests_UFunctionOverride_0 FixtureInstance;
	FixtureInstance.BlueprintOverrideBeginPlayTickAndSuperExecute();
}
TEST_CASE("AngelscriptBind.Game.UFunctionOverride.BlueprintOverrideNativeActorEventParameterMatrix", "[Game][UFunctionOverride]")
{
	FBindFixture_RuntimeUFunctionOverrideTests_UFunctionOverride_0 FixtureInstance;
	FixtureInstance.BlueprintOverrideNativeActorEventParameterMatrix();
}

}
#endif
