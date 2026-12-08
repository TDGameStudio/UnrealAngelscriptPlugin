#include "TestHarness.h"
#include "as_definitions.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"

namespace LiveMethodRegistrationPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        const auto* Self=static_cast<const FValue*>(Generic->GetObject());
        const asDWORD Extra=Generic->GetArgCount()>0?Generic->GetArgDWord(0):0;
        Generic->SetReturnDWord(static_cast<asDWORD>(Self->Value)+Extra);
    }
    static void ReadDouble(asIScriptGeneric* Generic){Generic->SetReturnDouble(2.5);}
    static void NoOp(asIScriptGeneric*){}
    static void Construct(asIScriptGeneric* Generic){new(Generic->GetObject())FValue{5};}
    static void Increment(asIScriptGeneric* Generic){++static_cast<FValue*>(Generic->GetObject())->Value;}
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
    TEST_CASE("AngelscriptCore.Registration.LiveMethodRegistration.DuplicateMethodRejectsBeforeMetadataPublicationAndKeepsOriginalCallable", "[Registration][LiveMethodRegistration]")
    {
        FEngineOwner Owner;REQUIRE(Owner.Engine != nullptr);
        CHECK(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int FirstId=Owner.Engine->RegisterObjectMethod("MethodValue","int Read(int Value)",asFUNCTION(ReadValue),asCALL_GENERIC);CHECK(FirstId>=0);
        auto* Type=static_cast<asCObjectType*>(Owner.Engine->GetTypeInfoByName("MethodValue"));REQUIRE(Type != nullptr);
        asIScriptFunction* First=Owner.Engine->GetFunctionById(FirstId);REQUIRE(First != nullptr);
        const int32 Functions=Type->GetDefinitions()->GetFunctions().Num();const asUINT MethodCount=Type->GetMethodCount();
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","int Read(int Renamed = 3)",asFUNCTION(ReadValue),asCALL_GENERIC) == int(asALREADY_REGISTERED));
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","double Read(int Renamed)",asFUNCTION(ReadDouble),asCALL_GENERIC) == int(asALREADY_REGISTERED));
        CHECK(Type->GetDefinitions()->GetFunctions().Num() == Functions);CHECK(Type->GetMethodCount() == MethodCount);
        CHECK((Owner.Engine->GetFunctionById(FirstId)==First&&Type->GetMethodByIndex(0)==First));
        FContextOwner Context{Owner.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);FValue Value{37};
        CHECK(Context.Context->Prepare(First) == 0);CHECK(Context.Context->SetObject(&Value) == 0);CHECK(Context.Context->SetArgDWord(0,5) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Context.Context->GetReturnDWord() == asDWORD(42));
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","int Other()",asFUNCTION(ReadValue),asCALL_GENERIC)>=0);
    }

    TEST_CASE("AngelscriptCore.Registration.LiveMethodRegistration.ArityParameterTypesDirectionsAndConstRemainLegalOverloads", "[Registration][LiveMethodRegistration]")
    {
        FEngineOwner Owner;REQUIRE(Owner.Engine != nullptr);CHECK(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const char* Overloads[]={"int Read()","int Read() const","int Read(int Value)","int Read(float Value)"};
        int Ids[4]={};for(int32 Index=0;Index<4;++Index){Ids[Index]=Owner.Engine->RegisterObjectMethod("MethodValue",Overloads[Index],asFUNCTION(ReadValue),asCALL_GENERIC);CHECK(Ids[Index]>=0);}
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","void Touch(const int& Value)",asFUNCTION(NoOp),asCALL_GENERIC)>=0);
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","void Touch(int& Value)",asFUNCTION(NoOp),asCALL_GENERIC)>=0);
        auto* Type=Owner.Engine->GetTypeInfoByName("MethodValue");REQUIRE(Type != nullptr);CHECK(Type->GetMethodCount() == asUINT(6));
        CHECK(Owner.Engine->GetFunctionById(Ids[1])->IsReadOnly());CHECK_FALSE(Owner.Engine->GetFunctionById(Ids[0])->IsReadOnly());
        CHECK(Owner.Engine->RegisterObjectMethod("MethodValue","int Read() const",asFUNCTION(ReadValue),asCALL_GENERIC) == int(asALREADY_REGISTERED));
        CHECK(Type->GetMethodCount() == asUINT(6));
        FContextOwner Context{Owner.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);FValue Value{19};
        CHECK(Context.Context->Prepare(Owner.Engine->GetFunctionById(Ids[1])) == 0);CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Context.Context->GetReturnDWord() == asDWORD(19));
    }

    TEST_CASE("AngelscriptCore.Registration.LiveMethodRegistration.ConversionMethodsKeepReturnTypeOverloadsAndOwnerBoundaries", "[Registration][LiveMethodRegistration]")
    {
        FEngineOwner A,B;CHECK((A.Engine!=nullptr&&B.Engine!=nullptr));
        CHECK(A.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        CHECK(B.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int IntId=A.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC);
        const int DoubleId=A.Engine->RegisterObjectMethod("MethodValue","double opConv() const",asFUNCTION(ReadDouble),asCALL_GENERIC);
        CHECK((IntId>=0&&DoubleId>=0&&IntId!=DoubleId));
        CHECK(A.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC) == int(asALREADY_REGISTERED));
        const int OtherId=B.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC);CHECK((OtherId>=0&&OtherId!=IntId));
        CHECK(B.Engine->GetFunctionById(IntId) == nullptr);CHECK(A.Engine->GetFunctionById(OtherId) == nullptr);
        FContextOwner Context{A.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);FValue Value{9};
        CHECK(Context.Context->Prepare(A.Engine->GetFunctionById(DoubleId)) == 0);CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Context.Context->GetReturnDouble()==2.5);
    }

    TEST_CASE("AngelscriptCore.Registration.LiveMethodRegistration.OrdinaryMethodDoesNotCollideWithConstructorBehaviourName", "[Registration][LiveMethodRegistration]")
    {
        FEngineOwner Owner;REQUIRE(Owner.Engine != nullptr);CHECK(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0);
        const int Ctor=Owner.Engine->RegisterObjectBehaviour("MethodValue",asBEHAVE_CONSTRUCT,"void f()",asFUNCTION(Construct),asCALL_GENERIC);CHECK(Ctor>=0);
        const int Method=Owner.Engine->RegisterObjectMethod("MethodValue","void f()",asFUNCTION(Increment),asCALL_GENERIC);
        { INFO(TCHAR_TO_UTF8(TEXT("A constructor behaviour does not occupy the ordinary method overload set"))); CHECK(Method>=0); }
        FContextOwner Context{Owner.Engine->CreateContext()};REQUIRE(Context.Context != nullptr);FValue Value{};
        CHECK(Context.Context->Prepare(Owner.Engine->GetFunctionById(Ctor)) == 0);CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Value.Value == 5);
        CHECK(Context.Context->Prepare(Owner.Engine->GetFunctionById(Method)) == 0);CHECK(Context.Context->SetObject(&Value) == 0);
        CHECK(Context.Context->Execute() == int(asEXECUTION_FINISHED));CHECK(Value.Value == 6);
    }

}
