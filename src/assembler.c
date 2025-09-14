#include <stdio.h>
#include <unistd.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define TAB 9
#define SPACE 32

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

#define RAMBITS 0x701f

#define SYMBOLLISTLENGTH (128-sizeof(struct List))
#define ADDRESSLISTLENGTH (128-sizeof(struct List))
#define MACROLISTLENGTH (128-sizeof(struct List))
#define UNKNOWNLISTLENGTH (128-sizeof(struct List))

#define MAXIF 20
#define MAXINC 15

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
#define ILLEGAL -1

#define ILGL 0xff

#define ENDFORMULE 0xff
#define MIN 1
#define VALUE 16
#define ADDRESSVALUE 24

extern UBYTE FrmBuffer[512];
extern int FrmPos,FrmPos2,StackPtr,FrmLen;
extern BOOL SubtractAddresses,Computed,Changed,AddUnknown;
extern WORD Result;
extern BYTE ASCFlag;

extern VOID Compute(),CompFrm(),ComputeAll();
extern VOID PushByte(),PushWord();

extern struct ListHeader *MakeListHeader();
extern VOID DeleteEntry(),FreeListHeader();
extern UBYTE *SearchEntry(),*FirstEntry(),*NextEntry(),*AddEntry();

/* extern UBYTE fgetc(); */
extern UBYTE *AllocMem();

char OutMem[]="Out of memory !";
char SynErr[]="Syntax error";
char LineTL[]="Line over 255 characters";
char IllIns[]="Illegal instruction";
char IllAdr[]="Illegal adressing mode";
char EndMcE[]=".endmacro without .macro";
char EndIfE[]=".endif without .if";
char ElseEr[]=".else / .elif without .if";
char DupDef[]="Duplicate label definition";
char NtComp[]="Expression not computable";
char UnADir[]="Unknown assembler directive";
char MisLab[]="Missing label";
char MacNst[]="Can't nest macro definitions";
char DupMac[]="Duplicate macro definition";
char VarUsd[]="Variable used before";
char VarExp[]="A variable symbol can't be exported";
char IncErr[]="Error on opening include file";
char MisEIf[]="Missing .endif";
char MisEMc[]="Missing .endmacro";
char IllRam[]="Illegal instruction / directive in RAM-section";
char IlElif[]="Illegal .elif after .ifdef / .ifndef";
char TooMIf[]="Too many .if nestings !";
char TMSegs[]="Too many segments !";
char TMIncs[]="Includes nested too deep !";

struct SegmentEntry
{
 USHORT Flags;
 union
 {
  UBYTE *f;
  WORD w;
 } Value;
};

struct MacroRegel
{
 struct MacroRegel *Next;
};

struct
{
 char *Naam;
 UBYTE OpCode[13];
} InstrSet[] =
{
 "adc",0x69,0x6d,0x65,ILGL,0x61,0x71,0x75,0x7d,0x79,ILGL,ILGL,ILGL,ILGL,
 "and",0x29,0x2d,0x25,ILGL,0x21,0x31,0x35,0x3d,0x39,ILGL,ILGL,ILGL,ILGL,
 "asl",ILGL,0x0e,0x06,0x0a,ILGL,ILGL,0x16,0x1e,ILGL,ILGL,ILGL,ILGL,ILGL,
 "bcc",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x90,ILGL,ILGL,ILGL,
 "bcs",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0xb0,ILGL,ILGL,ILGL,
 "beq",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0xf0,ILGL,ILGL,ILGL,
 "bit",ILGL,0x2c,0x24,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "bmi",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x30,ILGL,ILGL,ILGL,
 "bne",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0xd0,ILGL,ILGL,ILGL,
 "bpl",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x10,ILGL,ILGL,ILGL,
 "brk",ILGL,ILGL,ILGL,0x00,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "bvc",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x50,ILGL,ILGL,ILGL,
 "bvs",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x70,ILGL,ILGL,ILGL,
 "clc",ILGL,ILGL,ILGL,0x18,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "cld",ILGL,ILGL,ILGL,0xd8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "cli",ILGL,ILGL,ILGL,0x58,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "clv",ILGL,ILGL,ILGL,0xb8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "cmp",0xc9,0xcd,0xc5,ILGL,0xc1,0xd1,0xd5,0xdd,0xd9,ILGL,ILGL,ILGL,ILGL,
 "cpx",0xe0,0xec,0xe4,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "cpy",0xc0,0xcc,0xc4,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "dec",ILGL,0xce,0xc6,ILGL,ILGL,ILGL,0xd6,0xde,ILGL,ILGL,ILGL,ILGL,ILGL,
 "dex",ILGL,ILGL,ILGL,0xca,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "dey",ILGL,ILGL,ILGL,0x88,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "eor",0x49,0x4d,0x45,ILGL,0x41,0x51,0x55,0x5d,0x59,ILGL,ILGL,ILGL,ILGL,
 "inc",ILGL,0xee,0xe6,ILGL,ILGL,ILGL,0xf6,0xfe,ILGL,ILGL,ILGL,ILGL,ILGL,
 "inx",ILGL,ILGL,ILGL,0xe8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "iny",ILGL,ILGL,ILGL,0xc8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "jmp",ILGL,0x4c,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x6c,ILGL,ILGL,
 "jsr",ILGL,0x20,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "lda",0xa9,0xad,0xa5,ILGL,0xa1,0xb1,0xb5,0xbd,0xb9,ILGL,ILGL,ILGL,ILGL,
 "ldx",0xa2,0xae,0xa6,ILGL,ILGL,ILGL,ILGL,ILGL,0xbe,ILGL,ILGL,0xb6,ILGL,
 "ldy",0xa0,0xac,0xa4,ILGL,ILGL,ILGL,0xb4,0xbc,ILGL,ILGL,ILGL,ILGL,ILGL,
 "lsr",ILGL,0x4e,0x46,0x4a,ILGL,ILGL,0x56,0x5e,ILGL,ILGL,ILGL,ILGL,ILGL,
 "nop",ILGL,ILGL,ILGL,0xea,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "ora",0x09,0x0d,0x05,ILGL,0x01,0x11,0x15,0x1d,0x19,ILGL,ILGL,ILGL,ILGL,
 "pha",ILGL,ILGL,ILGL,0x48,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "php",ILGL,ILGL,ILGL,0x08,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "pla",ILGL,ILGL,ILGL,0x68,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "plp",ILGL,ILGL,ILGL,0x28,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "rol",ILGL,0x2e,0x26,0x2a,ILGL,ILGL,0x36,0x3e,ILGL,ILGL,ILGL,ILGL,ILGL,
 "ror",ILGL,0x6e,0x66,0x6a,ILGL,ILGL,0x76,0x7e,ILGL,ILGL,ILGL,ILGL,ILGL,
 "rti",ILGL,ILGL,ILGL,0x40,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "rts",ILGL,ILGL,ILGL,0x60,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "sbc",0xe9,0xed,0xe5,ILGL,0xe1,0xf1,0xf5,0xfd,0xf9,ILGL,ILGL,ILGL,ILGL,
 "sec",ILGL,ILGL,ILGL,0x38,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "sed",ILGL,ILGL,ILGL,0xf8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "sei",ILGL,ILGL,ILGL,0x78,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "sta",ILGL,0x8d,0x85,ILGL,0x81,0x91,0x95,0x9d,0x99,ILGL,ILGL,ILGL,ILGL,
 "stx",ILGL,0x8e,0x86,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x96,ILGL,
 "sty",ILGL,0x8c,0x84,ILGL,ILGL,ILGL,0x94,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "tax",ILGL,ILGL,ILGL,0xaa,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "tay",ILGL,ILGL,ILGL,0xa8,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "tsx",ILGL,ILGL,ILGL,0xba,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "txa",ILGL,ILGL,ILGL,0x8a,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "txs",ILGL,ILGL,ILGL,0x9a,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "tya",ILGL,ILGL,ILGL,0x98,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,
 "jeq",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x00,
 "jne",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x01,
 "jcc",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x02,
 "jcs",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x03,
 "jpl",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x04,
 "jmi",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x05,
 "jvc",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x06,
 "jvs",ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,ILGL,0x07
};

