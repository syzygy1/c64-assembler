#include <stdio.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define ASCII 0
#define PETASCII 1

#define SKIPLINE 0
#define SKIPLABEL 1
#define VARSET 2
#define SETASC 3
#define SETPET 4
#define SETPSECT 5
#define SECTPRG 6
#define SETDSECT 7
#define SECTDAT 8
#define DBYTE 9
#define DWORD 10
#define DBLOCK 11
#define BEGMACRO 12
#define INCLUDEFILE 13
#define ENDFILE 14
#define SKIPLINES 15

#define MAXSEGMENTS 30
#define PRG 0
#define DAT 1
#define RAM 2

#define NUMJB 20

#define IMMEDIATE 0
#define ABSOLUTE 1
#define ZEROPAGE 2
#define IMPLIED 3	/* Implied & Accumulator */
#define INDX 4
#define INDY 5
#define ZPAGEX 6
#define ABSX 7
#define ABSY 8
#define RELATIVE 9
#define INDIRECT 10
#define ZPAGEY 11
#define SPECIAL 12

#define ENDFORMULE 0xff
#define MIN 1
#define VALUE 16
#define SYMBOL 21
#define UNKNWN 23
#define ADDRESSVALUE 24

#define PRGSEG 0
#define DATSEG 1
#define PADDRESSVAL 2
#define DADDRESSVAL 3
#define RADDRESSVAL 4
#define ADDRESSVAL 5
#define BSYMBOLVAL 6
#define WSYMBOLVAL 7
#define BYTEFRM 8
#define SBYTEFRM 9
#define WORDFRM 10
#define ZEROS 11

extern UBYTE FrmBuffer[512];
extern int FrmPos,FrmPos2,StackPtr,FrmLen;
extern BOOL SubtractAddresses,Computed,Changed;
extern UWORD Result;
extern BYTE ASCFlag;
extern FILE *IncFiles[];

extern UBYTE GetChar(),GetRealChar(),GetRawChar();
extern VOID SkipBlanks(),GetSourceLine(),MyExit(),GetName(),IncPC();
extern VOID HandleMacro(),OpenInclude();
extern FILE *MyOpen();

extern VOID Compute(),CompFrm(),PushByte(),PushWord(),RemoveBytes();

extern UBYTE *SearchEntry(),*FirstEntry(),*NextEntry();

/* extern UBYTE fgetc(); */

struct SegmentEntry
{
 USHORT Flags;
 union
 {
  UBYTE *f;
  WORD w;
 } Value;
};

extern UBYTE Special1[];
extern UBYTE Special2[];

extern char SynErr[];
extern char IntErr[];
extern char NtComp[];
char NotByt[]="Not a byte value";
char OutRan[]="Out of range";

struct JBList
{
 struct JBList *Next;
 USHORT Address[NUMJB];
 USHORT Segment[NUMJB];
 USHORT FrmLen[NUMJB];
 UBYTE *Frm[NUMJB];
};

extern FILE *Source,*Temp,*Object;
extern int IncNivo;
extern FILE *IncFiles[];
extern UBYTE IncFlag[];
extern int LineCount[];
extern BOOL EndFile;
extern int CurPos,Pos,BaseLen;
extern UBYTE LabelBuffer[],CommandBuffer[],BaseName[];
extern struct ListHeader *Symbol,*Address,*Macro,*Unknown;
extern int AdresMode,ins,InsByte,InsLen;
extern int CurPC,PrgPC,DatPC,RamPC;
extern struct MacroRegel *MacroDefinitie;
extern struct EntryInfo EntryInfo;
extern BYTE Section;
extern struct SegmentEntry SegmentList[];
extern int MaxSeg,CurSeg,CurJB;
extern struct JBList *HeadJB;
extern UBYTE InstrLength[];

UBYTE DatBuf[128];
int Skipping,DatCount;

