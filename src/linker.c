#include <stdio.h>
#include "types.h"
#include "memory.h"
#include "list.h"

#define NORMALSYMBOLSIZE (128-sizeof(struct List))
#define NORMALADDRESSSIZE (128-sizeof(struct List))
#define NORMALUNKNOWNSIZE (128-sizeof(struct List))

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

extern UBYTE *AllocMem();

extern struct ListHeader *MakeListHeader();
extern UBYTE *SearchEntry(),*AddEntry(),*FirstEntry(),*NextEntry();
extern VOID DeleteEntry();

extern VOID Compute(),AdjustSegments(),ComputeAll();

extern UBYTE FrmBuffer[];
extern int FrmPos;
extern UWORD Result;
extern BOOL Changed,Computed;

struct ListHeader *Symbol=NULL,*Address=NULL,*Unknown=NULL;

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

struct EntryInfo EntryInfo;
struct Object *Files = NULL;
int NumObj,Obj;
FILE *ObjFile = NULL,*DstFile = NULL;
char FileNaam[40];
UBYTE LabelBuffer[34];
UWORD Base,NumSegs,SegOff;

char OutMem[]="Out of memory !";
char OutErr[]="Can't create output file !";
char NotByt[]="Not a byte value";
char OutRan[]="Out of range";
char NotDef[]="Symbol not defined - %s";
char DupDef[]="Duplicate definition - %s";
extern char CmpErr[],IntErr[];

main(argc,argv)
int argc;
char **argv;
{
 InterpretArguments(argc,argv);
 ReadHeaders();
 CheckNotDefined();
 ComputeAll();
 Link();
 MyExit();
}

Error(Message)
char *Message;
{
 printf("%s : ",Files[Obj].Naam);
 printf(Message,LabelBuffer);
 printf("\n");
}

Quit(Message)
char *Message;
{
 puts(Message);
 MyExit();
}

MyExit()
{
 register int Obj,Seg;
 register struct Segment *Segment;

 if(ObjFile) fclose(ObjFile);
 if(DstFile) fclose(DstFile);

 if(Symbol) FreeListHeader(Symbol);
 if(Address) FreeListHeader(Address);
 if(Unknown) FreeListHeader(Unknown);

 if(Files)
 {
  for(Obj=0;Obj<NumObj;Obj++)
   if(Files[Obj].Segment)
   {
    for(Seg=0;Seg<Files[Obj].NumSegs;Seg++)
    {
	Segment=&(Files[Obj].Segment[Seg]);
	if((Segment->Flags & 0x8000)!=0)
	 FreeMem(Segment->Value.f,Segment->Flags & 0x1fff);
    }
    FreeMem(Files[Obj].Segment,sizeof(struct Segment)*Files[Obj].NumSegs);
   }
  FreeMem(Files,sizeof(struct Object)*NumObj);
 }

 exit(0);
}

InterpretArguments(argc,argv)
int argc;
char **argv;
{
 register int i,j;

 if(argc<3)
 {
  printf("USAGE: %s Address File1 [File2 ...]\n",argv[0]);
  printf("%s is geprogrammeerd door Ronald de Man.\n",argv[0]);
  exit(0);
 }
 Base=atoi(argv[1]);
 NumObj=argc-2;
 if(!(Files=(struct Object *)AllocMem(NumObj*sizeof(struct Object),
	MEMF_PUBLIC|MEMF_CLEAR))) Quit(OutMem);
 for(i=2;i<argc;i++) Files[i-2].Naam=argv[i];
 j=strlen(argv[2])-4;
 for(i=0;i<j && i<39;i++) FileNaam[i]=argv[2][i];
 FileNaam[i]=0;
}

MyOpen(Obj)
int Obj;
{
 if(!(ObjFile=fopen(Files[Obj].Naam,"r")))
 {
  printf("Error on opening %s !!\n",Files[Obj].Naam);
  MyExit();
 }
}

UBYTE OGet()
{
 return(fgetc(ObjFile));
}

UWORD OGetW()
{
 return((fgetc(ObjFile)<<8)+fgetc(ObjFile));
}

GetFrm()
{
 register UBYTE *ptr;
 register int i;

 ptr=FrmBuffer;
 i=OGetW();
 for(;i>0;i--) *ptr++=OGet();
}

PutB(Byte)
UBYTE Byte;
{
 fputc(Byte,DstFile);
}

PutW(Word)
UWORD Word;
{
 fputc(Word & 0xff,DstFile);
 fputc(Word>>8,DstFile);
}

ReadHeaders()
{
 if(!(Symbol=MakeListHeader(NORMALSYMBOLSIZE,0))) Quit(OutMem);
 if(!(Address=MakeListHeader(NORMALADDRESSSIZE,4))) Quit(OutMem);
 if(!(Unknown=MakeListHeader(NORMALUNKNOWNSIZE,1))) Quit(OutMem);

 NumSegs=0;

 for(Obj=0;Obj<NumObj;Obj++)
 {
  MyOpen(Obj);
  OGet();
  ReadSegments();
  ReadUnknown();
  ReadSymbols();
  ReadAddresses();
  Files[Obj].StartCode=ftell(ObjFile);
  fclose(ObjFile);
  ObjFile=NULL;
 }
 AdjustFirstSegments();
}

