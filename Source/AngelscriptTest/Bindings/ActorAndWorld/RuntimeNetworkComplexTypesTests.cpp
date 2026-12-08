#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "ClassGenerator/ASClass.h"
#include "CoreGlobals.h"
#include "Editor.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Tests/NetTestHelpers.h"
#include "RuntimeNetworkWorldTestUtils.h"
#include "UObject/CoreNet.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace AngelscriptRuntimeNetworkComplexTypesTests
{
    struct FNativeAsserter
    {
        FAutomationTestBase& Test;
        explicit FNativeAsserter(FAutomationTestBase& InTest):Test(InTest){}
        template<typename T> bool IsNotNull(T* Value,const TCHAR* Message){return Test.TestNotNull(Message,Value);}
    };
    struct FComplexRuntime
    {
        FAngelscriptEngine Runtime;
        bool Start(FAutomationTestBase& Test,const FString& Source,const TCHAR* Filename)
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-network-complex-types")/Id);
            if(!Test.TestTrue(TEXT("Write retained complex replication script"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNetworkComplexTypes_")+Id;
            Runtime.Start(Request);return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    UClass* CompileScriptModule(FAutomationTestBase& Test,FComplexRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {
        return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;
    }

static FName ResolveReplicatedPropertyName(const UClass* OwnerClass, const FLifetimeProperty& LifetimeProperty)
	{
		for (TFieldIterator<FProperty> It(OwnerClass); It; ++It)
		{
			if (It->RepIndex == LifetimeProperty.RepIndex)
			{
				return It->GetFName();
			}
		}

		return NAME_None;
	}

static TSet<FName> CollectReplicatedPropertyNames(
		const UClass* OwnerClass,
		const TArray<FLifetimeProperty>& LifetimeProperties)
	{
		TSet<FName> PropertyNames;
		for (const FLifetimeProperty& LifetimeProperty : LifetimeProperties)
		{
			const FName PropertyName = ResolveReplicatedPropertyName(OwnerClass, LifetimeProperty);
			if (PropertyName != NAME_None)
			{
				PropertyNames.Add(PropertyName);
			}
		}

		return PropertyNames;
	}

static FProperty* RequireGeneratedProperty(FAutomationTestBase& Test, UClass* OwnerClass, FName PropertyName)
	{
		FNativeAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(OwnerClass, TEXT("networking generated class should be available for property lookup")))
		{
			return nullptr;
		}

		FProperty* Property = FindFProperty<FProperty>(OwnerClass, PropertyName);
		(void)LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("networking property '%s' should be generated"), *PropertyName.ToString()));
		return Property;
	}

    const FString OriginalSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingComplexTypesActor : AActor
			{
				ACoverageNetworkingComplexTypesActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				TArray<int> ReplicatedIntArray;

				UPROPERTY(Replicated)
				TArray<FVector> ReplicatedVectorArray;

				UPROPERTY(Replicated)
				FVector ReplicatedVector;

				UPROPERTY(Replicated)
				FRotator ReplicatedRotator;

				UPROPERTY(Replicated)
				FTransform ReplicatedTransform;

				UPROPERTY(Replicated)
				FString ReplicatedString;

				UPROPERTY(Replicated)
				FName ReplicatedName;

				UPROPERTY(Replicated)
				FText ReplicatedText;

				UPROPERTY(ReplicatedUsing=OnRep_ReplicatedActor)
				AActor ReplicatedActorRef;

				UFUNCTION()
				void OnRep_ReplicatedActor()
				{
				}
			}
			)AS");
    const FString InstrumentedSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingComplexTypesActor : AActor
			{
				ACoverageNetworkingComplexTypesActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				TArray<int> ReplicatedIntArray;

				UPROPERTY(Replicated)
				TArray<FVector> ReplicatedVectorArray;

				UPROPERTY(Replicated)
				FVector ReplicatedVector;

				UPROPERTY(Replicated)
				FRotator ReplicatedRotator;

				UPROPERTY(Replicated)
				FTransform ReplicatedTransform;

				UPROPERTY(Replicated)
				FString ReplicatedString;

				UPROPERTY(Replicated)
				FName ReplicatedName;

				UPROPERTY(Replicated)
				FText ReplicatedText;

				UPROPERTY(ReplicatedUsing=OnRep_ReplicatedActor)
				AActor ReplicatedActorRef;

				UPROPERTY() int ActorNotifyCount;
                UFUNCTION() void OnRep_ReplicatedActor() { ActorNotifyCount += 1; }
			}
			)AS");
    const FString ScriptWriterSource=TEXT(R"AS(
			UCLASS()
			class ACoverageNetworkingComplexTypesActor : AActor
			{
				ACoverageNetworkingComplexTypesActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				TArray<int> ReplicatedIntArray;

				UPROPERTY(Replicated)
				TArray<FVector> ReplicatedVectorArray;

				UPROPERTY(Replicated)
				FVector ReplicatedVector;

				UPROPERTY(Replicated)
				FRotator ReplicatedRotator;

				UPROPERTY(Replicated)
				FTransform ReplicatedTransform;

				UPROPERTY(Replicated)
				FString ReplicatedString;

				UPROPERTY(Replicated)
				FName ReplicatedName;

				UPROPERTY(Replicated)
				FText ReplicatedText;

				UPROPERTY(ReplicatedUsing=OnRep_ReplicatedActor)
				AActor ReplicatedActorRef;

				UPROPERTY() int ActorNotifyCount;
                UFUNCTION() void OnRep_ReplicatedActor() { ActorNotifyCount += 1; }
			    UPROPERTY() int ScriptWriterCalls;

    UFUNCTION() void WriteFirstPayload(AActor Reference)
    {
        ReplicatedIntArray.Empty();
        ReplicatedIntArray.Add(11); ReplicatedIntArray.Add(22); ReplicatedIntArray.Add(33);
        ReplicatedVectorArray.Empty();
        ReplicatedVectorArray.Add(FVector(1.25,-2.5,3.75));
        ReplicatedVectorArray.Add(FVector(-4.5,5.25,6.5));
        ReplicatedVector=FVector(101.25,202.5,-303.75);
        ReplicatedRotator=FRotator(10.0,20.0,30.0);
        ReplicatedTransform=FTransform(FRotator(0.0,90.0,0.0),FVector(9.0,8.0,7.0),FVector(2.0,3.0,4.0));
        ReplicatedString="replicated string first";
        ReplicatedName=FName("ReplicatedNameFirst_17");
        ReplicatedText=FText::FromString("replicated text first");
        ReplicatedActorRef=Reference;
        ScriptWriterCalls+=1;
    }

    UFUNCTION() void ClearPayload()
    {
        ReplicatedIntArray.Empty(); ReplicatedVectorArray.Empty();
        ReplicatedVector=FVector(0.0,0.0,0.0);
        ReplicatedRotator=FRotator(0.0,0.0,0.0);
        ReplicatedTransform=FTransform(FRotator(0.0,0.0,0.0),FVector(0.0,0.0,0.0),FVector(1.0,1.0,1.0));
        ReplicatedString=""; ReplicatedName=FName(""); ReplicatedText=FText::FromString("");
        ReplicatedActorRef=nullptr;
        ScriptWriterCalls+=1;
    }
}
			)AS");

    struct FPayload
    {
        TArray<int32> Ints;
        TArray<FVector> Vectors;
        FVector Vector=FVector::ZeroVector;
        FRotator Rotator=FRotator::ZeroRotator;
        FTransform Transform=FTransform::Identity;
        FString String;
        FName Name=NAME_None;
        FText Text;
        static FPayload First()
        {
            FPayload Value;
            Value.Ints={11,22,33};Value.Vectors={FVector(1.25,-2.5,3.75),FVector(-4.5,5.25,6.5)};
            Value.Vector=FVector(101.25,202.5,-303.75);Value.Rotator=FRotator(10,20,30);
            Value.Transform=FTransform(FRotator(0,90,0),FVector(9,8,7),FVector(2,3,4));
            Value.String=TEXT("replicated string first");Value.Name=FName(TEXT("ReplicatedNameFirst_17"));
            Value.Text=FText::FromString(TEXT("replicated text first"));return Value;
        }
    };
    struct FComplexProperties
    {
        FArrayProperty* Ints=nullptr;
        FArrayProperty* Vectors=nullptr;
        FStructProperty* Vector=nullptr;
        FStructProperty* Rotator=nullptr;
        FStructProperty* Transform=nullptr;
        FStrProperty* String=nullptr;
        FNameProperty* Name=nullptr;
        FTextProperty* Text=nullptr;
        FObjectPropertyBase* Reference=nullptr;
        FIntProperty* Notifies=nullptr;
        bool Find(FAutomationTestBase& Test,UClass* Class)
        {
            Ints=FindFProperty<FArrayProperty>(Class,TEXT("ReplicatedIntArray"));
            Vectors=FindFProperty<FArrayProperty>(Class,TEXT("ReplicatedVectorArray"));
            Vector=FindFProperty<FStructProperty>(Class,TEXT("ReplicatedVector"));
            Rotator=FindFProperty<FStructProperty>(Class,TEXT("ReplicatedRotator"));
            Transform=FindFProperty<FStructProperty>(Class,TEXT("ReplicatedTransform"));
            String=FindFProperty<FStrProperty>(Class,TEXT("ReplicatedString"));
            Name=FindFProperty<FNameProperty>(Class,TEXT("ReplicatedName"));
            Text=FindFProperty<FTextProperty>(Class,TEXT("ReplicatedText"));
            Reference=FindFProperty<FObjectPropertyBase>(Class,TEXT("ReplicatedActorRef"));
            Notifies=FindFProperty<FIntProperty>(Class,TEXT("ActorNotifyCount"));
            if(!Test.TestNotNull(TEXT("Native replicated int array"),Ints)||!Test.TestNotNull(TEXT("Native replicated vector array"),Vectors)
                ||!Test.TestNotNull(TEXT("Native replicated vector"),Vector)||!Test.TestNotNull(TEXT("Native replicated rotator"),Rotator)
                ||!Test.TestNotNull(TEXT("Native replicated transform"),Transform)||!Test.TestNotNull(TEXT("Native replicated string"),String)
                ||!Test.TestNotNull(TEXT("Native replicated name"),Name)||!Test.TestNotNull(TEXT("Native replicated text"),Text)
                ||!Test.TestNotNull(TEXT("Native replicated object reference"),Reference)||!Test.TestNotNull(TEXT("Observable AS reference notify"),Notifies))return false;
            FStructProperty* VectorInner=CastField<FStructProperty>(Vectors->Inner);
            return Test.TestTrue(TEXT("Int array has native int storage"),Ints->Inner->IsA<FIntProperty>())
                &Test.TestTrue(TEXT("Vector array has native vector storage"),VectorInner&&VectorInner->Struct==TBaseStructure<FVector>::Get())
                &Test.TestTrue(TEXT("Native vector struct"),Vector->Struct==TBaseStructure<FVector>::Get())
                &Test.TestTrue(TEXT("Native rotator struct"),Rotator->Struct==TBaseStructure<FRotator>::Get())
                &Test.TestTrue(TEXT("Native transform struct"),Transform->Struct==TBaseStructure<FTransform>::Get())
                &Test.TestTrue(TEXT("Native Actor reference class"),Reference->PropertyClass==AActor::StaticClass());
        }
        void Set(AActor* Actor,const FPayload& Value,AActor* ActorReference) const
        {
            FScriptArrayHelper IntArray(Ints,Ints->ContainerPtrToValuePtr<void>(Actor));IntArray.EmptyAndAddValues(Value.Ints.Num());
            for(int32 Index=0;Index<Value.Ints.Num();++Index)Ints->Inner->CopyCompleteValue(IntArray.GetRawPtr(Index),&Value.Ints[Index]);
            FScriptArrayHelper VectorArray(Vectors,Vectors->ContainerPtrToValuePtr<void>(Actor));VectorArray.EmptyAndAddValues(Value.Vectors.Num());
            for(int32 Index=0;Index<Value.Vectors.Num();++Index)Vectors->Inner->CopyCompleteValue(VectorArray.GetRawPtr(Index),&Value.Vectors[Index]);
            Vector->CopyCompleteValue(Vector->ContainerPtrToValuePtr<void>(Actor),&Value.Vector);
            Rotator->CopyCompleteValue(Rotator->ContainerPtrToValuePtr<void>(Actor),&Value.Rotator);
            Transform->CopyCompleteValue(Transform->ContainerPtrToValuePtr<void>(Actor),&Value.Transform);
            String->SetPropertyValue_InContainer(Actor,Value.String);Name->SetPropertyValue_InContainer(Actor,Value.Name);
            Text->SetPropertyValue_InContainer(Actor,Value.Text);Reference->SetObjectPropertyValue_InContainer(Actor,ActorReference);
        }
        bool Matches(AActor* Actor,const FPayload& Value,AActor* ActorReference) const
        {
            FScriptArrayHelper IntArray(Ints,Ints->ContainerPtrToValuePtr<void>(Actor));
            FScriptArrayHelper VectorArray(Vectors,Vectors->ContainerPtrToValuePtr<void>(Actor));
            if(IntArray.Num()!=Value.Ints.Num()||VectorArray.Num()!=Value.Vectors.Num())return false;
            for(int32 Index=0;Index<Value.Ints.Num();++Index)if(*reinterpret_cast<const int32*>(IntArray.GetRawPtr(Index))!=Value.Ints[Index])return false;
            for(int32 Index=0;Index<Value.Vectors.Num();++Index)if(!reinterpret_cast<const FVector*>(VectorArray.GetRawPtr(Index))->Equals(Value.Vectors[Index],0.01))return false;
            return Vector->ContainerPtrToValuePtr<FVector>(Actor)->Equals(Value.Vector,0.01)
                &&Rotator->ContainerPtrToValuePtr<FRotator>(Actor)->Equals(Value.Rotator,0.01)
                &&Transform->ContainerPtrToValuePtr<FTransform>(Actor)->Equals(Value.Transform,0.01)
                &&String->GetPropertyValue_InContainer(Actor)==Value.String&&Name->GetPropertyValue_InContainer(Actor)==Value.Name
                &&Text->GetPropertyValue_InContainer(Actor).ToString()==Value.Text.ToString()
                &&Reference->GetObjectPropertyValue_InContainer(Actor)==ActorReference;
        }
    };
    struct FComplexNetworkSession
    {
        FComplexRuntime Program;
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup WorldCleanup;
        TStrongObjectPtr<AActor> ServerHold,ReferenceHold;
        TUniquePtr<UE::Net::FTestWorlds> Worlds;
        AActor* Server=nullptr;
        AActor* Client=nullptr;
        AActor* ServerReference=nullptr;
        AActor* ClientReference=nullptr;
        FComplexProperties Properties;
        FAutomationTestBase* Runner=nullptr;
        UWorld* SavedWorld=nullptr;
        int32 SavedPieId=0,SavedContexts=0;
        bool SavedPieFlag=false;
        ~FComplexNetworkSession()
        {
            Worlds.Reset();WorldCleanup.Cleanup();ReferenceHold.Reset();ServerHold.Reset();
            if(Runner)
            {
                const bool Clean=Runner->TestEqual(TEXT("Complex replication world restored"),static_cast<UWorld*>(GWorld),SavedWorld)
                    &Runner->TestEqual(TEXT("Complex replication PIE id restored"),UE::GetPlayInEditorID(),SavedPieId)
                    &Runner->TestEqual(TEXT("Complex replication PIE flag restored"),GIsPlayInEditorWorld,SavedPieFlag)
                    &Runner->TestEqual(TEXT("Complex replication contexts restored"),GEngine->GetWorldContexts().Num(),SavedContexts);
                if(Clean)Runner->AddInfo(TEXT("Complex replication cleanup: worldContextsRestored=1 globalWorldRestored=1 pieIdAndFlagRestored=1"));
            }
        }
        bool Start(FAutomationTestBase& Test,const FString& Source)
        {
            if(!Test.TestNotNull(TEXT("Complex replication engine"),GEngine)||!Test.TestNotNull(TEXT("Complex replication editor"),GEditor))return false;
            if(!Program.Start(Test,Source,TEXT("ComplexReplicationTransport.as")))return false;
            UClass* Class=Program.Runtime.FindScriptClass(TEXT("ACoverageNetworkingComplexTypesActor"));
            if(!Test.TestNotNull(TEXT("Complex replication script class"),Class)||!Properties.Find(Test,Class))return false;
            Runner=&Test;SavedWorld=GWorld;SavedPieId=UE::GetPlayInEditorID();SavedPieFlag=GIsPlayInEditorWorld;SavedContexts=GEngine->GetWorldContexts().Num();
            WorldCleanup.Begin();
            Worlds=MakeUnique<UE::Net::FTestWorlds>();Worlds->SetDescription(TEXT("Angelscript complex property replication"));
            if(!Test.TestTrue(TEXT("Complex replication server loaded"),Worlds->Server.IsLoaded())||!Test.TestTrue(TEXT("Complex replication client connected"),Worlds->CreateAndConnectClient()))return false;
            Server=Worlds->Server.GetWorld()->SpawnActor<AActor>(Class,FTransform::Identity);ServerHold.Reset(Server);
            ServerReference=Worlds->Server.GetWorld()->SpawnActor<AActor>();ReferenceHold.Reset(ServerReference);
            if(!Test.TestNotNull(TEXT("Complex replication server Actor"),Server)||!Test.TestNotNull(TEXT("Replicated Actor reference target"),ServerReference)||!Test.TestTrue(TEXT("AS instance default enables replication"),Server->GetIsReplicated()))return false;
            Server->bAlwaysRelevant=true;ServerReference->bAlwaysRelevant=true;ServerReference->SetReplicates(true);
            const bool Ready=Worlds->TickUntil([&]()
            {
                if(!Worlds->IsServerObjectReplicated(Server)||!Worlds->IsServerObjectReplicated(ServerReference))return false;
                Client=Cast<AActor>(Worlds->FindReplicatedObjectOnClient(Server,0));ClientReference=Cast<AActor>(Worlds->FindReplicatedObjectOnClient(ServerReference,0));
                return IsValid(Client)&&IsValid(ClientReference)&&Client!=Server&&ClientReference!=ServerReference&&Client->GetClass()==Class&&Client->GetWorld()==Worlds->Clients[0].GetWorld();
            },240);
            Test.AddInfo(FString::Printf(TEXT("Complex replication setup: driver=%s iris=%d distinctActor=%d distinctReference=%d"),*Worlds->Server.GetNetDriver()->GetClass()->GetPathName(),Worlds->Server.GetNetDriver()->IsUsingIrisReplication()?1:0,Client&&Client!=Server,ClientReference&&ClientReference!=ServerReference));
            return Test.TestTrue(TEXT("Complex replication native channel ready"),Ready);
        }
    };

TEST_CLASS_WITH_FLAGS(NetworkComplexTypes,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ComplexReplicatedTypes)
	{
        FComplexRuntime Program;

		static const FName ModuleName(TEXT("ASCoverageNetworking_ComplexTypes"));


		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Program,
			ModuleName,
			TEXT("ASCoverageNetworkingComplexTypes.as"),
			OriginalSource,
			TEXT("ACoverageNetworkingComplexTypesActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("networking complex types actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		using namespace AngelscriptRuntimeNetworkComplexTypesTests;

		const FName PropertyNames[] = {
			TEXT("ReplicatedIntArray"),
			TEXT("ReplicatedVectorArray"),
			TEXT("ReplicatedVector"),
			TEXT("ReplicatedRotator"),
			TEXT("ReplicatedTransform"),
			TEXT("ReplicatedString"),
			TEXT("ReplicatedName"),
			TEXT("ReplicatedText"),
			TEXT("ReplicatedActorRef"),
		};

		for (const FName& PropertyName : PropertyNames)
		{
			FProperty* Property = RequireGeneratedProperty(*TestRunner, ScriptClass, PropertyName);
			if (Property != nullptr)
			{
				ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_Net),
					*FString::Printf(TEXT("%s should carry CPF_Net"), *PropertyName.ToString())));
			}
		}

		FTextProperty* ReplicatedTextProperty = FindFProperty<FTextProperty>(ScriptClass, TEXT("ReplicatedText"));
		ASSERT_THAT(IsNotNull(ReplicatedTextProperty,
			TEXT("ReplicatedText should be reflected as FTextProperty")));
		if (ReplicatedTextProperty == nullptr)
		{
			return;
		}

		UASClass* ScriptASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptASClass,
			TEXT("networking complex types class should be backed by UASClass")));
		if (ScriptASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ScriptClass, LifetimeProperties);
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ReplicatedText"))),
			TEXT("lifetime replication list should include ReplicatedText")));

		FProperty* ActorRefProperty = FindFProperty<FProperty>(ScriptClass, TEXT("ReplicatedActorRef"));
		if (ActorRefProperty != nullptr)
		{
			ASSERT_THAT(IsTrue(ActorRefProperty->HasAnyPropertyFlags(CPF_RepNotify),
				TEXT("ReplicatedActorRef should carry CPF_RepNotify")));
			ASSERT_THAT(AreEqual(FName(TEXT("OnRep_ReplicatedActor")),
				ActorRefProperty->RepNotifyFunc,
				TEXT("ReplicatedActorRef should preserve RepNotify function name")));
		}
	        TestRunner->AddInfo(TEXT("Retained complex replicated types: originalScript=1 originalAssertionsPreserved=1 replicatedFields=9 nativeTextProperty=1 actorRepNotifyMetadata=1"));
	}

    TEST_METHOD(ComplexValuesAndActorReferencesReplicateAndClearThroughNativeChannels)
    {
        FComplexNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner,InstrumentedSource)));
        const FPayload First=FPayload::First();Session.Properties.Set(Session.Server,First,Session.ServerReference);
        const bool FirstReceived=Session.Worlds->TickUntil([&](){return Session.Properties.Matches(Session.Client,First,Session.ClientReference)&&Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)==1;},240);
        ASSERT_THAT(IsTrue(FirstReceived));
        ASSERT_THAT(IsTrue(Session.Properties.Matches(Session.Server,First,Session.ServerReference)));
        ASSERT_THAT(AreEqual(0,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Server)));
        const FPayload Cleared;Session.Properties.Set(Session.Server,Cleared,nullptr);
        const bool ClearReceived=Session.Worlds->TickUntil([&](){return Session.Properties.Matches(Session.Client,Cleared,nullptr)&&Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)==2;},240);
        ASSERT_THAT(IsTrue(ClearReceived));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(IsTrue(Session.Properties.Matches(Session.Client,Cleared,nullptr)));
        ASSERT_THAT(AreEqual(2,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)));
        ASSERT_THAT(AreEqual(0,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Server)));
        TestRunner->AddInfo(TEXT("Complex replication transport: fields=9 intArray=1 vectorArray=1 vector=1 rotator=1 transform=1 string=1 name=1 text=1 mappedActorReference=1 clearedFields=9 asReferenceNotifies=2 serverNotifies=0 stableValuesNoExtraNotify=1 nativePropertyWrites=1 asValueWriterProven=0"));
    }
    TEST_METHOD(ScriptWrittenComplexValuesReplicateAndClearThroughNativeChannels)
    {
        FComplexNetworkSession Session;ASSERT_THAT(IsTrue(Session.Start(*TestRunner,ScriptWriterSource)));
        FIntProperty* WriterCalls=FindFProperty<FIntProperty>(Session.Server->GetClass(),TEXT("ScriptWriterCalls"));
        ASSERT_THAT(IsNotNull(WriterCalls));
        ASSERT_THAT(IsFalse(WriterCalls->HasAnyPropertyFlags(CPF_Net)));
        const auto InvokeWriter=[&](const TCHAR* Name,AActor* Reference)
        {
            UFunction* Function=Session.Server->FindFunction(FName(Name));
            if(!TestRunner->TestNotNull(TEXT("Script payload writer function"),Function))return false;
            FStructOnScope Parameters(Function);
            if(FCString::Strcmp(Name,TEXT("WriteFirstPayload"))==0)
            {
                FObjectPropertyBase* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("Reference"));
                if(!TestRunner->TestNotNull(TEXT("Script payload writer Actor input"),Input))return false;
                Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Reference);
            }
            Session.Server->ProcessEvent(Function,Parameters.GetStructMemory());return true;
        };
        const FPayload First=FPayload::First();
        ASSERT_THAT(IsTrue(InvokeWriter(TEXT("WriteFirstPayload"),Session.ServerReference)));
        ASSERT_THAT(IsTrue(Session.Properties.Matches(Session.Server,First,Session.ServerReference)));
        ASSERT_THAT(AreEqual(1,WriterCalls->GetPropertyValue_InContainer(Session.Server)));
        const bool FirstReceived=Session.Worlds->TickUntil([&](){return Session.Properties.Matches(Session.Client,First,Session.ClientReference)&&Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)==1;},240);
        ASSERT_THAT(IsTrue(FirstReceived));
        ASSERT_THAT(AreEqual(0,WriterCalls->GetPropertyValue_InContainer(Session.Client)));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(AreEqual(1,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)));
        const FPayload Cleared;
        ASSERT_THAT(IsTrue(InvokeWriter(TEXT("ClearPayload"),nullptr)));
        ASSERT_THAT(IsTrue(Session.Properties.Matches(Session.Server,Cleared,nullptr)));
        ASSERT_THAT(AreEqual(2,WriterCalls->GetPropertyValue_InContainer(Session.Server)));
        const bool ClearedReceived=Session.Worlds->TickUntil([&](){return Session.Properties.Matches(Session.Client,Cleared,nullptr)&&Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)==2;},240);
        ASSERT_THAT(IsTrue(ClearedReceived));
        Session.Worlds->TickAll(12);
        ASSERT_THAT(IsTrue(Session.Properties.Matches(Session.Client,Cleared,nullptr)));
        ASSERT_THAT(AreEqual(2,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Client)));
        ASSERT_THAT(AreEqual(0,Session.Properties.Notifies->GetPropertyValue_InContainer(Session.Server)));
        ASSERT_THAT(AreEqual(0,WriterCalls->GetPropertyValue_InContainer(Session.Client)));
        TestRunner->AddInfo(TEXT("Complex replication AS writer: fields=9 serverWriterCalls=2 clientWriterCalls=0 originalDeclarationsPreserved=1 nativePropertyWrites=0 valuesWrittenAndClearedInVm=1 mappedActorReference=1 asReferenceNotifies=2 serverNotifies=0 stableValuesNoExtraNotify=1"));
    }

};
}
#endif