Pass2()
{
 puts("Pass2");

 IncFiles[0]=Source=MyOpen(".asm","r");
 Temp=MyOpen(".tmp","r");
 Object=MyOpen(".obj","w");

 Skipping=DatCount=0;

 fputc(0,Object);
 WriteSegments();
 WriteUnknown();
 WriteSymbols();
 WriteAddresses();
 fputc(0,Object);

 CurJB=CurSeg=0;
 CurPC=PrgPC=DatPC=RamPC=0;
 IncNivo=0;
 LineCount[0]=0;
 ASCFlag=ASCII;

 EndFile=FALSE;
 while(!EndFile) LinePass2();

 if(DatCount>0)
 {
  register int i;
  fputc(DatCount+0x7f,Object);
  for(i=0;i<DatCount;i++) fputc(DatBuf[i],Object);
  DatCount=0;
 }

 fclose(Source);
 fclose(Object);
 Source=Object=NULL;
}

WriteName()
{
 register UBYTE *ptr;
 register int i;

 i=*(EntryInfo.Address);
 ptr=EntryInfo.Address+1;
 for(;i>0;i--) fputc(*ptr++,Object);
 fputc(0,Object);
}

WriteUnknown()
{
 register UBYTE *ptr;

 ptr=FirstEntry(Unknown,&EntryInfo);
 while(ptr!=NULL)
 {
  if(*ptr!=0) WriteName();
  ptr=NextEntry(&EntryInfo);
 }
 fputc(0,Object);
}

WriteSymbols()
{
 register UBYTE *ptr;
 register int i;

 ptr=FirstEntry(Symbol,&EntryInfo);
 while(ptr!=NULL)
 {
  if((*(ptr+2) & 0x40)!=0)
  {
   WriteName();
   if((*(ptr+2) & 0x80)==0)
   {
    fputc(0,Object);
    fputc(*(ptr+3),Object);
    fputc(*(ptr+4),Object);
   }
   else
   {
    i=((*ptr)<<8) + *(ptr+1) - 1;
    fputc((i>>8) | 0x80,Object);
    fputc(i & 0xff,Object);
    ptr+=3;
    for(;i>0;i--) fputc(*ptr++,Object);
   }
  }
  ptr=NextEntry(&EntryInfo);
 }
 fputc(0,Object);
}

UBYTE TGet()
{
 register UBYTE c;

 if(Skipping)
 {
  Skipping--;
  return(SKIPLINE);
 }
 c=fgetc(Temp);
 if(c==SKIPLINES)
 {
  Skipping=(fgetc(Temp)<<8)+fgetc(Temp)-1;
  return(SKIPLINE);
 }
 else return(c);
}

ODat(Byte)
{
 register int i;

 DatBuf[DatCount++]=Byte;
 if(DatCount==0x80)
 {
  fputc(0xff,Object);
  for(i=0;i<0x80;i++) fputc(DatBuf[i],Object);
  DatCount=0;
 }
}

OPut(Byte)
UBYTE Byte;
{
 register int i;

 if(DatCount>0)
 {
  fputc(DatCount+0x7f,Object);
  for(i=0;i<DatCount;i++) fputc(DatBuf[i],Object);
  DatCount=0;
 }
 fputc(Byte,Object);
}

OPutW(Word)
UWORD Word;
{
 OPut(Word>>8);
 OPut(Word & 0xff);
}

ODatW(Word)
UWORD Word;
{
 ODat(Word & 0xff);
 ODat(Word>>8);
}

WriteSegments()
{
 register int i,j;
 register UBYTE *ptr;
 register USHORT Flags;

 OPutW(MaxSeg);
 OPutW(PrgPC);
 OPutW(DatPC);
 OPutW(RamPC);
 for(i=3;i<MaxSeg;i++)
 {
  Flags=SegmentList[i].Flags;
  fputc(Flags>>8,Object);
  if((Flags & 0x8000)!=0)
  {
   fputc(Flags & 0xff,Object);
   Flags&=0x1fff;
   ptr=SegmentList[i].Value.f;
   for(;Flags>0;Flags--) fputc(*ptr++,Object);
  }
  else OPutW(SegmentList[i].Value.w);
 }
}

