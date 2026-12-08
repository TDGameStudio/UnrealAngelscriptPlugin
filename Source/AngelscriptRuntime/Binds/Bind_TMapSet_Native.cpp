#include "Binds/Bind_TMapSet_Native.h"
#include "Binds/Bind_NativeContainerFunctions.h"
#include "AngelscriptEngine.h"
#include "AngelscriptType.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "Containers/ScriptArray.h"
#include "Misc/ScopeExit.h"
#include "as_context.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_vm_object.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"

namespace UE::Angelscript::Private
{
    struct FNativeMapIteratorOwner
    {
        FScriptMap* Map=nullptr;
        void* Operations=nullptr;
        asCScriptEngine* Engine=nullptr;
        int32 Holds=0;
        uint32 Revision=0;
        bool Alive=true;
    };

    struct FNativeSetIteratorOwner
    {
        FScriptSet* Set=nullptr;
        void* Operations=nullptr;
        asCScriptEngine* Engine=nullptr;
        int32 Holds=0;
        bool Alive=true;
    };

namespace NativeMapSetBinding
{
    bool Failed(asCScriptEngine& Engine)
    {
        if (auto* Tld = asCThreadManager::GetLocalData(); Tld && Tld->activeExecution && Tld->activeExecution->jitEngine == &Engine)
        {
            return Tld->activeExecution->bExceptionThrown;
        }
        const asIScriptContext* Context = asGetActiveContext();
        return Context && Context->GetEngine() == &Engine && Context->GetState() == asEXECUTION_EXCEPTION;
    }
    bool Fail(asCScriptEngine& Engine, const char* Message)
    {
        if (auto* Tld = asCThreadManager::GetLocalData(); Tld && Tld->activeExecution && Tld->activeExecution->jitEngine == &Engine)
        {
            FAngelscriptEngine::Throw(Message);
            return false;
        }
        if (asIScriptContext* Context = asGetActiveContext(); Context && Context->GetEngine() == &Engine) Context->SetException(Message);
        return false;
    }

    thread_local TMap<const FScriptMap*,TWeakPtr<FNativeMapIteratorOwner,ESPMode::ThreadSafe>> IteratorOwners;
    TSharedPtr<FNativeMapIteratorOwner,ESPMode::ThreadSafe> IteratorOwner(FScriptMap& Map,asCScriptEngine& Engine,void* Operations)
    {
        if(auto* Weak=IteratorOwners.Find(&Map))
            if(auto Existing=Weak->Pin();Existing&&Existing->Alive)
            {
                if(Existing->Engine==&Engine&&Existing->Operations==Operations) return Existing;
                Existing->Alive=false; Existing->Map=nullptr; Existing->Operations=nullptr; Existing->Engine=nullptr;
            }
        auto Owner=MakeShared<FNativeMapIteratorOwner,ESPMode::ThreadSafe>();
        Owner->Map=&Map; Owner->Operations=Operations; Owner->Engine=&Engine;
        IteratorOwners.Add(&Map,Owner); return Owner;
    }
    void InvalidateIterators(FScriptMap& Map)
    {
        if(auto* Weak=IteratorOwners.Find(&Map)) if(auto Owner=Weak->Pin())
        { Owner->Alive=false; Owner->Map=nullptr; Owner->Operations=nullptr; Owner->Engine=nullptr; }
        IteratorOwners.Remove(&Map);
    }
    int32 NextMapIndex(const FScriptMap& Map,int32 Index)
    { for(++Index;Index<Map.GetMaxIndex();++Index) if(Map.IsValidIndex(Index)) return Index; return INDEX_NONE; }
    void HoldIterator(FNativeMapIterator& Iterator) { if(Iterator.Owner) ++Iterator.Owner->Holds; }
    void ReleaseIterator(FNativeMapIterator& Iterator)
    {
        if(!Iterator.Owner) return;
        check(Iterator.Owner->Holds>0);
        if(--Iterator.Owner->Holds==0&&Iterator.Owner->Map) IteratorOwners.Remove(Iterator.Owner->Map);
    }
    bool MapIsIterated(const void* Address)
    {
        if(auto* Weak=IteratorOwners.Find(static_cast<const FScriptMap*>(Address)))
            if(auto Owner=Weak->Pin()) return Owner->Alive&&Owner->Holds>0;
        return false;
    }

    thread_local TMap<const FScriptSet*,TWeakPtr<FNativeSetIteratorOwner,ESPMode::ThreadSafe>> SetIteratorOwners;
    TSharedPtr<FNativeSetIteratorOwner,ESPMode::ThreadSafe> SetIteratorOwner(FScriptSet& Set,asCScriptEngine& Engine,void* Operations)
    {
        if(auto* Weak=SetIteratorOwners.Find(&Set)) if(auto Owner=Weak->Pin();Owner&&Owner->Alive)
        {
            if(Owner->Engine==&Engine&&Owner->Operations==Operations) return Owner;
            Owner->Alive=false; Owner->Set=nullptr; Owner->Operations=nullptr; Owner->Engine=nullptr;
        }
        auto Owner=MakeShared<FNativeSetIteratorOwner,ESPMode::ThreadSafe>();
        Owner->Set=&Set; Owner->Engine=&Engine; Owner->Operations=Operations;
        SetIteratorOwners.Add(&Set,Owner); return Owner;
    }
    void InvalidateSetIterators(FScriptSet& Set)
    {
        if(auto* Weak=SetIteratorOwners.Find(&Set)) if(auto Owner=Weak->Pin())
        { Owner->Alive=false; Owner->Set=nullptr; Owner->Operations=nullptr; Owner->Engine=nullptr; }
        SetIteratorOwners.Remove(&Set);
    }
    int32 NextSetIndex(const FScriptSet& Set,int32 Index)
    { for(++Index;Index<Set.GetMaxIndex();++Index) if(Set.IsValidIndex(Index)) return Index; return INDEX_NONE; }
    void HoldSetIterator(FNativeSetIterator& It) { if(It.Owner) ++It.Owner->Holds; }
    void ReleaseSetIterator(FNativeSetIterator& It)
    { if(It.Owner) { check(It.Owner->Holds>0); if(--It.Owner->Holds==0&&It.Owner->Set) SetIteratorOwners.Remove(It.Owner->Set); } }
    bool SetIsIterated(const void* Address)
    {
        if(auto* Weak=SetIteratorOwners.Find(static_cast<const FScriptSet*>(Address)))
            if(auto Owner=Weak->Pin()) return Owner->Alive&&Owner->Holds>0;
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
    { return !ReadDepths.Contains(Address) || Fail(Engine,"Cannot modify a container during a read copy."); }

    bool CanRestructure(asCScriptEngine& Engine,const void* Address)
    {
        return CanMutate(Engine,Address)
            && (!MapIsIterated(Address)||Fail(Engine,"Cannot modify a map while iterating."))
            && (!SetIsIterated(Address)||Fail(Engine,"Cannot modify a set while iterating."));
    }

    struct FElement
    {
        asCDataType Type;
        asCObjectType* Object = nullptr;
        const asSNativeReferenceStorage* NativeReference = nullptr;
        int32 Size = 0;
        uint32 Alignment = 1;
        bool Handle = false;
        asCScriptFunction* Copy = nullptr;
        asCScriptFunction* HashFunction = nullptr;
        asCScriptFunction* EqualsFunction = nullptr;

        void* ReadHandle(const void* Address) const
        {
            return NativeReference ? NativeReference->Read(const_cast<void*>(Address), Object) : *static_cast<void* const*>(Address);
        }

        bool Initialize(const asCDataType& InType, bool RequireHash)
        {
            Type = InType; Object = CastToObjectType(Type.GetTypeInfo());
            Handle = Type.IsObjectHandle() || (Object && (Object->flags & asOBJ_REF));
            NativeReference = (Handle && Object && Object->GetNativeReferenceStorage().Size)
                ? &Object->GetNativeReferenceStorage() : nullptr;
            asUINT NativeSize = 0, NativeAlignment = 0;
            if (NativeReference)
            { Size = static_cast<int32>(NativeReference->Size); Alignment = NativeReference->Alignment; }
            else if (Object && !Handle && Object->GetDefinitions()->TryGetNativeLayout(*Object, NativeSize, NativeAlignment))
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
                    if (Method->name == "opEquals" && Method->GetParamCount() == 1
                        && Method->parameterTypes[0].GetTypeInfo() == Object && Method->returnType.GetTokenType() == ttBool) EqualsFunction = Method;
                }
                HashFunction = static_cast<asCScriptFunction*>(FAngelscriptType::FindScriptStructHashFunction(Object));
            }
            return Size > 0 && !Type.IsReference() && !Type.IsReadOnly()
                && (!Type.GetTypeInfo() || Object || Type.IsEnumType())
                && (!Object || Handle || (Object->flags & asOBJ_POD) || Copy)
                && (!RequireHash || !Object || Handle || (HashFunction && EqualsFunction));
        }
        bool CopyTo(asCScriptEngine& Engine, void* Destination, const void* Source, bool bNativeSource = true) const
        {
            if (Handle)
            {
                void* Value = bNativeSource ? ReadHandle(Source) : *static_cast<void* const*>(Source);
                if (NativeReference)
                {
                    FMemory::Memzero(Destination, Size);
                    NativeReference->Write(Destination, Value, Object);
                }
                else *static_cast<void**>(Destination) = Value;
                Engine.AddRefScriptObject(Value, Object); return true;
            }
            if (!Object || (Object->flags & asOBJ_POD)) { FMemory::Memcpy(Destination, Source, Size); return true; }
            if (Copy) if (auto Interface = Engine.AcquireSystemInterface(Copy))
            {
                Engine.CallObjectMethod(Destination, const_cast<void*>(Source), Interface.get(), Copy);
                return !Failed(Engine);
            }
            return Fail(Engine, "Container element has no usable copy constructor.");
        }
        bool CopyToVmOutput(asCScriptEngine& Engine, void* VmOutput, const void* NativeSource) const
        {
            if (Handle)
            {
                void* Value = ReadHandle(NativeSource);
                Engine.AddRefScriptObject(Value, Object);
                void* Previous = *static_cast<void**>(VmOutput);
                *static_cast<void**>(VmOutput) = Value;
                if (Previous) Engine.ReleaseScriptObject(Previous, Object);
                return true;
            }
            void* Temp = FMemory::Malloc(Size, Alignment);
            if (!Temp) return false;
            bool bCopied = CopyTo(Engine, Temp, NativeSource, true);
            if (!bCopied) { FMemory::Free(Temp); return false; }
            Destroy(Engine, VmOutput);
            FMemory::Memcpy(VmOutput, Temp, Size);
            FMemory::Free(Temp);
            return !Failed(Engine);
        }

