#pragma once

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Tests/NetTestHelpers.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectIterator.h"

namespace AngelscriptNetworkTestUtils
{
    // UE 5.8's native test worlds can load an initialized inactive map template
    // without a GameInstance or WorldContext. FTestWorldInstance only owns its
    // current world. Restore initialization for additional worlds from this scope.
    struct FScopedInactiveWorldCleanup
    {
        TSet<FObjectKey> InitiallyInitialized;
        bool Started=false;
        void Begin()
        {
            check(!Started);
            for(UWorld* World:TObjectRange<UWorld>())
                if(World->IsInitialized())InitiallyInitialized.Add(FObjectKey(World));
            Started=true;
        }
        void Cleanup()
        {
            if(!Started||!GEngine)return;
            UE::Net::FScopedNetTestPIERestoration RestoreWorldGlobals;
            for(UWorld* World:TObjectRange<UWorld>())
            {
                if(World->WorldType==EWorldType::Inactive&&World->IsInitialized()
                    &&!InitiallyInitialized.Contains(FObjectKey(World))
                    &&World->GetGameInstance()==nullptr&&GEngine->GetWorldContextFromWorld(World)==nullptr)
                {
                    // Let the owning collection deinitialize every subsystem.
                    // Preserve preexisting initialized worlds and all asset flags.
                    World->CleanupWorld(true,true);
                }
            }
            InitiallyInitialized.Reset();Started=false;
        }
        ~FScopedInactiveWorldCleanup(){Cleanup();}
        FScopedInactiveWorldCleanup()=default;
        FScopedInactiveWorldCleanup(const FScopedInactiveWorldCleanup&)=delete;
        FScopedInactiveWorldCleanup& operator=(const FScopedInactiveWorldCleanup&)=delete;
    };
}
#endif
