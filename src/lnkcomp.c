#include <stdio.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define ENDFORMULE 0xff
#define PLUS 0
#define MIN 1
#define MAAL 2
#define DEEL 3
#define MOD 4
#define OR 5
#define AND 6
#define EXOR 7
#define SHRIGHT 8
#define SHLEFT 9
#define EQ 10
#define LE 11
#define GR 12
#define EQLE 13
#define EQGR 14
#define GRLE 15
#define VALUE 16
#define LBYTE 17
#define HBYTE 18
#define NOT 19
#define NEGATE 20
#define SYMBOL 21
#define ADDRESS 22
#define UNKNWN 23
#define ADDRESSVALUE 24

extern UBYTE *AllocMem();

char IntErr[]="Internal error";
char FormTL[]="Expression too long";
char FormTC[]="Expression too complex";
char CmpErr[]="Can't compute expression";
char DivNul[]="Division by zero";
char ModNul[]="Mod by zero";
extern char NotDef[],OutMem[];

extern UBYTE LabelBuffer[];
extern struct ListHeader *Symbol,*Address,*Unknown;
extern struct EntryInfo EntryInfo;

extern VOID DeleteEntry();
extern UBYTE *SearchEntry(),*AddEntry(),*FirstEntry(),*NextEntry();

extern struct Segment *FindSegment();

struct
{
 USHORT Flags;
 UWORD Value;
} Stack[100];

struct Segment
{
 USHORT Flags;
 union
 {
  UWORD w;
  UBYTE *f;
 } Value;
};

struct Object
{
 char *Naam;
 UWORD Lengte[3];
 UWORD NumSegs;
 struct Segment *Segment;
 LONG StartCode;
};

extern struct Object *Files;
extern int NumObj;
extern UWORD SegOff;

UBYTE FrmBuffer[512];
int FrmPos,FrmPos2,StackPtr;
BOOL Changed,Finished,NogEens,Computed;
UWORD Result;

Compute()
{
 CompFrm();
 if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
 {
  Computed=TRUE;
  Result=(FrmBuffer[1]<<8)+FrmBuffer[2];
 }
 else
 {
  Computed=FALSE;
  Result=0;
 }
}

AdjustSegments(Frm)
UBYTE *Frm;
{
 register UBYTE c;
 register UBYTE *ptr;
 register UWORD Seg;
 register int i;

 ptr=Frm;
 while((c=*ptr++)!=ENDFORMULE)
 {
  switch(c)
  {
   case VALUE:
	ptr+=2;
	break;
   case SYMBOL:
   case UNKNWN:
	i=0;
	while(*ptr++!=0) i++;
	ptr+=3-i;
	break;
   case ADDRESSVALUE:
	ptr+=2;
	Seg=((*ptr)<<8) + *(ptr+1) + SegOff;
	*ptr=Seg>>8;
	*(ptr+1)=Seg & 0xff;
	ptr+=2;
	break;
  }
 }
}