UBYTE Special1[] = {0xf0,0xd0,0x90,0xb0,0x10,0x30,0x50,0x70};
UBYTE Special2[] = {0xd0,0xf0,0xb0,0x90,0x30,0x10,0x70,0x50};

UBYTE InstrLength[] = { 2,3,2,1,2,2,2,3,3,2,3,2,2 };

struct
{
 USHORT Flags;
 WORD Value;
} Stack[100];

struct JBList
{
 struct JBList *Next;
 USHORT Address[NUMJB];
 USHORT Segment[NUMJB];
 USHORT FrmLen[NUMJB];
 UBYTE *Frm[NUMJB];
};

struct Macro
{
 struct Macro *Next;
 struct Macro *Prev;
 UBYTE *Address;
 UBYTE *Arguments;
};

char *Directives[] =
{
 "equ",
 "set",
 "macro",
 "psect",
 "dsect",
 "byte",
 "word",
 "block",
 "if",
 "elif",
 "else",
 "endif",
 "asc",
 "petasc",
 "endmacro",
 "include",
 "end",
 "public",
 "nolist",
 "list",
 "ramsect",
 "ifdef",
 "ifndef"
};

#define EQU 0
#define SET 1
#define MACRO 2
#define PSECT 3
#define DSECT 4
#define BYTE 5
#define WORD 6
#define BLOCK 7
#define IF 8
#define ELIF 9
#define ELSE 10
#define ENDIF 11
#define ASC 12
#define PETASC 13
#define ENDMACRO 14
#define INCLUDE 15
#define END 16
#define PUBLIC 17
#define NOLIST 18
#define LIST 19
#define RAMSECT 20
#define IFDEF 21
#define IFNDEF 22
#define NUMDIRECTIVES 23

char *SourceName;
char BaseName[40];
int BaseLen;
FILE *Source=NULL,*Temp=NULL,*Object=NULL;
FILE *IncFiles[MAXINC];
int SkipCount[MAXINC];
UBYTE IncFlag[MAXINC];
int LineCount[MAXINC];
char *IncName[MAXINC];
int IncNivo,IncPut,ListNivo;
BOOL EndFile,SkipAT;
UBYTE LineBuffer[258];
int CurPos,Pos;
UBYTE LabelBuffer[34];
BOOL Label,EindeRegel;
struct ListHeader *Symbol=NULL,*Address=NULL,*Macro=NULL,*Unknown=NULL;
UBYTE CommandBuffer[34];
int AdresMode,ins,InsByte,InsLen;
int CurPC,PrgPC,DatPC,RamPC;
struct MacroRegel *MacroDefinitie=NULL;
struct EntryInfo EntryInfo;
UBYTE Section;
int IfNivo;
UBYTE IfStack[MAXIF];
struct SegmentEntry SegmentList[MAXSEGMENTS];
int MaxSeg,CurSeg,CurJB;
struct JBList *HeadJB=NULL;
struct Macro *ActiveMacro;

main(argc,argv)
int argc;
char **argv;
{
 InterpretArguments(argc,argv);
 Pass1();
 Pass2();
 CheckNotDefined();
 MyExit();
}

InterpretArguments(argc,argv)
int argc;
char **argv;
{
 if(argc!=2)
 {
  printf("USAGE: %s File\n",argv[0]);
  printf("%s is geprogrammeerd door Ronald de Man.\n",argv[0]);
  exit(0);
 }

 IncName[0]=SourceName=argv[1];

 BaseLen=strlen(SourceName);
 if(strcmp(&SourceName[BaseLen-4],".asm")==0 && BaseLen>4) BaseLen-=4;
 strcpy(BaseName,SourceName);
}

FILE *MyOpen(Suffix,Type)
char *Suffix,*Type;
{
 register FILE *file;

 strcpy(&BaseName[BaseLen],Suffix);
 if(!(file=fopen(BaseName,Type)))
 {
  printf("Error on opening %s !!\n",BaseName);
  MyExit();
 }
 return(file);
}