        bool DefaultTo(asCScriptEngine& Engine,void* Destination) const
        {
            FMemory::Memzero(Destination,Size);
            if(Handle||!Object) return true;
            asCScriptFunction* Constructor=nullptr;
            for(asUINT I=0;I<Object->metadataBehaviours.GetLength();++I)
            {
                const auto& Entry=Object->metadataBehaviours[I];
                if(Entry.kind==asBEHAVE_CONSTRUCT&&Entry.function&&Entry.function->GetParamCount()==0)
                { Constructor=Entry.function; break; }
            }
            if(!Constructor) return (Object->flags&asOBJ_POD)||Fail(Engine,"Map value has no default constructor.");
            if(Constructor->funcType==asFUNC_SYSTEM)
            {
                auto Interface=Engine.AcquireSystemInterface(Constructor);
                if(!Interface) return Fail(Engine,"Map value default constructor is not bound.");
                Engine.CallObjectMethod(Destination,Interface.get(),Constructor);
                return !Failed(Engine);
            }
            if(Constructor->funcType!=asFUNC_SCRIPT) return Fail(Engine,"Map value default constructor is not executable.");
            auto* Outer=asGetActiveContext(); auto* Context=Engine.CreateContext();
            if(!Context) return Fail(Engine,"Could not create map value constructor context.");
            int Status=Context->Prepare(Constructor);
            if(Status>=0) Status=Context->SetObject(Destination);
            if(Status>=0) Status=Context->Execute();
            const FString Error=Status==asEXECUTION_FINISHED?FString():FString::Printf(TEXT("Map value default constructor failed: %s"),
                Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("could not prepare or execute"));
            Context->Release();
            if(!Error.IsEmpty()&&Outer&&Outer->GetEngine()==&Engine) Outer->SetException(TCHAR_TO_UTF8(*Error));
            return Status==asEXECUTION_FINISHED;
        }
        void Destroy(asCScriptEngine& Engine, void* Address) const
        {
            if (Handle)
            {
                void* Held = ReadHandle(Address);
                FMemory::Memzero(Address, Size);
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
            if (Handle) return GetTypeHash(ReadHandle(Address));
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
            case ttFloat: case ttFloat32: return GetTypeHash(*static_cast<const float*>(Address));
            case ttDouble: case ttFloat64: return GetTypeHash(*static_cast<const double*>(Address));
            default: Fail(Engine, "Container key has no supported hash operation."); return 0;
            }
        }
        bool Equal(asCScriptEngine& Engine, const void* A, const void* B) const
        {
            if (Handle) return ReadHandle(A) == ReadHandle(B);
            if (EqualsFunction) return Invoke(Engine, EqualsFunction, A, B) != 0;
            if (Type.GetTokenType() == ttFloat || Type.GetTokenType() == ttFloat32) return *static_cast<const float*>(A) == *static_cast<const float*>(B);
            if (Type.GetTokenType() == ttDouble || Type.GetTokenType() == ttFloat64) return *static_cast<const double*>(A) == *static_cast<const double*>(B);
            return FMemory::Memcmp(A, B, Size) == 0;
        }
        bool Comparable() const { return Handle || !Object || EqualsFunction; }
        bool Managed() const { return Object && ((Handle && !(Object->flags & asOBJ_NOCOUNT)) || (Object->flags & asOBJ_GC)); }
        void Enum(asCScriptEngine& Engine, void* Address) const
        {
            if (!Managed()) return;
            if (Handle) { if (void* Held = ReadHandle(Address)) Engine.GCEnumCallback(Held); }
            else Engine.ForwardGCEnumReferences(Address, Object);
        }
    };
    struct FTemporary
    {
        const FElement& Element; asCScriptEngine& Engine; void* Address; bool Constructed = false;
        FTemporary(const FElement& InElement, asCScriptEngine& InEngine) : Element(InElement), Engine(InEngine), Address(FMemory::Malloc(Element.Size, Element.Alignment)) {}
        ~FTemporary() { if (Constructed) Element.Destroy(Engine, Address); FMemory::Free(Address); }
        bool Copy(const void* Source, bool bNativeSource = true) { return Constructed = Address && Element.CopyTo(Engine, Address, Source, bNativeSource); }
        bool Default() { return Constructed=Address&&Element.DefaultTo(Engine,Address); }
        void Relocate(void* Destination) { FMemory::Memcpy(Destination, Address, Element.Size); Constructed = false; }
    };


