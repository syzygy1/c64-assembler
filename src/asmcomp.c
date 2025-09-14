#include <stdio.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define ASCII 0
#define PETASCII 1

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

UBYTE Priorities[] = { 7,7,9,9,9,1,3,2,6,6,4,4,4,4,4,4 };

extern char SynErr[];
extern char OutMem[];
char IntErr[]="Internal error";
char FormTL[]="Expression too long";
char FormTC[]="Expression too complex";
char DivNul[]="Division by zero";
char ModNul[]="Mod by zero";

#define HBytePR 5
#define LBytePR 5
#define NotPR 10
#define NegPR 8

extern int CurPos,Pos,MaxSeg;
extern UBYTE LabelBuffer[];
extern BOOL Label;
extern struct ListHeader *Symbol,*Address,*Unknown;
extern struct EntryInfo EntryInfo;

extern UBYTE GetRealChar(),GetRawChar();
extern VOID Error(),Quit();

extern struct ListHeader *MakeListHeader();
extern VOID DeleteEntry(),FreeListHeader();
extern UBYTE *SearchEntry(),*AddEntry(),*FirstEntry(),*NextEntry();

extern UBYTE *AllocMem();

extern struct
{
 USHORT Flags;
 UWORD Value;
} Stack[100];

struct SegmentEntry
{
 USHORT Flags;
 union
 {
  UWORD w;
  UBYTE *f;
 } Value;
};

extern struct SegmentEntry SegmentList[];

UBYTE FrmBuffer[512];
int FrmPos,FrmPos2,StackPtr,FrmLen;
BOOL SubtractAddresses,Computed,Changed,AddUnknown;
UWORD Result;
BYTE ASCFlag;

ComputeAll()
{
 int Seg,Entry,NumSegs,FLen;
 register UBYTE *ptr;
 register int i;
 register struct SegmentEntry *Segment;
 register BOOL NogEens,Finished;
 UBYTE c;
 struct EntryInfo EntryInfo;

 SubtractAddresses=TRUE;
 do
 {
  NogEens=FALSE;
  Finished=TRUE;
  for(Seg=2;Seg<MaxSeg;Seg++)
  {
   Segment=&SegmentList[Seg];
   if((Segment->Flags & 0x8000)!=0)
   {
    FLen=Segment->Flags & 0x1fff;
    ptr=Segment->Value.f;
    for(i=0;i<FLen;i++)
     FrmBuffer[i]=*ptr++;
    Changed=FALSE;
    CompFrm();
    if(Changed)
    {
	if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
	{
	 FreeMem(Segment->Value.f,FLen);
	 Segment->Flags&=0xe000;
	 Segment->Value.w=(FrmBuffer[1]<<8)+FrmBuffer[2];
	}
	else
	{
	 Finished=FALSE;
	 if(!(ptr=AllocMem(FrmPos,MEMF_PUBLIC))) Quit(OutMem);
	 Segment->Flags=(Segment->Flags & 0xe000) | FrmPos;
	 FreeMem(Segment->Value.f,FLen);
	 Segment->Value.f=ptr;
	 for(i=0;i<FrmPos;i++) *ptr++=FrmBuffer[i];
	}
    }
    else Finished=FALSE;
   }
  }
  ptr=FirstEntry(Symbol,&EntryInfo);
  while(ptr!=NULL)
  {
   if((*(ptr+2) & 0x80)!=0)
   {
    FLen=((*ptr)<<8) + *(ptr+1) - 1;
    c=*(ptr+2) & 0x40;
    ptr+=3;
    for(i=0;i<FLen;i++) FrmBuffer[i]=*ptr++;
    Changed=FALSE;
    CompFrm();
    if(Changed)
    {
	FLen=*EntryInfo.Address;
	ptr=EntryInfo.Address+1;
	for(i=0;i<FLen;i++) LabelBuffer[i]=*ptr++;
	LabelBuffer[i]=0;
	DeleteEntry(&EntryInfo);
	if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
	{
	 NogEens=TRUE;
	 FrmBuffer[0]=c;
	 if(!(ptr=AddEntry(Symbol,LabelBuffer,FrmBuffer,3))) Quit(OutMem);
	}
	else if(FrmBuffer[0]==ADDRESSVALUE && FrmBuffer[5]==ENDFORMULE)
	{
	 NogEens=TRUE;
	 FrmBuffer[5]=(c<<1);
	 if(!(ptr=AddEntry(Address,LabelBuffer,FrmBuffer+1,0))) Quit(OutMem);
	}
	else
	{
	 Finished=FALSE;
	 if(!(ptr=AddEntry(Symbol,LabelBuffer,FrmBuffer-1,FrmPos+1)))
		Quit(OutMem);
	 *ptr=0x80|c;
	}
	EntryInfo.List=Symbol->List[EntryInfo.EntryNum];
	EntryInfo.Address=((UBYTE *)EntryInfo.List)+sizeof(struct List);
    }
    else Finished=FALSE;
   }
   ptr=NextEntry(&EntryInfo);
  }
 } while(NogEens && !Finished);
}