TPut(Byte)
UBYTE Byte;
{
 register int i,j;

 SkipAT=FALSE;
 if(ListNivo!=-1)
 {
  if(ListNivo==IncNivo) Byte=SKIPLINE;
  else return;
 }
 if(Section==RAM && (RAMBITS & (1<<Byte))==0)
 {
  if(Byte!=DBLOCK) Error(IllRam);
  Byte=SKIPLINE;
  SkipAT=TRUE;
 }
 if(Byte==INCLUDEFILE)
 {
  IncPut++;
  IncFlag[IncPut]=0;
  SkipCount[IncPut]=0;
 }
 else if(Byte==ENDFILE)
 {
  if(IncFlag[IncPut--]!=0)
  {
   Skip(IncPut+1);
   fputc(ENDFILE,Temp);
  }
  else TPut(SKIPLINE);
 }
 else if(Byte==SKIPLINE) SkipCount[IncPut]++;
 else if(IncFlag[IncPut]==0)
 {
  i=IncPut;
  while(IncFlag[i]==0) i--;
  Skip(i++);
  for(;i<=IncPut;i++)
  {
   fputc(INCLUDEFILE,Temp);
   Skip(i);
   IncFlag[i]=1;
  }
  fputc(Byte,Temp);
 }
 else
 {
  Skip(IncPut);
  fputc(Byte,Temp);
 }
}

ATPut(Byte)
UBYTE Byte;
{
 if(ListNivo==-1 && !SkipAT) fputc(Byte,Temp);
}

Skip(i)
int i;
{
 register int j;

 if((j=SkipCount[i])<3) for(;j>0;j--) fputc(SKIPLINE,Temp);
 else
 {
  fputc(SKIPLINES,Temp);
  fputc(j>>8,Temp);
  fputc(j & 0xff,Temp);
 }
 SkipCount[i]=0;
}

Error(Message)
char *Message;
{
 register int Line,Col,i;
 register UBYTE Buf;
 
 Line=CurPos/77;
 Col=CurPos%77;
 i=(Line+1)*77;
 if(i<256)
 {
  Buf=LineBuffer[i];
  LineBuffer[i]=0;
 }
 puts(&LineBuffer[Line*77]);
 if(i<256) LineBuffer[i]=Buf;
 for(i=0;i<Col;i++)
  if(LineBuffer[i]==9) printf("\011");
  else printf(" ");
 puts("^");
 printf("%s:%d: %s\n",IncName[IncNivo],LineCount[IncNivo],Message);
}

Quit(Message)
char *Message;
{
 puts(Message);
 MyExit();
}

MyExit()
{
 if(MacroDefinitie)
 {
  register struct MacroRegel *mr1,*mr2;
  do
  {
   mr2=mr1->Next;
   FreeMem(mr1,strlen(mr1+1) + 1 +
	sizeof(struct MacroRegel));
  } while (mr2!=NULL);
 }

 if(ActiveMacro)
 {
  register struct Macro *m,*m2;
  m=ActiveMacro;
  while(m->Next) m=m->Next;
  while(m)
  {
   if(m->Arguments) FreeMem(m->Arguments,strlen(m->Arguments)+1);
   m2=m->Prev;
   FreeMem(m,sizeof(struct Macro));
   m=m2;
  }
 }

 if(HeadJB)
 {
  register struct JBList *jb,*jb2;
  register int i;
  jb=HeadJB;
  while(jb)
  {
   for(i=0;i<NUMJB;i++)
    if(jb->Frm[i]) FreeMem(jb->Frm[i],jb->FrmLen[i] & 0x7fff);
   jb2=jb->Next;
   FreeMem(jb,sizeof(struct JBList));
   jb=jb2;
  }
 }

 if(MaxSeg>3)
 {
  register int i;
  for(i=3;i<MaxSeg;i++)
   if((SegmentList[i].Flags & 0x8000)!=0)
    FreeMem(SegmentList[i].Value.f,SegmentList[i].Flags & 0x1fff);
 }

 if(IncNivo>0)
 {
  register int i;
  for(i=IncNivo;i>0;i--)
  {
   fclose(IncFiles[i]);
   FreeMem(IncName[i],strlen(IncName[i])+1);
  }
 }

 if(Symbol) FreeListHeader(Symbol);
 if(Address) FreeListHeader(Address);
 if(Macro) FreeListHeader(Macro);
 if(Unknown) FreeListHeader(Unknown);

 if(Source) fclose(Source);
 if(Temp)
 {
  fclose(Temp);
  strcpy(&BaseName[BaseLen],".tmp");
  unlink(BaseName);
 }
 if(Object)
 {
  fclose(Object);
  strcpy(&BaseName[BaseLen],".obj");
  unlink(BaseName);
 }
 exit(0);
}

GetSourceLine()
{
 register UBYTE *ptr=LineBuffer,*ptr2;
 register UBYTE c;
 register int len=0,i;
 UBYTE Quote;
 UBYTE *ptr3;
 struct Macro *m;

 while(ActiveMacro && *ActiveMacro->Address==0)
 {
  m=ActiveMacro->Prev;
  if(ActiveMacro->Arguments)
	FreeMem(ActiveMacro->Arguments,strlen(ActiveMacro->Arguments)+1);
  FreeMem(ActiveMacro,sizeof(struct Macro));
  ActiveMacro=m;
 }
 CurPos=0;
 Label=EindeRegel=FALSE;
 if(ActiveMacro==NULL)
 {
  LineCount[IncNivo]++;
  c=fgetc(IncFiles[IncNivo]);
  if(feof(IncFiles[IncNivo])) strcpy(LineBuffer,".end");
  else
  {
   while (c!=10 && len<256)
   {
    *ptr++=c;
    len++;
    c=fgetc(IncFiles[IncNivo]);
   }
   if(c!=10) Error(LineTL);
   *ptr=0;
  }
 }
 else
 {
  ptr2=ActiveMacro->Address;
  do
  {
   c=*ptr++=*ptr2++;
   len++;
   if(c==':' && *ptr2>='1' && *ptr2<='9')
   {
    len--;
    ptr--;
    i=(*ptr2++)-'0';
    ptr3=ptr2;
    ptr2=ActiveMacro->Arguments;
    Quote=0;
    do
    {
     c=*ptr2++;
     if(c==';' && Quote==0) c=0;
     else if(c==34 && Quote!=39) Quote^=34;
     else if(c==39 && Quote!=34) Quote^=39;
     if(c==',' && Quote==0) i--;
     else if (i==1 && c!=0) {*ptr++=c;len++;}
    } while(c!=0 && len<256);
    ptr2=ptr3;
    c=1;
   }
  } while(c!=0 && len<256);
  if(c!=0)
  {
   Error(LineTL);
   while(*ptr++!=0);
  }
  *ptr++=0;
  *ptr=0;
  ActiveMacro->Address=ptr2;
 }
}