    // Resolve siblings through the registered template and the actual source
    // argument identities, including mutable source-class handle types.
    asCQualType DescribeSiblingType(asCASTContext& Context,const asCGenericType& Owner,
        const TCHAR* Name,TConstArrayView<asCQualType> Arguments)
    {
        const auto* Template=dyn_cast<asCNominalType>(Owner.GetTemplateType()); if(!Template) return {};
        auto& Registry=Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
        if(Registry.ResolveNominalType(Template->GetDeclarationIdentity(),Descriptor)!=asETypeIdentityStatus::Succeeded) return {};
        Descriptor.Name=Name; Descriptor.GenericArity=Arguments.Num();
        asSStableKey Declaration,BareKey,InstanceKey;
        if(Registry.InternNominalType(Descriptor,Declaration)!=asETypeIdentityStatus::Succeeded) return {};
        asSStableTypeUseDescriptor Use; Use.Kind=asETypeUseKind::Nominal; Use.Declaration=Declaration;
        if(Registry.InternTypeUse(Use,BareKey)!=asETypeIdentityStatus::Succeeded) return {};
        for(const auto& Argument:Arguments)
        { asSStableKey Key; if(Argument.GetStableIdentity(Registry,Key)!=asETypeIdentityStatus::Succeeded) return {}; Use.Arguments.Add(Key); }
        if(Registry.InternTypeUse(Use,InstanceKey)!=asETypeIdentityStatus::Succeeded) return {};
        TArray<asCQualType> Types; Types.Append(Arguments);
        auto* Generic=Context.GetGenericType(Context.GetNominalType(Declaration,BareKey),MoveTemp(Types),InstanceKey);
        asCQualType Result; asCQualType::TryCreate(Generic,asETypeQualifiers::None,Result); return Result;
    }
    asCQualType DescribeArrayType(asCASTContext& Context,const asCGenericType& Owner,asCQualType Element)
    { return DescribeSiblingType(Context,Owner,TEXT("TArray"),MakeArrayView(&Element,1)); }
    asCObjectType* GetSiblingType(asCDefinitions& Definitions,asCObjectType& Owner,
        const char* Name,TConstArrayView<asCDataType> Arguments)
    {
        auto* Root=Owner.GetTemplateDefinition()->GetDefinitions();
        auto* Template=CastToObjectType(Root->FindType(Name)); if(!Template) return nullptr;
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
        asCASTContext Types{asCSourceManager(),Context.ToSharedRef()}; bool MutableArgument=false;
        for(const auto& Argument:Arguments)
        {
            asSStableKey Key;
            if(asCallAssessment::QualTypeFromHost(Types,Argument).GetStableIdentity(Registry,Key)!=asETypeIdentityStatus::Succeeded) return nullptr;
            Use.Arguments.Add(Key);
            if(auto* Type=Argument.GetTypeInfo();Type&&!Type->GetDefinitions()->IsFrozen()) MutableArgument=true;
        }
        asSStableKey Key; if(Registry.InternTypeUse(Use,Key)!=asETypeIdentityStatus::Succeeded) return nullptr;
        asCObjectType* Result=nullptr;
        if(Root==&Definitions) return Definitions.CreateHostTemplateInstance(*Template,Key,Arguments,Result)==asEDefinitionResult::Succeeded?Result:nullptr;
        if(MutableArgument) return Definitions.CreateTemplateInstance(*Template,Key,Arguments,Result)==asEDefinitionResult::Succeeded?Result:nullptr;
        asCDefinitionGraphLease Graph;
        if(Root->MaterializeNativeTemplate(*Template,Key,Arguments,Graph,Definitions.GetIdentityContext())!=asEDefinitionResult::Succeeded||!Graph
            ||Definitions.AddDependency(Graph.Get())!=asEDefinitionResult::Succeeded
            ||Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease,ESPMode::ThreadSafe>(Graph))!=asEDefinitionResult::Succeeded) return nullptr;
        return CastToObjectType(Graph->FindType(Key));
    }
    asCObjectType* GetArrayType(asCDefinitions& Definitions,asCObjectType& Owner,const asCDataType& Element)
    { return GetSiblingType(Definitions,Owner,"TArray",MakeArrayView(&Element,1)); }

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
        int32 Find(asCScriptEngine& Engine, Container& Items, const void* Address, bool bNativeKey = false) const
        {
            void* KeyStorage = nullptr;
            const void* LookupKey = Address;
            if (Key.NativeReference && !bNativeKey)
            {
                KeyStorage = FMemory::Malloc(Key.Size, Key.Alignment);
                FMemory::Memzero(KeyStorage, Key.Size);
                Key.NativeReference->Write(KeyStorage, *static_cast<void* const*>(Address), Key.Object);
                LookupKey = KeyStorage;
            }
            ON_SCOPE_EXIT { if (KeyStorage) FMemory::Free(KeyStorage); };
            auto Hash = [&](const void* P) { return Key.Hash(Engine, P); };
            auto Equal = [&](const void* A, const void* B) { return Key.Equal(Engine, A, B); };
            if constexpr (IsMap) return Items.FindPairIndex(LookupKey, Layout(), Hash, Equal);
            else return Items.FindIndex(LookupKey, Layout(), Hash, Equal);
        }
        bool AddCopy(asCScriptEngine& Engine, Container& Items, const void* K, const void* V = nullptr, bool bNativeSource = false) const
        {
            if(!CanRestructure(Engine,&Items)) return false;
            // Preserve aliased keys/values before the UE container grows or replaces a pair.
            FTemporary SavedKey(Key, Engine);
            if (!SavedKey.Copy(K, bNativeSource)) return false;
            auto Hash = [&](const void* P) { return Key.Hash(Engine, P); };
            auto Equal = [&](const void* A, const void* B) { return Key.Equal(Engine, A, B); };
            if constexpr (IsMap)
            {
                FTemporary SavedValue(Value, Engine);
                if (!SavedValue.Copy(V, bNativeSource)) return false;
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
            if(!CanRestructure(Engine,&Destination)) return false;
            if (&Destination == &Source) return true;
            Container Copy;
            ON_SCOPE_EXIT { DestroyAll(Engine, Copy); };
            for (int32 Index = 0; Index < Source.GetMaxIndex(); ++Index) if (Source.IsValidIndex(Index))
            {
                void* P = Pair(Source, Index);
                if (!AddCopy(Engine, Copy, P, IsMap ? ValueAt(P) : nullptr, true)) return false;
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
            FMapReadScope Read(&Items); const int32 Index=Find(Engine,Items,K,false);
            if(Index==INDEX_NONE||Failed(Engine)) return false;
            return Value.CopyToVmOutput(Engine,Output,ValueAt(Pair(Items,Index)));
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
        static void Equals(asIScriptGeneric* Call)
        {
            auto& E=Engine(Call); auto& O=Ops(Call); auto& Left=Self(Call);
            auto& Right=*static_cast<Container*>(Call->GetArgAddress(0));
            Call->SetReturnByte(false);
            if(!O.Key.Comparable() || (IsMap && !O.Value.Comparable()))
            {
                Fail(E,IsMap?"Cannot compare map key/value type for equality.":"Cannot compare set element type for equality."); return;
            }
            FMapReadScope ReadLeft(&Left),ReadRight(&Right);
            if(Left.Num()!=Right.Num()) return;
            for(int32 I=0;I<Left.GetMaxIndex();++I) if(Left.IsValidIndex(I))
            {
                void* Pair=O.Pair(Left,I); const int32 Found=O.Find(E,Right,Pair,true);
                if(Found==INDEX_NONE || Failed(E)) return;
                if constexpr(IsMap)
                    if(!O.Value.Equal(E,O.ValueAt(Pair),O.ValueAt(O.Pair(Right,Found))) || Failed(E)) return;
            }
            Call->SetReturnByte(true);
        }
        static void RemoveAndCopyValue(asIScriptGeneric* Call)
        {
            auto& E=Engine(Call); auto& O=Ops(Call); auto& Items=Self(Call);
            Call->SetReturnByte(false);
            if(!CanRestructure(E,&Items)) return;
            FMapReadScope Read(&Items);
            const int32 Index=O.Find(E,Items,Call->GetArgAddress(0),false);
            if(Index==INDEX_NONE || Failed(E)) return;
            if(!O.Value.CopyToVmOutput(E,Call->GetArgAddress(1),O.ValueAt(O.Pair(Items,Index)))) return;
            O.Remove(E,Items,Index); Call->SetReturnByte(!Failed(E));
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
        static void Destruct(asIScriptGeneric* Call)
        {
            if constexpr(IsMap) InvalidateIterators(Self(Call));
            else InvalidateSetIterators(Self(Call));
            Ops(Call).DestroyAll(Engine(Call),Self(Call)); Self(Call).~Container();
        }
        static void CreateIterator(asIScriptGeneric* Call)
        {
            if constexpr(IsMap)
            {
                auto* It=new(Call->GetAddressOfReturnLocation()) FNativeMapIterator();
                It->Owner=IteratorOwner(Self(Call),Engine(Call),&Ops(Call));
                It->NextIndex=NextMapIndex(Self(Call),INDEX_NONE);
                It->bCanProceed=It->NextIndex!=INDEX_NONE; It->Revision=It->Owner->Revision;
                HoldIterator(*It);
            }
            else
            {
                auto* It=new(Call->GetAddressOfReturnLocation()) FNativeSetIterator();
                It->Owner=SetIteratorOwner(Self(Call),Engine(Call),&Ops(Call));
                It->NextIndex=NextSetIndex(Self(Call),INDEX_NONE);
                It->bCanProceed=It->NextIndex!=INDEX_NONE; HoldSetIterator(*It);
            }
        }
        static void Assign(asIScriptGeneric* Call)
        { if (Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<Container*>(Call->GetArgAddress(0)))) Call->SetReturnAddress(Call->GetObject()); }
        static void Add(asIScriptGeneric* Call)
        { Ops(Call).AddCopy(Engine(Call), Self(Call), Call->GetArgAddress(0), IsMap ? Call->GetArgAddress(1) : nullptr); }

        static void AppendSet(asIScriptGeneric* Call)
        {
            if constexpr(!IsMap)
            {
                auto& E=Engine(Call); auto& O=Ops(Call); auto& Items=Self(Call);
                auto& Source=*static_cast<FScriptSet*>(Call->GetArgAddress(0));
                if(!CanRestructure(E,&Items)||&Items==&Source) return;
                FScriptSet Staged; ON_SCOPE_EXIT { O.DestroyAll(E,Staged); };
                {
                    FMapReadScope ReadDestination(&Items),ReadSource(&Source);
                    if(!O.Assign(E,Staged,Items)) return;
                    for(int32 I=0;I<Source.GetMaxIndex();++I) if(Source.IsValidIndex(I))
                        if(!O.AddCopy(E,Staged,O.Pair(Source,I),nullptr,true)) return;
                }
                O.DestroyAll(E,Items); Items.MoveAssign(Staged,O.Layout());
            }
        }
        static void AppendArray(asIScriptGeneric* Call)
        {
            if constexpr(!IsMap)
            {
                auto& E=Engine(Call); auto& O=Ops(Call); auto& Items=Self(Call);
                const auto& Source=*static_cast<const FScriptArray*>(Call->GetArgAddress(0));
                if(!CanRestructure(E,&Items)) return;
                FScriptSet Staged; ON_SCOPE_EXIT { O.DestroyAll(E,Staged); };
                {
                    FMapReadScope ReadDestination(&Items);
                    if(!O.Assign(E,Staged,Items)) return;
                    for(int32 I=0;I<Source.Num();++I)
                        if(!O.AddCopy(E,Staged,static_cast<const uint8*>(Source.GetData())+I*O.Key.Size,nullptr,true)) return;
                }
                O.DestroyAll(E,Items); Items.MoveAssign(Staged,O.Layout());
            }
        }
        static void FindOrAdd(asIScriptGeneric* Call)
        {
            auto& E=Engine(Call); auto& O=Ops(Call); auto& Items=Self(Call);
            if(!CanMutate(E,Call->GetObject())) return;
            const void* Key=Call->GetArgAddress(0);
            int32 Found=O.Find(E,Items,Key,false); if(Failed(E)) return;
            if(Found==INDEX_NONE)
            {
                if(!CanRestructure(E,Call->GetObject())) return;
                // Preserve the lookup key and supplied default across container
                // growth and constructors before returning an element reference.
                FTemporary SavedKey(O.Key,E); if(!SavedKey.Copy(Key,false)) return;
                FTemporary Value(O.Value,E);
                if(Call->GetArgCount()==2) { if(!Value.Copy(Call->GetArgAddress(1),false)) return; }
                else if(!Value.Default()) return;
                if(!O.AddCopy(E,Items,SavedKey.Address,Value.Address,true)) return;
                Found=O.Find(E,Items,SavedKey.Address,true);
                if(Found==INDEX_NONE||Failed(E)) { Fail(E,"Map default insertion could not be found."); return; }
            }
            Call->SetReturnAddress(O.ValueAt(O.Pair(Items,Found)));
        }
        static void Contains(asIScriptGeneric* Call) { Call->SetReturnByte(Ops(Call).Find(Engine(Call), Self(Call), Call->GetArgAddress(0)) != INDEX_NONE); }
        static void Remove(asIScriptGeneric* Call)
        {
            if(!CanRestructure(Engine(Call),Call->GetObject())) return;
            const int32 Index = Ops(Call).Find(Engine(Call), Self(Call), Call->GetArgAddress(0));
            if (Index != INDEX_NONE && !Failed(Engine(Call))) Ops(Call).Remove(Engine(Call), Self(Call), Index);
            Call->SetReturnByte(Index != INDEX_NONE);
        }
        static void Num(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Num()); }
        static void IsEmpty(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).Num() == 0); }
        static void Clear(asIScriptGeneric* Call)
        {
            if(!CanRestructure(Engine(Call),Call->GetObject())) return;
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
        {
            if constexpr(IsMap) InvalidateIterators(Self(Call));
            else InvalidateSetIterators(Self(Call));
            Ops(Call).DestroyAll(Engine(Call),Self(Call)); Self(Call).Empty(0,Ops(Call).Layout());
        }
    };

    FNativeMapIterator& IteratorSelf(asIScriptGeneric* Call) { return *static_cast<FNativeMapIterator*>(Call->GetObject()); }
    FNativeMapIteratorOwner* CheckIterator(asIScriptGeneric* Call,bool Current)
    {
        auto& It=IteratorSelf(Call); auto* Owner=It.Owner.Get();
        if(!Owner||!Owner->Alive||!Owner->Map||!Owner->Operations||Owner->Engine!=Call->GetEngine()||Owner->Revision!=It.Revision)
        { Fail(*static_cast<asCScriptEngine*>(Call->GetEngine()),"Map iterator has been invalidated."); return nullptr; }
        if(Current&&!Owner->Map->IsValidIndex(It.Index))
        { Fail(*Owner->Engine,"Iterator out of bounds."); return nullptr; }
        return Owner;
    }
    void ConstructIterator(asIScriptGeneric* Call) { new(Call->GetObject()) FNativeMapIterator(); }
    void CopyIterator(asIScriptGeneric* Call)
    {
        auto* It=new(Call->GetObject()) FNativeMapIterator(*static_cast<const FNativeMapIterator*>(Call->GetArgAddress(0)));
        HoldIterator(*It);
    }
    void AssignIterator(asIScriptGeneric* Call)
    {
        auto& It=IteratorSelf(Call); const auto& Other=*static_cast<const FNativeMapIterator*>(Call->GetArgAddress(0));
        if(&It!=&Other) { ReleaseIterator(It); It=Other; HoldIterator(It); }
        Call->SetReturnAddress(&It);
    }
    void DestroyIterator(asIScriptGeneric* Call) { auto& It=IteratorSelf(Call); ReleaseIterator(It); It.~FNativeMapIterator(); }
    void ProceedIterator(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,false); if(!Owner) return;
        auto& It=IteratorSelf(Call);
        if(It.NextIndex==INDEX_NONE||!Owner->Map->IsValidIndex(It.NextIndex)) { Fail(*Owner->Engine,"Iterator out of bounds."); return; }
        It.Index=It.NextIndex; It.NextIndex=NextMapIndex(*Owner->Map,It.Index); It.bCanProceed=It.NextIndex!=INDEX_NONE;
        Call->SetReturnAddress(&It);
    }
    void ReturnIteratorElement(asIScriptGeneric* Call,const FElement& Element,void* Address)
    {
        if(static_cast<asCScriptFunction*>(Call->GetFunction())->returnType.IsReference()) Call->SetReturnAddress(Address);
        else
        {
            // Readonly handle slots yield an owned copy, without making the pointee const.
            void* Object=Element.ReadHandle(Address);
            static_cast<asCScriptEngine*>(Call->GetEngine())->AddRefScriptObject(Object,Element.Object);
            Call->SetReturnAddress(Object);
        }
    }
    void IteratorKey(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,true); if(!Owner) return;
        const auto& Ops=*static_cast<TOperations<true>*>(Owner->Operations);
        ReturnIteratorElement(Call,Ops.Key,Ops.Pair(*Owner->Map,IteratorSelf(Call).Index));
    }
    void IteratorValue(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,true); if(!Owner) return;
        const auto& Ops=*static_cast<TOperations<true>*>(Owner->Operations);
        ReturnIteratorElement(Call,Ops.Value,Ops.ValueAt(Ops.Pair(*Owner->Map,IteratorSelf(Call).Index)));
    }
    void IteratorPair(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,true); if(!Owner) return;
        const auto& Ops=*static_cast<TOperations<true>*>(Owner->Operations);
        Call->SetReturnAddress(Ops.Pair(*Owner->Map,IteratorSelf(Call).Index));
    }

    struct FPairOperations
    {
        FElement Key;
        FElement Value;
        int32 ValueOffset = 0;

        static FPairOperations& Get(asIScriptGeneric* Call) { return *static_cast<FPairOperations*>(Call->GetAuxiliary()); }
        void* ValueAt(void* Pair) const { return static_cast<uint8*>(Pair) + ValueOffset; }
        const void* ValueAt(const void* Pair) const { return static_cast<const uint8*>(Pair) + ValueOffset; }

        static void Construct(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            Ops.Key.DefaultTo(Engine, Self);
            Ops.Value.DefaultTo(Engine, Ops.ValueAt(Self));
        }
        static void ConstructFromKV(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            Ops.Key.CopyTo(Engine, Self, Call->GetArgAddress(0), false);
            Ops.Value.CopyTo(Engine, Ops.ValueAt(Self), Call->GetArgAddress(1), false);
        }
        static void CopyConstruct(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            const void* Other = Call->GetArgAddress(0);
            Ops.Key.CopyTo(Engine, Self, Other, true);
            Ops.Value.CopyTo(Engine, Ops.ValueAt(Self), Ops.ValueAt(Other), true);
        }
        static void Destruct(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            Ops.Value.Destroy(Engine, Ops.ValueAt(Self));
            Ops.Key.Destroy(Engine, Self);
        }
        static void Assign(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            const void* Other = Call->GetArgAddress(0);
            if (Self != Other)
            {
                Ops.Key.Destroy(Engine, Self);
                Ops.Value.Destroy(Engine, Ops.ValueAt(Self));
                Ops.Key.CopyTo(Engine, Self, Other, true);
                Ops.Value.CopyTo(Engine, Ops.ValueAt(Self), Ops.ValueAt(Other), true);
            }
            Call->SetReturnAddress(Self);
        }
        static void Enum(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            if (Ops.Key.Managed()) Ops.Key.Enum(Engine, Self);
            if (Ops.Value.Managed()) Ops.Value.Enum(Engine, Ops.ValueAt(Self));
        }
        static void Release(asIScriptGeneric* Call)
        {
            auto& Ops = Get(Call);
            auto& Engine = *static_cast<asCScriptEngine*>(Call->GetEngine());
            void* Self = Call->GetObject();
            if (Ops.Key.Managed()) Ops.Key.Destroy(Engine, Self);
            if (Ops.Value.Managed()) Ops.Value.Destroy(Engine, Ops.ValueAt(Self));
        }
    };
    void IteratorSetValue(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,true); if(!Owner) return;
        if(ReadDepths.Contains(Owner->Map)) { Fail(*Owner->Engine,"Cannot modify a map during a read copy."); return; }
        const auto& Ops=*static_cast<TOperations<true>*>(Owner->Operations); FMapReadScope Read(Owner->Map);
        FTemporary Saved(Ops.Value,*Owner->Engine); if(!Saved.Copy(Call->GetArgAddress(0),false)) return;
        void* Value=Ops.ValueAt(Ops.Pair(*Owner->Map,IteratorSelf(Call).Index));
        Ops.Value.Destroy(*Owner->Engine,Value); Saved.Relocate(Value);
    }
    void IteratorRemoveCurrent(asIScriptGeneric* Call)
    {
        auto* Owner=CheckIterator(Call,true); if(!Owner) return;
        if(ReadDepths.Contains(Owner->Map)) { Fail(*Owner->Engine,"Cannot modify a map during a read copy."); return; }
        auto& It=IteratorSelf(Call); const auto& Ops=*static_cast<TOperations<true>*>(Owner->Operations);
        FMapReadScope Read(Owner->Map);
        const int32 Removed=It.Index; Ops.Remove(*Owner->Engine,*Owner->Map,Removed);
        It.Index=INDEX_NONE; It.NextIndex=NextMapIndex(*Owner->Map,Removed-1); It.bCanProceed=It.NextIndex!=INDEX_NONE;
        It.Revision=++Owner->Revision;
    }

    FNativeSetIterator& SetIteratorSelf(asIScriptGeneric* Call) { return *static_cast<FNativeSetIterator*>(Call->GetObject()); }
    void ConstructSetIterator(asIScriptGeneric* Call) { new(Call->GetObject()) FNativeSetIterator(); }
    void CopySetIterator(asIScriptGeneric* Call)
    { auto* It=new(Call->GetObject()) FNativeSetIterator(*static_cast<const FNativeSetIterator*>(Call->GetArgAddress(0))); HoldSetIterator(*It); }
    void AssignSetIterator(asIScriptGeneric* Call)
    {
        auto& It=SetIteratorSelf(Call); const auto& Other=*static_cast<const FNativeSetIterator*>(Call->GetArgAddress(0));
        if(&It!=&Other) { ReleaseSetIterator(It); It=Other; HoldSetIterator(It); }
        Call->SetReturnAddress(&It);
    }
    void DestroySetIterator(asIScriptGeneric* Call) { auto& It=SetIteratorSelf(Call); ReleaseSetIterator(It); It.~FNativeSetIterator(); }
    void ProceedSetIterator(asIScriptGeneric* Call)
    {
        auto& It=SetIteratorSelf(Call); auto* Owner=It.Owner.Get();
        if(!Owner||!Owner->Alive||!Owner->Set||!Owner->Operations||Owner->Engine!=Call->GetEngine())
        { Fail(*static_cast<asCScriptEngine*>(Call->GetEngine()),"Set iterator has been invalidated."); return; }
        if(It.NextIndex==INDEX_NONE||!Owner->Set->IsValidIndex(It.NextIndex))
        { Fail(*Owner->Engine,"Iterator out of bounds."); return; }
        It.Index=It.NextIndex; It.NextIndex=NextSetIndex(*Owner->Set,It.Index); It.bCanProceed=It.NextIndex!=INDEX_NONE;
        const auto& O=*static_cast<TOperations<false>*>(Owner->Operations);
        ReturnIteratorElement(Call,O.Key,O.Pair(*Owner->Set,It.Index));
    }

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
            || !Add("opEquals", Kind::Method, Bool, {Q(Self, ConstRef)}, {TEXT("Other")}, {Mode::In}, true)
            || !Add("Contains", Kind::Method, Bool, {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In}, true)
            || !Add("Remove", Kind::Method, Bool, {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In})
            || !Add("Num", Kind::Method, Int, {}, {}, {}, true) || !Add("IsEmpty", Kind::Method, Bool, {}, {}, {}, true)
            || !Add("Empty", Kind::Method, Void, {Int}, {TEXT("Slack")}, {Mode::Value}, false, {true})
            || !Add("Reset", Kind::Method, Void, {}, {}, {})) return false;
        if constexpr (IsMap)
        {
            const auto Value = Generic.GetArguments()[1];
            const auto Keys=DescribeArrayType(Context,Generic,Key),Values=DescribeArrayType(Context,Generic,Value);
            const auto Iterator=DescribeSiblingType(Context,Generic,TEXT("TMapIterator"),Generic.GetArguments());
            const auto ConstIterator=DescribeSiblingType(Context,Generic,TEXT("TMapConstIterator"),Generic.GetArguments());
            if(!Keys.GetType()||!Values.GetType()||!Iterator.GetType()||!ConstIterator.GetType()) return false;
            return Add("Add", Kind::Method, Void, {Q(Key, ConstRef), Q(Value, ConstRef)}, {TEXT("Key"), TEXT("Value")}, {Mode::In, Mode::In})
                && Add("opIndex", Kind::Method, Q(Value, Ref), {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In})
                && Add("opIndex", Kind::Method, Q(Value, ConstRef), {Q(Key, ConstRef)}, {TEXT("Key")}, {Mode::In}, true)
                && Add("FindOrAdd",Kind::Method,Q(Value,Ref),{Q(Key,ConstRef)},{TEXT("Key")},{Mode::In})
                && Add("FindOrAdd",Kind::Method,Q(Value,Ref),{Q(Key,ConstRef),Q(Value,ConstRef)},{TEXT("Key"),TEXT("DefaultValue")},{Mode::In,Mode::In})
                && Add("Find",Kind::Method,Bool,{Q(Key,ConstRef),Q(Value,Ref)},{TEXT("Key"),TEXT("OutValue")},{Mode::In,Mode::Out},true)
                && Add("RemoveAndCopyValue",Kind::Method,Bool,{Q(Key,ConstRef),Q(Value,Ref)},{TEXT("Key"),TEXT("OutValue")},{Mode::In,Mode::Out})
                && Add("GetKeys",Kind::Method,Void,{Q(Keys,Ref)},{TEXT("OutKeys")},{Mode::InOut},true)
                && Add("GetValues",Kind::Method,Void,{Q(Values,Ref)},{TEXT("OutValues")},{Mode::InOut},true)
                && Add("Iterator",Kind::Method,Iterator,{},{},{})
                && Add("Iterator",Kind::Method,ConstIterator,{},{},{},true);
        }
        else
        {
            const auto Array=DescribeArrayType(Context,Generic,Key);
            const auto Iterator=DescribeSiblingType(Context,Generic,TEXT("TSetIterator"),Generic.GetArguments());
            const auto ConstIterator=DescribeSiblingType(Context,Generic,TEXT("TSetConstIterator"),Generic.GetArguments());
            if(!Array.GetType()||!Iterator.GetType()||!ConstIterator.GetType()) return false;
            return Add("Add",Kind::Method,Void,{Q(Key,ConstRef)},{TEXT("Value")},{Mode::In})
                &&Add("Append",Kind::Method,Void,{Q(Self,ConstRef)},{TEXT("Other")},{Mode::In})
                &&Add("Append",Kind::Method,Void,{Q(Array,ConstRef)},{TEXT("Array")},{Mode::In})
                &&Add("Iterator",Kind::Method,Iterator,{},{},{})
                &&Add("Iterator",Kind::Method,ConstIterator,{},{},{},true);
        }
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
            || !Add("opEquals", Kind::Method, Bool, MakeArrayView(&Other, 1), true, &Ops::Equals)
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
            const auto Arguments=MakeArrayView(Instance.templateSubTypes.AddressOf(),int32(Instance.templateSubTypes.GetLength()));
            auto* Iterator=GetSiblingType(Definitions,Instance,"TMapIterator",Arguments);
            auto* ConstIterator=GetSiblingType(Definitions,Instance,"TMapConstIterator",Arguments);
            if(!Keys||!Values||!Iterator||!ConstIterator) return false;
            asSDefinitionParameter OutValue; OutValue.Name="OutValue"; OutValue.Type=Operations->Value.Type;
            OutValue.Type.MakeReference(true); OutValue.Flags=asTM_OUTREF;
            const asSDefinitionParameter Lookup[]={Key,OutValue};
            asSDefinitionParameter OutKeys; OutKeys.Name="OutKeys"; OutKeys.Type=asCDataType::CreateType(Keys,false);
            OutKeys.Type.MakeReference(true); OutKeys.Flags=asTM_INOUTREF;
            asSDefinitionParameter OutValues; OutValues.Name="OutValues"; OutValues.Type=asCDataType::CreateType(Values,false);
            OutValues.Type.MakeReference(true); OutValues.Flags=asTM_INOUTREF;
            const asSDefinitionParameter Parameters[] = {Key, MakeParameter("Value", Operations->Value.Type, true)};
            const asSDefinitionParameter DefaultParameters[]={Key,MakeParameter("DefaultValue",Operations->Value.Type,true)};
            asCDataType ValueRef = Operations->Value.Type; ValueRef.MakeReference(true);
            if (!Add("Add", Kind::Method, Void, MakeArrayView(Parameters), false, &Ops::Add)
                || !Add("opIndex", Kind::Method, ValueRef, MakeArrayView(&Key, 1), false, &Ops::Index)
                || !Add("FindOrAdd",Kind::Method,ValueRef,MakeArrayView(&Key,1),false,&Ops::FindOrAdd)
                || !Add("FindOrAdd",Kind::Method,ValueRef,MakeArrayView(DefaultParameters),false,&Ops::FindOrAdd)) return false;
            ValueRef.MakeReadOnly(true);
            return Add("opIndex", Kind::Method, ValueRef, MakeArrayView(&Key, 1), true, &Ops::Index)
                && Add("Find",Kind::Method,Bool,MakeArrayView(Lookup),true,&Ops::FindValue)
                && Add("RemoveAndCopyValue",Kind::Method,Bool,MakeArrayView(Lookup),false,&Ops::RemoveAndCopyValue)
                && Add("GetKeys",Kind::Method,Void,MakeArrayView(&OutKeys,1),true,&Ops::GetKeys)
                && Add("GetValues",Kind::Method,Void,MakeArrayView(&OutValues,1),true,&Ops::GetValues)
                && Add("Iterator",Kind::Method,asCDataType::CreateType(Iterator,false),{},false,&Ops::CreateIterator)
                && Add("Iterator",Kind::Method,asCDataType::CreateType(ConstIterator,false),{},true,&Ops::CreateIterator);
        }
        else
        {
            auto* Array=GetArrayType(Definitions,Instance,Operations->Key.Type);
            const auto Arguments=MakeArrayView(Instance.templateSubTypes.AddressOf(),int32(Instance.templateSubTypes.GetLength()));
            auto* Iterator=GetSiblingType(Definitions,Instance,"TSetIterator",Arguments);
            auto* ConstIterator=GetSiblingType(Definitions,Instance,"TSetConstIterator",Arguments);
            if(!Array||!Iterator||!ConstIterator) return false;
            const auto ArrayInput=MakeParameter("Array",asCDataType::CreateType(Array,false),true);
            return Add("Add",Kind::Method,Void,MakeArrayView(&Key,1),false,&Ops::Add)
                &&Add("Append",Kind::Method,Void,MakeArrayView(&Other,1),false,&Ops::AppendSet)
                &&Add("Append",Kind::Method,Void,MakeArrayView(&ArrayInput,1),false,&Ops::AppendArray)
                &&Add("Iterator",Kind::Method,asCDataType::CreateType(Iterator,false),{},false,&Ops::CreateIterator)
                &&Add("Iterator",Kind::Method,asCDataType::CreateType(ConstIterator,false),{},true,&Ops::CreateIterator);
        }
    }
}
bool DescribeNativePairInstance(asCASTContext& Context, const asCDefinitions&, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
    const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType());
    if (!Template || Generic.GetArguments().Num() != 2) return false;
    const auto Q = [](asCQualType Type, asETypeQualifiers Flags)
    { asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result; };
    asCQualType Self, Void;
    asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Self);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
    const auto Ref = asETypeQualifiers::Reference, ConstRef = Ref | asETypeQualifiers::Const;
    const auto Key = Generic.GetArguments()[0], Value = Generic.GetArguments()[1];
    using Kind = asEFunctionIdentityKind; using Mode = asEParameterPassingMode;
    const auto Add = [&](const char* Name, Kind K, asCQualType Return, TArray<asCQualType> Parameters,
        TArray<FString> Names, TArray<Mode> Modes)
    {
        asSExternalCallable Decl;
        if (!DescribeNativeContainerFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(), Name, K,
            Return, MoveTemp(Parameters), MoveTemp(Names), MoveTemp(Modes), false, Decl)) return false;
        Out.Add(MoveTemp(Decl)); return true;
    };
    return Add("TPair", Kind::Constructor, Void, {}, {}, {})
        && Add("TPair", Kind::Constructor, Void, {Q(Self, ConstRef)}, {TEXT("Other")}, {Mode::In})
        && Add("TPair", Kind::Constructor, Void, {Q(Key, ConstRef), Q(Value, ConstRef)}, {TEXT("InKey"), TEXT("InValue")}, {Mode::In, Mode::In})
        && Add("~TPair", Kind::Destructor, Void, {}, {}, {})
        && Add("opAssign", Kind::Method, Q(Self, Ref), {Q(Self, ConstRef)}, {TEXT("Other")}, {Mode::In});
}

