////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for AVL trees
// ---------------------------------
// Implements CAVLtree object, an autobalanced binary tree
// 
///////////////////////////////////////////////////////////////////////////////////////////
#include "Defines.h"
#include <iostream.h>
#include <string.h>
#include <fstream.h>
#include <malloc.h>
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"


//----------------------------------------------------------------------------------
// Default constructor
//----------------------------------------------------------------------------------
CAVLtree::CAVLtree() 		
{
	m_pRoot= NULL;
	m_KeyType=0;
}	

//----------------------------------------------------------------------------------
// Constructor, with key type
//----------------------------------------------------------------------------------
CAVLtree::CAVLtree(int type) 		
{
	m_pRoot = NULL;
	m_KeyType=type;
}

//----------------------------------------------------------------------------------
// Destructor
//----------------------------------------------------------------------------------
CAVLtree::~CAVLtree() 		
{
	destroy(m_pRoot);
}	
	
//----------------------------------------------------------------------------------
// Destroy entire tree
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::destroy(CAVLnode* t) 		
{
	if(t==NULL) return NULL;							// safety check
	if(t==(CAVLnode*)TREE_ROOT) t=m_pRoot;

	if(t->l) destroy(t->l);								// recursively destroy left branch
	if(t->r) destroy(t->r);								// recursively destroy right branch
	if(t!=m_pRoot)
		delete(t);										// destroy this node (unless it's the root)
	else
		m_pRoot=NULL;									// set empty tree

	return NULL;										// in case called as assignment
}	
			
//----------------------------------------------------------------------------------
// Compare keys from two nodes
//----------------------------------------------------------------------------------
int CAVLtree::compare(PTR left, PTR right)
{
	switch(m_KeyType)
	{
	case 0:												// key is a numeric value
		if(left<right) return -1;
		else if (right<left) return 1;
		else return 0;
	case 1:												// key is a string ptr
		return strcmp((char*)left,(char*)right);
	}
	return 0;
}
		
//----------------------------------------------------------------------------------
// Find key in subtree
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::find(PTR value, CAVLnode* t)
{
	if(t==(CAVLnode*)TREE_ROOT) t=m_pRoot;				// default: start from root
	if(t==NULL) return NULL;							// empty tree = not found

	int i=compare(value,t->key);						// compare with current key
	if(i<0) 
		return find(value,t->l);						// recursive call if smaller
	else if(i>0) 
		return find(value,t->r);						// recursive call if larger
	return t;											// found
}

//----------------------------------------------------------------------------------
// Return height of a tree (or subtree)
//----------------------------------------------------------------------------------
int CAVLtree::height(CAVLnode* t) 
{
	if (t == NULL)  return 0;							// safety check
	if (t == (CAVLnode*) TREE_ROOT) t = m_pRoot;		// default: start from root

	return max(height(t->l),height(t->r))+1;			// recursive calls to calculate height of each branch
}

//----------------------------------------------------------------------------------
// Check for imbalance
//----------------------------------------------------------------------------------
int CAVLtree::difference(CAVLnode *t) 
{
	int l_height = height(t->l);						// height of left branch
	int r_height = height(t->r);						// height of right branch
	int b_factor = l_height - r_height;					// skewing
	return height(t->l)-height(t->r);					// return skewing
}

//----------------------------------------------------------------------------------
// Right-right rotation
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::rr_rotat(CAVLnode *parent) 
{
	CAVLnode *t;
	t = parent->r;										// remember right child
	parent->r = t->l;									// parent right points to left grand-child
	t->l = parent;										// child left points to left sibbling
	return t;											// return old child							
}

//----------------------------------------------------------------------------------
// Left-left rotation
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::ll_rotat(CAVLnode *parent) 
{
	CAVLnode *t;
	t = parent->l;										// remember left child
	parent->l = t->r;									// parent left points to right grand-child
	t->r = parent;										// child left points to right sibbling
	return t;
}

//----------------------------------------------------------------------------------
// Left-right rotation
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::lr_rotat(CAVLnode *parent) 
{
	CAVLnode *t;
	t = parent->l;										// remember left child
	parent->l = rr_rotat(t);							// rotate child right 
	return ll_rotat(parent);							// rotate parent left
}

