#ifndef _CITEMLINK_H_
#define _CITEMLINK_H_

#include <string>
#include "../GameCommon/Item.h"

struct CItemLink
{
    tagITEM    m_Item;
    std::string m_strDisplayName;
    DWORD       m_dwNameColor;

    CItemLink()
    {
        m_Item.Clear();
        m_dwNameColor = D3DCOLOR_ARGB(255, 255, 255, 255);
    }

    CItemLink(const tagITEM& item)
    {
        SetItem(item);
    }

    void SetItem(const tagITEM& item)
    {
        m_Item = item;

        if (m_Item.IsEmpty())
        {
            m_strDisplayName.clear();
            m_dwNameColor = D3DCOLOR_ARGB(255, 255, 255, 255);
            return;
        }

        if (m_Item.GetGrade() > 0)
        {
            char szName[256];

            sprintf_s(
                szName,
                sizeof(szName),
                "[%s (%d)]",
                ITEM_NAME(
                    m_Item.GetTYPE(),
                    m_Item.GetItemNO()
                ),
                m_Item.GetGrade()
            );

            m_strDisplayName = szName;
        }
        else
        {
            char szName[256];

            sprintf_s(
                szName,
                sizeof(szName),
                "[%s]",
                ITEM_NAME(
                    m_Item.GetTYPE(),
                    m_Item.GetItemNO()
                )
            );

            m_strDisplayName = szName;
        }

        m_dwNameColor = CItem::GetItemNameColor(
            m_Item.GetTYPE(),
            m_Item.GetItemNO()
        );
    }

    bool IsValid()
    {
        return !m_Item.IsEmpty() &&
            !m_strDisplayName.empty();
    }
};

#endif