#include "CQTest.h"
#include "as_context.h"
#include "NativeSourceExecutionTestSupport.h"
#include "../Definitions/NativeDetachedDefinitionTestSupport.h"
#include "frontend/Compile/as_binding_declaration.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FWildcardProbe
    {
        int32 Calls = 0;
        int32 InspectCalls = 0;
        int32 InspectTypeId = 0;
        void* Inspected = nullptr;
        int32 TypeId = 0;
        int32 Tail = 0;
        alignas(16) uint64 Object[4] = {17, 29, 37, 43};
    };
    void FillWildcard(asIScriptGeneric* Call)
    {
        auto* Probe = static_cast<FWildcardProbe*>(Call->GetAuxiliary());
        ++Probe->Calls;
        Probe->TypeId = Call->GetArgTypeId(0);
        Probe->Tail = static_cast<int32>(Call->GetArgDWord(1));
        void* Address = Call->GetArgAddress(0);
        if (Probe->TypeId == asTYPEID_INT32) *static_cast<int32*>(Address) = 37;
        else if (Probe->TypeId == asTYPEID_UINT64) *static_cast<asQWORD*>(Address) = 0x123456789ABCDEF0ull;
        else if (Probe->TypeId & asTYPEID_OBJHANDLE) *static_cast<void**>(Address) = Probe->Object;
    }
    void FillNativeWildcard(void* Address, int TypeId, int Tail)
    {
        auto* Context = static_cast<asCContext*>(asGetActiveContext());
        auto* Probe = static_cast<FWildcardProbe*>(Context->GetNativeCallAuxiliary());
        ++Probe->Calls; Probe->TypeId = TypeId; Probe->Tail = Tail;
        if (TypeId == asTYPEID_INT32) *static_cast<int32*>(Address) = 37;
        else if (TypeId & asTYPEID_OBJHANDLE) *static_cast<void**>(Address) = Probe->Object;
    }
    void CallNativeWildcard(asFUNCTION_t Method, void** Parameters, void*)
    {
        using FNative = void (*)(void*, int, int);
        reinterpret_cast<FNative>(Method)(Parameters[0], *static_cast<int*>(Parameters[1]), *static_cast<int*>(Parameters[2]));
    }
    void InspectConstWildcardObject(asIScriptGeneric* Call)
    {
        auto* Probe = static_cast<FWildcardProbe*>(Call->GetAuxiliary());
        ++Probe->InspectCalls; Probe->InspectTypeId = Call->GetArgTypeId(0); Probe->Inspected = Call->GetArgObject(0);
    }
    struct FWildcardHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        FWildcardProbe Probe;
        asCObjectType* Object = nullptr;
        bool Initialize(bool bNative = false)
        {
            asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
            Fixture.Set = asCDefinitions::Create(Options); Fixture.Scope = TEXT("vm-source-wildcard-references");
            Object = Fixture.DefineType(TEXT("WildcardObject"), TEXT(""), asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
            if (!Object || Fixture.Set->SetNativeLayout(*Object, sizeof(Probe.Object), alignof(FWildcardProbe)) != asEDefinitionResult::Succeeded) return false;
            AS_NAMESPACE_QUALIFIER asSBindingDeclarationContext Environment; Environment.StableScope = Fixture.Scope;
            AS_NAMESPACE_QUALIFIER asSBindingDeclaration Parsed;
            AS_NAMESPACE_QUALIFIER asSBindingDeclarationDiagnostic Diagnostic;
            if (!AS_NAMESPACE_QUALIFIER asCBindingDeclarationParser::Parse(TEXT("void Fill(?& Value, int Tail)"), Environment,
                *Fixture.Context, [](const FString&, const FString&) { return AS_NAMESPACE_QUALIFIER asSStableKey{}; }, Parsed, Diagnostic)) return false;
            asCScriptFunction* Function = nullptr;
            asSDefinitionParameter Parameters[2];
            Parameters[0].Name = "Value"; Parameters[0].Type = Fixture.Set->Primitive(ttQuestion); Parameters[0].Type.MakeReference(true); Parameters[0].Flags = asTM_INOUTREF;
            Parameters[1].Name = "Tail"; Parameters[1].Type = Fixture.Set->Primitive(ttInt);
            if (Fixture.Set->CreateFunction(Parsed.Function, "Fill", "", asFUNC_SYSTEM, Function) != asEDefinitionResult::Succeeded
                || Fixture.Set->DefineFunction(*Function, Fixture.Set->Primitive(ttVoid), MakeArrayView(Parameters, 2)) != asEDefinitionResult::Succeeded
                || Fixture.Set->SetFunctionDeclarationFacts(*Function, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global) != asEDefinitionResult::Succeeded
                || (bNative
                    ? Fixture.Set->BindNativeFunction(*Function, asFUNCTION(FillNativeWildcard), asCALL_CDECL, asFunctionCaller(&CallNativeWildcard), &Probe)
                    : Fixture.Set->BindNativeFunction(*Function, asFUNCTION(FillWildcard), asCALL_GENERIC, nullptr, &Probe)) != asEDefinitionResult::Succeeded
                ) return false;
            asSDefinitionParameter InspectParameter; InspectParameter.Name = "Value";
            InspectParameter.Type = asCDataType::CreateType(Object, false); InspectParameter.Type.MakeHandle(true); InspectParameter.Type.MakeHandleToConst(true);
            auto* Inspect = Fixture.DefineFunction(TEXT("Inspect"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&InspectParameter, 1));
            if (!Inspect || Fixture.Set->BindNativeFunction(*Inspect, asFUNCTION(InspectConstWildcardObject), asCALL_GENERIC, nullptr, &Probe) != asEDefinitionResult::Succeeded
                || !Fixture.FinalizeAndFreeze()) return false;
            Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set)); return bool(Graph);
        }
    };
}

