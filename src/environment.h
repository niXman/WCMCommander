/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "fileassociations.h"
#include "filehighlighting.h"
#include "usermenu.h"

#include <vector>

class clEnvironment
{
public:
    const std::vector<clNCFileAssociation>& GetFileAssociations() const { return m_FileAssociations; }
    std::vector<clNCFileAssociation>* GetFileAssociationsPtr() { return &m_FileAssociations; }
    void SetFileAssociations( const std::vector<clNCFileAssociation>& Assoc ) { m_FileAssociations = Assoc; }

    const std::vector<clNCFileHighlightingRule>& GetFileHighlightingRules() const { return m_FileHighlightingRules; }
    std::vector<clNCFileHighlightingRule>* GetFileHighlightingRulesPtr() { return &m_FileHighlightingRules; }
    void SetFileHighlightingRules( const std::vector<clNCFileHighlightingRule>& Rules ) { m_FileHighlightingRules = Rules; }

    const std::vector<clNCUserMenuItem>& GetUserMenuItems() const { return m_UserMenuItems; }
    std::vector<clNCUserMenuItem>* GetUserMenuItemsPtr() { return &m_UserMenuItems; }
    void SetUserMenuItems( const std::vector<clNCUserMenuItem>& Items ) { m_UserMenuItems = Items; }

private:
    std::vector<clNCUserMenuItem> m_UserMenuItems;
    std::vector<clNCFileAssociation> m_FileAssociations;
    std::vector<clNCFileHighlightingRule> m_FileHighlightingRules;
};
