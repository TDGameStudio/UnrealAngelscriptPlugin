#pragma once
#include "as_config.h"
BEGIN_AS_NAMESPACE
enum class asECallableStorage : asBYTE { Compact, NativeSingle, NativeMulticast };
struct asSNativeCallableLayouts
{
    asUINT SingleSize = 0, SingleAlignment = 0;
    asUINT MulticastSize = 0, MulticastAlignment = 0;
    bool IsEnabled() const { return SingleSize != 0 || MulticastSize != 0; }
};
END_AS_NAMESPACE
