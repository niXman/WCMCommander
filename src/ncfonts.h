/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "swl/swl.h"

class clWcmConfig;

class clNcFonts
{
public:
    void Init( const clWcmConfig& config );
    void ImpToConfig( clWcmConfig& config ) const;

    clPtr<cfont> panel;
    clPtr<cfont> viewer;
    clPtr<cfont> editor;
    clPtr<cfont> dialog;
    clPtr<cfont> terminal;
    clPtr<cfont> helpText;
    clPtr<cfont> helpBold;
    clPtr<cfont> helpHead;
};
