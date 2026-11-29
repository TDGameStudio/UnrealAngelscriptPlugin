#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "as_value_operations.h"
#include "as_vm_object.h"
#include "as_property.h"
#include "Misc/ScopeExit.h"


namespace VMSourceValueTypesFileHelpers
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

namespace VMSourceValueTypesTestHelpers
{
using namespace VMSourceValueTypesFileHelpers;

void CheckSource(const FString& Source,int32 Expected,FValueFieldCounters& Counters,bool ExpectException=false,bool Tagged=false,bool ReadOnlyParameters=false)
{
    GValueFields=&Counters; ON_SCOPE_EXIT { GValueFields=nullptr; };
    FValueFieldHost Host; CHECK(Host.Initialize());
    FSourceExecutionInput Input(Source,Host.Fixture.Context,Host.Graph.Get());
    Input.Options.TagSourceValueStorage=Tagged;
    Input.Options.ReadOnlyValueParameters=ReadOnlyParameters;
    asCBuilder Builder(Input.Sources,Input.Options);
    const bool Built=Builder.RunThrough();
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
    // Do not execute an owned-field copy until the source type exposes an
    // actual copy operation. Raw copying FString storage would be unsafe.
    asCObjectType* Payload=nullptr;
    for(auto* Type:Builder.GetDefinitions()->GetTypes())
        if(Type->name=="Payload"&&(Type->flags&asOBJ_VALUE)) Payload=static_cast<asCObjectType*>(Type);
    REQUIRE(Payload != nullptr);
    asCScriptFunction* Copy=nullptr;
    for(asUINT Index=0;Index<Payload->metadataBehaviours.GetLength();++Index)
    {
        const auto& Entry=Payload->metadataBehaviours[Index];
        if(Entry.kind==asBEHAVE_CONSTRUCT&&Entry.function&&Entry.function->GetParamCount()==1
            &&Entry.function->parameterTypes[0].GetTypeInfo()==Payload) Copy=Entry.function;
    }
    { INFO(TCHAR_TO_UTF8(TEXT("Source value types must expose a real copy constructor before owned copies can execute."))); REQUIRE(Copy != nullptr); }
    auto Emitted=EmitFromSession(Builder);
    CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
    auto* Run=FindSourceFunction(Builder,"Run"); REQUIRE(Run != nullptr);
    FNativeEngineOwner Engine;
    CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);
    ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
    auto* Context=Engine.Ptr->CreateContext(); REQUIRE(Context != nullptr);
    ON_SCOPE_EXIT { Context->Release(); };
    CHECK(Context->Prepare(Run) == 0);
    Payload->AddRef(); const int TypeReferencesBefore=Payload->Release();
    const int32 Status=Context->Execute();
    { INFO(TCHAR_TO_UTF8(Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT(""))); CHECK(Status == (ExpectException?asEXECUTION_EXCEPTION:asEXECUTION_FINISHED)); }
    if(ExpectException) { CHECK(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("copy-field-failed"))); }
    else { CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected); }
    Context->Unprepare();
    if(ReadOnlyParameters)
    {
        Payload->AddRef(); const int TypeReferencesAfter=Payload->Release();
        { INFO(TCHAR_TO_UTF8(TEXT("Returned values must balance their type cleanup leases."))); CHECK(TypeReferencesAfter == TypeReferencesBefore); }
    }
    { INFO(TCHAR_TO_UTF8(TEXT("Every completed native member must be destroyed, including copies made before a later field fails."))); CHECK(Counters.Alive == 0); }
    CHECK(Counters.Destroyed == Counters.Defaults+Counters.Copies);
}
void CheckTaggedNativeValues(bool Shutdown)
{
    FValueFieldCounters Counters; GValueFields=&Counters; ON_SCOPE_EXIT { GValueFields=nullptr; };
    FValueFieldHost Host; CHECK(Host.Initialize());
    FSourceExecutionInput Input(TEXT("struct Payload { OwnedField Item; }"),Host.Fixture.Context,Host.Graph.Get());
    Input.Options.TagSourceValueStorage=true;
    asCBuilder Builder(Input.Sources,Input.Options); const bool Built=Builder.RunThrough();
    { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
    asCObjectType* Payload=nullptr;
    for(auto* Type:Builder.GetDefinitions()->GetTypes())
        if(Type->name=="Payload"&&(Type->flags&asOBJ_VALUE)) Payload=static_cast<asCObjectType*>(Type);
    REQUIRE(Payload != nullptr);
    CHECK(Builder.GetDefinitions()->HasValueTypeTag(*Payload));
    CHECK(Payload->basePropertyOffset == int32(sizeof(asSValueTypeTag)));
    CHECK(Payload->properties[0]->byteOffset == int32(sizeof(asSValueTypeTag)));
    auto Emitted=EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
    FNativeEngineOwner Engine;
    CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    const asSStableKey PayloadKey=Payload->GetStableKey();
    const int32 FieldOffset=Payload->properties[0]->byteOffset;
    auto* CleanupEngine=Engine.Ptr; bool ManualPin=false;
    ON_SCOPE_EXIT { if(ManualPin) CleanupEngine->Release(); };
    asCExecutableSnapshot* Snapshot=nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);
    ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
    asCScriptFunction* Default=nullptr;
    for(asUINT Index=0;Index<Payload->metadataBehaviours.GetLength();++Index)
    { const auto& B=Payload->metadataBehaviours[Index]; if(B.kind==asBEHAVE_CONSTRUCT&&B.function&&B.function->GetParamCount()==0) Default=B.function; }
    REQUIRE(Default != nullptr);
    auto* Context=Engine.Ptr->CreateContext(); REQUIRE(Context != nullptr); ON_SCOPE_EXIT { if(Context) Context->Release(); };
    void* A=FMemory::Malloc(Payload->size,Payload->alignment); void* B=FMemory::Malloc(Payload->size,Payload->alignment);
    bool AliveA=false,AliveB=false;
    ON_SCOPE_EXIT {
        // Emergency cleanup keeps a failed proof from leaking FString buffers.
        if(AliveB) reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(B)+FieldOffset)->~FOwnedValueField();
        if(AliveA) reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(A)+FieldOffset)->~FOwnedValueField();
        FMemory::Free(B); FMemory::Free(A);
    };
    FMemory::Memzero(A,Payload->size); FMemory::Memzero(B,Payload->size);
    CHECK(Context->Prepare(Default) == 0); CHECK(Context->SetObject(A) == 0);
    const int32 Status=Context->Execute(); AliveA=Status==asEXECUTION_FINISHED;
    CHECK(Status == asEXECUTION_FINISHED);
    CHECK(asValueTypeFromTag(A)==Payload);
    auto* FieldA=reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(A)+Payload->properties[0]->byteOffset);
    FieldA->Number=12; FieldA->Text=TEXT("independent-owned-source");
    AliveB=asCopyConstructValue(*Engine.Ptr,B,A,*Payload); CHECK(AliveB);
    CHECK(asValueTypeFromTag(B)==Payload);
    auto* FieldB=reinterpret_cast<FOwnedValueField*>(static_cast<uint8*>(B)+Payload->properties[0]->byteOffset);
    FieldA->Text=FString::ChrN(512,TCHAR('Z'));
    CHECK(FieldB->Text == FString(TEXT("independent-owned-source")));
    CHECK(FieldB->Number == 12);
    if(Shutdown)
    {
        Context->Unprepare(); Context->Release(); Context=nullptr;
        Snapshot->Release(); Snapshot=nullptr;
        CleanupEngine->AddRef(); ManualPin=true;
        Engine.Ptr=nullptr; CleanupEngine->ShutDownAndRelease();
        CHECK(CleanupEngine->IsVmRetirementRequested());
        // Query the still-pinned engine before touching metadata: an absent
        // value lease must fail safely rather than dereference retired storage.
        { INFO(TCHAR_TO_UTF8(TEXT("Live source values must preserve their cleanup metadata until destruction."))); CHECK(CleanupEngine->FindType(PayloadKey)==Payload); }
    }
    int32 Before=Counters.Destroyed;
    asVmInvokeDestruct(B,Payload,CleanupEngine); AliveB=Counters.Destroyed==Before;
    Before=Counters.Destroyed;
    asVmInvokeDestruct(A,Payload,CleanupEngine); AliveA=Counters.Destroyed==Before;
    CHECK(Counters.Alive == 0); CHECK(Counters.Destroyed == 2);
}

