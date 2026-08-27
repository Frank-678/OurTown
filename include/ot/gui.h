#pragma once
#include "ot/common.h"

namespace ot {

// Experimental Linux/X11 frontend. It launches the normal executable as the
// authoritative CLI engine and renders its complete interaction in a window.
// The argument vector excludes argv[0] and any --gui setting.
int runX11TerminalGui(const string& enginePath,const vector<string>& engineArguments);

} // namespace ot
