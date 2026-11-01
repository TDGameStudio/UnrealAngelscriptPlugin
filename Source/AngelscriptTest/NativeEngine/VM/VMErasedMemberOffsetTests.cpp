#include "CQTest.h"
#include "NativeVMTestSupport.h"
#include "FunctionCallers.h"
#include "as_datatype.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptErasedMemberOffsetTests
{
    struct FPrimary { uint64 Guard=0x1122334455667788; uint64 Padding=0; };
    struct FSecondary
    {
        int32 Value=7; int32 Calls=0;
        int32 Add(int32 Amount){++Calls;Value+=Amount;return Value;}
    };
    struct FDerived : FPrimary,FSecondary { uint64 Tail=0x7766554433221100; };
    struct FVirtualPrimary { virtual ~FVirtualPrimary()=default; uint64 Guard=0x1122334455667788; };
    struct FVirtualSecondary
    {
        virtual ~FVirtualSecondary()=default;
        virtual void Set(int32 NewValue){++Calls;Value=NewValue;}
        virtual bool HasValue()const{++Queries;return Value!=0;}
        int32 Value=7; int32 Calls=0; mutable int32 Queries=0;
    };
    struct FVirtualDerived : FVirtualPrimary,FVirtualSecondary { uint64 Tail=0x7766554433221100; };
    struct FExplicitReceiver { uint64 Guard=0x1122334455667788; FSecondary Receiver; uint64 Tail=0x7766554433221100; };
    thread_local asFunctionCaller NativeCaller;
    thread_local void* ExpectedReceiver=nullptr;
    thread_local void* ObservedReceiver=nullptr;
    void CheckedMemberCaller(asMETHOD_t Method,void** Arguments,void* ReturnValue)
    {
        ObservedReceiver=Arguments[0];
        // Stop a wrong receiver before a virtual call can dereference the wrong vtable.
        if(ObservedReceiver!=ExpectedReceiver)
        {asGetActiveContext()->SetException("native member receiver was adjusted twice");return;}
        NativeCaller.MethodCaller(Method,Arguments,ReturnValue);
    }
    template<typename Object,typename Member>
    bool Invoke(FAutomationTestBase& Test,Object& Value,void* Expected,Member Pointer,eTokenType ReturnToken,bool HasArgument,int32& Result,int32 ExplicitOffset=0)
    {
        const auto Auto=ASAutoCaller::MakeFunctionCaller(Pointer);
        NativeCaller=asFunctionCaller(reinterpret_cast<asFunctionCaller::MethodCallerPtr>(Auto.MethodPtr));
        ExpectedReceiver=Expected;ObservedReceiver=nullptr;
        ON_SCOPE_EXIT{ExpectedReceiver=nullptr;ObservedReceiver=nullptr;NativeCaller=nullptr;};
        FDetachedDefinitionFixture Fixture;
        auto* Type=Fixture.DefineType(TEXT("ErasedReceiver"),TEXT(""),asOBJ_VALUE|asOBJ_APP_CLASS);
        if(!Test.TestEqual(TEXT("Native receiver layout"),Fixture.Set->SetNativeLayout(*Type,sizeof(Object),alignof(Object)),asEDefinitionResult::Succeeded))return false;
        asSDefinitionParameter Addend;Addend.Name="amount";Addend.Type=Fixture.Set->Primitive(ttInt);
        const TConstArrayView<asSDefinitionParameter> Arguments=HasArgument?MakeArrayView(&Addend,1):TConstArrayView<asSDefinitionParameter>{};
        auto* Method=Fixture.DefineFunction(TEXT("Call"),TEXT(""),asFUNC_SYSTEM,Fixture.Set->Primitive(ReturnToken),Arguments,Type);
        asSDefinitionParameter Receiver;Receiver.Name="receiver";Receiver.Type=asCDataType::CreateType(Type,false);Receiver.Type.MakeReference(true);Receiver.Flags=asTM_INOUTREF;
        auto* Run=Fixture.DefineFunction(TEXT("Run"),TEXT(""),asFUNC_SCRIPT,Fixture.Set->Primitive(ReturnToken),MakeArrayView(&Receiver,1));
        if(!Test.TestNotNull(TEXT("Native method"),Method)||!Test.TestNotNull(TEXT("Script entry"),Run)||!Test.TestTrue(TEXT("Frozen definitions"),Fixture.FinalizeAndFreeze()))return false;
        FNativeEngineOwner Engine;
        if(!Test.TestEqual(TEXT("Register frozen definitions"),RegisterCompiledDefinitions(*Engine.Ptr,MoveTemp(Fixture.Set)),asERegistrationResult::Succeeded))return false;
        const auto Function=asSMethodPtr<sizeof(Member)>::Convert(Pointer);
        if(!Test.TestEqual(TEXT("Bind typed native member"),Engine.Ptr->BindNativeFunction(Method->GetStableKey(),Function,asCALL_THISCALL,asFunctionCaller(&CheckedMemberCaller),nullptr,ExplicitOffset),asEByteCodeLinkStatus::Succeeded))return false;
        asCByteCodeImageBuilder Builder;asUINT TypeSlot=0,MethodSlot=0,RunSlot=0;
        if(!Test.TestEqual(TEXT("Receiver requirement"),Builder.AddTypeRequirement(*Type,TypeSlot),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("Native requirement"),Builder.AddFunctionRequirement(*Method,MethodSlot),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("Entry requirement"),Builder.AddFunctionRequirement(*Run,RunSlot),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("Begin script entry"),Builder.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),8,ByteArgumentDwords(*Run)),asEByteCodeImageStatus::Succeeded))return false;
        if(HasArgument){const auto Five=ByteImm32(5);if(!Test.TestEqual(TEXT("Native argument"),Builder.Emit(asBC_PshC4,MakeArrayView(&Five,1)),asEByteCodeImageStatus::Succeeded))return false;}
        const auto Self=ByteLocal(0),Call=ByteSlot(asEByteCodeOperandKind::FunctionSlot,MethodSlot),Ret=ByteImm16(ByteArgumentDwords(*Run));
        if(!Test.TestEqual(TEXT("Receiver address"),Builder.Emit(asBC_PshVPtr,MakeArrayView(&Self,1)),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("Native dispatch"),Builder.Emit(asBC_CALLSYS,MakeArrayView(&Call,1)),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("Return"),Builder.Emit(asBC_RET,MakeArrayView(&Ret,1)),asEByteCodeImageStatus::Succeeded)
            ||!Test.TestEqual(TEXT("End entry"),Builder.EndFunction(),asEByteCodeImageStatus::Succeeded))return false;
        TUniquePtr<asCByteCodeImage> Image;if(!Test.TestEqual(TEXT("Finish image"),Builder.Finish(Image),asEByteCodeImageStatus::Succeeded))return false;
        asCExecutableSnapshot* Snapshot=nullptr;if(!Test.TestEqual(TEXT("Link native entry"),asLinkByteCodeImage(*Engine.Ptr,*Image,Snapshot),asEByteCodeLinkStatus::Succeeded))return false;
        auto* Context=Engine.Ptr->CreateContext();ON_SCOPE_EXIT{Context->Release();Snapshot->Release();};
        if(!Test.TestEqual(TEXT("Prepare entry"),Context->Prepare(Run),0)||!Test.TestEqual(TEXT("Set native receiver"),Context->SetArgAddress(0,&Value),0))return false;
        const int Status=Context->Execute();
        Test.AddInfo(FString::Printf(TEXT("Erased member invocation: rawReceiverPreserved=%d explicitOffset=%d status=%d"),ObservedReceiver==Expected,ExplicitOffset,Status));
        const bool Passed=Test.TestEqual(TEXT("Native member runs without double adjustment"),Status,static_cast<int>(asEXECUTION_FINISHED));
        Test.TestTrue(TEXT("Only the explicit receiver adjustment is applied by VM"),ObservedReceiver==Expected);
        if(!Passed){Test.AddInfo(ANSI_TO_TCHAR(Context->GetExceptionString()));return false;}
        Result=ReturnToken==ttVoid?0:static_cast<int32>(Context->GetReturnDWord());return true;
    }
