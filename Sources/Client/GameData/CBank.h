#ifndef _CBank_
#define _CBank_

#include "../gamecommon/CObservable.h"
#include "../common/citem.h"

#include <map>
const int g_iSlotCountPerPage = 40;

// Account Storage
const int g_iAccountPageCount = 8;
const int g_iAccountSlotCount =
g_iSlotCountPerPage * g_iAccountPageCount;

// Premium Storage
const int g_iPremiumSlotCount = 40;

// Absolute bank ranges
const int g_iPremiumStartIndex =
g_iAccountSlotCount;

const int g_iTotalBankSlotCount =
g_iAccountSlotCount + g_iPremiumSlotCount;
class CItem;


/**
* 계정창고에 대한 데이타 Class
*	- 싱글톤
*	- Observer : CBankDlg
*
* @Author		최종진
* @Date			2005/9/15
*/
class CBank : public CObservable
{
	CBank(void);
public:
	static CBank& GetInstance();
	~CBank(void);

	void	SetItem( int iIndex, tagITEM& Item );
	void	ClearItems();
	void	SetNpcClientIndex( int iIndex );
	int		GetNpcClientIndex();
	bool	HasEmptySlot( bool bPlatinum );
	void	SetMoney( __int64 money );
	__int64 GetMoney();

private:
	std::map< int, CItem* >	m_Items;

	int		m_iNpcClientIndex;
	__int64	m_Money;

	//CItem* CreateItem( tagITEM& Item );
};
#endif