bool BindNativePairInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
    using namespace NativeMapSetBinding;
    if (!Instance.GetTemplateDefinition() || Instance.templateSubTypes.GetLength() != 2) return false;
    auto Operations = MakeShared<FPairOperations, ESPMode::ThreadSafe>();
    if (!Operations->Key.Initialize(Instance.templateSubTypes[0], false)
        || !Operations->Value.Initialize(Instance.templateSubTypes[1], false)) return false;

    const FScriptMapLayout MapLayout = FScriptMap::GetScriptLayout(
        Operations->Key.Size, Operations->Key.Alignment,
        Operations->Value.Size, Operations->Value.Alignment);
    Operations->ValueOffset = MapLayout.ValueOffset;
    const uint32 PairAlignment = FMath::Max(Operations->Key.Alignment, Operations->Value.Alignment);
    const uint32 PairSize = Align(static_cast<uint32>(Operations->ValueOffset + Operations->Value.Size), PairAlignment);
    if (Definitions.SetNativeLayout(Instance, PairSize, PairAlignment) != asEDefinitionResult::Succeeded) return false;
    Instance.size = PairSize;
    Instance.alignment = PairAlignment;

    if (Definitions.RetainNativeResource(Operations) != asEDefinitionResult::Succeeded) return false;

    // Define Key (read-only) at offset 0 and Value (mutable) at MapLayout.ValueOffset,
    // matching live FScriptMap slot layout for zero-copy reference iteration.
    bool HasKey = false, HasValue = false;
    for (asUINT I = 0; I < Instance.properties.GetLength(); ++I)
    {
        if (Instance.properties[I]->name == "Key") HasKey = true;
        if (Instance.properties[I]->name == "Value") HasValue = true;
    }
    if (!HasKey)
    {
        asCDataType KeyPropType = Operations->Key.Type;
        KeyPropType.MakeReadOnly(true);
        asSNativePropertyAddress KeyAddr; KeyAddr.Mode = asENativeAddressMode::Direct; KeyAddr.Offset = 0;
        asCObjectProperty* KeyProp = nullptr;
        if (Definitions.DefineNativeProperty(Instance, "Key", KeyPropType, KeyAddr, KeyProp) != asEDefinitionResult::Succeeded) return false;
    }
    if (!HasValue)
    {
        asSNativePropertyAddress ValueAddr; ValueAddr.Mode = asENativeAddressMode::Direct; ValueAddr.Offset = Operations->ValueOffset;
        asCObjectProperty* ValueProp = nullptr;
        if (Definitions.DefineNativeProperty(Instance, "Value", Operations->Value.Type, ValueAddr, ValueProp) != asEDefinitionResult::Succeeded) return false;
    }

    using Kind = asEFunctionIdentityKind;
    const asCDataType Self = asCDataType::CreateType(&Instance, false), Void = Definitions.Primitive(ttVoid);
    asCDataType SelfRef = Self; SelfRef.MakeReference(true);
    auto MakeParam = [](const char* Name, const asCDataType& Type)
    {
        asSDefinitionParameter P; P.Name = Name; P.Type = Type;
        P.Type.MakeReadOnly(true); P.Type.MakeReference(true); P.Flags = asTM_INREF;
        return P;
    };
    const asSDefinitionParameter Other = MakeParam("Other", Self);
    const asSDefinitionParameter KVParams[2] = { MakeParam("InKey", Operations->Key.Type), MakeParam("InValue", Operations->Value.Type) };
    const auto Add = [&](const char* Name, Kind K, const asCDataType& Return, TConstArrayView<asSDefinitionParameter> Params,
        asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX)
    { return BindNativeContainerFunction(Definitions, Instance, &Operations.Get(), Name, K, Return, Params, false, Callback, Behaviour); };

    if (Operations->Key.Managed() || Operations->Value.Managed())
    {
        Instance.flags |= asOBJ_GC;
        if (!Add("__gcEnumReferences", Kind::Behaviour, Void, {}, &FPairOperations::Enum, asBEHAVE_ENUMREFS)
            || !Add("__gcReleaseReferences", Kind::Behaviour, Void, {}, &FPairOperations::Release, asBEHAVE_RELEASEREFS)) return false;
    }
    return Add("TPair", Kind::Constructor, Void, {}, &FPairOperations::Construct, asBEHAVE_CONSTRUCT)
        && Add("TPair", Kind::Constructor, Void, MakeArrayView(&Other, 1), &FPairOperations::CopyConstruct, asBEHAVE_CONSTRUCT)
        && Add("TPair", Kind::Constructor, Void, MakeArrayView(KVParams, 2), &FPairOperations::ConstructFromKV, asBEHAVE_CONSTRUCT)
        && Add("~TPair", Kind::Destructor, Void, {}, &FPairOperations::Destruct, asBEHAVE_DESTRUCT)
        && Add("opAssign", Kind::Method, SelfRef, MakeArrayView(&Other, 1), &FPairOperations::Assign);
}