TEST_CLASS_WITH_FLAGS(VMErasedMemberOffsets,"Angelscript.UnitTest.NativeEngine.VM",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(SecondaryBaseNonVirtualMemberAdjustsExactlyOnce)
    {
        FDerived Value;int32 Result=0;
        ASSERT_THAT(IsTrue(static_cast<void*>(static_cast<FSecondary*>(&Value))!=static_cast<void*>(&Value)));
        const auto Pointer=static_cast<int32(FDerived::*)(int32)>(&FSecondary::Add);
        ASSERT_THAT(IsTrue(Invoke(*TestRunner,Value,&Value,Pointer,ttInt,true,Result)));
        ASSERT_THAT(AreEqual(12,Result));ASSERT_THAT(AreEqual(12,Value.Value));ASSERT_THAT(AreEqual(1,Value.Calls));
        ASSERT_THAT(IsTrue(Value.Guard==0x1122334455667788));ASSERT_THAT(IsTrue(Value.Tail==0x7766554433221100));
    }
    TEST_METHOD(SecondaryBaseVirtualVoidMemberReceivesOriginalObject)
    {
        FVirtualDerived Value;int32 Result=0;
        ASSERT_THAT(IsTrue(static_cast<void*>(static_cast<FVirtualSecondary*>(&Value))!=static_cast<void*>(&Value)));
        const auto Pointer=static_cast<void(FVirtualDerived::*)(int32)>(&FVirtualSecondary::Set);
        ASSERT_THAT(IsTrue(Invoke(*TestRunner,Value,&Value,Pointer,ttVoid,true,Result)));
        ASSERT_THAT(AreEqual(5,Value.Value));ASSERT_THAT(AreEqual(1,Value.Calls));
        ASSERT_THAT(IsTrue(Value.Guard==0x1122334455667788));ASSERT_THAT(IsTrue(Value.Tail==0x7766554433221100));
    }
    TEST_METHOD(SecondaryBaseConstVirtualMemberReturnsBool)
    {
        FVirtualDerived Value;int32 Result=0;
        const auto Pointer=static_cast<bool(FVirtualDerived::*)()const>(&FVirtualSecondary::HasValue);
        ASSERT_THAT(IsTrue(Invoke(*TestRunner,Value,&Value,Pointer,ttBool,false,Result)));
        ASSERT_THAT(AreEqual(1,Result));ASSERT_THAT(AreEqual(7,Value.Value));ASSERT_THAT(AreEqual(1,Value.Queries));
        ASSERT_THAT(IsTrue(Value.Guard==0x1122334455667788));ASSERT_THAT(IsTrue(Value.Tail==0x7766554433221100));
    }
    TEST_METHOD(ExplicitReceiverOffsetRemainsEffective)
    {
        FExplicitReceiver Value;int32 Result=0;
        const int32 Offset=static_cast<int32>(reinterpret_cast<UPTRINT>(&Value.Receiver)-reinterpret_cast<UPTRINT>(&Value));
        ASSERT_THAT(IsTrue(Offset>0));
        ASSERT_THAT(IsTrue(Invoke(*TestRunner,Value,&Value.Receiver,&FSecondary::Add,ttInt,true,Result,Offset)));
        ASSERT_THAT(AreEqual(12,Result));ASSERT_THAT(AreEqual(12,Value.Receiver.Value));ASSERT_THAT(AreEqual(1,Value.Receiver.Calls));
        ASSERT_THAT(IsTrue(Value.Guard==0x1122334455667788));ASSERT_THAT(IsTrue(Value.Tail==0x7766554433221100));
    }
};
}
#endif