AdjustFirstSegments()
{
 register UWORD PC;
 register int Seg,Obj;

 PC=Base;
 for(Seg=0;Seg<3;Seg++)
  for(Obj=0;Obj<NumObj;Obj++)
  {
   Files[Obj].Segment[Seg].Value.w=PC;
   PC+=Files[Obj].Lengte[Seg];
  }
}

ReadSegments()
{
 UWORD Segs;
 register int i,j;
 register struct Object *Object;
 register UBYTE *ptr;
 register UBYTE c;
 int FrmLen;

 Object=&Files[Obj];
 Segs=OGetW();
 SegOff=NumSegs;
 NumSegs+=Segs;
 Object->Lengte[0]=OGetW();
 Object->Lengte[1]=OGetW();
 Object->Lengte[2]=OGetW();
 if(!(Object->Segment=(struct Segment *)AllocMem(sizeof(struct Segment)*
	Segs,MEMF_PUBLIC|MEMF_CLEAR))) Quit(OutMem);
 Object->NumSegs=Segs;
 Object->Segment[0].Flags=0;
 Object->Segment[0].Value.w=0;
 Object->Segment[1].Flags=0x2000;
 Object->Segment[1].Value.w=0;
 Object->Segment[2].Flags=0x4000;
 Object->Segment[2].Value.w=0;
 for(i=3;i<Segs;i++)
 {
  c=OGet();
  if((c & 0x80)!=0)
  {
   FrmLen=((c & 0x1f)<<8)+OGet();
   if(!(ptr=Object->Segment[i].Value.f=AllocMem(FrmLen & 0x1fff,
	MEMF_PUBLIC))) Quit(OutMem);
   Object->Segment[i].Flags=FrmLen;
   FrmLen&=0x1fff;
   for(j=0;j<FrmLen;j++) *ptr++=OGet();
   AdjustSegments(Object->Segment[i].Value.f);
  }
  else Object->Segment[i].Value.w=OGetW();
 }
}

ReadName()
{
 register UBYTE *ptr;

 ptr=LabelBuffer;
 while((*ptr++=OGet())!=0) ;
}

ReadUnknown()
{
 ReadName();
 while(LabelBuffer[0]!=0)
 {
  if(SearchEntry(Symbol,LabelBuffer,&EntryInfo)==NULL &&
	SearchEntry(Address,LabelBuffer,&EntryInfo)==NULL &&
	SearchEntry(Unknown,LabelBuffer,&EntryInfo)==NULL)
   if(!(AddEntry(Unknown,LabelBuffer,0,0))) Quit(OutMem);
  ReadName();
 }
}

ReadSymbols()
{
 register UBYTE *ptr,*ptr2;
 register UWORD FrmLen;
 register UBYTE c;

 ReadName();
 while(LabelBuffer[0]!=0)
 {
  if(SearchEntry(Unknown,LabelBuffer,&EntryInfo)!=NULL)
	DeleteEntry(&EntryInfo);
  if(SearchEntry(Symbol,LabelBuffer,&EntryInfo)!=NULL ||
	SearchEntry(Address,LabelBuffer,&EntryInfo)!=NULL)
  {
   Error(DupDef);
   if((c=OGet())==0) OGetW();
   else for(FrmLen=((c&0x7f)<<8)+OGet();FrmLen>0;FrmLen--) OGet();
  }
  else
  {
   c=OGet();
   if(c==0)
   {
    if(!(ptr=AddEntry(Symbol,LabelBuffer,0,3))) Quit(OutMem);
    *ptr=0;
    *(ptr+1)=OGet();
    *(ptr+2)=OGet();
   }
   else
   {
    FrmLen=((c&0x7f)<<8)+OGet();
    if(!(ptr2=ptr=AddEntry(Symbol,LabelBuffer,0,1+FrmLen))) Quit(OutMem);
    *ptr++=0x80;
    for(;FrmLen>0;FrmLen--) *ptr++=OGet();
    AdjustSegments(ptr2+1);
   }
  }
  ReadName();
 }
}

ReadAddresses()
{
 UBYTE *ptr;
 UWORD Segment;

 ReadName();
 while(LabelBuffer[0]!=0)
 {
  if(SearchEntry(Unknown,LabelBuffer,&EntryInfo)!=NULL)
	DeleteEntry(&EntryInfo);
  if(SearchEntry(Symbol,LabelBuffer,&EntryInfo)!=NULL ||
	SearchEntry(Address,LabelBuffer,&EntryInfo)!=NULL)
  {
   Error(DupDef);
   OGetW();
   OGetW();
  }
  else
  {
   if(!(ptr=AddEntry(Address,LabelBuffer,0,0))) Quit(OutMem);
   *ptr=OGet();
   *(ptr+1)=OGet();
   Segment=OGetW()+SegOff;
   *(ptr+2)=Segment>>8;
   *(ptr+3)=Segment & 0xff;
  }
  ReadName();
 }
}