bool DescribeNativeMapIteratorInstance(asCASTContext& Context, const asCDefinitions&,const asCGenericType& Generic,TArray<asSExternalCallable>& Out)
{
    const auto* Template=dyn_cast<asCNominalType>(Generic.GetTemplateType()); if(!Template||Generic.GetArguments().Num()!=2) return false;
    auto& Registry=Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
    if(Registry.ResolveNominalType(Template->GetDeclarationIdentity(),Descriptor)!=asETypeIdentityStatus::Succeeded) return false;
    const bool Const=Descriptor.Name==TEXT("TMapConstIterator");
    const auto Q=[](asCQualType Type,asETypeQualifiers Flags)
    { asCQualType Result; asCQualType::TryCreate(Type.GetType(),Type.GetQualifiers()|Flags,Result); return Result; };
    asCQualType Self,Void;
    asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic),asETypeQualifiers::None,Self);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void),asETypeQualifiers::None,Void);
    const auto Ref=asETypeQualifiers::Reference,ConstRef=Ref|asETypeQualifiers::Const;
    const auto Key=Generic.GetArguments()[0],Value=Generic.GetArguments()[1];
    using Kind=asEFunctionIdentityKind; using Mode=asEParameterPassingMode;
    const auto Add=[&](const FString& Name,Kind K,asCQualType Return,TArray<asCQualType> Parameters,
        TArray<FString> Names,TArray<Mode> Modes,bool ReadOnly=false)
    {
        asSExternalCallable Declaration;
        if(!DescribeNativeContainerFunction(Context,Template->GetDeclarationIdentity(),Generic.GetStableIdentity(),TCHAR_TO_UTF8(*Name),K,
            Return,MoveTemp(Parameters),MoveTemp(Names),MoveTemp(Modes),ReadOnly,Declaration)) return false;
        Out.Add(MoveTemp(Declaration)); return true;
    };
    const auto PairType = NativeMapSetBinding::DescribeSiblingType(Context, Generic, TEXT("TPair"), Generic.GetArguments());
    if (!PairType.GetType()) return false;
    return Add(Descriptor.Name,Kind::Constructor,Void,{},{},{})
        && Add(Descriptor.Name,Kind::Constructor,Void,{Q(Self,ConstRef)},{TEXT("Other")},{Mode::In})
        && Add(TEXT("~")+Descriptor.Name,Kind::Destructor,Void,{},{},{})
        && Add(TEXT("opAssign"),Kind::Method,Q(Self,Ref),{Q(Self,ConstRef)},{TEXT("Other")},{Mode::In})
        && Add(TEXT("Proceed"),Kind::Method,Q(Self,Ref),{},{},{})
        && Add(TEXT("GetKey"),Kind::Method,Key.IsHandle()?Key:Q(Key,ConstRef),{},{},{},true)
        && Add(TEXT("GetValue"),Kind::Method,Const&&Value.IsHandle()?Value:Q(Value,Const?ConstRef:Ref),{},{},{},true)
        && Add(TEXT("GetPair"),Kind::Method,Q(PairType,Const?ConstRef:Ref),{},{},{},true)
        && (Const||(Add(TEXT("SetValue"),Kind::Method,Void,{Q(Value,ConstRef)},{TEXT("NewValue")},{Mode::In},true)
            && Add(TEXT("RemoveCurrent"),Kind::Method,Void,{},{},{},true)));
}

