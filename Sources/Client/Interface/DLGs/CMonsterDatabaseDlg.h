#ifndef _CMONSTERDATABASEDLG_H_
#define _CMONSTERDATABASEDLG_H_

#if _MSC_VER > 1000
#pragma once
#endif

#include "TDialog.h"

#include <vector>
#include <string>
#include <Icon/CIconItem.h>

class CIconItem;
class CTEditBox;

struct SMonsterDrop
{
    int iItemType;
    int iItemNo;

    tagITEM* pItem;

    CIconItem* pIcon;

    SMonsterDrop()
    {
        iItemType = 0;
        iItemNo = 0;
        pItem = NULL;
        pIcon = NULL;
    }
};

class CMonsterDatabaseDlg : public CTDialog
{
public:
    CMonsterDatabaseDlg();
    virtual ~CMonsterDatabaseDlg();

    virtual unsigned int Process(
        UINT uiMsg,
        WPARAM wParam,
        LPARAM lParam
    );

    virtual void Draw();
    virtual void Update(POINT ptMouse);
    virtual void Show();
    virtual void Hide();

    enum
    {
        IID_BTN_CLOSE = 10,

        IID_EDIT_SEARCH = 20,

        IID_ZLIST_MONSTERS = 30,
        IID_SCROLL_MONSTERS = 31,
        IID_SCROLLBOX_MONSTERS = 32,

        IID_ZLIST_MONSTER_ITEM = 40,

        IID_PANE_MONSTER_LIST = 100,
        IID_PANE_MONSTER_INFO = 200
    };

protected:
    bool On_LButtonUP(unsigned int uiControlID);
    bool On_LButtonDN(unsigned int uiControlID);

    CWinCtrl* FindChildInPane(
        unsigned int uiPaneID,
        unsigned int uiChildID
    );

private:
    void LoadMonsters();
    void UpdateMonsterList();
    void UpdateSelectedMonster();
    void UpdateSearch();

    void DrawMonsterInfo();

    void LoadSelectedMonsterDrops();
    void ClearMonsterDrops();
    void DrawMonsterDrops();
    void UpdateMonsterDrops(POINT ptMouse);

private:
    int m_iSelectedMonsterID;

    std::vector<int> m_MonsterIDs;
    std::vector<int> m_VisibleMonsterIDs;

    std::string m_LastSearchText;

    std::vector<SMonsterDrop> m_MonsterDrops;

    // Modern database view and native edit control geometry.
    bool m_rmlActive=false;
    int m_oldWidth=0,m_oldHeight=0,m_oldSearchWidth=0,m_oldSearchHeight=0;
    POINT m_oldSearchOffset={0,0},m_rmlDrag={0,0};
    int m_rmlPressed=0,m_rmlHover=0,m_rmlPressedID=0,m_rmlGrab=0;
    int m_rmlListOffset=0,m_rmlDropOffset=0,m_rmlListWheel=0,m_rmlDropWheel=0;
    int m_legacyDropOffset=0;
    CTEditBox* RmlEdit();
    void RmlMove(int x,int y);
    bool RmlApply();
    void RmlRestore(bool rebuild);
    void RmlFilter();
    void RmlSelect(int id);
    int RmlHit(POINT mouse);
    void RmlScrollDrag(int y);
    unsigned RmlProcess(UINT msg,WPARAM wp,LPARAM lp);
    void RmlUpdate(POINT mouse);
    bool RmlDraw();
    int LegacyDropRows();
};

#endif