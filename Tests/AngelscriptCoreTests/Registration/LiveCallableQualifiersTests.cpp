#include "TestHarness.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"


namespace LiveCallableQualifiersPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(static_cast<asDWORD>(static_cast<FValue*>(Generic->GetObject())->Value));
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
    TEST_CASE("AngelscriptCore.Registration.LiveCallableQualifiers.ConstMethodMetadataAndActualCallPreserveQualifier", "[Registration][LiveCallableQualifiers]")
    {
        FEngineOwner Owner;
        REQUIRE(Owner.Engine != nullptr);
        CHECK(Owner.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int Id=Owner.Engine->RegisterObjectMethod("QualifierValue","int Read() const",asFUNCTION(ReadValue),asCALL_GENERIC);
        CHECK(Id>=0);
        asITypeInfo* Type=Owner.Engine->GetTypeInfoByName("QualifierValue");
        REQUIRE(Type != nullptr);
        CHECK(Type->GetMethodCount() == asUINT(1));
        asIScriptFunction* Function=Type->GetMethodByIndex(0);
        REQUIRE(Function != nullptr);
        CHECK((Function==Owner.Engine->GetFunctionById(Id)&&Function->GetObjectType()==Type));
        { INFO(TCHAR_TO_UTF8(TEXT("Live registration must retain the declared trailing const qualifier"))); CHECK(Function->IsReadOnly()); }
        CHECK(Function->GetReturnTypeId() == asTYPEID_INT32);
        CHECK(Function->GetParamCount() == asUINT(0));
        FContextOwner Context{Owner.Engine->CreateContext()};
        REQUIRE(Context.Context != nullptr);
        FValue Value{42};
        CHECK(Context.Context->Prepare(Function) == 0);
        CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));
        CHECK(Context.Context->GetReturnDWord() == asDWORD(42));
        CHECK(Value.Value == 42);
    }

    TEST_CASE("AngelscriptCore.Registration.LiveCallableQualifiers.NonConstMethodRemainsMutableAndMetadataStaysOwnerLocal", "[Registration][LiveCallableQualifiers]")
    {
        FEngineOwner A,B;
        REQUIRE(A.Engine != nullptr);REQUIRE(B.Engine != nullptr);
        CHECK(A.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        CHECK(B.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int Id=A.Engine->RegisterObjectMethod("QualifierValue","int Read()",asFUNCTION(ReadValue),asCALL_GENERIC);
        CHECK(Id>=0);
        asITypeInfo* TypeA=A.Engine->GetTypeInfoByName("QualifierValue"),*TypeB=B.Engine->GetTypeInfoByName("QualifierValue");
        CHECK((TypeA!=nullptr&&TypeB!=nullptr&&TypeA!=TypeB));
        asIScriptFunction* Function=TypeA->GetMethodByIndex(0);
        CHECK((Function!=nullptr&&Function==A.Engine->GetFunctionById(Id)&&Function->GetEngine()==A.Engine));
        CHECK_FALSE(Function->IsReadOnly());
        CHECK(TypeB->GetMethodCount() == asUINT(0));
        CHECK(B.Engine->GetFunctionById(Id) == nullptr);
        FContextOwner Context{A.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);
        FValue Value{73};
        CHECK(Context.Context->Prepare(Function) == 0);
        CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));
        CHECK(Context.Context->GetReturnDWord() == asDWORD(73));
    }

}
