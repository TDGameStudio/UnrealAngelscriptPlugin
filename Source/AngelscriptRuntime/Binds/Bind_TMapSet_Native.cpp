#include "Binds/Bind_TMapSet_Native.h"
#include "Binds/Bind_NativeContainerFunctions.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "Containers/ScriptArray.h"
#include "Misc/ScopeExit.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_vm_object.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"

namespace UE::Angelscript::Private
{
namespace NativeMapSetBinding
{
    bool Failed(asCScriptEngine& Engine)
    {
        const asIScriptContext* Context = asGetActiveContext();
        return Context && Context->GetEngine() == &Engine && Context->GetState() == asEXECUTION_EXCEPTION;
    }
    bool Fail(asCScriptEngine& Engine, const char* Message)
    {
        if (asIScriptContext* Context = asGetActiveContext(); Context && Context->GetEngine() == &Engine) Context->SetException(Message);
        return false;
    }

    thread_local TMap<const void*,uint32> ReadDepths;
    struct FMapReadScope
    {
        const void* Address;
        explicit FMapReadScope(const void* InAddress) : Address(InAddress) { ++ReadDepths.FindOrAdd(Address); }
        ~FMapReadScope() { if(--ReadDepths.FindChecked(Address)==0) ReadDepths.Remove(Address); }
    };
    bool CanMutate(asCScriptEngine& Engine,const void* Address)
    { return !ReadDepths.Contains(Address) || Fail(Engine,"Cannot modify a map during a read copy."); }

    struct FElement
    {
        asCDataType Type;
        asCObjectType* Object = nullptr;
        int32 Size = 0;
        uint32 Alignment = 1;
        bool Handle = false;
        asCScriptFunction* Copy = nullptr;
        asCScriptFunction* HashFunction = nullptr;
        asCScriptFunction* EqualsFunction = nullptr;

