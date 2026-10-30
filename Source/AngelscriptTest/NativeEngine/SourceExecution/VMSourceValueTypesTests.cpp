#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "as_value_operations.h"
#include "as_vm_object.h"
#include "as_property.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FValueFieldCounters
    {
        int32 Defaults=0, Copies=0, CopyAttempts=0, Destroyed=0, Alive=0, FailCopy=0;
    };
    thread_local FValueFieldCounters* GValueFields=nullptr;
    struct FOwnedValueField
    {
        int32 Number=7;
        FString Text=FString::ChrN(256,TCHAR('A'+7));
    };
    void DefaultValueField(asIScriptGeneric* Call)
    {
        new(Call->GetObject()) FOwnedValueField;
        ++GValueFields->Defaults; ++GValueFields->Alive;
    }
    void CopyValueField(asIScriptGeneric* Call)
    {
        if(++GValueFields->CopyAttempts==GValueFields->FailCopy)
        { asGetActiveContext()->SetException("copy-field-failed"); return; }
        new(Call->GetObject()) FOwnedValueField(*static_cast<const FOwnedValueField*>(Call->GetArgAddress(0)));
        ++GValueFields->Copies; ++GValueFields->Alive;
    }
    void DestroyValueField(asIScriptGeneric* Call)
    {
        static_cast<FOwnedValueField*>(Call->GetObject())->~FOwnedValueField();
        ++GValueFields->Destroyed; --GValueFields->Alive;
    }
    void AssignValueField(asIScriptGeneric* Call)
    { *static_cast<FOwnedValueField*>(Call->GetObject())=*static_cast<const FOwnedValueField*>(Call->GetArgAddress(0)); }
    void SetValueField(asIScriptGeneric* Call)
    {
        auto& Field=*static_cast<FOwnedValueField*>(Call->GetObject());
        Field.Number=Call->GetArgDWord(0);
        Field.Text=FString::ChrN(256,TCHAR('A'+Field.Number%26));
    }
    void ReadValueField(asIScriptGeneric* Call)
    {
        const auto& Field=*static_cast<const FOwnedValueField*>(Call->GetObject());
        Call->SetReturnDWord(Field.Text==FString::ChrN(256,TCHAR('A'+Field.Number%26))?Field.Number:9999);
    }
    struct FValueFieldHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        bool Initialize()
        {
            asSDefinitionOptions Options; Options.Kind=asETypeInfoKind::HostProcess;
            Fixture.Set=asCDefinitions::Create(Options); Fixture.Scope=TEXT("source-value-fields");
            auto* Type=Fixture.DefineType(TEXT("OwnedField"),TEXT(""),asOBJ_VALUE|asOBJ_APP_CLASS);
            if(!Type||Fixture.Set->SetNativeLayout(*Type,sizeof(FOwnedValueField),alignof(FOwnedValueField))!=asEDefinitionResult::Succeeded) return false;
            auto Bind=[&](const TCHAR* Name,asEFunctionIdentityKind Kind,TConstArrayView<asSDefinitionParameter> Parameters,
                const asCDataType& Return,asGENFUNC_t Callback,asEBehaviours Behaviour=asBEHAVE_MAX)
            {
                auto* Function=Fixture.DefineFunction(Name,TEXT(""),asFUNC_SYSTEM,Return,Parameters,Type,Kind);
                return Function&&Fixture.Set->BindNativeFunction(*Function,asFUNCTION(Callback),asCALL_GENERIC)==asEDefinitionResult::Succeeded
                    &&(Behaviour==asBEHAVE_MAX||Fixture.Set->AddBehaviour(*Type,Behaviour,*Function)==asEDefinitionResult::Succeeded);
            };
            asSDefinitionParameter Source; Source.Name="Source"; Source.Type=asCDataType::CreateType(Type,true);
            Source.Type.MakeReference(true); Source.Flags=asTM_INREF;
            asSDefinitionParameter Number; Number.Name="Number"; Number.Type=Fixture.Set->Primitive(ttInt);
            const auto Void=Fixture.Set->Primitive(ttVoid);
            if(!Bind(TEXT("OwnedField"),asEFunctionIdentityKind::Constructor,{},Void,DefaultValueField,asBEHAVE_CONSTRUCT)
                ||!Bind(TEXT("OwnedField"),asEFunctionIdentityKind::Constructor,MakeArrayView(&Source,1),Void,CopyValueField,asBEHAVE_CONSTRUCT)
                ||!Bind(TEXT("~OwnedField"),asEFunctionIdentityKind::Destructor,{},Void,DestroyValueField,asBEHAVE_DESTRUCT)
                ||!Bind(TEXT("opAssign"),asEFunctionIdentityKind::Method,MakeArrayView(&Source,1),Void,AssignValueField)
                ||!Bind(TEXT("Set"),asEFunctionIdentityKind::Method,MakeArrayView(&Number,1),Void,SetValueField)
                ||!Bind(TEXT("Read"),asEFunctionIdentityKind::Method,{},Fixture.Set->Primitive(ttInt),ReadValueField)
                ||!Fixture.FinalizeAndFreeze()) return false;
            Graph=asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
        }
    };
}

