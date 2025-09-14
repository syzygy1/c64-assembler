# README

[The text below is an English translation of the original README in Dutch.]


With the **assembler** and **linker** programs you can create programs
for the Commodore 64.\
The workflow is as follows:

1.  Enter the machine-language program in a text editor. Save it with
    the `.asm` extension.
2.  Assemble the program with **assembler**. This produces a file with
    the `.obj` extension.
3.  Link the program with **linker** to create a C64-executable program.
4.  Transfer the program to a 1541-format disk using a conversion
    program.

------------------------------------------------------------------------

## Assembler

### Syntax

```
assembler prog.asm
```

This assembles the source code of `prog` in two passes (Pass1 and Pass2).\
If errors are found, they are reported with the relevant line number.

You can insert comments anywhere by starting them with `;`.\
A line that begins with any character other than `.`, space or tab is
assumed to start with a **label**.\
A label ends with `:` or a space (or tab). An instruction may follow.

An instruction can be:

-   a **6510 CPU instruction**,
-   a **directive** (assembler command), or
-   a **macro instruction**.

Directives start with a dot followed by a letter code.\
6510 instructions and directives are case-insensitive, macro names are
case-sensitive.

------------------------------------------------------------------------

### 6510 instruction examples
```
        lda #1        ; immediate
        asl           ; accumulator
        asl a         ; accumulator
        tax           ; implied
        lda address   ; absolute or zeropage (if address<256)
        lda address,x ; absolute/zeropage,x
        lda address,y ; absolute/zeropage,y 
        lda (ptr),y   ; indirect indexed
        lda (ptr,x)   ; indexed indirect
        jmp (vctr)    ; absolute indirect
        beq skip      ; relative
        beq *+5       ; relative (skip 5 bytes beyond instruction)
```

Eight special jump mnemonics are provided as aliases:

```
       jcc   Jump on Carry Clear
       jcs   Jump on Carry Set
       jeq   Jump on Result Zero
       jne   Jump on Result Not Zero
       jpl   Jump on Result Plus
       jmi   Jump on Result Minus
       jvc   Jump on Overflow Clear
       jvs   Jump on Overflow Set
```

Example:
```
        jeq skip
```
results in either:
```
        beq skip
```
or:
```
        bne continue
        jmp skip
continue:
```

------------------------------------------------------------------------

### Expression and operator support

| Operator | Meaning |
 --------- | -------------------------------- |
| ( ), { }  | Parentheses (use '{ }' where '( )' conflicts with indirect addressing) |
| + | Addition |
| -	| Subtraction (or negation) |
| *	| Multiplication |
| /	| Division |
| \	| Modulus |
| !	| NOT |
| &	| AND |
| \| | OR |
| ^	| EXCLUSIVE-OR |
| $a9b3	| Hexadecimal |
| %10011 | Binary |
| 5294 | Decimal |
| 'a', "a" | ASCII-code |
| Label	| Value of a label |
| =	| Equal to (-1 if true, 0 if false) |
| >	| Greater than |
| <	| Smaller than |
| >=, =>	| Greater than or equal to |
| <=, =<	| Smaller than or equal to |
| <>, ><	| Unequal to |
| << | Bit shift left (so 18<<3 equals 18*2*2*2=144) |
| >> | Bit shift right (so 144>>3 equals 144/(2*2*2)=18) |
| [	| Low-Byte |
| ]	| High-Byte |


Operator precedence (from high to low):
```
    ( … ), { … }
    !
    *, /, - (negation)
    +, -
    <<, >>
    ], [
    =, <, >, <=, =<, >=, =>, <>, >< 
    &
    ^
    |
```
------------------------------------------------------------------------

### Directives

-   `.equ` or `=` -- Assign a value

    ```
    CR        .equ    13
    Bit       =       5
    Waarde    =       (1<<Bit)
    ```

-   `.set` -- Assign a value that can later be changed. The value must be computable based on the preceding program text.

    ```
    Count   .set    4
    Vier    .equ    Count
    Count   .set    Count+1
    Vijf    .equ    Count
    ```

-   `.macro … .endmacro` -- Define a macro

    ```
    LoadW   .macro
            lda    #]{:2}
            sta    {:1}+1
            lda    #[{:2}
            sta    {:1}
            .endmacro
    ```

    Now
    ```
            LoadW   IrqVector,NewIrq
    ```
    expands into:

    ```
            lda     #]{NewIrq}
            sta     {IrqVector}+1
            lda     #[{NewIrq}
            sta     {IrqVector}
    ```

    A macro definition may invoke other macros (which may be defined later in the file) and directives (except for the .macro and .end directives).