        bool Initialize(const asCDataType& InType, bool RequireHash)
        {
            Type = InType; Object = CastToObjectType(Type.GetTypeInfo());
            Handle = Type.IsObjectHandle() || (Object && (Object->flags & asOBJ_REF));
            asUINT NativeSize = 0, NativeAlignment = 0;
            if (Object && !Handle && Object->GetDefinitions()->TryGetNativeLayout(*Object, NativeSize, NativeAlignment))
            { Size = static_cast<int32>(NativeSize); Alignment = NativeAlignment; }
            else
            { Size = Handle ? sizeof(void*) : Type.GetSizeInMemoryBytes(); Alignment = Handle ? alignof(void*) : Object ? Object->alignment : FMath::Min(Size, 8); }
            if (Object)
            {
                for (asUINT Index = 0; Index < Object->metadataBehaviours.GetLength(); ++Index)
                {
                    const auto& Behaviour = Object->metadataBehaviours[Index];
                    if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->funcType == asFUNC_SYSTEM
                        && Behaviour.function->GetParamCount() == 1 && Behaviour.function->parameterTypes[0].GetTypeInfo() == Object) Copy = Behaviour.function;
                }
                for (asUINT Index = 0; Index < Object->metadataMethods.GetLength(); ++Index)
                {
                    asCScriptFunction* Method = Object->metadataMethods[Index];
                    if (!Method || !Method->IsReadOnly()) continue;
                    if ((Method->name == "GetHash" || Method->name == "opHash") && Method->GetParamCount() == 0
                        && Method->returnType.GetSizeInMemoryBytes() == sizeof(uint32)) HashFunction = Method;
                    if (Method->name == "opEquals" && Method->GetParamCount() == 1
                        && Method->parameterTypes[0].GetTypeInfo() == Object && Method->returnType.GetTokenType() == ttBool) EqualsFunction = Method;
                }
            }
            return Size > 0 && !Type.IsReference() && !Type.IsReadOnly()
                && (!Type.GetTypeInfo() || Object || Type.IsEnumType())
                && (!Object || Handle || (Object->flags & asOBJ_POD) || Copy)
                && (!RequireHash || !Object || Handle || (HashFunction && EqualsFunction));
        }
        bool CopyTo(asCScriptEngine& Engine, void* Destination, const void* Source) const
        {
            if (Handle)
            {
                *static_cast<void**>(Destination) = *static_cast<void* const*>(Source);
                Engine.AddRefScriptObject(*static_cast<void**>(Destination), Object); return true;
            }
            if (!Object || (Object->flags & asOBJ_POD)) { FMemory::Memcpy(Destination, Source, Size); return true; }
            if (Copy) if (auto Interface = Engine.AcquireSystemInterface(Copy))
            {
                Engine.CallObjectMethod(Destination, const_cast<void*>(Source), Interface.get(), Copy);
                return !Failed(Engine);
            }
            return Fail(Engine, "Container element has no usable copy constructor.");
        }
        void Destroy(asCScriptEngine& Engine, void* Address) const
        {
            if (Handle)
            {
                void* Held = *static_cast<void**>(Address); *static_cast<void**>(Address) = nullptr;
                if (Held) Engine.ReleaseScriptObject(Held, Object);
            }
            else if (Object) asVmInvokeDestruct(Address, Object, &Engine);
        }
        uint32 Invoke(asCScriptEngine& Engine, asCScriptFunction* Function, const void* Self, const void* Other = nullptr) const
        {
            asIScriptContext* Outer = asGetActiveContext();
            asIScriptContext* Context = Engine.CreateContext();
            if (!Context) { Fail(Engine, "Could not create container key operation context."); return 0; }
            int Result = Context->Prepare(Function);
            if (Result >= 0) Result = Context->SetObject(const_cast<void*>(Self));
            if (Result >= 0 && Other) Result = Context->SetArgAddress(0, const_cast<void*>(Other));
            if (Result >= 0) Result = Context->Execute();
            const uint32 Value = Result == asEXECUTION_FINISHED
                ? (Other ? Context->GetReturnByte() : Context->GetReturnDWord()) : 0;
            const FString Error = Result == asEXECUTION_FINISHED ? FString() : FString::Printf(TEXT("Container key operation failed: %s"),
                Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("could not prepare or execute"));
            Context->Release();
            if (!Error.IsEmpty() && Outer && Outer->GetEngine() == &Engine) Outer->SetException(TCHAR_TO_UTF8(*Error));
            return Value;
        }
        uint32 Hash(asCScriptEngine& Engine, const void* Address) const
        {
            if (Handle) return GetTypeHash(*static_cast<void* const*>(Address));
            if (HashFunction) return Invoke(Engine, HashFunction, Address);
            if (Type.IsEnumType()) return GetTypeHash(*static_cast<const int32*>(Address));
            switch (Type.GetTokenType())
            {
            case ttBool: return GetTypeHash(*static_cast<const bool*>(Address));
            case ttInt8: return GetTypeHash(*static_cast<const int8*>(Address));
            case ttUInt8: return GetTypeHash(*static_cast<const uint8*>(Address));
            case ttInt16: return GetTypeHash(*static_cast<const int16*>(Address));
            case ttUInt16: return GetTypeHash(*static_cast<const uint16*>(Address));
            case ttInt: return GetTypeHash(*static_cast<const int32*>(Address));
            case ttUInt: return GetTypeHash(*static_cast<const uint32*>(Address));
            case ttInt64: return GetTypeHash(*static_cast<const int64*>(Address));
            case ttUInt64: return GetTypeHash(*static_cast<const uint64*>(Address));
            case ttFloat: return GetTypeHash(*static_cast<const float*>(Address));
            case ttDouble: return GetTypeHash(*static_cast<const double*>(Address));
            default: Fail(Engine, "Container key has no supported hash operation."); return 0;
            }
        }
        bool Equal(asCScriptEngine& Engine, const void* A, const void* B) const
        {
            if (Handle) return *static_cast<void* const*>(A) == *static_cast<void* const*>(B);
            if (EqualsFunction) return Invoke(Engine, EqualsFunction, A, B) != 0;
            if (Type.GetTokenType() == ttFloat) return *static_cast<const float*>(A) == *static_cast<const float*>(B);
            if (Type.GetTokenType() == ttDouble) return *static_cast<const double*>(A) == *static_cast<const double*>(B);
            return FMemory::Memcmp(A, B, Size) == 0;
        }
        bool Managed() const { return Object && ((Handle && !(Object->flags & asOBJ_NOCOUNT)) || (Object->flags & asOBJ_GC)); }
        void Enum(asCScriptEngine& Engine, void* Address) const
        {
            if (!Managed()) return;
            if (Handle) { if (void* Held = *static_cast<void**>(Address)) Engine.GCEnumCallback(Held); }
            else Engine.ForwardGCEnumReferences(Address, Object);
        }
    };
    struct FTemporary
    {
        const FElement& Element; asCScriptEngine& Engine; void* Address; bool Constructed = false;
        FTemporary(const FElement& InElement, asCScriptEngine& InEngine) : Element(InElement), Engine(InEngine), Address(FMemory::Malloc(Element.Size, Element.Alignment)) {}
        ~FTemporary() { if (Constructed) Element.Destroy(Engine, Address); FMemory::Free(Address); }
        bool Copy(const void* Source) { return Constructed = Address && Element.CopyTo(Engine, Address, Source); }
        void Relocate(void* Destination) { FMemory::Memcpy(Destination, Address, Element.Size); Constructed = false; }
    };