TEST_CLASS_WITH_FLAGS(VMSourceValueTypes,"Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void CheckSource(const FString& Source,int32 Expected,FValueFieldCounters& Counters,bool ExpectException=false,bool Tagged=false,bool ReadOnlyParameters=false)
    {
        GValueFields=&Counters; ON_SCOPE_EXIT { GValueFields=nullptr; };
        FValueFieldHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
        FSourceExecutionInput Input(Source,Host.Fixture.Context,Host.Graph.Get());
        Input.Options.TagSourceValueStorage=Tagged;
        Input.Options.ReadOnlyValueParameters=ReadOnlyParameters;
        asCBuilder Builder(Input.Sources,Input.Options);
        const bool Built=Builder.RunThrough();
        ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));
        // Do not execute an owned-field copy until the source type exposes an
        // actual copy operation. Raw copying FString storage would be unsafe.
        asCObjectType* Payload=nullptr;
        for(auto* Type:Builder.GetDefinitions()->GetTypes())
            if(Type->name=="Payload"&&(Type->flags&asOBJ_VALUE)) Payload=static_cast<asCObjectType*>(Type);
        ASSERT_THAT(IsNotNull(Payload));
        asCScriptFunction* Copy=nullptr;
        for(asUINT Index=0;Index<Payload->metadataBehaviours.GetLength();++Index)
        {
            const auto& Entry=Payload->metadataBehaviours[Index];
            if(Entry.kind==asBEHAVE_CONSTRUCT&&Entry.function&&Entry.function->GetParamCount()==1
                &&Entry.function->parameterTypes[0].GetTypeInfo()==Payload) Copy=Entry.function;
        }
        ASSERT_THAT(IsNotNull(Copy,TEXT("Source value types must expose a real copy constructor before owned copies can execute.")));
        auto Emitted=EmitFromSession(Builder);
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));
        auto* Run=FindSourceFunction(Builder,"Run"); ASSERT_THAT(IsNotNull(Run));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Engine.Ptr->InjectDefinitions(*Host.Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));
        ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
        auto* Context=Engine.Ptr->CreateContext(); ASSERT_THAT(IsNotNull(Context));
        ON_SCOPE_EXIT { Context->Release(); };
        ASSERT_THAT(AreEqual(0,Context->Prepare(Run)));
        Payload->AddRef(); const int TypeReferencesBefore=Payload->Release();
        const int32 Status=Context->Execute();
        ASSERT_THAT(AreEqual(ExpectException?asEXECUTION_EXCEPTION:asEXECUTION_FINISHED,Status,
            Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("")));
        if(ExpectException) { ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("copy-field-failed")))); }
        else { ASSERT_THAT(AreEqual(Expected,static_cast<int32>(Context->GetReturnDWord()))); }
        Context->Unprepare();
        if(ReadOnlyParameters)
        {
            Payload->AddRef(); const int TypeReferencesAfter=Payload->Release();
            ASSERT_THAT(AreEqual(TypeReferencesBefore,TypeReferencesAfter,TEXT("Returned values must balance their type cleanup leases.")));
        }
        ASSERT_THAT(AreEqual(0,Counters.Alive,TEXT("Every completed native member must be destroyed, including copies made before a later field fails.")));
        ASSERT_THAT(AreEqual(Counters.Defaults+Counters.Copies,Counters.Destroyed));
    }