//----------------------------------------------------------------------------------
// Right-left rotation
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::rl_rotat(CAVLnode *parent) 
{
	CAVLnode *t;
	t = parent->r;										// remember right child
	parent->r = ll_rotat(t);							// rotate child left
	return rr_rotat(parent);							// rotate parent right
}

//----------------------------------------------------------------------------------
// Balance the tree (or subtree)
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::balance(CAVLnode *t) 
{
	int bal_factor = difference(t);						// calculate skewing

	if (bal_factor > 1)									// skewed to the left
	{
		if (difference(t->l) > 0)						// skewing of left child
			t = ll_rotat(t);							// skewed to the left: rotate left
		else
			t = lr_rotat(t);							// other wise rotate left-right
	} 
	else if (bal_factor < -1)							// skewed to the right
	{
		if (difference(t->r) > 0)						// skewing of right child
			t = rl_rotat(t);							// skewed to the left: rotate right-left
		else
			t = rr_rotat(t);							// other wise rotate right
	}
	return t;
}

//----------------------------------------------------------------------------------
// Create new node and insert it at proper place
//----------------------------------------------------------------------------------
CAVLnode* CAVLtree::insert(PTR k, PTR v, CAVLnode* r) 
{
	if(r==(CAVLnode*)TREE_ROOT) return(m_pRoot=insert(k,v,m_pRoot));	// default: start from root				

	if (r == NULL)										// end of branch reached
	{
		r = new CAVLnode;								// new node
		r->key = k;										// remember key
		r->payload = v;									// remember payload
		r->l = NULL;									// no children
		r->r = NULL;
		return r;										// return new node
	}
	else if(compare(k,r->key)<0)						// insert to the left 
	{
		r->l = insert(k,v,r->l);						// new node or recurrent call
		r = balance(r);									// balance this branch
	} 
	else												// insert to the right
	{
		r->r = insert(k,v,r->r);						// new node or recurrent call
		r = balance(r);									// balance this branch
	} 
	return r;
}

//----------------------------------------------------------------------------------
// Create balanced tree from a pre-ordered list
//----------------------------------------------------------------------------------
void CAVLtree::create_balanced(PTR keys[], PTR loads[], int start, int end, CAVLnode** pT)
{
	if(pT==NULL) return;										// safety check
	if(pT==(CAVLnode**)TREE_ROOT) pT=&m_pRoot;					// default: start from root

	if (start <= end)
	{
		int mid = (start + end + 1) / 2;						// start at mid point
		*pT = insert(keys[mid],loads[mid],*pT);					// create node for this value

		create_balanced(keys,loads,start,mid-1,&((*pT)->l));	// recursive call for left branch
		create_balanced(keys,loads,mid+1,end,&((*pT)->r));		// recursive call for right branch
	}
}

//----------------------------------------------------------------------------------
// Travel the tree and call provided callback function at every node
//----------------------------------------------------------------------------------
void CAVLtree::TravelTree(PCALLBACK pCB, CAVLnode* t, int i)
{
	if(t==(CAVLnode*)TREE_ROOT) t=m_pRoot;						// default: start from root
	if(t==NULL) return;											// empty link, do nothing

	TravelTree(pCB,t->l,i);										// do left branch recursively
	TravelTree(pCB,t->r,i);										// do right branch recursively
	pCB(t,i);													// call callback function
}

//..................................................................................
// Debugging functions
//..................................................................................
void CAVLtree::preorder(CAVLnode *t) 
{
	if (t == NULL) return;
	if (t == (CAVLnode*)TREE_ROOT) t = m_pRoot;
	switch(m_KeyType)
	{
	case 0:
		cout << t->key << " " << t->payload << "\n";
		break;
	case 1:
		cout << (char*)t->key << " " << t->payload << "\n";
		break;
	}
	preorder(t->l);
	preorder(t->r);
}

void CAVLtree::inorder(CAVLnode *t) 
{
	if (t == NULL) return;
	if (t == (CAVLnode*)TREE_ROOT) t = m_pRoot;
	inorder(t->l);
	switch(m_KeyType)
	{
	case 0:
		cout << t->key << " " << t->payload << "\n";
		break;
	case 1:
		cout << (char*)t->key << " " << (char*)t->payload << "\n";
		break;
	}
	inorder(t->r);
}