UBYTE GetRawChar()
{
 register UBYTE c;

 if(EindeRegel) return(0);
 if((c=LineBuffer[CurPos++])==0) EindeRegel=TRUE;
 return(c);
}

UBYTE GetChar()
{
 register UBYTE c;

 if(EindeRegel) return(0);
 if((c=LineBuffer[CurPos++])==';') c=0;
 if(c==0) EindeRegel=TRUE;
 if(c==TAB) c=SPACE;
 return(c);
}

SkipBlanks()
{
 register UBYTE c;

 c=LineBuffer[CurPos];
 while((c==SPACE || c==TAB) && c!=0) c=LineBuffer[++CurPos];
}

UBYTE GetRealChar()
{
 SkipBlanks();
 return(GetChar());
}

Pass1()
{
 puts("Pass1");
 Source=IncFiles[0]=MyOpen(".asm","r");
 Temp=MyOpen(".tmp","w");

 if(!(Symbol=MakeListHeader(SYMBOLLISTLENGTH,0))) MyExit();
 if(!(Address=MakeListHeader(ADDRESSLISTLENGTH,6))) MyExit();
 if(!(Macro=MakeListHeader(MACROLISTLENGTH,0))) MyExit();
 if(!(Unknown=MakeListHeader(UNKNOWNLISTLENGTH,1))) MyExit();

 EndFile=FALSE;
 IncFlag[0]=1;
 LineCount[0]=SkipCount[0]=0;
 ASCFlag=ASCII;
 IfNivo=IncNivo=IncPut=0;
 CurPC=PrgPC=DatPC=RamPC=0;
 Section=PRG;
 SegmentList[PRG].Flags=0;
 SegmentList[DAT].Flags=0x2000;
 SegmentList[RAM].Flags=0x4000;
 MaxSeg=3;
 CurSeg=CurJB=0;
 ActiveMacro=NULL;
 AddUnknown=TRUE;
 ListNivo=-1;

 while(!EndFile) LinePass1();

 Skip(0);

 fclose(Source);
 fclose(Temp);
 Source=Temp=NULL;

 AdjustJB();

 ComputeAll();
}

GetName(Buffer)
UBYTE *Buffer;
{
 register UBYTE c;
 register UBYTE *ptr;
 register int i=0;

 ptr=Buffer;
 c=GetRealChar();
 if((c>='?' && c<='Z') || (c>='a' && c<='z') || c=='.' || c=='_')
 {
  do
  {
   *ptr++=c;
   i++;
   c=GetChar();
  } while(((c>='?' && c<='Z') || (c>='a' && c<='z') || c=='.' || c=='_' ||
	(c>='0' && c<='9')) && i<32);
  if(c!=':') CurPos--;
 }
 else if(c=='=') *ptr++='=';
 *ptr=0;
}

Check6510ins()
{
 register int i;
 char InsBuffer[4];

 if(strlen(CommandBuffer)!=3) return(-1);
 strcpy(InsBuffer,CommandBuffer);
 ToLowerCase(InsBuffer);
 InsBuffer[3]=0;
 for(i=0;i<64;i++)
  if(strcmp(InsBuffer,InstrSet[i].Naam)==0) return(i);
 return(-1);
}

GetAdresMode()
{
 UBYTE First[2],Last[5];
 register UBYTE c;
 register int i,Pos,NewMode;
 UBYTE Quote=0;
 int Bracket=1;

 AdresMode=ILLEGAL;
 Pos=CurPos;
 c=GetRealChar();
 if(c==0) AdresMode=IMPLIED;
 else if(c=='a' || c=='A')
 {
  if(GetRealChar()==0) AdresMode=IMPLIED;
  else CurPos--;
 }
 if(AdresMode==ILLEGAL)
 {
  First[0]=First[1]=0;
  if(c=='#' || c=='(') First[0]=c;
  do
  {
   c=GetRealChar();
   if(c==34 || c==39)
   {
    Quote=c;
    do c=GetRealChar(); while(c!=0 && c!=Quote);
   }
   if(c=='(') Bracket++;
   if(c==')') Bracket--;
  } while(c!=0 && c!=',' && (c!=')' || Bracket>0));
  i=0;
  while(c!=0 && i<5)
  {
   Last[i++]=c;
   c=GetRealChar();
  }
  Last[i]=0;
  ToLowerCase(First);
  ToLowerCase(Last);
  if(strcmp(First,"")==0)
  {
   if(strcmp(Last,",x")==0) AdresMode=ABSX;
   else if(strcmp(Last,",y")==0) AdresMode=ABSY;
   else
   {
    AdresMode=ABSOLUTE;
    if(strcmp(Last,"")!=0) Error(SynErr);
   }
  }
  else if(strcmp(First,"#")==0)
  {
   AdresMode=IMMEDIATE;
   if(strcmp(Last,"")!=0) Error(SynErr);
  }
  else if(strcmp(First,"(")==0)
  {
   if(strcmp(Last,"),y")==0) AdresMode=INDY;
   else if(strcmp(Last,",x)")==0) AdresMode=INDX;
   else if(strcmp(Last,")")==0) AdresMode=INDIRECT;
   else Error(SynErr);
  }
 }
 if(AdresMode==ILLEGAL) return;
 if(InstrSet[ins].OpCode[AdresMode]==ILGL)
 {
  if(InstrSet[ins].OpCode[AdresMode=SwitchMode()]==ILGL)
  {
   if(AdresMode==ZEROPAGE)
   {
    if(InstrSet[ins].OpCode[RELATIVE]!=ILGL) AdresMode=RELATIVE;
    else if(InstrSet[ins].OpCode[SPECIAL]!=ILGL) AdresMode=SPECIAL;
    else if(InstrSet[ins].OpCode[IMPLIED]!=ILGL) AdresMode=IMPLIED;
    else AdresMode=ILLEGAL;
   }
   else AdresMode=ILLEGAL;
  }
 }
 else
 {
  NewMode=SwitchMode();
  if(NewMode!=AdresMode && InstrSet[ins].OpCode[NewMode]!=ILGL)
  {
   CurPos=Pos;
   EindeRegel=FALSE;
   Compute(FALSE);
   if(Computed && Result>=0 && Result<=255) AdresMode=NewMode;
  }
 }
}