    // Array outputs share the registered sibling template and the source graph's
    // actual element identity, including mutable source-class handle arguments.
    asCQualType DescribeArrayType(asCASTContext& Context,const asCGenericType& Owner,asCQualType Element)
    {
        const auto* Template=dyn_cast<asCNominalType>(Owner.GetTemplateType()); if(!Template) return {};
        auto& Registry=Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
        if(Registry.ResolveNominalType(Template->GetDeclarationIdentity(),Descriptor)!=asETypeIdentityStatus::Succeeded) return {};
        Descriptor.Name=TEXT("TArray"); Descriptor.GenericArity=1;
        asSStableKey Declaration,BareKey,InstanceKey,ElementKey;
        if(Registry.InternNominalType(Descriptor,Declaration)!=asETypeIdentityStatus::Succeeded) return {};
        asSStableTypeUseDescriptor Use; Use.Kind=asETypeUseKind::Nominal; Use.Declaration=Declaration;
        if(Registry.InternTypeUse(Use,BareKey)!=asETypeIdentityStatus::Succeeded
            || Element.GetStableIdentity(Registry,ElementKey)!=asETypeIdentityStatus::Succeeded) return {};
        Use.Arguments.Add(ElementKey);
        if(Registry.InternTypeUse(Use,InstanceKey)!=asETypeIdentityStatus::Succeeded) return {};
        auto* Generic=Context.GetGenericType(Context.GetNominalType(Declaration,BareKey),{Element},InstanceKey);
        asCQualType Result; asCQualType::TryCreate(Generic,asETypeQualifiers::None,Result); return Result;
    }
    asCObjectType* GetArrayType(asCDefinitions& Definitions,asCObjectType& Owner,const asCDataType& Element)
    {
        auto* Root=Owner.GetTemplateDefinition()->GetDefinitions();
        auto* Template=CastToObjectType(Root->FindType("TArray")); if(!Template) return nullptr;
        const auto Arguments=MakeArrayView(&Element,1);
        TArray<asCDefinitions*> Pending{&Definitions}; TSet<asCDefinitions*> Visited;
        while(!Pending.IsEmpty())
        {
            auto* Set=Pending.Pop(EAllowShrinking::No); if(Visited.Contains(Set)) continue; Visited.Add(Set);
            if(auto* Existing=Set->FindTemplateInstance(Template,Arguments)) return Existing;
            Pending.Append(Set->GetDependencies());
        }
        auto Context=ConstCastSharedPtr<asCTypeContext>(Definitions.GetIdentityContext()); if(!Context) return nullptr;
        auto& Registry=Context->GetIdentityRegistry(); asSStableTypeUseDescriptor Use;
        Use.Kind=asETypeUseKind::Nominal; Use.Declaration=Template->GetStableKey();
        asCASTContext Types{asCSourceManager(),Context.ToSharedRef()}; asSStableKey ElementKey,Key;
        if(asCallAssessment::QualTypeFromHost(Types,Element).GetStableIdentity(Registry,ElementKey)!=asETypeIdentityStatus::Succeeded) return nullptr;
        Use.Arguments.Add(ElementKey); if(Registry.InternTypeUse(Use,Key)!=asETypeIdentityStatus::Succeeded) return nullptr;
        asCObjectType* Result=nullptr;
        if(Root==&Definitions) return Definitions.CreateHostTemplateInstance(*Template,Key,Arguments,Result)==asEDefinitionResult::Succeeded?Result:nullptr;
        if(auto* Type=Element.GetTypeInfo();Type&&!Type->GetDefinitions()->IsFrozen())
            return Definitions.CreateTemplateInstance(*Template,Key,Arguments,Result)==asEDefinitionResult::Succeeded?Result:nullptr;
        asCDefinitionGraphLease Graph;
        if(Root->MaterializeNativeTemplate(*Template,Key,Arguments,Graph,Definitions.GetIdentityContext())!=asEDefinitionResult::Succeeded||!Graph
            ||Definitions.AddDependency(Graph.Get())!=asEDefinitionResult::Succeeded
            ||Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease,ESPMode::ThreadSafe>(Graph))!=asEDefinitionResult::Succeeded) return nullptr;
        return CastToObjectType(Graph->FindType(Key));
    }

    template <bool IsMap> struct TOperations
    {
        using Container = std::conditional_t<IsMap, FScriptMap, FScriptSet>;
        FElement Key, Value;
        FScriptMapLayout MapLayout{};
        FScriptSetLayout SetLayout{};
        decltype(auto) Layout() const { if constexpr (IsMap) return (MapLayout); else return (SetLayout); }
        void* Pair(Container& Items, int32 Index) const { return Items.GetData(Index, Layout()); }
        void* ValueAt(void* PairAddress) const { return static_cast<uint8*>(PairAddress) + MapLayout.ValueOffset; }
        void DestroyPair(asCScriptEngine& Engine, void* Address) const
        { if constexpr (IsMap) Value.Destroy(Engine, ValueAt(Address)); Key.Destroy(Engine, Address); }
        void DestroyAll(asCScriptEngine& Engine, Container& Items) const
        { for (int32 Index = Items.GetMaxIndex(); Index-- > 0;) if (Items.IsValidIndex(Index)) DestroyPair(Engine, Pair(Items, Index)); }
        int32 Find(asCScriptEngine& Engine, Container& Items, const void* Address) const
        {
            auto Hash = [&](const void* P) { return Key.Hash(Engine, P); };
            auto Equal = [&](const void* A, const void* B) { return Key.Equal(Engine, A, B); };
            if constexpr (IsMap) return Items.FindPairIndex(Address, Layout(), Hash, Equal);
            else return Items.FindIndex(Address, Layout(), Hash, Equal);
        }
        bool AddCopy(asCScriptEngine& Engine, Container& Items, const void* K, const void* V = nullptr) const
        {
            if(!CanMutate(Engine,&Items)) return false;
            // Preserve aliased keys/values before the UE container grows or replaces a pair.
            FTemporary SavedKey(Key, Engine);
            if (!SavedKey.Copy(K)) return false;
            auto Hash = [&](const void* P) { return Key.Hash(Engine, P); };
            auto Equal = [&](const void* A, const void* B) { return Key.Equal(Engine, A, B); };
            if constexpr (IsMap)
            {
                FTemporary SavedValue(Value, Engine);
                if (!SavedValue.Copy(V)) return false;
                Items.Add(SavedKey.Address, SavedValue.Address, Layout(), Hash, Equal,
                    [&](void* P) { SavedKey.Relocate(P); }, [&](void* P) { SavedValue.Relocate(P); },
                    [&](void*) {}, [&](void* P) { Key.Destroy(Engine, P); }, [&](void* P) { Value.Destroy(Engine, P); });
            }
            else Items.Add(SavedKey.Address, Layout(), Hash, Equal,
                [&](void* P) { SavedKey.Relocate(P); }, [&](void* P) { Key.Destroy(Engine, P); });
            return !Failed(Engine);
        }
        bool Assign(asCScriptEngine& Engine, Container& Destination, Container& Source) const
        {
            if(!CanMutate(Engine,&Destination)) return false;
            if (&Destination == &Source) return true;
            Container Copy;
            ON_SCOPE_EXIT { DestroyAll(Engine, Copy); };
            for (int32 Index = 0; Index < Source.GetMaxIndex(); ++Index) if (Source.IsValidIndex(Index))
            {
                void* P = Pair(Source, Index);
                if (!AddCopy(Engine, Copy, P, IsMap ? ValueAt(P) : nullptr)) return false;
            }
            DestroyAll(Engine, Destination); Destination.MoveAssign(Copy, Layout()); return true;
        }
        void Remove(asCScriptEngine& Engine, Container& Items, int32 Index) const
        {
#if UE_USE_COMPACT_SET_AS_DEFAULT
            Items.RemoveAt(Index, Layout(), [&](const void* P) { return Key.Hash(Engine, P); }, [&](void* P) { DestroyPair(Engine, P); });
#else
            DestroyPair(Engine, Pair(Items, Index)); Items.RemoveAt(Index, Layout());
#endif
        }
        bool CopyFound(asCScriptEngine& Engine,Container& Items,const void* K,void* Output) const
        {
            FMapReadScope Read(&Items); const int32 Index=Find(Engine,Items,K);
            if(Index==INDEX_NONE||Failed(Engine)) return false;
            FTemporary Copy(Value,Engine); if(!Copy.Copy(ValueAt(Pair(Items,Index)))) return false;
            // Capture first: Output may be the very map value being copied.
            Value.Destroy(Engine,Output); Copy.Relocate(Output); return !Failed(Engine);
        }
        bool Export(asCScriptEngine& Engine,Container& Items,FScriptArray& Output,const FElement& Element,bool Values) const
        {
            if(Items.Num()==0) return true;
            if(Items.Num()>MAX_int32-Output.Num()) return Fail(Engine,"Map export exceeds the maximum array count.");
            FMapReadScope Read(&Items); FScriptArray Copy; int32 Constructed=0;
            ON_SCOPE_EXIT { for(int32 I=0;I<Constructed;++I) Element.Destroy(Engine,static_cast<uint8*>(Copy.GetData())+I*Element.Size); };
            Copy.Add(Items.Num()+Output.Num(),Element.Size,Element.Alignment);
            const auto Append=[&](const void* Address)
            {
                void* Destination=static_cast<uint8*>(Copy.GetData())+Constructed*Element.Size;
                if(!Element.CopyTo(Engine,Destination,Address)) return false;
                ++Constructed; return true;
            };
            for(int32 I=0;I<Items.GetMaxIndex();++I) if(Items.IsValidIndex(I))
            { void* P=Pair(Items,I); if(!Append(Values?ValueAt(P):P)) return false; }
            // The retained API inserts at the front; existing outputs remain a suffix.
            for(int32 I=0;I<Output.Num();++I)
                if(!Append(static_cast<uint8*>(Output.GetData())+I*Element.Size)) return false;
            for(int32 I=0;I<Output.Num();++I) Element.Destroy(Engine,static_cast<uint8*>(Output.GetData())+I*Element.Size);
            Output.MoveAssign(Copy,Element.Size,Element.Alignment); Constructed=0; return !Failed(Engine);
        }
        static void FindValue(asIScriptGeneric* Call)
        { Call->SetReturnByte(Ops(Call).CopyFound(Engine(Call),Self(Call),Call->GetArgAddress(0),Call->GetArgAddress(1))); }
        static void GetKeys(asIScriptGeneric* Call)
        { Ops(Call).Export(Engine(Call),Self(Call),*static_cast<FScriptArray*>(Call->GetArgAddress(0)),Ops(Call).Key,false); }
        static void GetValues(asIScriptGeneric* Call)
        { Ops(Call).Export(Engine(Call),Self(Call),*static_cast<FScriptArray*>(Call->GetArgAddress(0)),Ops(Call).Value,true); }
        static TOperations& Ops(asIScriptGeneric* Call) { return *static_cast<TOperations*>(Call->GetAuxiliary()); }
        static asCScriptEngine& Engine(asIScriptGeneric* Call) { return *static_cast<asCScriptEngine*>(Call->GetEngine()); }
        static Container& Self(asIScriptGeneric* Call) { return *static_cast<Container*>(Call->GetObject()); }
        static void Construct(asIScriptGeneric* Call) { new (Call->GetObject()) Container(); }
        static void CopyConstruct(asIScriptGeneric* Call)
        { Construct(Call); if (!Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<Container*>(Call->GetArgAddress(0)))) Self(Call).~Container(); }
        static void Destruct(asIScriptGeneric* Call) { Ops(Call).DestroyAll(Engine(Call), Self(Call)); Self(Call).~Container(); }
        static void Assign(asIScriptGeneric* Call)
        { if (Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<Container*>(Call->GetArgAddress(0)))) Call->SetReturnAddress(Call->GetObject()); }
        static void Add(asIScriptGeneric* Call)
        { Ops(Call).AddCopy(Engine(Call), Self(Call), Call->GetArgAddress(0), IsMap ? Call->GetArgAddress(1) : nullptr); }
        static void Contains(asIScriptGeneric* Call) { Call->SetReturnByte(Ops(Call).Find(Engine(Call), Self(Call), Call->GetArgAddress(0)) != INDEX_NONE); }
        static void Remove(asIScriptGeneric* Call)
        {
            if(!CanMutate(Engine(Call),Call->GetObject())) return;
            const int32 Index = Ops(Call).Find(Engine(Call), Self(Call), Call->GetArgAddress(0));
            if (Index != INDEX_NONE && !Failed(Engine(Call))) Ops(Call).Remove(Engine(Call), Self(Call), Index);
            Call->SetReturnByte(Index != INDEX_NONE);
        }
        static void Num(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Num()); }
        static void IsEmpty(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).Num() == 0); }
        static void Clear(asIScriptGeneric* Call)
        {
            if(!CanMutate(Engine(Call),Call->GetObject())) return;
            const int32 Slack = Call->GetArgCount() ? static_cast<int32>(Call->GetArgDWord(0)) : 0;
            if (Slack < 0) { Fail(Engine(Call), "Container reserve size cannot be negative."); return; }
            Ops(Call).DestroyAll(Engine(Call), Self(Call)); Self(Call).Empty(Slack, Ops(Call).Layout());
        }
        static void Index(asIScriptGeneric* Call)
        {
            if(!Call->GetFunction()->IsReadOnly()&&!CanMutate(Engine(Call),Call->GetObject())) return;
            const int32 Found = Ops(Call).Find(Engine(Call), Self(Call), Call->GetArgAddress(0));
            if (Found == INDEX_NONE) { Fail(Engine(Call), "Map key was not found."); return; }
            Call->SetReturnAddress(Ops(Call).ValueAt(Ops(Call).Pair(Self(Call), Found)));
        }
        static void Enum(asIScriptGeneric* Call)
        {
            for (int32 Index = 0; Index < Self(Call).GetMaxIndex(); ++Index) if (Self(Call).IsValidIndex(Index))
            {
                void* P = Ops(Call).Pair(Self(Call), Index); Ops(Call).Key.Enum(Engine(Call), P);
                if constexpr (IsMap) Ops(Call).Value.Enum(Engine(Call), Ops(Call).ValueAt(P));
            }
        }
        static void Release(asIScriptGeneric* Call)
        { Ops(Call).DestroyAll(Engine(Call), Self(Call)); Self(Call).Empty(0, Ops(Call).Layout()); }
    };

    template <bool IsMap> bool Describe(asCASTContext& Context, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
    {
        const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType());
        if (!Template || Generic.GetArguments().Num() != (IsMap ? 2 : 1)) return false;
        const auto Q = [](asCQualType Type, asETypeQualifiers Flags)
        { asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result; };
        asCQualType Self, Void, Int, Bool;
        asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Self);
        asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
        asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Int32), asETypeQualifiers::None, Int);
        asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, Bool);
        const auto Ref = asETypeQualifiers::Reference, ConstRef = Ref | asETypeQualifiers::Const;
        const auto Key = Generic.GetArguments()[0];
        using Kind = asEFunctionIdentityKind; using Mode = asEParameterPassingMode;
        const auto Add = [&](const char* Name, Kind K, asCQualType Return, TArray<asCQualType> Parameters,
            TArray<FString> Names, TArray<Mode> Modes, bool Const = false, TArray<bool> Defaults = {})
        {
            asSExternalCallable Decl;
            if (!DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(), Name, K,
                Return, MoveTemp(Parameters), MoveTemp(Names), MoveTemp(Modes), Const, Decl)) return false;
            Decl.ParameterHasDefault = MoveTemp(Defaults); Out.Add(MoveTemp(Decl)); return true;
        };
        const char* Name = IsMap ? "TMap" : "TSet";
        if (!Add(Name, Kind::Constructor, Void, {}, {}, {})
            || !Add(Name, Kind::Constructor, Void, {Q(Self, ConstRef)}, {TEXT("Other")}, {Mode::In})
            || !Add(IsMap ? "~TMap" : "~TSet", Kind::Destructor, Void, {}, {}, {})
            || !Add("opAssign", Kind::Method, Q(Self, Ref), {Q(Self, ConstRef)}, {TEXT("Other")}, {Mode::In})
            || !Add("Contains", Kind::Method, Bool, {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In}, true)
            || !Add("Remove", Kind::Method, Bool, {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In})
            || !Add("Num", Kind::Method, Int, {}, {}, {}, true) || !Add("IsEmpty", Kind::Method, Bool, {}, {}, {}, true)
            || !Add("Empty", Kind::Method, Void, {Int}, {TEXT("Slack")}, {Mode::Value}, false, {true})
            || !Add("Reset", Kind::Method, Void, {}, {}, {})) return false;
        if constexpr (IsMap)
        {
            const auto Value = Generic.GetArguments()[1];
            const auto Keys=DescribeArrayType(Context,Generic,Key),Values=DescribeArrayType(Context,Generic,Value);
            if(!Keys.GetType()||!Values.GetType()) return false;
            return Add("Add", Kind::Method, Void, {Q(Key, ConstRef), Q(Value, ConstRef)}, {TEXT("Key"), TEXT("Value")}, {Mode::In, Mode::In})
                && Add("opIndex", Kind::Method, Q(Value, Ref), {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In})
                && Add("opIndex", Kind::Method, Q(Value, ConstRef), {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In}, true)
                && Add("Find",Kind::Method,Bool,{Q(Key,ConstRef),Q(Value,Ref)},{TEXT("Key"),TEXT("OutValue")},{Mode::In,Mode::Out},true)
                && Add("GetKeys",Kind::Method,Void,{Q(Keys,Ref)},{TEXT("OutKeys")},{Mode::InOut},true)
                && Add("GetValues",Kind::Method,Void,{Q(Values,Ref)},{TEXT("OutValues")},{Mode::InOut},true);
        }
        else return Add("Add", Kind::Method, Void, {Q(Key, ConstRef)}, {TEXT("Value")}, {Mode::In});
    }

    template <bool IsMap> bool Bind(asCDefinitions& Definitions, asCObjectType& Instance)
    {
        using Ops = TOperations<IsMap>; using Kind = asEFunctionIdentityKind;
        if (Instance.templateSubTypes.GetLength() != (IsMap ? 2 : 1) || !Instance.GetTemplateDefinition()) return false;
        auto Operations = MakeShared<Ops, ESPMode::ThreadSafe>();
        if (!Operations->Key.Initialize(Instance.templateSubTypes[0], true)) return false;
        if constexpr (IsMap)
        {
            if (!Operations->Value.Initialize(Instance.templateSubTypes[1], false)) return false;
            Operations->MapLayout = FScriptMap::GetScriptLayout(Operations->Key.Size, Operations->Key.Alignment, Operations->Value.Size, Operations->Value.Alignment);
        }
        else Operations->SetLayout = FScriptSet::GetScriptLayout(Operations->Key.Size, Operations->Key.Alignment);
        if (Definitions.RetainNativeResource(Operations) != asEDefinitionResult::Succeeded) return false;
        const auto MakeParameter = [](const char* Name, asCDataType Type, bool Reference)
        {
            asSDefinitionParameter P; P.Name = Name; P.Type = Type;
            if (Reference) { P.Type.MakeReadOnly(true); P.Type.MakeReference(true); P.Flags = asTM_INREF; }
            return P;
        };
        const asCDataType Self = asCDataType::CreateType(&Instance, false), Void = Definitions.Primitive(ttVoid), Bool = Definitions.Primitive(ttBool);
        asCDataType SelfRef = Self; SelfRef.MakeReference(true);
        const auto Other = MakeParameter("Other", Self, true), Key = MakeParameter(IsMap ? "Key" : "Value", Operations->Key.Type, true);
        auto Slack = MakeParameter("Slack", Definitions.Primitive(ttInt), false); Slack.DefaultArgument = "0";
        const auto Add = [&](const char* Name, Kind K, const asCDataType& Return, TConstArrayView<asSDefinitionParameter> Params,
            bool Const, asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX)
        { return BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), Name, K, Return, Params, Const, Callback, Behaviour); };
        if (Operations->Key.Managed() || (IsMap && Operations->Value.Managed()))
        {
            Instance.flags |= asOBJ_GC;
            if (!Add("__gcEnumReferences", Kind::Behaviour, Void, {}, false, &Ops::Enum, asBEHAVE_ENUMREFS)
                || !Add("__gcReleaseReferences", Kind::Behaviour, Void, {}, false, &Ops::Release, asBEHAVE_RELEASEREFS)) return false;
        }
        if (!Add(Instance.GetName(), Kind::Constructor, Void, {}, false, &Ops::Construct, asBEHAVE_CONSTRUCT)
            || !Add(Instance.GetName(), Kind::Constructor, Void, MakeArrayView(&Other, 1), false, &Ops::CopyConstruct, asBEHAVE_CONSTRUCT)
            || !Add(IsMap ? "~TMap" : "~TSet", Kind::Destructor, Void, {}, false, &Ops::Destruct, asBEHAVE_DESTRUCT)
            || !Add("opAssign", Kind::Method, SelfRef, MakeArrayView(&Other, 1), false, static_cast<asGENFUNC_t>(&Ops::Assign))
            || !Add("Contains", Kind::Method, Bool, MakeArrayView(&Key, 1), true, &Ops::Contains)
            || !Add("Remove", Kind::Method, Bool, MakeArrayView(&Key, 1), false, static_cast<asGENFUNC_t>(&Ops::Remove))
            || !Add("Num", Kind::Method, Definitions.Primitive(ttInt), {}, true, &Ops::Num)
            || !Add("IsEmpty", Kind::Method, Bool, {}, true, &Ops::IsEmpty)
            || !Add("Empty", Kind::Method, Void, MakeArrayView(&Slack, 1), false, &Ops::Clear)
            || !Add("Reset", Kind::Method, Void, {}, false, &Ops::Clear)) return false;
        if constexpr (IsMap)
        {
            auto* Keys=GetArrayType(Definitions,Instance,Operations->Key.Type);
            auto* Values=GetArrayType(Definitions,Instance,Operations->Value.Type);
            if(!Keys||!Values) return false;
            asSDefinitionParameter OutValue; OutValue.Name="OutValue"; OutValue.Type=Operations->Value.Type;
            OutValue.Type.MakeReference(true); OutValue.Flags=asTM_OUTREF;
            const asSDefinitionParameter Lookup[]={Key,OutValue};
            asSDefinitionParameter OutKeys; OutKeys.Name="OutKeys"; OutKeys.Type=asCDataType::CreateType(Keys,false);
            OutKeys.Type.MakeReference(true); OutKeys.Flags=asTM_INOUTREF;
            asSDefinitionParameter OutValues; OutValues.Name="OutValues"; OutValues.Type=asCDataType::CreateType(Values,false);
            OutValues.Type.MakeReference(true); OutValues.Flags=asTM_INOUTREF;
            const asSDefinitionParameter Parameters[] = {Key, MakeParameter("Value", Operations->Value.Type, true)};
            asCDataType ValueRef = Operations->Value.Type; ValueRef.MakeReference(true);
            if (!Add("Add", Kind::Method, Void, MakeArrayView(Parameters), false, &Ops::Add)
                || !Add("opIndex", Kind::Method, ValueRef, MakeArrayView(&Key, 1), false, &Ops::Index)) return false;
            ValueRef.MakeReadOnly(true);
            return Add("opIndex", Kind::Method, ValueRef, MakeArrayView(&Key, 1), true, &Ops::Index)
                && Add("Find",Kind::Method,Bool,MakeArrayView(Lookup),true,&Ops::FindValue)
                && Add("GetKeys",Kind::Method,Void,MakeArrayView(&OutKeys,1),true,&Ops::GetKeys)
                && Add("GetValues",Kind::Method,Void,MakeArrayView(&OutValues,1),true,&Ops::GetValues);
        }
        else return Add("Add", Kind::Method, Void, MakeArrayView(&Key, 1), false, &Ops::Add);
    }
}
bool DescribeNativeMapInstance(asCASTContext& C, const asCGenericType& T, TArray<asSExternalCallable>& Out) { return NativeMapSetBinding::Describe<true>(C, T, Out); }
bool DescribeNativeSetInstance(asCASTContext& C, const asCGenericType& T, TArray<asSExternalCallable>& Out) { return NativeMapSetBinding::Describe<false>(C, T, Out); }
bool BindNativeMapInstance(asCDefinitions& D, asCObjectType& T) { return NativeMapSetBinding::Bind<true>(D, T); }
bool BindNativeSetInstance(asCDefinitions& D, asCObjectType& T) { return NativeMapSetBinding::Bind<false>(D, T); }
}