ComputeAll()
{
 int Obj,Entry,NumSegs,FLen;
 register UBYTE *ptr;
 register int i;
 register struct Segment *Seg;
 struct EntryInfo EntryInfo;

 do
 {
  NogEens=FALSE;
  Finished=TRUE;
  for(Obj=0;Obj<NumObj;Obj++)
  {
   NumSegs=Files[Obj].NumSegs;
   for(Entry=3;Entry<NumSegs;Entry++)
   {
    Seg=&(Files[Obj].Segment[Entry]);
    if((Seg->Flags & 0x8000)!=0)
    {
     FLen=Seg->Flags & 0x1fff;
     ptr=Seg->Value.f;
     for(i=0;i<FLen;i++)
      FrmBuffer[i]=*ptr++;
     Changed=FALSE;
     Compute();
     if(Changed)
     {
	if(Computed)
	{
	 FreeMem(Seg->Value.f,FLen);
	 Seg->Flags&=0x6000;
	 Seg->Value.w=Result;
	 NogEens=TRUE;
	}
	else
	{
	 Finished=FALSE;
	 if(!(ptr=AllocMem(FrmPos,MEMF_PUBLIC))) Quit(OutMem);
	 Seg->Flags=(Seg->Flags & 0xe000) | FrmPos;
	 FreeMem(Seg->Value.f,FLen);
	 Seg->Value.f=ptr;
	 for(i=0;i<FrmPos;i++) *ptr++=FrmBuffer[i];
	}
     }
     else Finished=FALSE;
    }
   }
  }
  ptr=FirstEntry(Symbol,&EntryInfo);
  while(ptr!=NULL)
  {
   if((*(ptr+2) & 0x80)!=0)
   {
    FLen=((*ptr)<<8) + *(ptr+1) - 1;
    ptr+=3;
    for(i=0;i<FLen;i++) FrmBuffer[i]=*ptr++;
    Changed=FALSE;
    Compute();
    if(Changed)
    {
	FLen=*EntryInfo.Address;
	ptr=EntryInfo.Address+1;
	for(i=0;i<FLen;i++) LabelBuffer[i]=*ptr++;
	LabelBuffer[i]=0;
	DeleteEntry(&EntryInfo);
	if(Computed)
	{
	 NogEens=TRUE;
	 if(!(ptr=AddEntry(Symbol,LabelBuffer,0,3))) Quit(OutMem);
	 *ptr=0;
	 *(ptr+1)=FrmBuffer[1];
	 *(ptr+2)=FrmBuffer[2];
	}
	else
	{
	 Finished=FALSE;
	 if(!(ptr=AddEntry(Symbol,LabelBuffer,FrmBuffer-1,FrmPos+1)))
		Quit(OutMem);
	 *ptr=0x80;
	}
	EntryInfo.List=Symbol->List[EntryInfo.EntryNum];
	EntryInfo.Address=(UBYTE *)EntryInfo.List+sizeof(struct List);
    }
    else Finished=FALSE;
   }
   ptr=NextEntry(&EntryInfo);
  }
 } while(NogEens && !Finished);
 if(!Finished) Quit(CmpErr);
}

PushValue(Value)
UWORD Value;
{
 PushByte(VALUE);
 PushByte(Value>>8);
 PushByte(Value & 0xff);
}

RemoveBytes(Count)
int Count;
{
 if(FrmPos<Count) Error(IntErr);
 else
 {
  FrmPos-=Count;
  Changed=TRUE;
 }
}

PushByte(Byte)
UBYTE Byte;
{
 if(FrmPos==512) Error(FormTL);
 else FrmBuffer[FrmPos++]=Byte;
}

UBYTE GetByte()
{
 if(FrmPos2==512) Error(IntErr);
 else return(FrmBuffer[FrmPos2++]);
}

UWORD GetValue()
{
 return((GetByte()<<8)+GetByte());
}

PushStack(Flags,Value)
USHORT Flags;
UWORD Value;
{
 if(StackPtr==100) Error(FormTC);
 else
 {
  Stack[StackPtr].Flags=Flags;
  Stack[StackPtr++].Value=Value;
 }
}

UWORD PullStack()
{
 if(StackPtr==0) Error(IntErr);
 else return(Stack[--StackPtr].Value);
}

PullName()
{
 register int i=0;

 while((LabelBuffer[i++]=GetByte())!=0) ;
 if(i<4) FrmPos2+=4-i;
}

PushName()
{
 register int i=0;
 register UBYTE c;

 do PushByte(c=LabelBuffer[i++]); while(c!=0);
 for(;i<4;i++) PushByte(0);
}

PushWord(Word)
UWORD Word;
{
 PushByte(Word>>8);
 PushByte(Word & 0xff);
}

BOOL OneValue(Byte)
UBYTE Byte;
{
 if(StackPtr>0 && Stack[StackPtr-1].Flags==1)
 {
  RemoveBytes(3);
  return(TRUE);
 }
 else
 {
  PushByte(Byte);
  StackPtr=0;
  return(FALSE);
 }
}