SwitchMode()
{
 switch(AdresMode)
 {
  case ABSOLUTE:
	return(ZEROPAGE);
	break;
  case ABSX:
	return(ZPAGEX);
	break;
  case ABSY:
	return(ZPAGEY);
	break;
  case ZEROPAGE:
	return(ABSOLUTE);
	break;
  case ZPAGEX:
	return(ABSX);
	break;
  case ZPAGEY:
	return(ABSY);
	break;
  default:
	return(AdresMode);
	break;
 }
}

IncPC(Count)
int Count;
{
 CurPC+=Count;
 if(Section==PRG) PrgPC+=Count;
 else if(Section==DAT) DatPC+=Count;
 else RamPC+=Count;
}

LinePass1()
{
 register UBYTE c;

 GetSourceLine();
 if((c=GetChar())==0)
 {
  TPut(SKIPLINE);
  return;
 }
 CurPos--;
 if(c=='.')
 {
  GetName(CommandBuffer);
  HandleDirective();
  return;
 }
 else if(c!=SPACE)
 {
  GetName(LabelBuffer);
  Label=TRUE;
 }
 if((c=GetRealChar())==0)
 {
  if(Label) AdresLabel(FALSE);
  TPut(SKIPLINE);
  return;
 }
 Pos=CurPos;
 CurPos--;
 GetName(CommandBuffer);
 if(CommandBuffer[0]=='.' || CommandBuffer[0]=='=') HandleDirective();
 else if((ins=Check6510ins())!=-1) HandleInstruction();
 else
 {
  if(Label) AdresLabel(TRUE);
  TPut(BEGMACRO);
  HandleMacro();
 }
}

HandleMacro()
{
 register UBYTE *ptr;
 register struct Macro *m;
 register int i,len;

 if((ptr=SearchEntry(Macro,CommandBuffer,&EntryInfo))==NULL)
  Error(IllIns);
 else
 {
  if(!(m=(struct Macro *)AllocMem(sizeof(struct Macro),
		MEMF_PUBLIC|MEMF_CLEAR)))
	Quit(OutMem);
  m->Prev=ActiveMacro;
  m->Address=ptr+2;
  if(ActiveMacro) ActiveMacro->Next=m;
  ActiveMacro=m;
  SkipBlanks();
  if(!(ptr=AllocMem(strlen(&LineBuffer[CurPos])+1,MEMF_PUBLIC)))
	Quit(OutMem);
  strcpy(ptr,&LineBuffer[CurPos]);
  m->Arguments=ptr;
 }
}

HandleInstruction()
{
 if(Label) AdresLabel(TRUE);
 Pos=CurPos;
 GetAdresMode();
 if(AdresMode==ILLEGAL)
 {
  Error(IllAdr);
  TPut(SKIPLINE);
  return;
 }
 InsByte=InstrSet[ins].OpCode[AdresMode];
 InsLen=InstrLength[AdresMode];
 TPut(0x10+AdresMode);
 ATPut(InsByte);
 IncPC(InsLen);
 if(AdresMode==SPECIAL) HandleSpecial();
}

HandleSpecial()
{
 register struct JBList *jb,*jb2;
 register UBYTE *ptr;
 register int i,Entry;

 CurPos=Pos;
 EindeRegel=FALSE;
 Compute(FALSE);
 i=CurJB/NUMJB;
 Entry=(CurJB++) % NUMJB;
 jb=HeadJB;
 for(;i>0;i--)
  jb=jb->Next;
 if(Entry==0)
 {
  if(!(jb2=(struct JBList *)AllocMem(sizeof(struct JBList),
		MEMF_PUBLIC|MEMF_CLEAR)))
	Quit(OutMem);
  if(jb) jb->Next=jb2;
  else HeadJB=jb2;
  jb=jb2;
 }
 jb->Address[Entry]=CurPC;
 jb->Segment[Entry]=CurSeg;
 jb->FrmLen[Entry]=FrmLen;
 if(!(ptr=AllocMem(FrmLen,MEMF_PUBLIC)))
	Quit(OutMem);
 jb->Frm[Entry]=ptr;
 for(i=0;i<FrmLen;i++) *ptr++=FrmBuffer[i];
}

