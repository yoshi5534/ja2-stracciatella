/* \file dependencies/lib-lua/ios_compat.h
 *
 * Force-included into the Lua sources when building for iOS.
 * system() and popen() are marked unavailable in the iOS SDK, so using them
 * is a compile error. Stracciatella's scripts need neither, so os.execute and
 * io.popen simply report failure on iOS.
 */
#ifndef JA2_LUA_IOS_COMPAT_H
#define JA2_LUA_IOS_COMPAT_H

/* Include the declaration first; the include guard keeps it from being
 * declared again after the macro below is defined. */
#include <stdlib.h>
#define system(cmd) ((cmd) == NULL ? 0 : -1)

/* liolib.c only defines these if they are not defined yet */
#define l_popen(L,c,m) ((void)(c), (void)(m), luaL_error(L, "'popen' not supported"), (FILE*)0)
#define l_pclose(L,file) ((void)(L), (void)(file), -1)

#endif