CheckNotDefined()
{
 register UBYTE *ptr;
 register BOOL Verder=TRUE;
 register int i,len;

 if(ptr=FirstEntry(Unknown,&EntryInfo)) Verder=FALSE;
 while(ptr!=NULL)
 {
  len=*EntryInfo.Address;
  ptr=EntryInfo.Address+1;
  for(i=0;i<len;i++) LabelBuffer[i]=*ptr++;
  LabelBuffer[i]=0;
  printf("%s not defined !\n",LabelBuffer);
  ptr=NextEntry(&EntryInfo);
 }
 if(!Verder) MyExit();
}

struct Segment *FindSegment(SegNr)
int SegNr;
{
 register int i,Count=0;

 for(i=0;i<NumObj;i++)
 {
  Count+=Files[i].NumSegs;
  if(Count>SegNr) break;
 }
 if(i==NumObj) Error(IntErr);
 Count=SegNr-(Count-Files[i].NumSegs);
 return(&(Files[i].Segment[Count]));
}

Link()
{
 int Type;
 register UBYTE *ptr;
 register UBYTE c;
 register int i;
 register LONG Count;
 register BOOL Linking;
 int Seg;

 if(!(DstFile=fopen(FileNaam,"w"))) Quit(OutErr);
 PutW(Base);

 for(Type=0;Type<2;Type++)
 {
  NumSegs=0;
  for(Obj=0;Obj<NumObj;Obj++)
  {
   SegOff=NumSegs;
   NumSegs+=Files[Obj].NumSegs;
   MyOpen(Obj);
   fseek(ObjFile,Files[Obj].StartCode,0);
   OGet();
   Linking=(Type==PRGSEG);
   Count=Files[Obj].Lengte[Type];
   while(Count>0)
   {
    c=OGet();
    if(c>0x7f)
    {
     if(!Linking) for(i=(c-0x7f);i>0;i--) OGet();
     else
     {
      for(i=(c-0x7f);i>0;i--) PutB(OGet());
      Count-=(c-0x7f);
     }
    }
    else switch(c)
    {
     case PRGSEG:
	Linking=(Type==PRGSEG);
	break;
     case DATSEG:
	Linking=(Type==DATSEG);
	break;
     case PADDRESSVAL:
     case DADDRESSVAL:
     case RADDRESSVAL:
	if(!Linking) OGetW();
	else
	{
	 if(c==PADDRESSVAL) Seg=0;
	 else if(c==DADDRESSVAL) Seg=1;
	 else Seg=2;
	 PutW(OGetW()+Files[Obj].Segment[Seg].Value.w);
	 Count-=2;
	}
	break;
     case ADDRESSVAL:
	if(!Linking) for(i=0;i<4;i++) OGet();
	else
	{
	 PutW(OGetW()+Files[Obj].Segment[OGetW()].Value.w);
	 Count-=2;
	}
	break;
     case BYTEFRM:
	GetFrm();
	if(Linking)
	{
	 AdjustSegments(FrmBuffer);
	 Compute();
	 if(!Computed) Error(CmpErr);
	 else if(Result>0xff && Result<0xff80) Error(NotByt);
	 PutB(Result & 0xff);
	 Count--;
	}
	break;
     case SBYTEFRM:
	GetFrm();
	if(Linking)
	{
	 AdjustSegments(FrmBuffer);
	 Compute();
	 if(!Computed) Error(CmpErr);
	 else if(Result>0x7f && Result<0xff80) Error(OutRan);
	 PutB(Result & 0xff);
	 Count--;
	}
	break;
     case WORDFRM:
	GetFrm();
	if(Linking)
	{
	 AdjustSegments(FrmBuffer);
	 Compute();
	 if(!Computed) Error(CmpErr);
	 PutW(Result);
	 Count-=2;
	}
	break;
     case ZEROS:
	if(!Linking) OGetW();
	else
	{
	 i=OGetW();
	 Count-=i;
	 for(;i>0;i--) PutB(0);
	}
	break;
     case BSYMBOLVAL:
	ReadName();
	if(Linking)
	{
	 Count--;
	 if(!(ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo)))
	 {
	  PutB(0);
	  Error(NotDef);
	 }
	 else
	 {
	  Result=(*(ptr+3)<<8) + *(ptr+4);
	  if(Result>0xff && Result<0xff80) Error(NotByt);
	  PutB(Result & 0xff);
	 }
	}
	break;
     case WSYMBOLVAL:
	ReadName();
	if(Linking)
	{
	 Count-=2;
	 if((ptr=SearchEntry(Symbol,LabelBuffer,&EntryInfo))!=NULL)
	  PutW((*(ptr+3)<<8) + *(ptr+4));
	 else if((ptr=SearchEntry(Address,LabelBuffer,&EntryInfo))!=NULL)
	  PutW((*ptr<<8) + *(ptr+1)
		+ (FindSegment((*(ptr+2)<<8) + *(ptr+3))->Value.w));
	 else
	 {
	  PutW(0);
	  Error(NotDef);
	 }
	}
	break;
    }
   }
  }
 }
 fclose(DstFile);
 DstFile=NULL;
}

_abort()
{
 puts("^c");
 MyExit();
}