bool BindNativeMapIteratorInstance(asCDefinitions& Definitions,asCObjectType& Instance)
{
    using namespace NativeMapSetBinding;
    if(!Instance.GetTemplateDefinition()||Instance.templateSubTypes.GetLength()!=2) return false;
    bool HasCanProceed=false;
    for(asUINT I=0;I<Instance.properties.GetLength();++I) if(Instance.properties[I]->name=="CanProceed") HasCanProceed=true;
    if(!HasCanProceed)
    {
        asSNativePropertyAddress Address; Address.Mode=asENativeAddressMode::Direct; Address.Offset=STRUCT_OFFSET(FNativeMapIterator,bCanProceed);
        asCObjectProperty* Property=nullptr;
        if(Definitions.DefineNativeProperty(Instance,"CanProceed",Definitions.Primitive(ttBool),Address,Property)!=asEDefinitionResult::Succeeded) return false;
    }
    const bool Const=Instance.name=="TMapConstIterator";
    using Kind=asEFunctionIdentityKind; const auto Void=Definitions.Primitive(ttVoid);
    asCDataType Self=asCDataType::CreateType(&Instance,false),SelfRef=Self; SelfRef.MakeReference(true);
    asSDefinitionParameter Other; Other.Name="Other"; Other.Type=SelfRef; Other.Type.MakeReadOnly(true); Other.Flags=asTM_INREF;
    asCDataType Key=Instance.templateSubTypes[0];
    if(!Key.IsObjectHandle()) { Key.MakeReference(true); Key.MakeReadOnly(true); }
    asCDataType Value=Instance.templateSubTypes[1];
    if(!Const||!Value.IsObjectHandle()) { Value.MakeReference(true); Value.MakeReadOnly(Const); }
    asSDefinitionParameter NewValue; NewValue.Name="NewValue"; NewValue.Type=Instance.templateSubTypes[1];
    NewValue.Type.MakeReference(true); NewValue.Type.MakeReadOnly(true); NewValue.Flags=asTM_INREF;
    const auto Add=[&](const char* Name,Kind K,const asCDataType& Return,TConstArrayView<asSDefinitionParameter> Params,
        bool ReadOnly,asGENFUNC_t Callback,asEBehaviours Behaviour=asBEHAVE_MAX)
    { return BindNativeContainerFunction(Definitions,Instance,nullptr,Name,K,Return,Params,ReadOnly,Callback,Behaviour); };
    const auto Arguments = MakeArrayView(Instance.templateSubTypes.AddressOf(), int32(Instance.templateSubTypes.GetLength()));
    asCObjectType* PairObj = GetSiblingType(Definitions, Instance, "TPair", Arguments);
    if (!PairObj) return false;
    asCDataType PairRet = asCDataType::CreateType(PairObj, false);
    PairRet.MakeReference(true);
    PairRet.MakeReadOnly(Const);
    return Add(Instance.GetName(),Kind::Constructor,Void,{},false,&ConstructIterator,asBEHAVE_CONSTRUCT)
        && Add(Instance.GetName(),Kind::Constructor,Void,MakeArrayView(&Other,1),false,&CopyIterator,asBEHAVE_CONSTRUCT)
        && Add(Const?"~TMapConstIterator":"~TMapIterator",Kind::Destructor,Void,{},false,&DestroyIterator,asBEHAVE_DESTRUCT)
        && Add("opAssign",Kind::Method,SelfRef,MakeArrayView(&Other,1),false,&AssignIterator)
        && Add("Proceed",Kind::Method,SelfRef,{},false,&ProceedIterator)
        && Add("GetKey",Kind::Method,Key,{},true,&IteratorKey)
        && Add("GetValue",Kind::Method,Value,{},true,&IteratorValue)
        && Add("GetPair",Kind::Method,PairRet,{},true,&IteratorPair)
        && (Const||(Add("SetValue",Kind::Method,Void,MakeArrayView(&NewValue,1),true,&IteratorSetValue)
            && Add("RemoveCurrent",Kind::Method,Void,{},true,&IteratorRemoveCurrent)));
}

