// Fallback for non-CMake builds (makefile.windows).
// CMake generates wcm-version.h into the build tree from wcm-version.h.in
// and puts that directory earlier on the include path.
#define WCM_VERSION "0.20.0"
#define WCM_REVISION "0"
#define WCM_VERSION_FULL "0.20.0-0"
