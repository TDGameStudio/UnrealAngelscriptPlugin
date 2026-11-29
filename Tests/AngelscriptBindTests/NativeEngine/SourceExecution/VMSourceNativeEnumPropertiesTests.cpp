#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_property.h"
#include "as_bytecode_verifier.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    namespace ENativeStorageProbe { enum Type : int32 { First=1, Second=7 }; }
    struct FAlignedEnumProbe
    {
        TEnumAsByte<ENativeStorageProbe::Type> Byte=ENativeStorageProbe::First;
        uint8 AfterA=0x61,AfterB=0x52,AfterC=0x43;
        ENativeStorageProbe::Type Full=ENativeStorageProbe::First;
    };
    struct FUnalignedEnumProbe
    {
        uint8 Before=0x99;
        TEnumAsByte<ENativeStorageProbe::Type> Byte=ENativeStorageProbe::First;
        uint8 AfterA=0x52,AfterB=0x43;
        ENativeStorageProbe::Type Full=ENativeStorageProbe::First;
    };
    static_assert(sizeof(TEnumAsByte<ENativeStorageProbe::Type>)==1);
    static_assert(sizeof(ENativeStorageProbe::Type)==4);
    FAlignedEnumProbe GAlignedEnumProbe;
    FUnalignedEnumProbe GUnalignedEnumProbe;
    bool GUseUnalignedEnumProbe=false;
    void EnumStorageTypes(FAngelscriptBinds& Binds)
    {
        auto Enum=Binds.EnumForTarget("ENativeStorageProbe");
        Enum["First"]=ENativeStorageProbe::First; Enum["Second"]=ENativeStorageProbe::Second;
        FBindFlags Flags; Flags.bPOD=true;
        Flags.Alignment=alignof(FAlignedEnumProbe);
        if (GUseUnalignedEnumProbe) Binds.ValueClassForTarget<FUnalignedEnumProbe>("NativeEnumProbe",Flags);
        else Binds.ValueClassForTarget<FAlignedEnumProbe>("NativeEnumProbe",Flags);
    }
    void EnumStorageFields(FAngelscriptBinds& Binds)
    {
        auto Probe=Binds.ExistingClassForTarget("NativeEnumProbe");
        if (GUseUnalignedEnumProbe)
        {
            Probe.Property("ENativeStorageProbe Byte",&FUnalignedEnumProbe::Byte);
            Probe.Property("ENativeStorageProbe Full",&FUnalignedEnumProbe::Full);
            Binds.BindGlobalVariableForTarget("NativeEnumProbe Probe",&GUnalignedEnumProbe);
        }
        else
        {
            Probe.Property("ENativeStorageProbe Byte",&FAlignedEnumProbe::Byte);
            Probe.Property("ENativeStorageProbe Full",&FAlignedEnumProbe::Full);
            Binds.BindGlobalVariableForTarget("NativeEnumProbe Probe",&GAlignedEnumProbe);
        }
    }
    FAngelscriptBindRecord EnumStorageRecord(FName Name,EAngelscriptBindPhase Phase,FAngelscriptBindCallback Callback)
    {
        FAngelscriptBindRecord R; R.OwnerModule=TEXT("AngelscriptTest"); R.BindName=Name;
        R.Phase=Phase; R.SourceFile="VMSourceNativeEnumPropertiesTests.cpp"; R.SourceLine=1; R.Callback=Callback; return R;
    }
    struct FEnumStorageFixture
    {
        UE::Angelscript::Private::FAngelscriptBindCollection Collection;
        asCDefinitionGraphLease Host;
        FNativeEngineOwner Engine;
        TUniquePtr<FSourceExecutionInput> Input;
        TUniquePtr<asCBuilder> Builder;
        asCScriptFunction* Read=nullptr;
        asCScriptFunction* Write=nullptr;
        asCExecutableSnapshot* Snapshot=nullptr;
        FString Error;
        ~FEnumStorageFixture() { if(Snapshot)Snapshot->Release(); }
        bool Initialize(bool Unaligned,bool RoundTrip)
        {
            GAlignedEnumProbe=FAlignedEnumProbe(); GUnalignedEnumProbe=FUnalignedEnumProbe();
            TGuardValue<bool> Guard(GUseUnalignedEnumProbe,Unaligned);
            if(!Collection.Append(EnumStorageRecord(TEXT("NativeEnumProbe.Types"),EAngelscriptBindPhase::TypeDeclarations,&EnumStorageTypes),Error)
                ||!Collection.Append(EnumStorageRecord(TEXT("NativeEnumProbe.Fields"),EAngelscriptBindPhase::ExplicitBindings,&EnumStorageFields),Error)
                ||!Collection.Finalize(Error)||!Collection.ExecuteToHost(Error))return false;
            Host=Collection.RetainHostGraph();
            if(!Host)return false;
            auto ContextConst=Host->GetIdentityContext();
            TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext,ESPMode::ThreadSafe> Context(ContextConst,const_cast<AS_NAMESPACE_QUALIFIER asCTypeContext*>(ContextConst.Get()));
            const FString Source=TEXT("int Read() { return int(Probe.Byte); } int Write() { Probe.Full = ENativeStorageProbe::Second; Probe.Byte = ENativeStorageProbe::Second; return int(Probe.Byte) + int(Probe.Full); }");
            Input=MakeUnique<FSourceExecutionInput>(Source,Context,Host.Get());
            Builder=MakeUnique<asCBuilder>(Input->Sources,Input->Options);
            if(!Builder->RunThrough()){Error=DescribeBuilderFailure(*Builder);return false;}
            Read=FindSourceFunction(*Builder,"Read"); Write=FindSourceFunction(*Builder,"Write");
            FSessionEmission Emitted=EmitFromSession(*Builder);
            Error=FString::Printf(TEXT("emission=%d"),int32(Emitted.Status));
            if(!Read||!Write||!Emitted.Image||Emitted.Status!=asEByteCodeImageStatus::Succeeded)return false;
            TUniquePtr<asCByteCodeImage> Image=MoveTemp(Emitted.Image);
            const auto Verify=asCByteCodeVerifier::VerifyWithFault(*Image);
            if(Verify.Status!=asEByteCodeVerifyStatus::Succeeded)
            {
                const auto* Body=Image->Functions.FindByPredicate([&](const asSByteCodeFunctionBody& B){return B.FunctionKey==Verify.FunctionKey;});
                const auto* Instruction=Body&&Body->Instructions.IsValidIndex(Verify.InstructionIndex)?&Body->Instructions[Verify.InstructionIndex]:nullptr;
                Error=FString::Printf(TEXT("verify=%d instruction=%d operand=%d opcode=%d frame=%u params=%u"),int32(Verify.Status),Verify.InstructionIndex,Verify.OperandIndex,Instruction?int32(Instruction->Opcode):-1,Body?Body->FrameSize:0,Body?Body->ParameterSize:0);
                if(Instruction)for(const auto& Operand:Instruction->Operands)Error+=FString::Printf(TEXT(" [kind=%d imm=%lld slot=%u]"),int32(Operand.Kind),int64(Operand.Immediate),Operand.Slot);
                return false;
            }
            if(RoundTrip)
            {
                TArray<uint8> Bytes;TUniquePtr<asCByteCodeImage> Decoded;
                const auto Encoded=asCByteCodeImageCodec::Encode(*Image,Bytes);
                if(Encoded!=asEByteCodeImageStatus::Succeeded){Error=FString::Printf(TEXT("encode=%d"),int32(Encoded));return false;}
                const auto DecodedStatus=asCByteCodeImageCodec::Decode(Bytes,Decoded);
                if(DecodedStatus!=asEByteCodeImageStatus::Succeeded||!Decoded){Error=FString::Printf(TEXT("decode=%d"),int32(DecodedStatus));return false;}
                Image=MoveTemp(Decoded);
            }
            const auto Injected=Engine.Ptr->InjectDefinitions(*Host);
            if(Injected!=asERegistrationResult::Succeeded){Error=FString::Printf(TEXT("inject=%d"),int32(Injected));return false;}
            const auto Registered=RegisterCompiledDefinitions(*Engine.Ptr,*Builder);
            if(Registered!=asERegistrationResult::Succeeded){Error=FString::Printf(TEXT("register=%d"),int32(Registered));return false;}
            for(const asCGlobalProperty* Global:Host->GetGlobals())
            {
                const auto Bound=Engine.Ptr->BindGlobalStorage(Global->GetStableKey(),Global->GetRegisteredAddress());
                if(Bound!=asEByteCodeLinkStatus::Succeeded){Error=FString::Printf(TEXT("bind-global=%d"),int32(Bound));return false;}
            }
            const auto Linked=asLinkByteCodeImage(*Engine.Ptr,*Image,Snapshot);
            Error=FString::Printf(TEXT("link=%d"),int32(Linked));
            return Linked==asEByteCodeLinkStatus::Succeeded;
        }
        bool Execute(FAutomationTestBase& Test,asCScriptFunction* Function,int32& Result)
        {
            asIScriptContext* Context=Engine.Ptr->CreateContext();
            if(!Test.TestNotNull(TEXT("Native enum property context"),Context))return false;
            const bool Prepared=Context->Prepare(Function)==asSUCCESS;
            const int32 State=Prepared?Context->Execute():asEXECUTION_ERROR;
            const FString Exception=UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"");
            Result=int32(Context->GetReturnDWord());Context->Release();
            return Test.TestEqual(*Exception,State,int32(asEXECUTION_FINISHED));
        }
    };
    void CheckNativeEnumStorage(FAutomationTestBase& Test,bool Unaligned,bool RoundTrip)
    {
        FEnumStorageFixture F;
        const bool Initialized=F.Initialize(Unaligned,RoundTrip);
        if(!Test.TestTrue(*F.Error,Initialized))return;
        asCTypeInfo* Enum=F.Host->FindType("ENativeStorageProbe");
        bool Passed=Test.TestNotNull(TEXT("Canonical public enum"),Enum);
        if(Enum)Passed=Test.TestEqual(TEXT("Canonical enum remains four bytes"),Enum->size,4)&&Passed;
        int32 Read=0,Written=0;
        Passed=F.Execute(Test,F.Read,Read)&&Passed;
        Passed=Test.TestEqual(TEXT("Byte enum read excludes adjacent bytes"),Read,1)&&Passed;
        Passed=F.Execute(Test,F.Write,Written)&&Passed;
        Passed=Test.TestEqual(TEXT("Byte and full enum writes return canonical values"),Written,14)&&Passed;
        if(Unaligned)
        {
            Passed=Test.TestEqual(TEXT("Unaligned byte enum assigned"),uint8(GUnalignedEnumProbe.Byte.GetValue()),uint8(7))&&Passed;
            Passed=Test.TestEqual(TEXT("Leading neighbor preserved"),GUnalignedEnumProbe.Before,uint8(0x99))&&Passed;
            Passed=Test.TestEqual(TEXT("First unaligned trailing neighbor preserved"),GUnalignedEnumProbe.AfterA,uint8(0x52))&&Passed;
            Passed=Test.TestEqual(TEXT("Second unaligned trailing neighbor preserved"),GUnalignedEnumProbe.AfterB,uint8(0x43))&&Passed;
            Passed=Test.TestEqual(TEXT("Full-width enum assigned independently"),int32(GUnalignedEnumProbe.Full),7)&&Passed;
        }
        else
        {
            Passed=Test.TestEqual(TEXT("Byte enum assigned"),uint8(GAlignedEnumProbe.Byte.GetValue()),uint8(7))&&Passed;
            Passed=Test.TestEqual(TEXT("First trailing neighbor preserved"),GAlignedEnumProbe.AfterA,uint8(0x61))&&Passed;
            Passed=Test.TestEqual(TEXT("Second trailing neighbor preserved"),GAlignedEnumProbe.AfterB,uint8(0x52))&&Passed;
            Passed=Test.TestEqual(TEXT("Third trailing neighbor preserved"),GAlignedEnumProbe.AfterC,uint8(0x43))&&Passed;
            Passed=Test.TestEqual(TEXT("Full-width enum assigned independently"),int32(GAlignedEnumProbe.Full),7)&&Passed;
        }
        if(Passed)Test.AddInfo(FString::Printf(TEXT("Native enum storage: canonical4=1 physical1=1 adjacentBytesPreserved=1 fullWidthMemberIndependent=1 unaligned=%d serialized=%d"),Unaligned?1:0,RoundTrip?1:0));
    }
}
struct FBindFixture_VMSourceNativeEnumPropertiesTests_VMSourceNativeEnumProperties_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ByteEnumReadsAndWritesPreserveAdjacentNativeFields() { CheckNativeEnumStorage(*TestRunner,false,false); }
    void UnalignedByteEnumKeepsCanonicalPublicType() { CheckNativeEnumStorage(*TestRunner,true,false); }
    void SerializedByteEnumOperationsKeepNativeStorageWidth() { CheckNativeEnumStorage(*TestRunner,false,true); }
};

