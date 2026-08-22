#ifndef	__CLASS_HASH
#define	__CLASS_HASH
//-------------------------------------------------------------------------------------------------

typedef	unsigned long	t_HASHKEY;

t_HASHKEY StrToHashKey(const char* pString);

//-------------------------------------------------------------------------------------------------

#define DEFAULT_HASH_ENTRIES 	 128
// #define DEFAULT_HASH_ENTRIES (1024*8)

template <class t_HASHDATA>
struct tagHASH {
	t_HASHDATA		m_DATA;
	t_HASHKEY		m_ulKEY;
	tagHASH* m_NEXT;
};

template <class t_HASHDATA>
class classHASH {
private:
	int					 m_iRegCount;

	// Each table entry points directly at the first real node.
	// The original implementation allocated one dummy node per bucket.
	tagHASH<t_HASHDATA>** m_pTABLE;
	int					 m_iEntryCount;

	unsigned long GetBucketIndex(t_HASHKEY ulHashKey) const
	{
		if (m_iEntryCount <= 0)
			return 0;

		// Use the complete hash value. The old code discarded the upper
		// 16 bits before applying modulo.
		return (unsigned long)(ulHashKey % (t_HASHKEY)m_iEntryCount);
	}

public:
	classHASH(int iEntryCount = DEFAULT_HASH_ENTRIES);
	~classHASH();

	int			GetTableCount() { return m_iEntryCount; }

	// Kept API-compatible: callers still receive the first real node.
	tagHASH<t_HASHDATA>* GetEntryNode(int iTableIDX)
	{
		if (iTableIDX < 0 || iTableIDX >= m_iEntryCount)
			return NULL;

		return m_pTABLE[iTableIDX];
	}

	int			GetCount(void) { return m_iRegCount; }
	int         GetEntryCount(int iEntryIDX);
	bool		GetFirst(t_HASHKEY* pHashKey, t_HASHDATA* pHashData);

	bool		Insert(t_HASHKEY ulHashKey, t_HASHDATA HashData);

	bool				 Delete(t_HASHKEY ulHashKey, t_HASHDATA HashData);
	tagHASH<t_HASHDATA>* Search(t_HASHKEY ulHashKey, t_HASHDATA HashData);

	t_HASHDATA			 Delete(t_HASHKEY ulHashKey);
	tagHASH<t_HASHDATA>* Search(t_HASHKEY ulHashKey);

	tagHASH<t_HASHDATA>* SearchContinue(tagHASH<t_HASHDATA>* pStartNODE, t_HASHKEY ulHashKey);
};


template <class t_HASHDATA>
classHASH<t_HASHDATA>::classHASH(int iEntryCount)
{
	if (iEntryCount <= 0)
		iEntryCount = DEFAULT_HASH_ENTRIES;

	m_iEntryCount = iEntryCount;
	m_pTABLE = new tagHASH<t_HASHDATA>*[m_iEntryCount];

	// No per-bucket heap allocation anymore.
	for (int iL = 0; iL < m_iEntryCount; iL++)
		m_pTABLE[iL] = NULL;

	m_iRegCount = 0;
}

template <class t_HASHDATA>
classHASH<t_HASHDATA>::~classHASH()
{
	tagHASH<t_HASHDATA>* pNODE;
	tagHASH<t_HASHDATA>* pNEXT;

	for (int iL = 0; iL < m_iEntryCount; iL++)
	{
		pNODE = m_pTABLE[iL];

		while (pNODE)
		{
			pNEXT = pNODE->m_NEXT;
			delete pNODE;
			pNODE = pNEXT;
		}
	}

	delete[] m_pTABLE;
	m_pTABLE = NULL;

	m_iEntryCount = 0;
	m_iRegCount = 0;
}


template <class t_HASHDATA>
bool classHASH<t_HASHDATA>::GetFirst(t_HASHKEY* pHashKey, t_HASHDATA* pHashData)
{
	if (!pHashKey || !pHashData)
		return false;

	for (int iL = 0; iL < m_iEntryCount; iL++)
	{
		if (m_pTABLE[iL])
		{
			*pHashData = m_pTABLE[iL]->m_DATA;
			*pHashKey = m_pTABLE[iL]->m_ulKEY;
			return true;
		}
	}

	return false;
}