TwoValue(Flag,Byte)
int Flag;
UBYTE Byte;
{
 if(StackPtr<2)
 {
  if(Flag==1 || Flag==3)
  {
   PushByte(Byte);
   StackPtr=0;
  }
  return(FALSE);
 }
 if(Flag<2)
 {
  if(Stack[StackPtr-1].Flags==1 && Stack[StackPtr-2].Flags==1)
  {
   if(Flag) RemoveBytes(6);
   return(TRUE);
  }
  else
  {
   if(Flag)
   {
    PushByte(Byte);
    StackPtr=0;
   }
   return(FALSE);
  }
 }
 else if(Flag==2)
 {
  if(Stack[StackPtr-2].Flags==1)
  {
   if((Stack[StackPtr-1].Flags & 0x8000)!=0) return(2);
  }
  else
  {
   if(Stack[StackPtr-1].Flags==Stack[StackPtr-2].Flags) return(1);
   else if(Stack[StackPtr-1].Flags==1) return(3);
   else return(0);
  }
 }
 else
 {
  if(Stack[StackPtr-2].Flags==Stack[StackPtr-1].Flags)
  {
   if(Stack[StackPtr-2].Flags==1) RemoveBytes(6);
   else RemoveBytes(10);
   return(TRUE);
  }
  else
  {
   PushByte(Byte);
   StackPtr=0;
   return(FALSE);
  }
 }
}