AdjustJB()
{
 register struct JBList *jb;
 register UBYTE *ptr;
 register int i,Entry,Entry2;
 int j,Lengte;
 BOOL NogEens;
 int Seg1,Seg2;
 struct JBList *jb2;

 if(HeadJB==NULL) return;

 do
 {
  Entry2=Entry=0;
  jb=HeadJB;
  NogEens=FALSE;
  while(Entry2<CurJB)
  {
   if((jb->FrmLen[Entry] & 0x8000)==0)
   {
    ptr=jb->Frm[Entry];
    Lengte=jb->FrmLen[Entry] & 0x7fff;
    for(i=0;i<Lengte;i++) FrmBuffer[i]=*ptr++;
    FrmPos=Lengte-1;
    PushByte(ADDRESSVALUE);
    PushWord(jb->Address[Entry]);
    PushWord(jb->Segment[Entry]);
    PushByte(MIN);
    PushByte(ENDFORMULE);
    SubtractAddresses=TRUE;
    CompFrm();
    j=0;
    if(FrmBuffer[0]==VALUE && FrmBuffer[3]==ENDFORMULE)
    {
     i=(FrmBuffer[1]<<8) + FrmBuffer[2];
     if(i<0x80 || i>0xff7f) j=1;
    }
    if(j==0)
    {
     NogEens=TRUE;
     jb->FrmLen[Entry]|=0x8000;
     j=SegmentList[Seg1=jb->Segment[Entry]].Flags & 0x6000;
     if(j==0)
     {
      Seg2=PRG;
      PrgPC+=3;
     }
     else if(j==0x2000)
     {
      Seg2=DAT;
      DatPC+=3;
     }
     else
     {
      Seg2=RAM;
      RamPC+=3;
     }
     ptr=FirstEntry(Address,&EntryInfo);
     while(ptr)
     {
	i=((*(ptr+2))<<8) + *(ptr+3);
	if(i==Seg1 || i==Seg2)
	 if((((*(ptr+4)&0x7f)<<8) + *(ptr+5))>Entry2)
	 {
	  i=((*ptr)<<8) + *(ptr+1) + 3;
	  *ptr=i>>8;
	  *(ptr+1)=i & 0xff;
	 }
	ptr=NextEntry(&EntryInfo);
     }
     i=Entry;
     j=Entry2+1;
     jb2=jb;
     while(j<CurJB)
     {
	if((++i)==NUMJB)
	{
	 i=0;
	 jb=jb->Next;
	}
	if(jb->Segment[i]==Seg1 || jb->Segment[i]==Seg2)
		jb->Address[i]+=3;
	j++;
     }
     jb=jb2;
    }
   }
   Entry2++;
   Entry++;
   if(Entry==NUMJB)
   {
    Entry=0;
    jb=jb->Next;
   }
  }
 } while(NogEens);
}

AdresLabel(Skip)
BOOL Skip;
{
 UBYTE MyBuffer[6];
 register UBYTE *ptr;
 register UWORD Flag=0;

 if(Skip) TPut(SKIPLABEL);
 if((ptr=SearchEntry(Unknown,LabelBuffer,&EntryInfo))!=NULL)
 {
  if((*ptr & 0x80)!=0) Flag=0x8000;
  DeleteEntry(&EntryInfo);
 }
 if(SearchEntry(Symbol,LabelBuffer,&EntryInfo)!=NULL ||
	SearchEntry(Address,LabelBuffer,&EntryInfo)!=NULL)
  Error(DupDef);
 else
 {
  MyBuffer[0]=CurPC>>8;
  MyBuffer[1]=CurPC & 0xff;
  MyBuffer[2]=CurSeg>>8;
  MyBuffer[3]=CurSeg & 0xff;
  MyBuffer[4]=(CurJB | Flag)>>8;
  MyBuffer[5]=(CurJB | Flag) & 0xff;
  if(!(AddEntry(Address,LabelBuffer,MyBuffer,0)))
	Quit(OutMem);
 }
}

AwaitCond()
{
 register int d=-1;
 register UBYTE c;
 register int Nest=0;

 do
 {
  GetSourceLine();
  TPut(SKIPLINE);
  c=GetChar();
  if(c==SPACE) c=GetRealChar();
  else if(c!='.')
  {
   GetName(LabelBuffer);
   c=GetRealChar();
  }
  if(c=='.')
  {
   GetName(CommandBuffer);
   ToLowerCase(CommandBuffer);
   if(strcmp(CommandBuffer,Directives[END])==0)
   {
    Error(MisEIf);
    MyExit();
   }
   if(Nest==0)
   {
    if(strcmp(CommandBuffer,Directives[IF])==0 ||
	strcmp(CommandBuffer,Directives[IFDEF])==0 ||
	strcmp(CommandBuffer,Directives[IFNDEF])==0) Nest++;
    else if(strcmp(CommandBuffer,Directives[ELIF])==0) d=ELIF;
    else if(strcmp(CommandBuffer,Directives[ELSE])==0) d=ELSE;
    else if(strcmp(CommandBuffer,Directives[ENDIF])==0) d=ENDIF;
   }
   else
   {
    if(strcmp(CommandBuffer,Directives[IF])==0 ||
	strcmp(CommandBuffer,Directives[IFDEF])==0 ||
	strcmp(CommandBuffer,Directives[IFNDEF])==0) Nest++;
    if(strcmp(CommandBuffer,Directives[ENDIF])==0) Nest--;
   }
  }
 } while (d==-1);
 return(d);
}

