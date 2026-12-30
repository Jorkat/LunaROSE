#ifndef	__CHOTICON_H
#define	__CHOTICON_H
#pragma warning (disable:4201)
//-------------------------------------------------------------------------------------------------

/// 최대 단축 아이콘 등록 가능 갯수
#ifdef _NEWUI

#define	MAX_ICONS_PAGES			6	// normal 4 + ext 2
#define	MAX_ICONS_PAGES_NORMAL	4
#define	MAX_ICONS_PAGES_EXT		2

#define	HOT_ICONS_PER_PAGE		8

#define	MAX_HOT_ICONS			48

#else

#define	MAX_ICONS_PAGES			4
#define	MAX_ICONS_PAGES_NORMAL	4

#define	HOT_ICONS_PER_PAGE		12

#define	MAX_HOT_ICONS			48
#define	LEGACY_HOT_ICONS_PER_PAGE	8
#define	LEGACY_MAX_HOT_ICONS	32

#endif


// The first 32 indices retain their original meaning. F9-F12 are appended.
// Never use page * 12 for the expanded legacy skillbar.
#ifndef _NEWUI
inline constexpr int HotIconStorageIndex(int page, int slot)
{
    if (page < 0 || page >= MAX_ICONS_PAGES || slot < 0 || slot >= HOT_ICONS_PER_PAGE)
        return -1;
    return slot < LEGACY_HOT_ICONS_PER_PAGE
        ? page * LEGACY_HOT_ICONS_PER_PAGE + slot
        : LEGACY_MAX_HOT_ICONS + page * (HOT_ICONS_PER_PAGE - LEGACY_HOT_ICONS_PER_PAGE)
          + slot - LEGACY_HOT_ICONS_PER_PAGE;
}
#endif

enum t_HotIconTYPE 
{
	INV_ICON = 1,
	COMMAND_ICON,
	SKILL_ICON,
	EMOTION_ICON,
	DIALOG_ICON,
	CLANSKILL_ICON,
} ;


#pragma pack (push, 1)
union tagHotICON {
	struct {
		unsigned short	m_cType			: 5;	// 0~31
		unsigned short	m_nSlotNo		: 11;	// 0~2047
	} ;
	WORD	m_wHotICON;
} ;

class CHotICONS {
public :
	union {
		tagHotICON	m_IconLIST[ MAX_HOT_ICONS ];
#ifdef _NEWUI
		tagHotICON	m_IconPAGE[ MAX_ICONS_PAGES ][ HOT_ICONS_PER_PAGE ];
#else
        // Legacy F1-F8 view only; use HotIconStorageIndex for F1-F12.
        tagHotICON m_IconPAGE[ MAX_ICONS_PAGES ][ LEGACY_HOT_ICONS_PER_PAGE ];
#endif
	} ;
	void Init ();
	bool RegHotICON (BYTE btListIDX, tagHotICON sHotICON);
	void DelHotICON (BYTE btListIDX);

#ifndef	__SERVER
	void UpdateHotICON();
#endif
} ;
#pragma pack (pop)

//-------------------------------------------------------------------------------------------------
#pragma warning (default:4201)
#endif