WriteAddresses()
{
 register UBYTE *ptr,*ptr2;
 register int i;

 ptr=FirstEntry(Address,&EntryInfo);
 while(ptr!=NULL)
 {
  if((*(ptr+4) & 0x80)!=0)
  {
   WriteName();
   for(i=0;i<4;i++) fputc(*ptr++,Object);
  }
  ptr=NextEntry(&EntryInfo);
 }
 fputc(0,Object);
}

LinePass2()
{
 register UBYTE c,Quote;
 register UBYTE *ptr;
 register int i;

 do
 {
  GetSourceLine();
  c=TGet();
  if(c==SKIPLABEL)
  {
   GetName(LabelBuffer);
   c=TGet();
  }
 } while(c==SKIPLINE);
 if(c<0x10) switch(c)
 {
  case SETASC:
	ASCFlag=ASCII;
	break;
  case SETPET:
	ASCFlag=PETASCII;
	break;
  case VARSET:
	GetName(LabelBuffer);
	if(!(ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo)))
	 Error(IntErr);
	else
	{
	 *(ptr+3)=fgetc(Temp);
	 *(ptr+4)=fgetc(Temp);
	}
	break;
  case DBYTE:
	GetName(CommandBuffer);
	IncPC(fgetc(Temp));
	c=GetRealChar();
	for(;;)
	{
	 if(c==0) ODat(0);
	 else if(c==34 || c==39)
	 {
	  Quote=c;
	  c=GetRawChar();
	  while(c!=Quote && c!=0)
	  {
	   ODat(ConvertChar(c));
	   c=GetRawChar();
	  }
	 }
	 else if(c==',')
	 {
	  ODat(0);
	  CurPos--;
	 }
	 else
	 {
	  CurPos--;
	  DoByte();
	 }
	 c=GetRealChar();
	 if(c!=0 && c!=',')
	 {
	  Error(SynErr);
	  do c=GetRealChar(); while(c!=0 && c!=',');
	 }
	 if(c==0) break;
	 c=GetRealChar();
	}
	break;
  case DWORD:
	GetName(CommandBuffer);
	IncPC(fgetc(Temp)*2);
	do
	{
	 c=GetRealChar();
	 if(c==0) ODatW(0);
	 else
	 {
	  CurPos--;
	  DoWord();
	 }
	 c=GetRealChar();
	 if(c!=0 && c!=',')
	 {
	  Error(SynErr);
	  do c=GetRealChar(); while(c!=0 && c!=',');
	 }
	} while(c!=0);
	break;
  case DBLOCK:
	i=(fgetc(Temp)<<8) + fgetc(Temp);
	IncPC(i);
	OPut(ZEROS);
	OPutW(i);
	break;
  case SETPSECT:
	Section=PRG;
	CurSeg=fgetc(Temp);
	CurPC=0;
	OPut(PRGSEG);
	break;
  case SETDSECT:
	Section=DAT;
	CurSeg=fgetc(Temp);
	CurPC=0;
	OPut(DATSEG);
	break;
  case SECTPRG:
	Section=PRG;
	CurSeg=0;
	CurPC=PrgPC;
	OPut(PRGSEG);
	break;
  case SECTDAT:
	Section=DAT;
	CurSeg=1;
	CurPC=DatPC;
	OPut(DATSEG);
	break;
  case INCLUDEFILE:
	GetName(CommandBuffer);
	OpenInclude();
	break;
  case BEGMACRO:
	GetName(CommandBuffer);
	HandleMacro();
	break;
  case ENDFILE:
	if(IncNivo>0) fclose(IncFiles[IncNivo--]);
	else EndFile=TRUE;
	break;
 }
 else
 {
  GetName(CommandBuffer);
  c-=0x10;
  if(c>12) Error(IntErr);
  if(c==RELATIVE) DoRelative(fgetc(Temp));
  else if(c==SPECIAL) DoSpecial();
  else
  {
   IncPC(i=InstrLength[c]);
   ODat(fgetc(Temp));
   switch(i)
   {
    case 2:
        SkipTillFrm();
        DoByte();
        break;
    case 3:
	SkipTillFrm();
	DoWord();
	break;
   }
  }
 }
}