TEST_CASE("AngelscriptBind.NativeEngine.VMSourceNativeEnumProperties.ByteEnumReadsAndWritesPreserveAdjacentNativeFields", "[NativeEngine][VMSourceNativeEnumProperties]")
{
	FBindFixture_VMSourceNativeEnumPropertiesTests_VMSourceNativeEnumProperties_0 FixtureInstance;
	FixtureInstance.ByteEnumReadsAndWritesPreserveAdjacentNativeFields();
}
TEST_CASE("AngelscriptBind.NativeEngine.VMSourceNativeEnumProperties.UnalignedByteEnumKeepsCanonicalPublicType", "[NativeEngine][VMSourceNativeEnumProperties]")
{
	FBindFixture_VMSourceNativeEnumPropertiesTests_VMSourceNativeEnumProperties_0 FixtureInstance;
	FixtureInstance.UnalignedByteEnumKeepsCanonicalPublicType();
}
TEST_CASE("AngelscriptBind.NativeEngine.VMSourceNativeEnumProperties.SerializedByteEnumOperationsKeepNativeStorageWidth", "[NativeEngine][VMSourceNativeEnumProperties]")
{
	FBindFixture_VMSourceNativeEnumPropertiesTests_VMSourceNativeEnumProperties_0 FixtureInstance;
	FixtureInstance.SerializedByteEnumOperationsKeepNativeStorageWidth();
}

#endif