void CAVLtree::postorder(CAVLnode *t) 
{
	if (t == NULL) return;
	if (t == (CAVLnode*)TREE_ROOT) t = m_pRoot;
	postorder(t ->l);
	postorder(t ->r);
	switch(m_KeyType)
	{
	case 0:
		cout << t->key << " " << t->payload << "\n";
		break;
	case 1:
		cout << (char*)t->key << " " << t->payload << "\n";
		break;
	}
}

void CAVLtree::show(CAVLnode *p, int l) 
{
	int i;

	if(p==(CAVLnode*)TREE_ROOT) p=m_pRoot;
	if (p == NULL) return; 

	show(p->r, l+ 1);
	cout<<" ";
	if (p == m_pRoot)
		cout << ">";
	for (i = 0; i < l&& p != m_pRoot; i++)
		cout << " ";
	switch(m_KeyType)
	{
	case 0:
		cout << p->key << " " << p->payload << "\n";
		break;
	case 1:
		cout << (char*)p->key << " " << (char*)p->payload << "\n";
		break;
	}
	show(p->l, l + 1);
}

////////////////////////////////////////////////////////////////////////////////////////////
// Implements CSTRtree, a CAVLtree where key is a string ptr (char *)
////////////////////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------------
// Default constructor for string tree
//----------------------------------------------------------------------------------
CSTRtree::CSTRtree()
{
	m_pRoot= NULL;
	m_KeyType=1;											// just in case
}

//----------------------------------------------------------------------------------
// Destructor
//----------------------------------------------------------------------------------
CSTRtree::~CSTRtree()
{
	destroy(m_pRoot);
}

//----------------------------------------------------------------------------------
// Compare string keys from two nodes
//----------------------------------------------------------------------------------
int CSTRtree::compare(PTR x, PTR y)
{
	if(!x) return y ? -1:0 ;
	if(!y) return 1;

	return strcmp((char*)x,(char*)y);						// perform string comparison
}

//----------------------------------------------------------------------------------
// Find string key in subtree
//----------------------------------------------------------------------------------
CAVLnode* CSTRtree::find(STR value, CAVLnode* t)
{
	return CAVLtree::find((PTR)value, t);							// call generic version
}

//----------------------------------------------------------------------------------
// Create new node and insert it at proper place (by string key)
//----------------------------------------------------------------------------------
CAVLnode* CSTRtree::insert(STR k, PTR v, CAVLnode* r) 
{
	k=_strdup(k);													// create local copy of name
	return CAVLtree::insert((PTR)k,v,r);							// call generic version
}

//----------------------------------------------------------------------------------
// Create balanced tree from a pre-ordered list (string keys)
//----------------------------------------------------------------------------------
void CSTRtree::create_balanced(STR keys[],PTR loads[],int start,int end,CAVLnode **pT)
{
	if(pT==NULL) return;										// safety check
	if(pT==(CAVLnode**)TREE_ROOT) pT=&m_pRoot;					// default: start from root

	if (start <= end)
	{
		int mid = (start + end + 1) / 2;						// start at mid point
		*pT = insert(keys[mid],loads[mid],*pT);					// create node for this value

		create_balanced(keys,loads,start,mid-1,&((*pT)->l));	// recursive call for left branch
		create_balanced(keys,loads,mid+1,end,&((*pT)->r));		// recursive call for right branch
	}
}

//----------------------------------------------------------------------------------
// Destroy entire tree
//----------------------------------------------------------------------------------
CAVLnode* CSTRtree::destroy(CAVLnode* t) 		
{
	if(t==(CAVLnode*)TREE_ROOT) t=m_pRoot;
	if(t==NULL) return NULL;							// safety check

	if(t->l) destroy(t->l);								// recursively destroy left branch
	if(t->r) destroy(t->r);								// recursively destroy right branch

	free(t->key);										// delete key string
	if(t!=m_pRoot)
		delete(t);										// destroy this node (unless it's the root)
	else
		m_pRoot=NULL;									// set empty tree

	return NULL;										// in case called as assignment
}	

