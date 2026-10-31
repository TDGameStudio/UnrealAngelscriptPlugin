#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "FunctionCallers.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptNativeNarrowReturnsTests
{
    uint64 ReadNativeWide() { return (uint64(1)<<56)|uint64(2779054122); }
    bool ReadNativeBool(bool Value) { return Value; }
    uint8 ReadNativeByte(uint8 Value) { return Value; }
    uint16 ReadNativeWord(uint16 Value) { return Value; }
    double ReadNativeDouble() { return -2.5; }
    struct FNativeNarrowReturnsHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        template<typename F>
        bool Bind(const TCHAR* Name,eTokenType ReturnToken,TConstArrayView<asSDefinitionParameter> Parameters,F Function)
        {
            auto* Defined=Fixture.DefineFunction(Name,TEXT(""),asFUNC_SYSTEM,Fixture.Set->Primitive(ReturnToken),Parameters);
            const auto Caller=ASAutoCaller::MakeFunctionCaller(Function);
            return Defined && Fixture.Set->BindNativeFunction(*Defined,asFUNCTION(Function),asCALL_CDECL,asFunctionCaller(Caller.FuncPtr))==asEDefinitionResult::Succeeded;
        }
        bool Initialize()
        {
            asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
            Fixture.Set=asCDefinitions::Create(Options);Fixture.Scope=TEXT("vm-source-native-narrow-returns");
            asSDefinitionParameter P;P.Name="Value";P.Type=Fixture.Set->Primitive(ttBool);
            if(!Bind(TEXT("ReadBool"),ttBool,MakeArrayView(&P,1),&ReadNativeBool))return false;
            P.Type=Fixture.Set->Primitive(ttUInt8);
            if(!Bind(TEXT("ReadByte"),ttUInt8,MakeArrayView(&P,1),&ReadNativeByte))return false;
            P.Type=Fixture.Set->Primitive(ttUInt16);
            if(!Bind(TEXT("ReadWord"),ttUInt16,MakeArrayView(&P,1),&ReadNativeWord)
                ||!Bind(TEXT("ReadWide"),ttUInt64,{},&ReadNativeWide)
                ||!Bind(TEXT("ReadDouble"),ttFloat64,{},&ReadNativeDouble)
                ||!Fixture.FinalizeAndFreeze())return false;
            Graph=asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));return bool(Graph);
        }
    };
TEST_CLASS_WITH_FLAGS(VMSourceNativeNarrowReturns,"Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	void VerifyExecution(const TCHAR* Source, int32 Expected, int32 ReturnKind = 0)
	{
		FNativeNarrowReturnsHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough(); ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
		const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
		asCASTProjection Projection, DecodedAST; FString Error; TArray<uint8> ASTBytes;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
		ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
		ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
		ASSERT_THAT(IsTrue(bool(Emitted.Image))); TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
		auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run)); FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		if(ReturnKind==1) { ASSERT_THAT(AreEqual(ReadNativeWide(),static_cast<uint64>(Context->GetReturnQWord()))); }
		else if(ReturnKind==2) { ASSERT_THAT(IsTrue(Context->GetReturnDouble()==-2.5)); }
		else { ASSERT_THAT(AreEqual(Expected, static_cast<int32>(Context->GetReturnDWord()))); }
	}

    TEST_METHOD(FalseErasedNativeResultAfterWideCallStaysFalse) { VerifyExecution(TEXT("int Run(){uint64 Previous=ReadWide(); if(ReadBool(false))return 1; if(!ReadBool(true))return 2; return 42;}"),42); }
    TEST_METHOD(ByteAndWordErasedResultsIgnorePreviousWideBits) { VerifyExecution(TEXT("int Run(){uint64 Previous=ReadWide(); uint8 Byte=ReadByte(7); Previous=ReadWide(); uint16 Word=ReadWord(35); return int(Byte)+int(Word);}"),42); }
    TEST_METHOD(FullWidthErasedResultsKeepAllTheirBits) { VerifyExecution(TEXT("uint64 Run(){return ReadWide();}"),42,1); VerifyExecution(TEXT("double Run(){return ReadDouble();}"),42,2); }
};
}
#endif
