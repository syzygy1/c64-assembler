#include <stdio.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define MAX(a,b) ((a) > (b) ? (a) : (b))

extern UBYTE *AllocMem();

struct List *MakeList(Size)
USHORT Size;
{
 register struct List *List;

 if(!(List=(struct List *)AllocMem(Size+sizeof(struct List),
	MEMF_PUBLIC|MEMF_CLEAR))) return(0);
 List->Next=NULL;
 List->Lengte=Size+sizeof(struct List);
 List->Vrij=Size;
 return(List);
}

UBYTE *AllocSpace(ListHeader,EntryNum,Lengte)
struct ListHeader *ListHeader;
UBYTE EntryNum;
USHORT Lengte;
{
 register struct List *List;
 register UBYTE *Space;

 if(!(List=ListHeader->List[EntryNum]))
  ListHeader->List[EntryNum]=List=MakeList(MAX(ListHeader->NormalLength,
	Lengte));
 if(!List) return(NULL);

 while(List->Vrij<Lengte && List->Next!=NULL)
	List=List->Next;
 if(List->Vrij<Lengte)
  if(!(List->Next=MakeList(MAX(ListHeader->NormalLength,Lengte))))
   return(NULL);
  else
  {
   List->Next->Prev=List;
   List=List->Next;
  }
 Space=((UBYTE *)List)+List->Lengte-List->Vrij;
 List->Vrij-=Lengte;
 return(Space);
}

struct ListHeader *MakeListHeader(NormalLength,EntryLength)
USHORT NormalLength,EntryLength;
{
 register struct ListHeader *lh;

 if(!(lh=(struct ListHeader *)AllocMem(sizeof(struct ListHeader),
	MEMF_PUBLIC|MEMF_CLEAR))) return(NULL);
 lh->NormalLength=NormalLength;
 lh->EntryLength=EntryLength;
 return(lh);
}

int ChooseList(c)
UBYTE c;
{
 if(c>='A' && c<='Z') return(c-'A'+1);
 if(c>='a' && c<='z') return(c-'a'+27);
 return(0);
}

UBYTE *AddEntry(ListHeader,Naam,Inhoud,LengteInhoud)
struct ListHeader *ListHeader;
UBYTE *Naam,*Inhoud;
USHORT LengteInhoud;
{
 register int Entry;
 register SHORT len,i;
 register UBYTE *Dest,*Source;
 USHORT Lengte;
 UBYTE *dst;

 len=strlen(Naam);

 if((Entry=ChooseList(*Naam))==0) Entry=ChooseList(*(Naam+1));

 Lengte=len+1;
 if((i=ListHeader->EntryLength)==0) Lengte+=LengteInhoud+2;
 else Lengte+=i;
 if(!(Dest=AllocSpace(ListHeader,Entry,Lengte)))
	return(NULL);

 Source=Naam;
 *Dest++=len;
 for(i=0;i<len;i++)
  *Dest++=*Source++;
 if(ListHeader->EntryLength==0)
 {
  *Dest++=(UBYTE)(LengteInhoud>>8);
  *Dest++=(UBYTE)(LengteInhoud & 0xff);
 }
 if((len=ListHeader->EntryLength)==0) len=LengteInhoud;
 if(Inhoud)
 {
  dst=Dest;
  Source=Inhoud;
  for(i=0;i<len;i++)
   *Dest++=*Source++;
  return(dst);
 }
 else return(Dest);
}

DeleteEntry(Info)
struct EntryInfo *Info;
{
 register USHORT len;
 register UBYTE *ptr;
 register SHORT i,j;
 UBYTE *Entry;
 struct List *List;

 Entry=Info->Address;
 List=Info->List;