HandleDirective()
{
 register int i,j;
 register int Drctv=-1;
 register UBYTE c;
 register UBYTE *ptr;
 struct MacroRegel *mr1,*mr2;
 UBYTE c2;

 if(CommandBuffer[0]=='=')
 {
  Drctv=EQU;
  CurPos=Pos;
 }
 else
 {
  ToLowerCase(CommandBuffer);
  for(i=0;i<NUMDIRECTIVES;i++)
   if(strcmp(&CommandBuffer[1],Directives[i])==0)
   {
    Drctv=i;
    break;
   }
 }
 if(Drctv==-1)
 {
  if(Label) AdresLabel(FALSE);
  Error(UnADir);
  TPut(SKIPLINE);
  return;
 }
 if(Drctv>MACRO && Label) AdresLabel(TRUE);
 if(Drctv<=MACRO && !Label)
 {
  Error(MisLab);
  TPut(SKIPLINE);
  return;
 }
 switch(Drctv)
 {
  case ENDMACRO:
	Error(EndMcE);
	TPut(SKIPLINE);
	break;
  case MACRO:
	TPut(SKIPLINE);
	if(ActiveMacro) Error(MacNst);
	else if(SearchEntry(Macro,LabelBuffer,&EntryInfo)!=NULL)
	 Error(DupMac);
	else
	{
	 i=1;
	 MacroDefinitie=mr2=NULL;
	 do
	 {
	  do
	  {
	   GetSourceLine();
	   TPut(SKIPLINE);
	  } while((c=GetRealChar())==0);
	  GetName(CommandBuffer);
	  ToLowerCase(CommandBuffer);
	  if(c=='.' && strcmp(CommandBuffer,Directives[END])==0)
	  {
	   Error(MisEMc);
	   MyExit();
	  }
	  if(c!='.' || strcmp(CommandBuffer,Directives[ENDMACRO])!=0)
	  {
	   j=strlen(LineBuffer)+1;
	   i+=j;
	   if(!(mr1=(struct MacroRegel *)AllocMem(sizeof(struct MacroRegel)
		+ j,MEMF_PUBLIC|MEMF_CLEAR))) Quit(OutMem);
	   if(MacroDefinitie==NULL) MacroDefinitie=mr1;
	   if(mr2) mr2->Next=mr1;
	   mr2=mr1;
	   strcpy(mr1+1,LineBuffer);
	   c=1;
	  }
	  else c=0;
	 } while(c!=0);
	 if(!(ptr=AddEntry(Macro,LabelBuffer,NULL,i))) Quit(OutMem);
	 mr1=MacroDefinitie;
	 i=0;
	 while(mr1!=NULL)
	 {
	  mr2=mr1->Next;
	  j=strlen(mr1+1)+1;
	  strcpy(ptr,mr1+1);
	  ptr+=j;
	  FreeMem(mr1,sizeof(struct MacroRegel)+j);
	  mr1=mr2;
	 }
	 *ptr=0;
	 MacroDefinitie=NULL;
	}
	break;
  case EQU:
	TPut(SKIPLINE);
	c=0;
	if((ptr=SearchEntry(Unknown,LabelBuffer,&EntryInfo))!=NULL)
	{
	 c=(*ptr)>>1;
	 DeleteEntry(&EntryInfo);
	}
	else if(SearchEntry(Address,LabelBuffer,&EntryInfo)!=NULL ||
		SearchEntry(Symbol,LabelBuffer,&EntryInfo)!=NULL)
	{
	 Error(DupDef);
	 break;
	}
	strcpy(CommandBuffer,LabelBuffer);
	Compute(FALSE);
	if(Computed)
	{
	 FrmBuffer[0]=c;
	 if(!(AddEntry(Symbol,CommandBuffer,FrmBuffer,3)))
		Quit(OutMem);
	}
	else
	{
	 if(!(ptr=AddEntry(Symbol,CommandBuffer,FrmBuffer-1,FrmLen+1)))
		Quit(OutMem);
	 *ptr=0x80|c;
	}
	break;
  case SET:
	strcpy(CommandBuffer,LabelBuffer);
	Compute(FALSE);
	if(!Computed) Error(NtComp);
	if(SearchEntry(Unknown,CommandBuffer,&EntryInfo)!=NULL)
	 Error(VarUsd);
	else if(SearchEntry(Address,CommandBuffer,&EntryInfo)!=NULL)
	 Error(DupDef);
	else if((ptr=SearchEntry(Symbol,CommandBuffer,&EntryInfo))!=NULL)
	{
	 ptr+=2;
	 if(((*ptr) & 0x20)==0) Error(DupDef);
	}
	else
	{
	 if(!(ptr=AddEntry(Symbol,CommandBuffer,NULL,3)))
		Quit(OutMem);
	 *ptr=0x20;
	}
	*(ptr+1)=Result>>8;
	*(ptr+2)=Result & 0xff;
	TPut(VARSET);
	ATPut(Result>>8);
	ATPut(Result & 0xff);
	break;
  case ASC:
	ASCFlag=ASCII;
	TPut(SETASC);
	break;
  case PETASC:
	ASCFlag=PETASCII;
	TPut(SETPET);
	break;
  case BYTE:
	i=1;
	do
	{
	 do c=GetRealChar(); while (c!=0 && c!=',' && c!=34 && c!=39);
	 if(c==34)
	 {
	  do
	  {
	   c=GetRawChar();
	   i++;
	  } while (c!=34 && c!=0);
	  i-=2;
	 }
	 if(c==39)
	 {
	  do
	  {
	   c=GetRawChar();
	   i++;
	  } while (c!=39 && c!=0);
	  i-=2;
	 }
	 if(c==',') i++;
	} while(c!=0);
	TPut(DBYTE);
	ATPut(i);
	IncPC(i);
	break;
  case WORD:
	i=1;
	do
	{
	 do c=GetRealChar(); while (c!=0 && c!=',');
	 if(c==',') i++;
	} while(c!=0);
	TPut(DWORD);
	ATPut(i);
	IncPC(i*2);
	break;
  case BLOCK:
	Compute(FALSE);
	if(!Computed) {Error(NtComp);TPut(SKIPLINE);}
	else
	{
	 TPut(DBLOCK);
	 ATPut(Result>>8);
	 ATPut(Result & 0xff);
	 IncPC(Result);
	}
	break;
  case IF:
	TPut(SKIPLINE);
	AddUnknown=FALSE;
	Compute(FALSE);
	AddUnknown=TRUE;
	if(!Computed) Result=FALSE;
	CheckIf();
	IfStack[++IfNivo]=0;
	if(!Result) do
	{
	 if((Drctv=AwaitCond())==ENDIF) IfNivo--;
	 else if(Drctv==ELSE) IfStack[IfNivo]=1;
	 else
	 {
	  AddUnknown=FALSE;
	  Compute(FALSE);
	  AddUnknown=TRUE;
	  if(!Computed) Result=FALSE;
	  if(Result) IfStack[IfNivo]=2;
	 }
	} while(Drctv==ELIF && Result==0);
	break;
  case IFDEF:
	IfDefNDef(FALSE);
	break;
  case IFNDEF:
	IfDefNDef(TRUE);
	break;
  case ELSE:
  case ELIF:
	TPut(SKIPLINE);
	if(IfNivo==0 || IfStack[IfNivo]==1)
		Error(ElseEr);
	else if(IfStack[IfNivo]==3 && Drctv==ELIF) Error(IlElif);
	else
	{
	 while(AwaitCond()!=ENDIF) ;
	 IfNivo--;
	}
	break;
  case ENDIF:
	TPut(SKIPLINE);
	if(IfNivo==0) Error(EndIfE);
	else IfNivo--;
	break;
  case PSECT:
	SetSection(PRG,0x0000,SETPSECT,SECTPRG,PrgPC);
	break;
  case DSECT:
	SetSection(DAT,0x2000,SETDSECT,SECTDAT,DatPC);
	break;
  case RAMSECT:
	SetSection(RAM,0x4000,0xff,0xff,RamPC);
	break;
  case PUBLIC:
	TPut(SKIPLINE);
	GetName(LabelBuffer);
	if((ptr=SearchEntry(Unknown,LabelBuffer,&EntryInfo))!=NULL)
	 *ptr=0x80;
	else if((ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo))!=NULL)
	{
	 if((*(ptr+2) & 0x20)!=0)
	  Error(VarExp);
	 else *(ptr+2)|=0x40;
	}
	else if((ptr=SearchEntry(Address,LabelBuffer,&EntryInfo))!=NULL)
	 *(ptr+4)|=0x80;
	else
	{
	 if(!(ptr=AddEntry(Unknown,LabelBuffer,0,0))) Quit(OutMem);
	 *ptr=0x80;
	}
	break;
  case INCLUDE:
	TPut(INCLUDEFILE);
	OpenInclude();
	break;
  case END:
	if(IncNivo<=ListNivo) ListNivo=-1;
	TPut(ENDFILE);
	if(IncNivo>0)
	{
	 fclose(IncFiles[IncNivo]);
	 FreeMem(IncName[IncNivo],strlen(IncName[IncNivo])+1);
	 IncNivo--;
	}
	else EndFile=TRUE;
	break;
  case NOLIST:
	TPut(SKIPLINE);
	if(ListNivo==-1) ListNivo=IncNivo;
	break;
  case LIST:
	TPut(SKIPLINE);
	if(ListNivo==IncNivo) ListNivo=-1;
	break;
 }
}