template <class t_HASHDATA>
bool classHASH<t_HASHDATA>::Insert(t_HASHKEY ulHashKey, t_HASHDATA HashData)
{
	unsigned long ulPos = GetBucketIndex(ulHashKey);

	tagHASH<t_HASHDATA>* pNODE = new tagHASH<t_HASHDATA>;
	if (NULL == pNODE)
		return false;

	pNODE->m_DATA = HashData;
	pNODE->m_ulKEY = ulHashKey;
	pNODE->m_NEXT = m_pTABLE[ulPos];

	m_pTABLE[ulPos] = pNODE;

	m_iRegCount++;
	return true;
}


template <class t_HASHDATA>
t_HASHDATA classHASH<t_HASHDATA>::Delete(t_HASHKEY ulHashKey)
{
	unsigned long ulPos = GetBucketIndex(ulHashKey);

	tagHASH<t_HASHDATA>* pNODE = m_pTABLE[ulPos];
	tagHASH<t_HASHDATA>* pPREV = NULL;

	while (pNODE)
	{
		if (pNODE->m_ulKEY == ulHashKey)
		{
			if (pPREV)
				pPREV->m_NEXT = pNODE->m_NEXT;
			else
				m_pTABLE[ulPos] = pNODE->m_NEXT;

			t_HASHDATA hashDATA = pNODE->m_DATA;
			delete pNODE;

			m_iRegCount--;
			return hashDATA;
		}

		pPREV = pNODE;
		pNODE = pNODE->m_NEXT;
	}

	return NULL;
}


template <class t_HASHDATA>
int classHASH<t_HASHDATA>::GetEntryCount(int iEntryIDX)
{
	if (iEntryIDX < 0 || iEntryIDX >= m_iEntryCount)
		return 0;

	int iCnt = 0;
	tagHASH<t_HASHDATA>* pNODE = m_pTABLE[iEntryIDX];

	while (pNODE)
	{
		pNODE = pNODE->m_NEXT;
		iCnt++;
	}

	return iCnt;
}


template <class t_HASHDATA>
tagHASH<t_HASHDATA>* classHASH<t_HASHDATA>::SearchContinue(tagHASH<t_HASHDATA>* pStartNODE, t_HASHKEY ulHashKey)
{
	if (!pStartNODE)
		return NULL;

	tagHASH<t_HASHDATA>* pNODE = pStartNODE->m_NEXT;

	while (pNODE)
	{
		if (pNODE->m_ulKEY == ulHashKey)
			return pNODE;

		pNODE = pNODE->m_NEXT;
	}

	return NULL;
}


template <class t_HASHDATA>
tagHASH<t_HASHDATA>* classHASH<t_HASHDATA>::Search(t_HASHKEY ulHashKey)
{
	unsigned long ulPos = GetBucketIndex(ulHashKey);

	tagHASH<t_HASHDATA>* pNODE = m_pTABLE[ulPos];

	while (pNODE)
	{
		if (pNODE->m_ulKEY == ulHashKey)
			return pNODE;

		pNODE = pNODE->m_NEXT;
	}

	return NULL;
}


template <class t_HASHDATA>
bool classHASH<t_HASHDATA>::Delete(t_HASHKEY ulHashKey, t_HASHDATA HashData)
{
	unsigned long ulPos = GetBucketIndex(ulHashKey);

	tagHASH<t_HASHDATA>* pNODE = m_pTABLE[ulPos];
	tagHASH<t_HASHDATA>* pPREV = NULL;

	while (pNODE)
	{
		if (pNODE->m_ulKEY == ulHashKey && pNODE->m_DATA == HashData)
		{
			if (pPREV)
				pPREV->m_NEXT = pNODE->m_NEXT;
			else
				m_pTABLE[ulPos] = pNODE->m_NEXT;

			delete pNODE;

			m_iRegCount--;
			return true;
		}

		pPREV = pNODE;
		pNODE = pNODE->m_NEXT;
	}

	return false;
}


template <class t_HASHDATA>
tagHASH<t_HASHDATA>* classHASH<t_HASHDATA>::Search(t_HASHKEY ulHashKey, t_HASHDATA HashData)
{
	unsigned long ulPos = GetBucketIndex(ulHashKey);

	tagHASH<t_HASHDATA>* pNODE = m_pTABLE[ulPos];

	while (pNODE)
	{
		if (pNODE->m_ulKEY == ulHashKey && pNODE->m_DATA == HashData)
			return pNODE;

		pNODE = pNODE->m_NEXT;
	}

	return NULL;
}


//-------------------------------------------------------------------------------------------------
#endif