TEST_CLASS_WITH_FLAGS(VMSourceWildcardReferences, "Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    void Verify(const TCHAR* Source, int32 ExpectedType, bool bWide = false, bool bHandle = false, bool bSerialized = false, bool bNative = false, bool bInspect = false)
    {
        FWildcardHost Host; ASSERT_THAT(IsTrue(Host.Initialize(bNative), TEXT("Wildcard host metadata must be valid before source compilation")));
        FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
        asCBuilder Builder(Input.Sources, Input.Options); const bool bBuilt = Builder.RunThrough();
        ASSERT_THAT(IsTrue(bBuilt, *DescribeBuilderFailure(Builder)));
        const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
        asCASTProjection Projection, DecodedAST; FString Error; TArray<uint8> ASTBytes;
        ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
        ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, ASTBytes)));
        ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(ASTBytes, DecodedAST)));
        ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
        ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error), *Error));
        auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
        if (bSerialized)
        {
            TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
            ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes)));
            ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded))); Emitted.Image = MoveTemp(Decoded);
        }
        auto* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run));
        FNativeEngineOwner Engine; ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
        if (bHandle || bInspect)
        {
            asCDataType Type = asCDataType::CreateType(Host.Object, false); Type.MakeHandle(true);
            ExpectedType = Engine.Ptr->GetTypeIdFromDataType(Type);
        }
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCExecutableSnapshot* Snapshot = nullptr; ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
        auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
        ASSERT_THAT(AreEqual(0, Context->Prepare(Run))); ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
        ASSERT_THAT(AreEqual(1, Host.Probe.Calls)); ASSERT_THAT(AreEqual(ExpectedType, Host.Probe.TypeId)); ASSERT_THAT(AreEqual(12345, Host.Probe.Tail));
        if (bInspect)
        {
            ASSERT_THAT(AreEqual(1, Host.Probe.InspectCalls)); ASSERT_THAT(IsTrue(Host.Probe.Inspected == Host.Probe.Object));
            ASSERT_THAT(AreEqual(ExpectedType | asTYPEID_HANDLETOCONST, Host.Probe.InspectTypeId));
        }
        if (bHandle) { ASSERT_THAT(IsTrue(Context->GetReturnObject() == Host.Probe.Object)); }
        else if (bWide) { ASSERT_THAT(AreEqual(asQWORD(0x123456789ABCDEF0ull), Context->GetReturnQWord())); }
        else { ASSERT_THAT(AreEqual(asDWORD(37), Context->GetReturnDWord())); }
    }
    TEST_METHOD(ConstHostHandleCanBeForwardedWithoutDroppingReadonlyQualification)
    {
        Verify(TEXT("void Forward(const WildcardObject Value) { Inspect(Value); } int Run() { WildcardObject Value; Fill(Value, 12345); Forward(Value); return 37; }"),
            0, false, false, true, false, true);
    }
    TEST_METHOD(NativeCallerWritesIntegerAndPreservesTypeAndTrailingArgument)
    {
        Verify(TEXT("int Run() { int Value = 7; Fill(Value, 12345); return Value; }"), asTYPEID_INT32, false, false, false, true);
    }
    TEST_METHOD(SerializedNativeCallerWritesTheFullObjectHandle)
    {
        Verify(TEXT("WildcardObject Run() { WildcardObject Value; Fill(Value, 12345); return Value; }"), 0, false, true, true, true);
    }
    TEST_METHOD(WritableWildcardRejectsReadonlyLocalsAndTemporaries)
    {
        FWildcardHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
        const TCHAR* Invalid[] = {
            TEXT("int Run() { const int Value = 7; Fill(Value, 12345); return Value; }"),
            TEXT("int Run() { Fill(7, 12345); return 0; }")
        };
        for (const TCHAR* Source : Invalid)
        {
            FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
            asCBuilder Builder(Input.Sources, Input.Options);
            ASSERT_THAT(IsFalse(Builder.RunThrough()));
            auto Emitted = EmitFromSession(Builder);
            ASSERT_THAT(IsTrue(Emitted.EmissionStatus != asEByteCodeEmissionStatus::Succeeded));
            ASSERT_THAT(IsNull(Emitted.Image.Get()));
        }
        ASSERT_THAT(AreEqual(0, Host.Probe.Calls));
    }
    TEST_METHOD(GenericCallWritesIntegerAndPreservesTrailingArgument)
    {
        Verify(TEXT("int Run() { int Value = 7; Fill(Value, 12345); return Value; }"), asTYPEID_INT32);
    }
    TEST_METHOD(GenericCallWritesWideValueWithoutTruncatingItsType)
    {
        Verify(TEXT("uint64 Run() { uint64 Value = 7; Fill(Value, 12345); return Value; }"), asTYPEID_UINT64, true);
    }
    TEST_METHOD(GenericCallWritesObjectHandleAndReportsHandleType)
    {
        Verify(TEXT("WildcardObject Run() { WildcardObject Value; Fill(Value, 12345); return Value; }"), 0, false, true);
    }
    TEST_METHOD(SerializedWildcardCallPreservesAddressTypeAndTail)
    {
        Verify(TEXT("int Run() { int Value = 7; Fill(Value, 12345); return Value; }"), asTYPEID_INT32, false, false, true);
    }
};
#endif