 ptr=Entry+(len=*Entry+1);
 if((i=Info->ListHeader->EntryLength)!=0) len+=i;
 else len+=(*ptr << 8) + *(ptr+1) + 2;
 j=List->Lengte-List->Vrij-(((ULONG)Entry)-((ULONG)List))-len;
 for(ptr=Entry,i=0;i<j;ptr++,i++)
  *ptr=*(ptr+len);
 List->Vrij+=len;
 if(List->Vrij==(List->Lengte-sizeof(struct List)))
 {
  if(List->Prev)
  {
   List->Prev->Next=List->Next;
   if(List->Next) List->Next->Prev=List->Prev;
  }
  else
  {
   if(List->Next) List->Next->Prev=NULL;
   Info->ListHeader->List[Info->EntryNum]=List->Next;
  }
  FreeMem(List,List->Lengte);
 }
}

FreeListHeader(ListHeader)
struct ListHeader *ListHeader;
{
 register struct List *List,*NList;
 register int i;

 for(i=0;i<53;i++)
 {
  List=ListHeader->List[i];
  while(List!=NULL)
  {
   NList=List->Next;
   FreeMem(List,List->Lengte);
   List=NList;
  }
 }
 FreeMem(ListHeader,sizeof(struct ListHeader));
}

UBYTE *SearchEntry(ListHeader,Naam,Info)
struct ListHeader *ListHeader;
UBYTE *Naam;
struct EntryInfo *Info;
{
 register USHORT len;
 int Entry;
 register UBYTE *ptr;
 register struct List *List;
 register SHORT i;
 register USHORT Lengte;
 USHORT j;

 if((Entry=ChooseList(*Naam))==0) Entry=ChooseList(*(Naam+1));

 len=strlen(Naam);
 
 List=ListHeader->List[Entry];
 while(List!=NULL)
 {
  ptr=(UBYTE *)List+sizeof(struct List);
  i=List->Lengte-List->Vrij-sizeof(struct List);

  while(i>0)
  {
   if(*ptr==len)
   {
    for(j=0;j<len;j++)
     if(*(ptr+j+1)!=*(Naam+j)) break;
    if(j==len)
    {
     Info->ListHeader=ListHeader;
     Info->EntryNum=Entry;
     Info->List=List;
     Info->Address=ptr;
     return(ptr+len+1);
    }
   }
   i-=*ptr+1;
   ptr+=*ptr+1;
   if((Lengte=ListHeader->EntryLength)==0)
    Lengte=((*ptr)<<8) + *(ptr+1) + 2;
   ptr+=Lengte;
   i-=Lengte;
  }
  List=List->Next;
 }
 return(NULL);
}

UBYTE *NextEntry(EntryInfo)
struct EntryInfo *EntryInfo;
{
 register struct EntryInfo *Info;
 register struct List *List;
 register int i;

 Info=EntryInfo;
 List=Info->List;
 if (List) {
  Info->Address+=(*(Info->Address))+1;
  if(i=Info->ListHeader->EntryLength) Info->Address+=i;
  else Info->Address+=(*(Info->Address)<<8) + *(Info->Address+1) + 2;
 }
 
 if(!List || (List->Lengte-List->Vrij)==(((ULONG)Info->Address)-
	((ULONG)List)))
 {
  if(List && List->Next) Info->List=List->Next;
  else
  {
   for(i=Info->EntryNum+1;i<53;i++)
    if(Info->ListHeader->List[i]) break;
   if(i==53)
   {
    Info->EntryNum=0;
    Info->Address=0;
    Info->List=0;
    return(NULL);
   }
   Info->List=Info->ListHeader->List[i];
   Info->EntryNum=i;
  }
  Info->Address=(UBYTE *)(Info->List+1);
 }
 return(Info->Address+(*(Info->Address))+1);
}

UBYTE *FirstEntry(ListHeader,Info)
struct ListHeader *ListHeader;
struct EntryInfo *Info;
{
 Info->ListHeader=ListHeader;
 Info->List=NULL;
 Info->EntryNum=-1;
 return(NextEntry(Info));
}