SkipTillFrm()
{
 register UBYTE c;

 c=GetRealChar();
 if(c=='#')
 {
  while(GetRealChar()=='#') ;
  CurPos--;
 }
 else if(c!='(') CurPos--;
}

DoByte()
{
 register int i;

 Compute(TRUE);
 if(Computed)
 {
  if(Result>0xff && Result<0xff80)
   Error(NotByt);
  ODat(Result & 0xff);
 }
 else PutFrm(BYTEFRM);
}

DoWord()
{
 register int i;

 Compute(TRUE);
 if(Computed) ODatW(Result);
 else if(FrmBuffer[0]==ADDRESSVALUE && FrmBuffer[5]==ENDFORMULE)
 {
  if(FrmBuffer[3]==0 && FrmBuffer[4]<3)
  {
   if(FrmBuffer[4]==0) OPut(PADDRESSVAL);
   else if(FrmBuffer[4]==1) OPut(DADDRESSVAL);
   else OPut(RADDRESSVAL);
   OPut(FrmBuffer[1]);
   OPut(FrmBuffer[2]);
  }
  else
  {
   OPut(ADDRESSVAL);
   for(i=1;i<5;i++) OPut(FrmBuffer[i]);
  }
 }
 else PutFrm(WORDFRM);
}

PutFrm(Type)
UBYTE Type;
{
 register UBYTE *ptr;
 register int i;
 register UBYTE c;

 if(FrmBuffer[0]==SYMBOL || FrmBuffer[0]==UNKNWN)
 {
  FrmPos2=1;
  PullName();
  if(GetByte()==ENDFORMULE)
  {
   if(Type==BYTEFRM) OPut(BSYMBOLVAL);
   else OPut(WSYMBOLVAL);
   ptr=LabelBuffer;
   do OPut(*ptr); while (*ptr++!=0);
   return;
  }
 }
 OPut(Type);
 OPutW(FrmLen);
 for(i=0;i<FrmLen;i++) OPut(FrmBuffer[i]);
}

DoRelative(Instruction)
UBYTE Instruction;
{
 register UBYTE c;
 register int i;

 IncPC(2);
 ODat(Instruction);
 c=GetRealChar();
 if(c!='*')
 {
  CurPos--;
  Compute(TRUE);
  RemoveBytes(1);
  PushByte(ADDRESSVALUE);
  PushWord(CurPC);
  PushWord(CurSeg);
  PushByte(MIN);
  PushByte(ENDFORMULE);
  SubtractAddresses=TRUE;
  CompFrm();
  if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
  {
   Result=(FrmBuffer[1]<<8)+FrmBuffer[2];
   if(Result>0x7f && Result<0xff80)
    Error(OutRan);
   ODat(FrmBuffer[2]);
  }
  else
  {
   OPut(SBYTEFRM);
   OPutW(FrmPos);
   for(i=0;i<FrmPos;i++) OPut(FrmBuffer[i]);
  }
 }
 else
 {
  c=GetRealChar();
  if(c!='+' && c!='-') Error(SynErr);
  CurPos--;
  Compute(TRUE);
  if(!Computed) Error(NtComp);
  if(Result>0x7f && Result<0xff80)
   Error(OutRan);
  ODat(Result & 0xff);
 }
}

DoSpecial()
{
 register struct JBList *jb;
 register UBYTE *ptr;
 register int i,Entry;

 i=CurJB/NUMJB;
 Entry=(CurJB++) % NUMJB;
 jb=HeadJB;
 for(;i>0;i--)
  jb=jb->Next;
 if((jb->FrmLen[Entry] & 0x8000)==0) DoRelative(Special1[fgetc(Temp)]);
 else
 {
  IncPC(5);
  ODat(Special2[fgetc(Temp)]);
  ODat(3);
  ODat(0x4c);
  DoWord();
 }
}