public:
    void CheckTaggedNativeValues(bool Shutdown)
    {
        FValueFieldCounters Counters; GValueFields=&Counters; ON_SCOPE_EXIT { GValueFields=nullptr; };
        FValueFieldHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
        FSourceExecutionInput Input(TEXT("struct Payload { OwnedField Item; }"),Host.Fixture.Context,Host.Graph.Get());
        Input.Options.TagSourceValueStorage=true;
        asCBuilder Builder(Input.Sources,Input.Options); const bool Built=Builder.RunThrough();
        ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));
        asCObjectType* Payload=nullptr;
        for(auto* Type:Builder.GetDefinitions()->GetTypes())
            if(Type->name=="Payload"&&(Type->flags&asOBJ_VALUE)) Payload=static_cast<asCObjectType*>(Type);
        ASSERT_THAT(IsNotNull(Payload));
        ASSERT_THAT(IsTrue(Builder.GetDefinitions()->HasValueTypeTag(*Payload)));
        ASSERT_THAT(AreEqual(int32(sizeof(asSValueTypeTag)),Payload->basePropertyOffset));
        ASSERT_THAT(AreEqual(int32(sizeof(asSValueTypeTag)),Payload->properties[0]->byteOffset));
        auto Emitted=EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,Engine.Ptr->InjectDefinitions(*Host.Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        const asSStableKey PayloadKey=Payload->GetStableKey();
        const int32 FieldOffset=Payload->properties[0]->byteOffset;
        auto* CleanupEngine=Engine.Ptr; bool ManualPin=false;
        ON_SCOPE_EXIT { if(ManualPin) CleanupEngine->Release(); };
        asCExecutableSnapshot* Snapshot=nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));
        ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
        asCScriptFunction* Default=nullptr;
        for(asUINT Index=0;Index<Payload->metadataBehaviours.GetLength();++Index)
        { const auto& B=Payload->metadataBehaviours[Index]; if(B.kind==asBEHAVE_CONSTRUCT&&B.function&&B.function->GetParamCount()==0) Default=B.function; }
        ASSERT_THAT(IsNotNull(Default));
        auto* Context=Engine.Ptr->CreateContext(); ASSERT_THAT(IsNotNull(Context)); ON_SCOPE_EXIT { if(Context) Context->Release(); };
        void* A=FMemory::Malloc(Payload->size,Payload->alignment); void* B=FMemory::Malloc(Payload->size,Payload->alignment);
        bool AliveA=false,AliveB=false;
        ON_SCOPE_EXIT {
            // Emergency cleanup keeps a failed proof from leaking FString buffers.
            if(AliveB) reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(B)+FieldOffset)->~FOwnedValueField();
            if(AliveA) reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(A)+FieldOffset)->~FOwnedValueField();
            FMemory::Free(B); FMemory::Free(A);
        };
        FMemory::Memzero(A,Payload->size); FMemory::Memzero(B,Payload->size);
        ASSERT_THAT(AreEqual(0,Context->Prepare(Default))); ASSERT_THAT(AreEqual(0,Context->SetObject(A)));
        const int32 Status=Context->Execute(); AliveA=Status==asEXECUTION_FINISHED;
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Status));
        ASSERT_THAT(IsTrue(asValueTypeFromTag(A)==Payload));
        auto* FieldA=reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(A)+Payload->properties[0]->byteOffset);
        FieldA->Number=12; FieldA->Text=TEXT("independent-owned-source");
        AliveB=asCopyConstructValue(*Engine.Ptr,B,A,*Payload); ASSERT_THAT(IsTrue(AliveB));
        ASSERT_THAT(IsTrue(asValueTypeFromTag(B)==Payload));
        auto* FieldB=reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(B)+Payload->properties[0]->byteOffset);
        FieldA->Text=FString::ChrN(512,TCHAR('Z'));
        ASSERT_THAT(AreEqual(FString(TEXT("independent-owned-source")),FieldB->Text));
        ASSERT_THAT(AreEqual(12,FieldB->Number));
        if(Shutdown)
        {
            Context->Unprepare(); Context->Release(); Context=nullptr;
            Snapshot->Release(); Snapshot=nullptr;
            CleanupEngine->AddRef(); ManualPin=true;
            Engine.Ptr=nullptr; CleanupEngine->ShutDownAndRelease();
            ASSERT_THAT(IsTrue(CleanupEngine->IsVmRetirementRequested()));
            // Query the still-pinned engine before touching metadata: an absent
            // value lease must fail safely rather than dereference retired storage.
            ASSERT_THAT(IsTrue(CleanupEngine->FindType(PayloadKey)==Payload,
                TEXT("Live source values must preserve their cleanup metadata until destruction.")));
        }
        int32 Before=Counters.Destroyed;
        asVmInvokeDestruct(B,Payload,CleanupEngine); AliveB=Counters.Destroyed==Before;
        Before=Counters.Destroyed;
        asVmInvokeDestruct(A,Payload,CleanupEngine); AliveA=Counters.Destroyed==Before;
        ASSERT_THAT(AreEqual(0,Counters.Alive)); ASSERT_THAT(AreEqual(2,Counters.Destroyed));
    }

    void CheckCompactCallableValueOwnership(bool Assignment)
    {
        FSourceExecutionInput Input(TEXT("DECLARE_DELEGATE(FCallback); struct Payload { FCallback Action; } void Target() {} void Other() {}"));
        asCBuilder Builder(Input.Sources,Input.Options);
        const bool Built=Builder.RunThrough(); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(Builder)));
        asCObjectType* Payload=nullptr;
        for(auto* Type:Builder.GetDefinitions()->GetTypes())
            if(Type->name=="Payload") Payload=static_cast<asCObjectType*>(Type);
        ASSERT_THAT(IsNotNull(Payload)); ASSERT_THAT(AreEqual(asUINT(1),Payload->properties.GetLength()));
        const auto* Action=Payload->properties[0]; ASSERT_THAT(IsTrue(Action->type.IsCallableType()));
        ASSERT_THAT(IsTrue(static_cast<asCCallableType*>(Action->type.GetTypeInfo())->GetStorageKind()==asECallableStorage::Compact));
        auto* Target=FindSourceFunction(Builder,"Target"); auto* Other=FindSourceFunction(Builder,"Other");
        ASSERT_THAT(IsNotNull(Target)); ASSERT_THAT(IsNotNull(Other));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        const int32 TargetBefore=Target->externalRefCount.get(),OtherBefore=Other->externalRefCount.get();
        void* A=FMemory::Malloc(Payload->size,Payload->alignment); void* B=FMemory::Malloc(Payload->size,Payload->alignment);
        FMemory::Memzero(A,Payload->size); FMemory::Memzero(B,Payload->size);
        ON_SCOPE_EXIT {
            // Preserve process hygiene even when the pre-fix ownership assertions fail.
            while(int32(Target->externalRefCount.get())>TargetBefore) Target->Release();
            while(int32(Other->externalRefCount.get())>OtherBefore) Other->Release();
            FMemory::Free(B); FMemory::Free(A);
        };
        auto& ActionA=*reinterpret_cast<asCScriptFunction**>(static_cast<uint8*>(A)+Action->byteOffset);
        auto& ActionB=*reinterpret_cast<asCScriptFunction**>(static_cast<uint8*>(B)+Action->byteOffset);
        Target->AddRef(); ActionA=Target;
        if(Assignment)
        {
            Other->AddRef(); ActionB=Other;
            ASSERT_THAT(IsTrue(asAssignValue(*Engine.Ptr,B,A,*Payload)));
            ASSERT_THAT(AreEqual(OtherBefore,int32(Other->externalRefCount.get())));
            ASSERT_THAT(IsTrue(asAssignValue(*Engine.Ptr,B,B,*Payload)));
        }
        else { ASSERT_THAT(IsTrue(asCopyConstructValue(*Engine.Ptr,B,A,*Payload))); }
        ASSERT_THAT(IsTrue(ActionB==Target));
        ASSERT_THAT(AreEqual(TargetBefore+2,int32(Target->externalRefCount.get())));
        asVmInvokeDestruct(B,Payload,Engine.Ptr);
        ASSERT_THAT(IsNull(ActionB));
        ASSERT_THAT(AreEqual(TargetBefore+1,int32(Target->externalRefCount.get())));
        asVmInvokeDestruct(A,Payload,Engine.Ptr);
        ASSERT_THAT(IsNull(ActionA));
        ASSERT_THAT(AreEqual(TargetBefore,int32(Target->externalRefCount.get())));
    }
    TEST_METHOD(CompactCallableFieldCopiesReleaseFunctionOwnership) { CheckCompactCallableValueOwnership(false); }
    TEST_METHOD(CompactCallableFieldAssignmentBalancesReplacingAndSelfAssignment) { CheckCompactCallableValueOwnership(true); }

    TEST_METHOD(TaggedDefaultAndCopyKeepTypeIdentityAndIndependentFields) { CheckTaggedNativeValues(false); }
    TEST_METHOD(TaggedValuesRetainCleanupAfterShutdown) { CheckTaggedNativeValues(true); }
    TEST_METHOD(TaggedValuesKeepCopyFailureOwnershipBalanced)
    {
        FValueFieldCounters Counters; Counters.FailCopy=2;
        CheckSource(TEXT("struct Payload { OwnedField First; OwnedField Second; } int Run() { Payload A; Payload B=A; return 1; }"),0,Counters,true,true);
        ASSERT_THAT(AreEqual(2,Counters.CopyAttempts)); ASSERT_THAT(AreEqual(1,Counters.Copies)); ASSERT_THAT(AreEqual(3,Counters.Destroyed));
    }
    TEST_METHOD(TaggedEmptyValuesHaveNativeIdentityStorage)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT("struct Payload {} int Run() { Payload A; Payload B=A; return 1; }"),1,Counters,false,true);
    }
    TEST_METHOD(ScalarStructCopiesAndAssignmentsHaveIndependentStorage)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT("struct Payload { int Number=7; } int Run() { Payload A; A.Number=41; Payload B=A; B.Number=52; Payload C; C=B; C=C; return A.Number*10000+B.Number*100+C.Number; }"),415252,Counters);
    }
    TEST_METHOD(OwnedNativeFieldsCopyDeeplyAndSurviveSelfAssignment)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT("struct Payload { OwnedField Item; } int Run() { int Result; { Payload A; A.Item.Set(41); Payload B=A; B.Item.Set(52); Payload C; C=B; C=C; Result=A.Item.Read()*10000+B.Item.Read()*100+C.Item.Read(); } return Result; }"),415252,Counters);
        ASSERT_THAT(IsTrue(Counters.Copies>=1)); ASSERT_THAT(AreEqual(2,Counters.Defaults));
    }
    TEST_METHOD(FailedLaterFieldCopyDestroysCompletedEarlierFieldsOnce)
    {
        FValueFieldCounters Counters; Counters.FailCopy=2;
        CheckSource(TEXT("struct Payload { OwnedField First; OwnedField Second; } int Run() { Payload A; Payload B=A; return 1; }"),0,Counters,true);
        ASSERT_THAT(AreEqual(2,Counters.Defaults)); ASSERT_THAT(AreEqual(2,Counters.CopyAttempts));
        ASSERT_THAT(AreEqual(1,Counters.Copies)); ASSERT_THAT(AreEqual(3,Counters.Destroyed));
    }
    TEST_METHOD(CopiedHandleFieldsRetainTheTargetUntilTheLastOwnerLeaves)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT("int Released; class Leaf { int Number=5; ~Leaf() { Released+=1; } } struct Payload { Leaf@ Held; } int Run() { int State; { Payload A; A.Held=Leaf(); { Payload B=A; A.Held=nullptr; State=B.Held.Number*100+Released*10; } State+=Released; } return State; }"),501,Counters);
    }
    TEST_METHOD(ReturnedOwnedNativeFieldsCopyIndependentlyAndBalanceCleanupLeases)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT(R"AS(
struct Payload { OwnedField Item; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Original.Item.Set(9); Payload Result=Copy(Original); Original.Item.Set(3); return Result.Item.Read()*100+Original.Item.Read(); }
)AS"),903,Counters,false,true,true);
        ASSERT_THAT(IsTrue(Counters.Copies>=1));
        ASSERT_THAT(AreEqual(1,Counters.Defaults));
    }
    TEST_METHOD(ReturnedValueHandleFieldsRetainTheirTargetUntilTheFinalCopyLeaves)
    {
        FValueFieldCounters Counters;
        CheckSource(TEXT(R"AS(
int Released;
class Leaf { int Number=5; ~Leaf() { Released+=1; } }
struct Payload { OwnedField Item; Leaf@ Held; }
Payload Copy(Payload Value) { return Value; }
int Run() { int State; { Payload Original; Original.Held=Leaf(); { Payload Result=Copy(Original); Original.Held=nullptr; State=Result.Held.Number*100+Released*10; } State+=Released; } return State; }
)AS"),501,Counters,false,true,true);
        ASSERT_THAT(IsTrue(Counters.Copies>=1));
        ASSERT_THAT(AreEqual(1,Counters.Defaults));
    }
    TEST_METHOD(FailedReturnValueCopyDestroysCompletedMembersAndBalancesTypeLeases)
    {
        FValueFieldCounters Counters; Counters.FailCopy=2;
        CheckSource(TEXT(R"AS(
struct Payload { OwnedField First; OwnedField Second; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Payload Result=Copy(Original); return 1; }
)AS"),0,Counters,true,true,true);
        ASSERT_THAT(AreEqual(2,Counters.Defaults)); ASSERT_THAT(AreEqual(2,Counters.CopyAttempts));
        ASSERT_THAT(AreEqual(1,Counters.Copies)); ASSERT_THAT(AreEqual(3,Counters.Destroyed));
    }

};
#endif
