/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "vfs-sftp.h"

class NCDialogParent;

bool GetSftpLogon( NCDialogParent* parent, FSSftpParam& params );
