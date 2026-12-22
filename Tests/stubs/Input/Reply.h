#pragma once
#include "CoreMinimal.h"
class SWidget {}; class FReply { public: bool H = false, Cap = false, Rel = false; static FReply Handled() { FReply R; R.H = true; return R; } static FReply Unhandled() { return FReply(); } FReply& CaptureMouse(TSharedRef<SWidget>) { Cap = true; return *this; } FReply& ReleaseMouseCapture() { Rel = true; return *this; } };