OpenInclude()
{
 register UBYTE *ptr;
 register UBYTE c,c2;

 if(IncNivo==(MAXINC-1)) Quit(TMIncs);
 ptr=LabelBuffer;
 c2=0;
 c=GetRealChar();
 if(c==34 || c==39)
 {
  c2=c;
  c=GetRawChar();
 }
 while (c!=0 && c!=c2)
 {
  *ptr++=c;
  if(c2==0) c=GetChar();
  else c=GetRawChar();
 }
 if(c!=c2) Error(SynErr);
 *ptr=0;
 if(!(IncName[IncNivo+1]=(char *)AllocMem(strlen(LabelBuffer)+1,MEMF_PUBLIC)))
	Quit(OutMem);
 strcpy(IncName[IncNivo+1],LabelBuffer);
 if(!(IncFiles[++IncNivo]=fopen(LabelBuffer,"r")))
 {
  FreeMem(IncName[IncNivo],strlen(IncName[IncNivo])+1);
  IncNivo--;
  Quit(IncErr);
 }
 LineCount[IncNivo]=0;
}

IfDefNDef(Flag)
BOOL Flag;
{
 register int i;

 TPut(SKIPLINE);
 CheckIf();
 IfStack[++IfNivo]=3;
 GetName(LabelBuffer);
 if(((((ULONG)SearchEntry(Symbol,LabelBuffer,&EntryInfo)) |
	((ULONG)SearchEntry(Address,LabelBuffer,&EntryInfo)))!=NULL)==Flag)
 {
  if((i=AwaitCond())==ENDIF) IfNivo--;
  else if(i==ELSE) IfStack[IfNivo]=1;
  else Error(IlElif);
 }
}

CheckIf()
{
 if(IfNivo==MAXIF) Quit(TooMIf);
}

SetSection(Type,Flag,Byte1,Byte2,PC)
UBYTE Type;
UWORD Flag;
UBYTE Byte1;
UBYTE Byte2;
int PC;
{
 int i;
 UBYTE *ptr;

 Section=Type;
 if(GetRealChar()!=0)
 {
  if(MaxSeg==MAXSEGMENTS) Quit(TMSegs);
  CurPos--;
  Compute(FALSE);
  if(Computed)
  {
   SegmentList[MaxSeg].Flags=Flag;
   SegmentList[MaxSeg].Value.w=Result;
  }
  else
  {
   if(!(ptr=AllocMem(FrmLen,MEMF_PUBLIC))) Quit(OutMem);
   SegmentList[MaxSeg].Flags=0x8000 | i | FrmLen;
   SegmentList[MaxSeg].Value.f=ptr;
   for(i=0;i<FrmLen;i++) *ptr++=FrmBuffer[i];
  }
  CurSeg=MaxSeg++;
  CurPC=0;
  if(Byte1!=0xff)
  {
   TPut(Byte1);
   ATPut(CurSeg);
  }
  else TPut(SKIPLINE);
 }
 else
 {
  CurPC=PC;
  CurSeg=Type;
  if(Byte1!=0xff) TPut(Byte2);
  else TPut(SKIPLINE);
 }
}

CheckNotDefined()
{
 register UBYTE *ptr;
 register int i,j;

 ptr=FirstEntry(Unknown,&EntryInfo);
 while(ptr!=NULL)
 {
  if(*ptr==0)
  {
   ptr=EntryInfo.Address;
   i=*ptr++;
   for(j=0;i>0;j++,i--) LabelBuffer[j]=*ptr++;
   LabelBuffer[j]=0;
   printf("%s not defined !\n",LabelBuffer);
  }
  ptr=NextEntry(&EntryInfo);
 }
 ptr=FirstEntry(Symbol,&EntryInfo);
 while(ptr!=NULL)
 {
  if((*(ptr+2) & 0xc0)==0x80)
  {
   ptr=EntryInfo.Address;
   i=*ptr++;
   for(j=0;i>0;j++,i--) LabelBuffer[j]=*ptr++;
   LabelBuffer[j]=0;
   printf("%s not computable !\n",LabelBuffer);
  }
  ptr=NextEntry(&EntryInfo);
 }
}

_abort()
{
 puts("^C");
 MyExit();
}

/*
#asm
	public	_ToLowerCase
_ToLowerCase:
	move.l	4(sp),a0
Loop:
	move.b	(a0),d0
	cmp.b	#'A',d0
	bcs	Skip
	cmp.b	#'Z'+1,d0
	bcc	Skip
	or.b	#$20,d0
Skip:
	move.b	d0,(a0)+
	tst.b	d0
	bne	Loop
	rts
#endasm
*/
void ToLowerCase(char *s)
{
  for (; *s; s++)
    if (*s >= 'A' && *s <= 'Z') *s |= 0x20;
}
