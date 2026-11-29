#include "TestHarness.h"
#include "as_generic.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"

namespace LiveCallableDeclarationsPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(static_cast<asDWORD>(static_cast<const FValue*>(Generic->GetArgAddress(0))->Value));
    }
    static void AddValues(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(Generic->GetArgDWord(0)+Generic->GetArgDWord(1));
    }
    struct FEngineOwner
    {
        asIScriptEngine* Engine=asCreateScriptEngine();
        ~FEngineOwner(){if(Engine)Engine->ShutDownAndRelease();}
    };
    struct FContextOwner
    {
        asIScriptContext* Context=nullptr;
        ~FContextOwner(){if(Context)Context->Release();}
    };
    TEST_CASE("AngelscriptCore.Registration.LiveCallableDeclarations.NominalReferenceQualifierAndActualVmCall", "[Registration][LiveCallableDeclarations]")
    {
        FEngineOwner Owner;REQUIRE(Owner.Engine != nullptr);
        CHECK(Owner.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int Id=Owner.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);
        CHECK(Id>=0);
        auto* Function=static_cast<asCScriptFunction*>(Owner.Engine->GetFunctionById(Id));REQUIRE(Function != nullptr);
        CHECK(Function->GetParamCount() == asUINT(1));
        CHECK(Function->parameterTypes[0].GetTypeInfo()==Owner.Engine->GetTypeInfoByName("DeclValue"));
        CHECK((Function->parameterTypes[0].IsReference()&&Function->parameterTypes[0].IsReadOnly()));
        CHECK(Function->inOutFlags[0] == asDWORD(asTM_INREF));
        FContextOwner Context{Owner.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);
        FValue Input{31};CHECK(Context.Context->Prepare(Function) == 0);
        CHECK(Context.Context->SetArgAddress(0,&Input) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));
        CHECK(Context.Context->GetReturnDWord() == asDWORD(31));CHECK(Input.Value == 31);
    }

    TEST_CASE("AngelscriptCore.Registration.LiveCallableDeclarations.DefaultMetadataBalancesExpressionsAndRejectsMalformedInput", "[Registration][LiveCallableDeclarations]")
    {
        FEngineOwner Owner;REQUIRE(Owner.Engine != nullptr);
        const int Id=Owner.Engine->RegisterGlobalFunction("int Add(int A = int(1), int B = (2 + 3))",asFUNCTION(AddValues),asCALL_GENERIC);
        CHECK(Id>=0);auto* Function=static_cast<asCScriptFunction*>(Owner.Engine->GetFunctionById(Id));REQUIRE(Function != nullptr);
        CHECK(Function->GetParamCount() == asUINT(2));
        CHECK((Function->defaultArgs.GetLength()==2&&Function->defaultArgs[0]!=nullptr&&Function->defaultArgs[1]!=nullptr));
        CHECK(FString(UTF8_TO_TCHAR(Function->defaultArgs[0]->AddressOf())) == FString(TEXT("int(1)")));
        CHECK(FString(UTF8_TO_TCHAR(Function->defaultArgs[1]->AddressOf())) == FString(TEXT("(2 + 3)")));
        const char* Invalid[]={"int Missing(int A = )","int Mismatch(int A = (1 + 2])","int Unterminated(int A = \"broken)","int UnknownType(MissingType A)"};
        const asUINT Before=Owner.Engine->GetGlobalFunctionCount();
        for(const char* Declaration:Invalid)
        {
            CHECK(Owner.Engine->RegisterGlobalFunction(Declaration,asFUNCTION(AddValues),asCALL_GENERIC)<0);
            CHECK(Owner.Engine->GetGlobalFunctionCount() == Before);
        }
        FContextOwner Context{Owner.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);
        CHECK(Context.Context->Prepare(Function) == 0);CHECK(Context.Context->SetArgDWord(0,17) == 0);CHECK(Context.Context->SetArgDWord(1,25) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Context.Context->GetReturnDWord() == asDWORD(42));
        CHECK(Owner.Engine->RegisterGlobalFunction("int Retry(int A, int B)",asFUNCTION(AddValues),asCALL_GENERIC)>=0);
    }

    TEST_CASE("AngelscriptCore.Registration.LiveCallableDeclarations.SameNameNominalTypesResolveOnlyInReceivingEngine", "[Registration][LiveCallableDeclarations]")
    {
        FEngineOwner A,B;CHECK((A.Engine!=nullptr&&B.Engine!=nullptr));
        CHECK(A.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        CHECK(B.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int IdA=A.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);
        CHECK(IdA>=0);CHECK(B.Engine->GetFunctionById(IdA) == nullptr);
        const int IdB=B.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);CHECK((IdB>=0&&IdA!=IdB));
        auto* FunctionA=static_cast<asCScriptFunction*>(A.Engine->GetFunctionById(IdA));auto* FunctionB=static_cast<asCScriptFunction*>(B.Engine->GetFunctionById(IdB));
        CHECK((FunctionA!=nullptr&&FunctionB!=nullptr&&FunctionA!=FunctionB));
        CHECK(FunctionA->parameterTypes[0].GetTypeInfo()==A.Engine->GetTypeInfoByName("DeclValue"));
        CHECK(FunctionB->parameterTypes[0].GetTypeInfo()==B.Engine->GetTypeInfoByName("DeclValue"));
        CHECK(FunctionA->parameterTypes[0].GetTypeInfo()!=FunctionB->parameterTypes[0].GetTypeInfo());
        FContextOwner Context{B.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);
        FValue Input{57};CHECK(Context.Context->Prepare(FunctionB) == 0);CHECK(Context.Context->SetArgAddress(0,&Input) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Context.Context->GetReturnDWord() == asDWORD(57));
    }

}