CompFrm()
{
 register UBYTE Byte;
 register UBYTE *ptr;
 register UWORD Value1,Value2;
 register int i;
 struct Segment *Sg;

 FrmPos=FrmPos2=0;
 StackPtr=0;
 while((Byte=GetByte())!=ENDFORMULE)
  switch(Byte)
  {
   case VALUE:
	PushStack(1,Value1=GetValue());
	PushValue(Value1);
	break;
   case SYMBOL:
	PullName();
	ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo);
SpringInSym:
	if(ptr==NULL) Error(IntErr);
	else
	{
	 if((*(ptr+2) & 0x80)==0)
	 {
	  PushValue(Value1=((*(ptr+3))<<8) + *(ptr+4));
	  PushStack(1,Value1);
	  Changed=TRUE;
	 }
	 else
	 {
	  PushByte(SYMBOL);
	  PushName();
	  StackPtr=0;
	 }
	}
	break;
   case ADDRESS:
	PullName();
	ptr=SearchEntry(Address,LabelBuffer,&EntryInfo);
SpringInAdr:
	if(ptr==NULL) Error(IntErr);
	Value1=((*ptr)<<8)+*(ptr+1);
	Value2=((*(ptr+2))<<8)+*(ptr+3);
	Changed=TRUE;
	goto SpringInAVal;
	break;
   case ADDRESSVALUE:
	Value1=(GetByte()<<8)+GetByte();
	Value2=(GetByte()<<8)+GetByte();
SpringInAVal:
	Sg=FindSegment(Value2);
	if((Sg->Flags & 0x8000)==0)
	{
	 Value1+=Sg->Value.w;
	 PushValue(Value1);
	 PushStack(1,Value1);
	 Changed=TRUE;
	}
	else
	{
	 PushByte(ADDRESSVALUE);
	 PushWord(Value1);
	 PushWord(Value2);
	 PushStack(0x8000 | Value2,Value1);
	}
	break;
   case UNKNWN:
	PullName();
	if((ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo))!=NULL)
	 goto SpringInSym;
	if((ptr=SearchEntry(Address,LabelBuffer,&EntryInfo))!=NULL)
	 goto SpringInAdr;
	Error(NotDef);
	break;
   case LBYTE:
	if(OneValue(LBYTE))
	{
	 PushStack(1,(Value1=PullStack() & 0xff));
	 PushValue(Value1);
	}
	break;
   case HBYTE:
	if(OneValue(HBYTE))
	{
	 PushStack(1,(Value1=(PullStack() >> 8) & 0xff));
	 PushValue(Value1);
	}
	break;
   case NOT:
	if(OneValue(NOT))
	{
	 PushStack(1,(Value1=(PullStack() ^ 0xffff)));
	 PushValue(Value1);
	}
	break;
   case NEGATE:
	if(OneValue(NEGATE))
	{
	 PushStack(1,(Value1=-PullStack()));
	 PushValue(Value1);
	}
	break;
   case PLUS:
	if(TwoValue(0))
	{
	 PushStack(1,(Value1=PullStack()+PullStack()));
	 RemoveBytes(6);
	 PushValue(Value1);
	}
	else if((i=TwoValue(2))>1)
	{
	 if(i==2) Value2=Stack[StackPtr-1].Flags;
	 else Value2=Stack[StackPtr-2].Flags;
	 PushStack(Value2,(Value1=PullStack()+PullStack()));
	 RemoveBytes(8);
	 PushByte(ADDRESSVALUE);
	 PushWord(Value1);
	 PushWord(Value2 & 0x7fff);
	}
	else
	{
	 PushByte(PLUS);
	 StackPtr=0;
	}
	break;
   case MIN:
	if(TwoValue(0))
	{
	 PushStack(1,(Value1=-PullStack()+PullStack()));
	 RemoveBytes(6);
	 PushValue(Value1);
	}
	else if((i=TwoValue(2))!=0)
	{
	 if(i==1)
	 {
	  PushStack(1,(Value1=-PullStack()+PullStack()));
	  RemoveBytes(10);
	  PushValue(Value1);
	 }
	 else if(i==3)
	 {
	  RemoveBytes(8);
	  PushByte(ADDRESSVALUE);
	  Value1=Stack[StackPtr-2].Flags & 0x7fff;
	  PushWord(Value2=-PullStack()+PullStack());
	  PushWord(Value1);
	  PushStack(Value1 | 0x8000,Value2);
	 }
	 else
	 {
	  PushByte(MIN);
	  StackPtr=0;
	 }
	}
	else
	{
	 PushByte(MIN);
	 StackPtr=0;
	}
	break;
   case MAAL:
	if(TwoValue(1,MAAL))
	{
	 PushStack(1,(Value1=PullStack()*PullStack()));
	 PushValue(Value1);
	}
	break;
   case DEEL:
	if(TwoValue(1,DEEL))
	{
	 Value2=PullStack();
	 if(Value2==0)
	 {
	  Error(DivNul);
	  Value2=1;
	 }
	 PushStack(1,(Value1=PullStack()/Value2));
	 PushValue(Value1);
	}
	break;
   case MOD:
	if(TwoValue(1,MOD))
	{
	 Value2=PullStack();
	 if(Value2==0)
	 {
	  Error(ModNul);
	  Value2=1;
	 }
	 PushStack(1,(Value1=PullStack()%Value2));
	 PushValue(Value1);
	}
	break;
   case OR:
	if(TwoValue(1,OR))
	{
	 PushStack(1,(Value1=PullStack()|PullStack()));
	 PushValue(Value1);
	}
	break;
   case AND:
	if(TwoValue(1,AND))
	{
	 PushStack(1,(Value1=PullStack()&PullStack()));
	 PushValue(Value1);
	}
	break;
   case EXOR:
	if(TwoValue(1,EXOR))
	{
	 PushStack(1,(Value1=PullStack()^PullStack()));
	 PushValue(Value1);
	}
	break;
   case SHRIGHT:
	if(TwoValue(1,SHRIGHT))
	{
	 Value2=PullStack();
	 PushStack(1,(Value1=PullStack() >> Value2));
	 PushValue(Value1);
	}
	break;
   case SHLEFT:
	if(TwoValue(1,SHLEFT))
	{
	 Value2=PullStack();
	 PushStack(1,(Value1=PullStack() << Value2));
	 PushValue(Value1);
	}
	break;
   case EQ:
	if(TwoValue(3,EQ))
	{
	 if(PullStack()==PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case LE:
	if(TwoValue(3,LE))
	{
	 if(PullStack()>PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case GR:
	if(TwoValue(3,GR))
	{
	 if(PullStack()<PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case EQLE:
	if(TwoValue(3,EQLE))
	{
	 if(PullStack()>=PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case EQGR:
	if(TwoValue(3,EQGR))
	{
	 if(PullStack()<=PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case GRLE:
	if(TwoValue(3,GRLE))
	{
	 if(PullStack()!=PullStack()) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
  }
 PushByte(ENDFORMULE);
}