void CheckCompactCallableValueOwnership(bool Assignment)
{
    FSourceExecutionInput Input(TEXT("DECLARE_DELEGATE(FCallback); struct Payload { FCallback Action; } void Target() {} void Other() {}"));
    asCBuilder Builder(Input.Sources,Input.Options);
    const bool Built=Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
    asCObjectType* Payload=nullptr;
    for(auto* Type:Builder.GetDefinitions()->GetTypes())
        if(Type->name=="Payload") Payload=static_cast<asCObjectType*>(Type);
    REQUIRE(Payload != nullptr); CHECK(Payload->properties.GetLength() == asUINT(1));
    const auto* Action=Payload->properties[0]; CHECK(Action->type.IsCallableType());
    CHECK(static_cast<asCCallableType*>(Action->type.GetTypeInfo())->GetStorageKind()==asECallableStorage::Compact);
    auto* Target=FindSourceFunction(Builder,"Target"); auto* Other=FindSourceFunction(Builder,"Other");
    REQUIRE(Target != nullptr); REQUIRE(Other != nullptr);
    FNativeEngineOwner Engine;
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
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
        CHECK(asAssignValue(*Engine.Ptr,B,A,*Payload));
        CHECK(int32(Other->externalRefCount.get()) == OtherBefore);
        CHECK(asAssignValue(*Engine.Ptr,B,B,*Payload));
    }
    else { CHECK(asCopyConstructValue(*Engine.Ptr,B,A,*Payload)); }
    CHECK(ActionB==Target);
    CHECK(int32(Target->externalRefCount.get()) == TargetBefore+2);
    asVmInvokeDestruct(B,Payload,Engine.Ptr);
    CHECK(ActionB == nullptr);
    CHECK(int32(Target->externalRefCount.get()) == TargetBefore+1);
    asVmInvokeDestruct(A,Payload,Engine.Ptr);
    CHECK(ActionA == nullptr);
    CHECK(int32(Target->externalRefCount.get()) == TargetBefore);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.CompactCallableFieldCopiesReleaseFunctionOwnership", "[SourceExecution][VMSourceValueTypes]")
{
 CheckCompactCallableValueOwnership(false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.CompactCallableFieldAssignmentBalancesReplacingAndSelfAssignment", "[SourceExecution][VMSourceValueTypes]")
{
 CheckCompactCallableValueOwnership(true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.TaggedDefaultAndCopyKeepTypeIdentityAndIndependentFields", "[SourceExecution][VMSourceValueTypes]")
{
 CheckTaggedNativeValues(false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.TaggedValuesRetainCleanupAfterShutdown", "[SourceExecution][VMSourceValueTypes]")
{
 CheckTaggedNativeValues(true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.TaggedValuesKeepCopyFailureOwnershipBalanced", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters; Counters.FailCopy=2;
    CheckSource(TEXT("struct Payload { OwnedField First; OwnedField Second; } int Run() { Payload A; Payload B=A; return 1; }"),0,Counters,true,true);
    CHECK(Counters.CopyAttempts == 2); CHECK(Counters.Copies == 1); CHECK(Counters.Destroyed == 3);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.TaggedEmptyValuesHaveNativeIdentityStorage", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT("struct Payload {} int Run() { Payload A; Payload B=A; return 1; }"),1,Counters,false,true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.ScalarStructCopiesAndAssignmentsHaveIndependentStorage", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT("struct Payload { int Number=7; } int Run() { Payload A; A.Number=41; Payload B=A; B.Number=52; Payload C; C=B; C=C; return A.Number*10000+B.Number*100+C.Number; }"),415252,Counters);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.OwnedNativeFieldsCopyDeeplyAndSurviveSelfAssignment", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT("struct Payload { OwnedField Item; } int Run() { int Result; { Payload A; A.Item.Set(41); Payload B=A; B.Item.Set(52); Payload C; C=B; C=C; Result=A.Item.Read()*10000+B.Item.Read()*100+C.Item.Read(); } return Result; }"),415252,Counters);
    CHECK(Counters.Copies>=1); CHECK(Counters.Defaults == 2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.FailedLaterFieldCopyDestroysCompletedEarlierFieldsOnce", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters; Counters.FailCopy=2;
    CheckSource(TEXT("struct Payload { OwnedField First; OwnedField Second; } int Run() { Payload A; Payload B=A; return 1; }"),0,Counters,true);
    CHECK(Counters.Defaults == 2); CHECK(Counters.CopyAttempts == 2);
    CHECK(Counters.Copies == 1); CHECK(Counters.Destroyed == 3);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.CopiedHandleFieldsRetainTheTargetUntilTheLastOwnerLeaves", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT("int Released; class Leaf { int Number=5; ~Leaf() { Released+=1; } } struct Payload { Leaf@ Held; } int Run() { int State; { Payload A; A.Held=Leaf(); { Payload B=A; A.Held=nullptr; State=B.Held.Number*100+Released*10; } State+=Released; } return State; }"),501,Counters);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.ReturnedOwnedNativeFieldsCopyIndependentlyAndBalanceCleanupLeases", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT(R"AS(
struct Payload { OwnedField Item; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Original.Item.Set(9); Payload Result=Copy(Original); Original.Item.Set(3); return Result.Item.Read()*100+Original.Item.Read(); }
)AS"),903,Counters,false,true,true);
    CHECK(Counters.Copies>=1);
    CHECK(Counters.Defaults == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.ReturnedValueHandleFieldsRetainTheirTargetUntilTheFinalCopyLeaves", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters;
    CheckSource(TEXT(R"AS(
int Released;
class Leaf { int Number=5; ~Leaf() { Released+=1; } }
struct Payload { OwnedField Item; Leaf@ Held; }
Payload Copy(Payload Value) { return Value; }
int Run() { int State; { Payload Original; Original.Held=Leaf(); { Payload Result=Copy(Original); Original.Held=nullptr; State=Result.Held.Number*100+Released*10; } State+=Released; } return State; }
)AS"),501,Counters,false,true,true);
    CHECK(Counters.Copies>=1);
    CHECK(Counters.Defaults == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceValueTypes.FailedReturnValueCopyDestroysCompletedMembersAndBalancesTypeLeases", "[SourceExecution][VMSourceValueTypes]")
{
    FValueFieldCounters Counters; Counters.FailCopy=2;
    CheckSource(TEXT(R"AS(
struct Payload { OwnedField First; OwnedField Second; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Payload Result=Copy(Original); return 1; }
)AS"),0,Counters,true,true,true);
    CHECK(Counters.Defaults == 2); CHECK(Counters.CopyAttempts == 2);
    CHECK(Counters.Copies == 1); CHECK(Counters.Destroyed == 3);
}
}