Compute(Flag)
BOOL Flag;
{
 FrmPos=0;
 Evaluate(0);
 PushByte(ENDFORMULE);
 SubtractAddresses=Flag;
 CompFrm();
 FrmLen=FrmPos;
 if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
 {
  Result=(FrmBuffer[1]<<8) + FrmBuffer[2];
  Computed=TRUE;
 }
 else Computed=FALSE;
}

Evaluate(Priority)
int Priority;
{
 register char Operator;
 register int pr;

 GetTerm();
 do
 {
  Operator=GetOperator();
  if(Operator>=0) pr=Priorities[Operator];
  else pr=0;
  if(pr>Priority)
  {
   Evaluate(pr);
   PushByte(Operator);
  }
 } while (pr>Priority);
 CurPos--;
}

GetOperator()
{
 register UBYTE c;

 c=GetRealChar();
 switch(c)
 {
  case '+':
	return(PLUS);
	break;
  case '-':
	return(MIN);
	break;
  case '*':
	return(MAAL);
	break;
  case 47:		/* '/' */
	return(DEEL);
	break;
  case 92:		/* '\' */
	return(MOD);
	break;
  case '|':
	return(OR);
	break;
  case '&':
	return(AND);
	break;
  case '^':
	return(EXOR);
	break;
  case '<':
	if((c=GetRealChar())=='<') return(SHLEFT);
	else if(c=='=') return(EQLE);
	else if(c=='>') return(GRLE);
	CurPos--;
	return(LE);
	break;
  case '>':
	if((c=GetRealChar())=='>') return(SHRIGHT);
	else if(c=='=') return(EQGR);
	else if(c=='<') return(GRLE);
	CurPos--;
	return(GR);
	break;
  case '=':
	if((c=GetRealChar())=='>') return(EQGR);
	else if(c=='<') return(EQLE);
	CurPos--;
	return(EQ);
	break;
  default:
	return(-1);
	break;
 }
}

UBYTE ConvertChar(c)
UBYTE c;
{
 if(ASCFlag==ASCII) return(c);
 if(c>='A' && c<='Z') return(c+0x80);
 if(c>='a' && c<='z') return(c-0x20);
 return(c);
}

