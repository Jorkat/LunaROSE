/*
	$Header: /Client/IO_MESH.H 8     03-11-27 3:05p Jeddli $
*/
#ifndef	__IO_MESH_H
#define	__IO_MESH_H
typedef unsigned int HNODE;
//-------------------------------------------------------------------------------------------------

/// mesh list
class CMeshLIST : public CFileLIST<HNODE> {
private:
	bool	Load_FILE(tagFileDATA<HNODE>* pHNODE);
	void	Free_FILE(tagFileDATA<HNODE>* pHNODE);

public:
	// Mesh registry also receives many thousands of entries.
	// Use a larger hash table than the CFileLIST default of 128.
	CMeshLIST() : CFileLIST<HNODE>("MESH", 128, 8192) { ; }
	~CMeshLIST() { CFileLIST< HNODE >::Free(); }

	HNODE	IDX_HNODE(short		nIndex) { return this->Get_DATAUseIDX(nIndex); }
	HNODE	KEY_HNODE(t_HASHKEY	HashKEY);
};
extern CMeshLIST g_MeshFILE;

//-------------------------------------------------------------------------------------------------
#endif