bool DescribeNativeSetIteratorInstance(asCASTContext& Context, const asCDefinitions&,const asCGenericType& Generic,TArray<asSExternalCallable>& Out)
{
    const auto* Template=dyn_cast<asCNominalType>(Generic.GetTemplateType()); if(!Template||Generic.GetArguments().Num()!=1) return false;
    auto& Registry=Context.GetTypeContext()->GetIdentityRegistry(); asSNominalTypeDescriptor Descriptor;
    if(Registry.ResolveNominalType(Template->GetDeclarationIdentity(),Descriptor)!=asETypeIdentityStatus::Succeeded) return false;
    const auto Q=[](asCQualType Type,asETypeQualifiers Flags)
    { asCQualType Result; asCQualType::TryCreate(Type.GetType(),Type.GetQualifiers()|Flags,Result); return Result; };
    asCQualType Self,Void;
    asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic),asETypeQualifiers::None,Self);
    asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void),asETypeQualifiers::None,Void);
    const auto Ref=asETypeQualifiers::Reference,ConstRef=Ref|asETypeQualifiers::Const;
    using Kind=asEFunctionIdentityKind; using Mode=asEParameterPassingMode;
    const auto Add=[&](const FString& Name,Kind K,asCQualType Return,TArray<asCQualType> Parameters,TArray<FString> Names,TArray<Mode> Modes)
    {
        asSExternalCallable Declaration;
        if(!DescribeNativeContainerFunction(Context,Template->GetDeclarationIdentity(),Generic.GetStableIdentity(),TCHAR_TO_UTF8(*Name),K,Return,MoveTemp(Parameters),MoveTemp(Names),MoveTemp(Modes),false,Declaration)) return false;
        Out.Add(MoveTemp(Declaration)); return true;
    };
    return Add(Descriptor.Name,Kind::Constructor,Void,{},{},{})
        &&Add(Descriptor.Name,Kind::Constructor,Void,{Q(Self,ConstRef)},{TEXT("Other")},{Mode::In})
        &&Add(TEXT("~")+Descriptor.Name,Kind::Destructor,Void,{},{},{})
        &&Add(TEXT("opAssign"),Kind::Method,Q(Self,Ref),{Q(Self,ConstRef)},{TEXT("Other")},{Mode::In})
        &&Add(TEXT("Proceed"),Kind::Method,Generic.GetArguments()[0].IsHandle()?Generic.GetArguments()[0]:Q(Generic.GetArguments()[0],ConstRef),{},{},{});
}
bool BindNativeSetIteratorInstance(asCDefinitions& Definitions,asCObjectType& Instance)
{
    using namespace NativeMapSetBinding;
    if(!Instance.GetTemplateDefinition()||Instance.templateSubTypes.GetLength()!=1) return false;
    bool HasCanProceed=false;
    for(asUINT I=0;I<Instance.properties.GetLength();++I) if(Instance.properties[I]->name=="CanProceed") HasCanProceed=true;
    if(!HasCanProceed)
    {
        asSNativePropertyAddress Address; Address.Mode=asENativeAddressMode::Direct; Address.Offset=STRUCT_OFFSET(FNativeSetIterator,bCanProceed);
        asCObjectProperty* Property=nullptr;
        if(Definitions.DefineNativeProperty(Instance,"CanProceed",Definitions.Primitive(ttBool),Address,Property)!=asEDefinitionResult::Succeeded) return false;
    }
    using Kind=asEFunctionIdentityKind; const auto Void=Definitions.Primitive(ttVoid);
    asCDataType Self=asCDataType::CreateType(&Instance,false),SelfRef=Self; SelfRef.MakeReference(true);
    asSDefinitionParameter Other; Other.Name="Other"; Other.Type=SelfRef; Other.Type.MakeReadOnly(true); Other.Flags=asTM_INREF;
    asCDataType Value=Instance.templateSubTypes[0];
    if(!Value.IsObjectHandle()) { Value.MakeReference(true); Value.MakeReadOnly(true); }
    const bool Const=Instance.name=="TSetConstIterator";
    const auto Add=[&](const char* Name,Kind K,const asCDataType& Return,TConstArrayView<asSDefinitionParameter> Params,asGENFUNC_t Callback,asEBehaviours Behaviour=asBEHAVE_MAX)
    { return BindNativeContainerFunction(Definitions,Instance,nullptr,Name,K,Return,Params,false,Callback,Behaviour); };
    return Add(Instance.GetName(),Kind::Constructor,Void,{},&ConstructSetIterator,asBEHAVE_CONSTRUCT)
        &&Add(Instance.GetName(),Kind::Constructor,Void,MakeArrayView(&Other,1),&CopySetIterator,asBEHAVE_CONSTRUCT)
        &&Add(Const?"~TSetConstIterator":"~TSetIterator",Kind::Destructor,Void,{},&DestroySetIterator,asBEHAVE_DESTRUCT)
        &&Add("opAssign",Kind::Method,SelfRef,MakeArrayView(&Other,1),&AssignSetIterator)
        &&Add("Proceed",Kind::Method,Value,{},&ProceedSetIterator);
}

bool DescribeNativeMapInstance(asCASTContext& C, const asCDefinitions&, const asCGenericType& T, TArray<asSExternalCallable>& Out) { return NativeMapSetBinding::Describe<true>(C, T, Out); }
bool DescribeNativeSetInstance(asCASTContext& C, const asCDefinitions&, const asCGenericType& T, TArray<asSExternalCallable>& Out) { return NativeMapSetBinding::Describe<false>(C, T, Out); }
bool BindNativeMapInstance(asCDefinitions& D, asCObjectType& T) { return NativeMapSetBinding::Bind<true>(D, T); }
bool BindNativeSetInstance(asCDefinitions& D, asCObjectType& T) { return NativeMapSetBinding::Bind<false>(D, T); }
}