GetTerm()
{
 register UBYTE c;
 register UWORD result=0;
 register UBYTE *ptr;
 register int i;

 do c=GetRealChar(); while (c=='+' || c=='#');
 if(c>='0' && c<='9')
 {
  while(c>='0' && c<='9')
  {
   result=result*10+c-'0';
   c=GetRealChar();
  }
  CurPos--;
  PushValue(result);
 }
 else switch(c)
 {
  case '{':
	Evaluate(0);
	if(GetRealChar()!='}') Error(SynErr);
	break;
  case '(':
	Evaluate(0);
	if(GetRealChar()!=')') Error(SynErr);
	break;
  case '$':
	c=GetRealChar();
	while((c>='0' && c<='9') || (c>='a' && c<='f') || (c>='A' && c<='F'))
	{
	 result=(result<<4)+c;
	 if(c<='9') result-='0';
	 else if(c<='F') result-='A'-10;
	 else result-='a'-10;
	 c=GetRealChar();
	}
	CurPos--;
	PushValue(result);
	break;
  case '%':
	c=GetRealChar();
	while(c=='0' || c=='1')
	{
	 result=(result<<1)+c-'0';
	 c=GetRealChar();
	}
	CurPos--;
	PushValue(result);
	break;
  case 34:	/* " */
	if((c=GetRawChar())!=34)
	{
	 result=ConvertChar(c);
	 if(GetRawChar()!=34) Error(SynErr);
	}
	PushValue(result);
	break;
  case 39:	/* ' */
	if((c=GetRawChar())!=39)
	{
	 result=ConvertChar(c);
	 if(GetRawChar()!=39) Error(SynErr);
	}
	PushValue(result);
	break;
  case '[':
	Evaluate(LBytePR);
	PushByte(LBYTE);
	break;
  case ']':
	Evaluate(HBytePR);
	PushByte(HBYTE);
	break;
  case '!':
	Evaluate(NotPR);
	PushByte(NOT);
	break;
  case '-':
	Evaluate(NegPR);
	PushByte(NEGATE);
	break;
  default:
	if((c>='?' && c<='Z') || (c>='a' && c<='z') || c=='_')
	{
	 CurPos--;
	 GetName(LabelBuffer);
	 c=1;
	 if(ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo))
	 {
	  if((*(ptr+2) & 0x80)==0)
	  {
	   PushValue((*(ptr+3)<<8) + *(ptr+4));
	   c=0;
	  }
	  else PushByte(SYMBOL);
	 }
	 else if(ptr=SearchEntry(Address,LabelBuffer,&EntryInfo))
		PushByte(ADDRESS);
	 else
	 {
	  if(SearchEntry(Unknown,LabelBuffer,&EntryInfo)==NULL && AddUnknown)
	   if(!(AddEntry(Unknown,LabelBuffer,0,0))) Quit(OutMem);
	  PushByte(UNKNWN);
	 }
	 if(c!=0) PushName();
	}
	else Error(SynErr);
	break;
 }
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
 UWORD v=GetByte()<<8;
 return(v+GetByte());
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
   if(Flag!=0) RemoveBytes(6);
   return(TRUE);
  }
  else
  {
   if(Flag!=0)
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
	if(ptr==NULL) goto SymNotFound;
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
SymNotFound:
	ptr=SearchEntry(Address,LabelBuffer,&EntryInfo);
SpringInAdr:
	if(ptr==NULL) Error(IntErr);
	else if(!SubtractAddresses)
	{
	 PushByte(ADDRESS);
	 PushName();
	 StackPtr=0;
	}
	else
	{
	 PushStack(0x8000 | (((*(ptr+2))<<8)+(*(ptr+3))),
		((*ptr)<<8) + (*(ptr+1)) );
	 PushByte(ADDRESSVALUE);
	 for(i=0;i<4;i++) PushByte(*ptr++);
	 Changed=TRUE;
	}
	break;
   case ADDRESSVALUE:
	PushByte(ADDRESSVALUE);
        Value1=GetByte()<<8;
        Value1+=GetByte();
        PushWord(Value1);
        Value2=GetByte()<<8;
        Value2+=GetByte();
        PushWord(Value2);
	PushStack(0x8000 | Value2,Value1);
	break;
   case UNKNWN:
	PullName();
	if(SearchEntry(Unknown,LabelBuffer,&EntryInfo)!=NULL || !AddUnknown)
	{
	 PushByte(UNKNWN);
	 PushName();
	 StackPtr=0;
	}
	else if((ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo))!=NULL)
	 goto SpringInSym;
	else
	{
	 ptr=SearchEntry(Address,LabelBuffer,&EntryInfo);
	 goto SpringInAdr;
	}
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
         Value2=PullStack();
	 PushStack(1,(Value1=PullStack()+Value2));
	 RemoveBytes(6);
	 PushValue(Value1);
	}
	else if((i=TwoValue(2))>1)
	{
	 if(i==2) Value2=Stack[StackPtr-1].Flags;
	 else Value2=Stack[StackPtr-2].Flags;
         Value1=PullStack();
	 PushStack(Value2,(Value1+=PullStack()));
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
         Value2=PullStack();
	 PushStack(1,Value1=PullStack()-Value2);
	 RemoveBytes(6);
	 PushValue(Value1);
	}
	else if((i=TwoValue(2))!=0)
	{
	 if(i==1)
	 {
          Value2=PullStack();
	  PushStack(1,Value1=PullStack()-Value2);
	  RemoveBytes(10);
	  PushValue(Value1);
	 }
	 else if(i==3)
	 {
	  RemoveBytes(8);
	  PushByte(ADDRESSVALUE);
	  Value1=Stack[StackPtr-2].Flags & 0x7fff;
          Value2=-PullStack();
          Value2+=PullStack();
	  PushWord(Value2);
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
         Value2=PullStack();
	 PushStack(1,(Value1=PullStack()*Value2));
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
         Value2=PullStack();
	 PushStack(1,(Value1=PullStack()|Value2));
	 PushValue(Value1);
	}
	break;
   case AND:
	if(TwoValue(1,AND))
	{
         Value2=PullStack();
	 PushStack(1,(Value1=PullStack()&Value2));
	 PushValue(Value1);
	}
	break;
   case EXOR:
	if(TwoValue(1,EXOR))
	{
         Value2=PullStack();
	 PushStack(1,(Value1=PullStack()^Value2));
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
         Value2=PullStack();
	 if(PullStack()==Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case LE:
	if(TwoValue(3,LE))
	{
         Value2=PullStack();
	 if(PullStack()<Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case GR:
	if(TwoValue(3,GR))
	{
         Value2=PullStack();
	 if(PullStack()>Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case EQLE:
	if(TwoValue(3,EQLE))
	{
         Value2=PullStack();
	 if(PullStack()<=Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case EQGR:
	if(TwoValue(3,EQGR))
	{
         Value2=PullStack();
	 if(PullStack()>=Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
   case GRLE:
	if(TwoValue(3,GRLE))
	{
         Value2=PullStack();
	 if(PullStack()!=Value2) Value1=0xffff;
	 else Value1=0;
	 PushStack(1,Value1);
	 PushValue(Value1);
	}
	break;
  }
 PushByte(ENDFORMULE);
}
