////////////////////////////////////////////////////////////////////////////////////////////
// Header file for AVL trees
// -------------------------
// Declares CAVLnode object, a tree node
// Declares CAVLtree, an autobalanced binary tree
// 
///////////////////////////////////////////////////////////////////////////////////////////

class CAVLnode
{
	public:
		PTR key;
		PTR payload;
		CAVLnode *l;
		CAVLnode *r;
};

typedef void (*PCALLBACK)(CAVLnode*,int);
class CSymbols;
typedef void (CSymbols::*PCBK)(CAVLnode*,int);	

class CAVLtree
{
private:
	int difference(CAVLnode* t);
	CAVLnode* rr_rotat(CAVLnode* t);
	CAVLnode* ll_rotat(CAVLnode* t);
	CAVLnode* lr_rotat(CAVLnode* t);
	CAVLnode* rl_rotat(CAVLnode* t);
	CAVLnode* balance(CAVLnode* t);
	virtual int compare(PTR x,PTR y);

public:
	int m_KeyType;
	CAVLnode* m_pRoot;

	CAVLtree();		
	CAVLtree(int type);		
	~CAVLtree();		
	virtual CAVLnode* destroy(CAVLnode* t=(CAVLnode*)TREE_ROOT);	
	void create_balanced(PTR keys[],PTR loads[],int start,int end,CAVLnode** root=(CAVLnode**)TREE_ROOT);
	CAVLnode* insert(PTR x,PTR y,CAVLnode* t=(CAVLnode*)TREE_ROOT);
	CAVLnode* find(PTR x ,CAVLnode* t=(CAVLnode*)TREE_ROOT);
	int height(CAVLnode* t=(CAVLnode*)TREE_ROOT);
	void TravelTree(PCALLBACK pCB, CAVLnode* t=(CAVLnode*)TREE_ROOT, int i=0);

	void show(CAVLnode* t=(CAVLnode*)TREE_ROOT,int i=1);
	void inorder(CAVLnode* t=(CAVLnode*)TREE_ROOT);
	void preorder(CAVLnode* t=(CAVLnode*)TREE_ROOT);
	void postorder(CAVLnode* t=(CAVLnode*)TREE_ROOT);
};

class CSTRtree: public CAVLtree
{
public:
	~CSTRtree();
	CSTRtree();
	virtual int compare(PTR x,PTR y);
	CAVLnode* find(STR value, CAVLnode* t=(CAVLnode*)TREE_ROOT);
	CAVLnode* insert(STR k, PTR v, CAVLnode* r=(CAVLnode*)TREE_ROOT); 
	void create_balanced(STR keys[],PTR loads[],int start,int end,CAVLnode **root=(CAVLnode**)TREE_ROOT);
	virtual CAVLnode* destroy(CAVLnode* t=(CAVLnode*)TREE_ROOT);	
}; 