-   `.include` -- Insert another file

    ```
    .include Defs
    .include "Defs"
    .include "df0:include/Defs"
    ```

-   `.end` -- Mark end of program or include file.

-   `.petasc` -- Use PETASCII character codes (C64).

-   `.asc` -- Use ASCII codes (e.g. GEOS).

-   `.byte` -- Emit bytes

    ```
    .byte 2,3,4
    .byte 'Hello',CR,0
    .byte 4+5*(6<<2)
    ```

-   `.word` -- Emit words (low byte first)

    ```
    .word $fec2
    .word Routine1,Routine2
    .word (320/8)*200
    ```

-   `.block` -- Reserve zero-filled bytes

    ```
    Buffer .block 100
    ```

-   Conditional assembly:\
    `.if`, `.elif`, `.else`, `.endif`, `.ifdef`, `.ifndef`\
    (up to 20 nested blocks)

    Examples:

    ```
            .ifndef Codes
    Codes   = 1
    CR      = 13
    SPACE   = 32
    DEL     = 20
            .endif
    ```

    ```
	        .ifdef	DEBUG
	        ldx     #0
    loop    lda     Tekst,x
	        beq     verder
	        jsr     chrout
	        inx
	        bne     loop
    Tekst	.byte   'Er gaat iets fout !',0
    verder:
	        .endif
    ```

    ```
    Dutch   = 1
    English = 2
    German  = 3
            .if      Language=Dutch
            .byte    'Ik ben een computer',0
            .elif    Language=English
            .byte    'I am a computer',0
            .else
            .byte    'Ich bin ein computer',0
            .endif
    ```

-   `.psect`, `.dsect`, `.ramsect` -- Define program/data/variable sections

    -   `.psect` and `.dsect`are in principle interchangeable, but the linker will place data sections after the program sections.
    -   `.ramsect` reserves uninitialized variable/buffer space after the end of the program. Only .block directives are allowed.
    
    Each of these directives optionally takes an address.

    Examples:

    ```
            .psect
    SpriteOn:
            lda VIC+21
            ldx SpriteNum
            ora BitValue,x
            .dsect
    BitValue:
            .byte 1,2,4,8,16,32,64,128
            .psect
            sta VIC+21
            rts
    ```
    ```
    Routine =       $8000
    chrout  =       $ffd2
	        .psect
	        ldx     #0
    loop1   lda     Begin,x
	        sta     $8000,x
	        inx
	        cpx     #End-Begin
	        bne     loop1
	        jsr     Routine
	        lda     #CR
	        jmp     chrout
    Begin:
	        .psect  Routine
	        ldx     #0
    loop2   lda     Tekst,x
	        beq     Exit
	        jsr     chrout
	        inx
	        bne     loop2
    Exit:   rts
    Tekst:  .byte   'Commodore 64',0
	        .psect
    End:
    ```
    ```
    Lengte  =	20
   	        .psect
	        LoadW   ptr,Buffer
            lda     #Lengte
	        jsr     Input
	        jmp     Print
	        .ramsect
    Buffer: .block  Lengte
	        .psect
    ```
    ```
	        .ramsect $C000
    oldirq  .block  2       ; oldirq  = $C000
    color   .block  1       ; color   = $C002
    counter .block  1       ; counter = $C003


-   `.public` -- Make a label visible to the linker across object files. Example:

    ```
    [Main.asm]
            .public ptr
    ptr     =       $fb
    Start:
	        LoadW   ptr,Tekst
	        jsr     Print
	        ...
	        rts
    Tekst:  .byte   'Amiga',13,0
	        .public Print
	        .end
    ```


    ```
    [Output.asm]
	        .public ptr
	        .public Print
    Print:
	        ldy     #0
    loop    lda     (ptr),y
	        beq     Exit
	        jsr     chrout
	        iny
	        bne     loop
    Exit:   rts
	        .end
    ```

------------------------------------------------------------------------

## Linker

### Syntax

```
linker address prog.obj [prog2.obj ...]
```

This links the object files into a single program `prog`.\
`address` (decimal, not an expression) specifies the program's start
address.
