/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "swl/swl.h"
#include "wcm-config.h"
#include <vector>

// Windows
#define WIN_REGISTRY_FIRM  "WCM" //firm name in windows registry
#define WIN_REGISTRY_APP   "WCM Commander" //app name in windows registry

// Unix
#ifndef UNIX_CONFIG_DIR_PATH
#	define UNIX_CONFIG_DIR_PATH  "/usr/share/wcm"
#endif

#if defined(_MSC_VER)
#	define UNUSED
#else
#	define UNUSED __attribute__ ((unused))
#endif


