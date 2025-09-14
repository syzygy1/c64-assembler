struct List
{
 struct List *Next;
 struct List *Prev;
 USHORT Lengte;
 USHORT Vrij;
};

struct ListHeader
{
 USHORT NormalLength;
 USHORT EntryLength;
 struct List *List[53];
};

struct EntryInfo
{
 struct ListHeader *ListHeader;
 SHORT EntryNum;
 struct List *List;
 UBYTE *Address;
};
