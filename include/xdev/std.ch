/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: std.ch
 *
 */

#ifndef STD_CH
#define STD_CH

#include "set.ch"

/* xBase commands written as #command rules. A program that uses them includes this file:

      #include "std.ch"

   @ ... GET and READ keep the Get objects in the array GetList. The program declares it:

      LOCAL GetList := {}

   The newest rule is tried first, so in each group the general rule stands before the special ones */

/* ---------------------------------------------------------------------------------------------
   Console
   --------------------------------------------------------------------------------------------- */

#command ? [<list,...>]                      => QOut( <list> )
#command ?? [<list,...>]                     => QQOut( <list> )

/* ---------------------------------------------------------------------------------------------
   @ ... SAY
   --------------------------------------------------------------------------------------------- */

#command @ <row>, <col> SAY <exp> [COLOR <color>] ;
      => DevPos( <row>, <col> ) ;
       ; DevOut( <exp> [, <color>] )

#command @ <row>, <col> SAY <exp> PICTURE <picture> [COLOR <color>] ;
      => DevPos( <row>, <col> ) ;
       ; DevOutPict( <exp>, <picture> [, <color>] )

#command @ <row>, <col> SAY <exp> COLOR <color> PICTURE <picture> ;
      => DevPos( <row>, <col> ) ;
       ; DevOutPict( <exp>, <picture>, <color> )

/* ---------------------------------------------------------------------------------------------
   @ ... GET and READ
   --------------------------------------------------------------------------------------------- */

#command @ <row>, <col> GET <var> [PICTURE <picture>] [COLOR <color>] [CAPTION <caption>] ;
            [MESSAGE <message>] [WHEN <when>] [RANGE <low>, <high>] [VALID <valid>] [SEND <send>] ;
      => AAdd( GetList, GetNew( <row>, <col>, {| _x | IIF( PCount() == 0, <var>, <var> := _x ) }, ;
                                <"var">, <picture>, <color> ) ) ;
      [; DispOutAt( ATail( GetList ):row, ATail( GetList ):col - Len( <caption> ) - 1, <caption> )] ;
      [; ATail( GetList ):message := <message>] ;
      [; ATail( GetList ):preBlock := <{when}>] ;
      [; ATail( GetList ):postBlock := {| _o | RangeCheck( _o, , <low>, <high> ) }] ;
      [; ATail( GetList ):postBlock := <{valid}>] ;
      [; ATail( GetList ):<send>] ;
       ; ATail( GetList ):Display()

/* The Get stands one column after the text of SAY */
#command @ <row>, <col> SAY <exp> [PICTURE <picture>] [COLOR <color>] GET <*get*> ;
      => @ <row>, <col> SAY <exp> [PICTURE <picture>] [COLOR <color>] ;
       ; @ Row(), Col() + 1 GET <get>

/* Without SAVE the array GetList is empty after READ */
#command READ [<save: SAVE>] [MENU <menu>] [MSG AT <row>, <left>, <right>] [MSG COLOR <color>] ;
      => ReadModal( GetList, , <menu>, <row>, <left>, <right>, <color> ) ;
       ; GetList := IIF( <.save.>, GetList, {} )

/* ---------------------------------------------------------------------------------------------
   Screen
   --------------------------------------------------------------------------------------------- */

/* Without CLEAR the row is cleared from the column to its end */
#command @ <row>, <col> ;
      => Scroll( <row>, <col>, <row> ) ;
       ; SetPos( <row>, <col> )

#command @ <top>, <left> CLEAR ;
      => Scroll( <top>, <left> ) ;
       ; SetPos( <top>, <left> )

#command @ <top>, <left> CLEAR TO <bottom>, <right> ;
      => Scroll( <top>, <left>, <bottom>, <right> ) ;
       ; SetPos( <top>, <left> )

#command @ <top>, <left>, <bottom>, <right> BOX <string> [COLOR <color>] ;
      => DispBox( <top>, <left>, <bottom>, <right>, <string> [, <color>] )

/* The box has single lines, with DOUBLE it has double lines */
#command @ <top>, <left> TO <bottom>, <right> [<double: DOUBLE>] [COLOR <color>] ;
      => DispBox( <top>, <left>, <bottom>, <right>, IIF( <.double.>, 2, 1 ) [, <color>] )

#command CLS                                 => Cls()
#command CLEAR SCREEN                        => Cls()

/* CLEAR also empties the array GetList, CLEAR SCREEN and CLS do not */
#command CLEAR ;
      => Cls() ;
       ; ReadKill( .T. ) ;
       ; GetList := {}

#command CLEAR GETS ;
      => ReadKill( .T. ) ;
       ; GetList := {}

#command CLEAR ALL ;
      => dbCloseAll() ;
       ; ReadFormat( NIL ) ;
       ; ReadKill( .T. ) ;
       ; GetList := {}

/* Without TO and FROM the screen is kept in a buffer of the runtime */
#command SAVE SCREEN                         => __XSaveScreen()
#command RESTORE SCREEN                      => __XRestScreen()
#command SAVE SCREEN TO <var>                => <var> := SaveScreen( 0, 0, MaxRow(), MaxCol() )
#command RESTORE SCREEN FROM <screen>        => RestScreen( 0, 0, MaxRow(), MaxCol(), <screen> )

/* ---------------------------------------------------------------------------------------------
   Menu and keyboard
   --------------------------------------------------------------------------------------------- */

#command @ <row>, <col> PROMPT <prompt> [MESSAGE <message>] ;
      => __AtPrompt( <row>, <col>, <prompt>, <message> )

#command MENU TO <var>                       => <var> := __MenuTo( {|| <var> }, <"var"> )

/* A rule cannot give Keyboard(), Wait() or Accept(): the call would be taken for the command again.
   A call of Keyboard() or Wait() without arguments, written in a program, has a rule of its own */
#command KEYBOARD <text>                     => __Keyboard( <text> )
#command KEYBOARD ( )                        => __Keyboard()
#command CLEAR TYPEAHEAD                     => __Keyboard()

#command WAIT                                => __Wait()
#command WAIT <prompt>                       => __Wait( <prompt> )
#command WAIT ( )                            => __Wait()
#command WAIT TO <var>                       => <var> := __Wait()
#command WAIT <prompt> TO <var>              => <var> := __Wait( <prompt> )

#command ACCEPT TO <var>                     => <var> := __Accept()
#command ACCEPT <prompt> TO <var>            => <var> := __Accept( <prompt> )

/* ---------------------------------------------------------------------------------------------
   SET: settings of the runtime
   --------------------------------------------------------------------------------------------- */

#command SET EXACT <x:ON,OFF>                => Set( _SET_EXACT, <(x)> )
#command SET EXACT ( <x> )                   => Set( _SET_EXACT, <x> )
#command SET FIXED <x:ON,OFF>                => Set( _SET_FIXED, <(x)> )
#command SET FIXED ( <x> )                   => Set( _SET_FIXED, <x> )
#command SET CONFIRM <x:ON,OFF>              => Set( _SET_CONFIRM, <(x)> )
#command SET CONFIRM ( <x> )                 => Set( _SET_CONFIRM, <x> )
#command SET ESCAPE <x:ON,OFF>               => Set( _SET_ESCAPE, <(x)> )
#command SET ESCAPE ( <x> )                  => Set( _SET_ESCAPE, <x> )
#command SET CANCEL <x:ON,OFF>               => Set( _SET_CANCEL, <(x)> )
#command SET CANCEL ( <x> )                  => Set( _SET_CANCEL, <x> )

/* WRAP, MESSAGE and INTENSITY work in MENU TO. BELL, SCOREBOARD, DELIMITERS and TYPEAHEAD are only
   kept: Set() returns them and the runtime does not use them */
#command SET WRAP <x:ON,OFF>                 => Set( _SET_WRAP, <(x)> )
#command SET WRAP ( <x> )                    => Set( _SET_WRAP, <x> )
#command SET INTENSITY <x:ON,OFF>            => Set( _SET_INTENSITY, <(x)> )
#command SET INTENSITY ( <x> )               => Set( _SET_INTENSITY, <x> )
#command SET BELL <x:ON,OFF>                 => Set( _SET_BELL, <(x)> )
#command SET BELL ( <x> )                    => Set( _SET_BELL, <x> )
#command SET SCOREBOARD <x:ON,OFF>           => Set( _SET_SCOREBOARD, <(x)> )
#command SET SCOREBOARD ( <x> )              => Set( _SET_SCOREBOARD, <x> )
#command SET DELIMITERS <x:ON,OFF>           => Set( _SET_DELIMITERS, <(x)> )
#command SET DELIMITERS ( <x> )              => Set( _SET_DELIMITERS, <x> )
#command SET DELIMITERS TO                   => Set( _SET_DELIMCHARS, "::" )
#command SET DELIMITERS TO <chars>           => Set( _SET_DELIMCHARS, <chars> )
#command SET DELIMITERS TO DEFAULT           => Set( _SET_DELIMCHARS, "::" )
#command SET TYPEAHEAD TO <n>                => Set( _SET_TYPEAHEAD, <n> )

#command SET MESSAGE TO ;
      => Set( _SET_MESSAGE, 0 ) ;
       ; Set( _SET_MCENTER, .F. )

#command SET MESSAGE TO <row> [<center: CENTER, CENTRE>] ;
      => Set( _SET_MESSAGE, <row> ) ;
       ; Set( _SET_MCENTER, <.center.> )

#command SET DECIMALS TO                     => Set( _SET_DECIMALS, 0 )
#command SET DECIMALS TO <n>                 => Set( _SET_DECIMALS, <n> )
#command SET EPOCH TO <year>                 => Set( _SET_EPOCH, <year> )

#command SET DEFAULT TO                      => Set( _SET_DEFAULT, "" )
#command SET DEFAULT TO <(path)>             => Set( _SET_DEFAULT, <(path)> )
#command SET PATH TO                         => Set( _SET_PATH, "" )
#command SET PATH TO <*path*>                => Set( _SET_PATH, #<path> )
#command SET PATH TO ( <path> )              => Set( _SET_PATH, <path> )

#command SET CENTURY <x:ON,OFF>              => SetCentury( <(x)> )
#command SET CENTURY ( <x> )                 => SetCentury( <x> )

/* A named date format keeps the SET CENTURY setting */
#command SET DATE FORMAT [TO] <format>       => Set( _SET_DATEFORMAT, <format> )
#command SET DATE [TO] AMERICAN              => Set( _SET_DATEFORMAT, IIF( SetCentury(), "mm/dd/yyyy", "mm/dd/yy" ) )
#command SET DATE [TO] ANSI                  => Set( _SET_DATEFORMAT, IIF( SetCentury(), "yyyy.mm.dd", "yy.mm.dd" ) )
#command SET DATE [TO] BRITISH               => Set( _SET_DATEFORMAT, IIF( SetCentury(), "dd/mm/yyyy", "dd/mm/yy" ) )
#command SET DATE [TO] FRENCH                => Set( _SET_DATEFORMAT, IIF( SetCentury(), "dd/mm/yyyy", "dd/mm/yy" ) )
#command SET DATE [TO] GERMAN                => Set( _SET_DATEFORMAT, IIF( SetCentury(), "dd.mm.yyyy", "dd.mm.yy" ) )
#command SET DATE [TO] ITALIAN               => Set( _SET_DATEFORMAT, IIF( SetCentury(), "dd-mm-yyyy", "dd-mm-yy" ) )
#command SET DATE [TO] JAPAN                 => Set( _SET_DATEFORMAT, IIF( SetCentury(), "yyyy/mm/dd", "yy/mm/dd" ) )
#command SET DATE [TO] USA                   => Set( _SET_DATEFORMAT, IIF( SetCentury(), "mm-dd-yyyy", "mm-dd-yy" ) )

/* Without colors SET COLOR TO puts back the default colors */
#command SET COLOR TO                        => SetColor( "" )
#command SET COLOR TO <*spec*>               => SetColor( #<spec> )
#command SET COLOR TO ( <spec> )             => SetColor( <spec> )
#command SET COLOUR TO                       => SetColor( "" )
#command SET COLOUR TO <*spec*>              => SetColor( #<spec> )
#command SET COLOUR TO ( <spec> )            => SetColor( <spec> )

#command SET CURSOR ON                       => SetCursor( 1 )
#command SET CURSOR OFF                      => SetCursor( 0 )
#command SET CURSOR ( <x> )                  => SetCursor( IIF( <x>, 1, 0 ) )

/* The procedure gets the name of the procedure, the line and the variable, as a SET KEY block does */
#command SET KEY <key> TO                    => SetKey( <key>, NIL )
#command SET KEY <key> TO <proc> ;
      => SetKey( <key>, {| _p, _l, _v | <proc>( _p, _l, _v ) } )

#command SET FORMAT TO                       => ReadFormat( NIL )
#command SET FORMAT TO <proc>                => ReadFormat( {|| <proc>() } )

/* ---------------------------------------------------------------------------------------------
   SET: settings of databases
   --------------------------------------------------------------------------------------------- */

#command SET EXCLUSIVE <x:ON,OFF>            => Set( _SET_EXCLUSIVE, <(x)> )
#command SET EXCLUSIVE ( <x> )               => Set( _SET_EXCLUSIVE, <x> )
#command SET DELETED <x:ON,OFF>              => Set( _SET_DELETED, <(x)> )
#command SET DELETED ( <x> )                 => Set( _SET_DELETED, <x> )
#command SET SOFTSEEK <x:ON,OFF>             => Set( _SET_SOFTSEEK, <(x)> )
#command SET SOFTSEEK ( <x> )                => Set( _SET_SOFTSEEK, <x> )
#command SET UNIQUE <x:ON,OFF>               => Set( _SET_UNIQUE, <(x)> )
#command SET UNIQUE ( <x> )                  => Set( _SET_UNIQUE, <x> )

#command SET FILTER TO                       => dbClearFilter()
#command SET FILTER TO <condition>           => dbSetFilter( <{condition}>, <"condition"> )

#command SET INDEX TO [<(index1)> [, <(indexN)>]] ;
      => ordListClear() ;
      [; ordListAdd( <(index1)> )] ;
      [; ordListAdd( <(indexN)> )]

#command SET INDEX TO <(index1)> [, <(indexN)>] ADDITIVE ;
      => ordListAdd( <(index1)> ) ;
      [; ordListAdd( <(indexN)> )]

#command SET ORDER TO                        => ordSetFocus( 0 )
#command SET ORDER TO <order> [IN <(bag)>]   => ordSetFocus( <order> [, <(bag)>] )
#command SET ORDER TO TAG <(tag)> [IN <(bag)>] ;
      => ordSetFocus( <(tag)> [, <(bag)>] )

#command SET DESCENDING ON                   => ordDescend( , , .T. )
#command SET DESCENDING OFF                  => ordDescend( , , .F. )
#command SET DESCENDING ( <x> )              => ordDescend( , , <x> )

/* SCOPE is the beginning of SCOPETOP and SCOPEBOTTOM, so its rules stand after them */
#command SET SCOPETOP TO [<value>]           => ordScope( 0, <value> )
#command SET SCOPEBOTTOM TO [<value>]        => ordScope( 1, <value> )
#command SET SCOPE TO ;
      => ordScope( 0, NIL ) ;
       ; ordScope( 1, NIL )

#command SET SCOPE TO <top> ;
      => ordScope( 0, <top> ) ;
       ; ordScope( 1, <top> )

#command SET SCOPE TO <top>, <bottom> ;
      => ordScope( 0, <top> ) ;
       ; ordScope( 1, <bottom> )

#command SET RELATION TO                     => dbClearRelation()
#command SET RELATION TO <key1> INTO <(alias1)> [, [TO] <keyN> INTO <(aliasN)>] ;
      => dbClearRelation() ;
       ; dbSetRelation( <(alias1)>, <{key1}>, <"key1"> ) ;
      [; dbSetRelation( <(aliasN)>, <{keyN}>, <"keyN"> )]

#command SET RELATION TO <key1> INTO <(alias1)> [, [TO] <keyN> INTO <(aliasN)>] ADDITIVE ;
      => dbSetRelation( <(alias1)>, <{key1}>, <"key1"> ) ;
      [; dbSetRelation( <(aliasN)>, <{keyN}>, <"keyN"> )]

/* ---------------------------------------------------------------------------------------------
   Databases
   --------------------------------------------------------------------------------------------- */

/* Without EXCLUSIVE and SHARED the file is opened as SET EXCLUSIVE says */
#command USE                                 => dbCloseArea()
#command USE <(db)> [INDEX <(index1)> [, <(indexN)>]] [ALIAS <alias>] [<exclusive: EXCLUSIVE>] ;
            [<shared: SHARED>] [<new: NEW>] [<readonly: READONLY>] [VIA <driver>] ;
      => dbUseArea( <.new.>, <driver>, <(db)>, <(alias)>, ;
                    IIF( <.shared.> .OR. <.exclusive.>, ! <.exclusive.>, NIL ), <.readonly.> ) ;
      [; dbSetIndex( <(index1)> )] ;
      [; dbSetIndex( <(indexN)> )]

#command SKIP                                => dbSkip()
#command SKIP <n>                            => dbSkip( <n> )
#command SKIP ALIAS <alias>                  => <alias>->( dbSkip() )
#command SKIP <n> ALIAS <alias>              => <alias>->( dbSkip( <n> ) )

#command GO <record>                         => dbGoto( <record> )
#command GOTO <record>                       => dbGoto( <record> )
#command GO TOP                              => dbGoTop()
#command GOTO TOP                            => dbGoTop()
#command GO BOTTOM                           => dbGoBottom()
#command GOTO BOTTOM                         => dbGoBottom()

/* Without SOFTSEEK the search works as SET SOFTSEEK says */
#command SEEK <key> [<soft: SOFTSEEK>] [<last: LAST>] ;
      => dbSeek( <key>, [ <.soft.> ], [ <.last.> ] )

/* The scope starts at the current record, so ordCondSet() gets no start record */
#command INDEX ON <key> [TAG <(tag)>] [TO <(bag)>] [FOR <for>] [<all: ALL>] [WHILE <while>] ;
            [NEXT <next>] [RECORD <record>] [<rest: REST>] [EVAL <eval>] [EVERY <every>] ;
            [<unique: UNIQUE>] [<ascending: ASCENDING>] [<descending: DESCENDING>] ;
            [<current: USECURRENT>] [<additive: ADDITIVE>] [<custom: CUSTOM>] [<noopt: NOOPTIMIZE>] ;
      => ordCondSet( <"for">, <{for}>, [ <.all.> ], <{while}>, <{eval}>, <every>, , <next>, <record>, ;
                     [ <.rest.> ], [ <.descending.> ], , [ <.additive.> ], [ <.current.> ], ;
                     [ <.custom.> ], [ <.noopt.> ], <"while"> ) ;
       ; ordCreate( <(bag)>, <(tag)>, <"key">, <{key}>, [ <.unique.> ] )

#command REINDEX                             => ordListRebuild()

#command DELETE TAG <(tag1)> [IN <(bag1)>] [, <(tagN)> [IN <(bagN)>]] ;
      => ordDestroy( <(tag1)>, <(bag1)> ) ;
      [; ordDestroy( <(tagN)>, <(bagN)> )]

/* A number is passed as text: dbSelectArea() takes "2" as the work area 2 */
#command SELECT <(area)>                     => dbSelectArea( <(area)> )
#command SELECT <f>( [<list,...>] )          => dbSelectArea( <f>( <list> ) )

#command CLOSE                               => dbCloseArea()
#command CLOSE <alias>                       => <alias>->( dbCloseArea() )
#command CLOSE DATABASES                     => dbCloseAll()
#command CLOSE INDEXES                       => dbClearIndex()
#command CLOSE FORMAT                        => ReadFormat( NIL )
#command CLOSE ALL ;
      => dbCloseAll() ;
       ; ReadFormat( NIL )

#command COMMIT                              => dbCommitAll()
#command UNLOCK                              => dbUnlock()
#command UNLOCK ALL                          => dbUnlockAll()
#command PACK                                => dbPack()
#command ZAP                                 => dbZap()
#command FIND <(text)>                       => dbSeek( <(text)> )

/* ---------------------------------------------------------------------------------------------
   Databases: commands with a scope
   --------------------------------------------------------------------------------------------- */

/* The scope is FOR, WHILE, NEXT, RECORD and REST. Without WHILE, NEXT, RECORD and REST it starts at
   the first record, so the word ALL changes nothing and is only accepted */
#command LOCATE [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] [<rest: REST>] [ALL] ;
      => DbLocate( <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command CONTINUE                            => DbContinue()

#command COUNT TO <var> [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] ;
            [<rest: REST>] [ALL] ;
      => <var> := DbCount( <{for}>, <{while}>, <next>, <record>, <.rest.> )

/* Many sums are counted in one pass through the records */
#command SUM <x1> [, <xN>] TO <v1> [, <vN>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] ;
      => <v1> := [ <vN> := ] 0 ;
       ; dbEval( {|| <v1> += <x1> [, <vN> += <xN>] }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command SUM <x1> TO <v1> [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] ;
            [<rest: REST>] [ALL] ;
      => <v1> := DbSum( <{x1}>, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command AVERAGE <x1> TO <v1> [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] ;
            [<rest: REST>] [ALL] ;
      => <v1> := DbAverage( <{x1}>, <{for}>, <{while}>, <next>, <record>, <.rest.> )

/* Without a scope the command works on the current record only */
#command DELETE [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] [<rest: REST>] [ALL] ;
      => dbEval( {|| dbDelete() }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command DELETE                              => dbDelete()

#command RECALL [FOR <for>] [WHILE <while>] [NEXT <next>] [RECORD <record>] [<rest: REST>] [ALL] ;
      => dbEval( {|| dbRecall() }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command RECALL                              => dbRecall()

/* The fields belong to the current work area */
#command REPLACE <f1> WITH <x1> [, <fN> WITH <xN>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] ;
      => dbEval( {|| _FIELD-><f1> := <x1> [, _FIELD-><fN> := <xN>] }, ;
                 <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command REPLACE <f1> WITH <x1> [, <fN> WITH <xN>] ;
      => _FIELD-><f1> := <x1> ;
      [; _FIELD-><fN> := <xN>]

#command UPDATE FROM <(alias)> ON <key> [<random: RANDOM>] ;
            REPLACE <f1> WITH <x1> [, <fN> WITH <xN>] ;
      => DbUpdate( <(alias)>, <{key}>, <.random.>, {|| _FIELD-><f1> := <x1> [, _FIELD-><fN> := <xN>] } )

/* Without a scope DISPLAY shows the current record and LIST shows all records. With TO PRINTER the
   lines go to the printer too */
#command DISPLAY [<list,...>] [<off: OFF>] [<print: TO PRINTER>] [TO FILE <(file)>] [FOR <for>] ;
            [WHILE <while>] [NEXT <next>] [RECORD <record>] [<rest: REST>] [<all: ALL>] ;
      => __dbList( <.off.>, { <{list}> }, <.all.>, <{for}>, <{while}>, <next>, <record>, <.rest.>, ;
                   <.print.>, <(file)> )

#command LIST [<list,...>] [<off: OFF>] [<print: TO PRINTER>] [TO FILE <(file)>] [FOR <for>] ;
            [WHILE <while>] [NEXT <next>] [RECORD <record>] [<rest: REST>] [ALL] ;
      => __dbList( <.off.>, { <{list}> }, .T., <{for}>, <{while}>, <next>, <record>, <.rest.>, ;
                   <.print.>, <(file)> )

/* ---------------------------------------------------------------------------------------------
   Databases: other files
   --------------------------------------------------------------------------------------------- */

#command APPEND BLANK                        => dbAppend()

/* A text file: SDF has fields of fixed width, DELIMITED has fields divided by commas. The rule with
   SDF or DELIMITED is tried when the rule without these words does not match */
#command APPEND FROM <(file)> [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [SDF] ;
      => DbSDF( .F., <(file)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command APPEND FROM <(file)> [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [DELIMITED [WITH <(delimiter)>]] ;
      => DbDelim( .F., <(file)>, <(delimiter)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, ;
                  <.rest.> )

#command APPEND FROM <(file)> [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [VIA <driver>] ;
      => DbAppendFrom( <(file)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.>, ;
                       <driver> )

#command COPY [TO <(file)>] [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [SDF] ;
      => DbSDF( .T., <(file)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command COPY [TO <(file)>] [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [DELIMITED [WITH <(delimiter)>]] ;
      => DbDelim( .T., <(file)>, <(delimiter)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, ;
                  <.rest.> )

#command COPY [TO <(file)>] [FIELDS <fields,...>] [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] [VIA <driver>] ;
      => DbCopy( <(file)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.>, <driver> )

#command COPY STRUCTURE [TO <(file)>] [FIELDS <fields,...>] ;
      => DbCopyStruct( <(file)>, { <(fields)> } )

#command COPY STRUCTURE EXTENDED TO <(file)> => DbCopyXStruct( <(file)> )

/* The new file has the four fields of an extended structure and stays open */
#command CREATE <(file)> [<new: NEW>] [ALIAS <alias>] [VIA <driver>] ;
      => dbCreate( <(file)>, { { "FIELD_NAME", "C", 32, 0 }, { "FIELD_TYPE", "C", 1, 0 }, ;
                               { "FIELD_LEN", "N", 3, 0 }, { "FIELD_DEC", "N", 3, 0 } }, ;
                   <driver>, <.new.>, <(alias)> )

#command CREATE <(file)> FROM <(from)> [<new: NEW>] [ALIAS <alias>] [VIA <driver>] ;
      => DbCreateFrom( <(file)>, <(from)>, <driver>, <.new.>, <(alias)> )

/* A field name may have the flags /A, /D and /C */
#command SORT TO <(file)> ON <fields,...> [FOR <for>] [WHILE <while>] [NEXT <next>] ;
            [RECORD <record>] [<rest: REST>] [ALL] ;
      => DbSort( <(file)>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command TOTAL ON <key> [FIELDS <fields,...>] [TO <(file)>] [FOR <for>] [WHILE <while>] ;
            [NEXT <next>] [RECORD <record>] [<rest: REST>] [ALL] ;
      => DbTotal( <(file)>, <{key}>, { <(fields)> }, <{for}>, <{while}>, <next>, <record>, <.rest.> )

#command JOIN WITH <(alias)> [TO <(file)>] [FIELDS <fields,...>] [FOR <for>] ;
      => DbJoin( <(alias)>, <(file)>, { <(fields)> }, <{for}> )

/* ---------------------------------------------------------------------------------------------
   Files
   --------------------------------------------------------------------------------------------- */

#command COPY FILE <(source)> TO <(target)>  => FileCopy( <(source)>, <(target)> )
#command ERASE <(file)>                      => FErase( <(file)> )
#command DELETE FILE <(file)>                => FErase( <(file)> )
#command RENAME <(old)> TO <(new)>           => FRename( <(old)>, <(new)> )

/* With TO PRINTER the text goes to the printer too, TO FILE makes a copy of the file */
#command TYPE <(file)> [<print: TO PRINTER>] [TO FILE <(target)>] ;
      => __TypeFile( <(file)>, <.print.>, <(target)> )

/* Without a mask DIR lists the database files */
#command DIR                                 => __Dir()
#command DIR <(mask)>                        => __Dir( <(mask)> )

/* ---------------------------------------------------------------------------------------------
   Program
   --------------------------------------------------------------------------------------------- */

#command QUIT                                => Quit()
#command CANCEL                              => Quit()

/* The text after RUN goes to the system as it stands. A text in ( ) is an expression */
#command RUN <*cmd*>                         => __Run( #<cmd> )
#command RUN ( <cmd> )                       => __Run( <cmd> )
#command ! <*cmd*>                           => RUN <cmd>

/* An assignment to a variable of the name run is not a command */
#command RUN := <value>                      => ( run := <value> )

#command STORE <value> TO <var1> [, <varN>]  => <var1> := [ <varN> := ] <value>

/* ---------------------------------------------------------------------------------------------
   Output and printer
   --------------------------------------------------------------------------------------------- */

/* The text of ? and ?? goes to the screen, to the file of SET ALTERNATE TO and to the printer, each of
   them is switched on and off on its own */
#command SET CONSOLE <x:ON,OFF>              => Set( _SET_CONSOLE, <(x)> )
#command SET CONSOLE ( <x> )                 => Set( _SET_CONSOLE, <x> )

#command SET ALTERNATE <x:ON,OFF>            => Set( _SET_ALTERNATE, <(x)> )
#command SET ALTERNATE ( <x> )               => Set( _SET_ALTERNATE, <x> )
#command SET ALTERNATE TO                    => Set( _SET_ALTFILE, "" )

#command SET ALTERNATE TO <(file)> [<add: ADDITIVE>] ;
      => Set( _SET_ALTFILE, <(file)>, <.add.> )

#command CLOSE ALTERNATE                     => Set( _SET_ALTFILE, "" )

#command SET PRINTER <x:ON,OFF>              => Set( _SET_PRINTER, <(x)> )
#command SET PRINTER ( <x> )                 => Set( _SET_PRINTER, <x> )

/* Without a name the printer port of the system is used */
#command SET PRINTER TO                      => Set( _SET_PRINTFILE, "" )

#command SET PRINTER TO <(file)> [<add: ADDITIVE>] ;
      => Set( _SET_PRINTFILE, <(file)>, <.add.> )

/* The place that @ SAY writes to */
#command SET DEVICE TO SCREEN                => Set( _SET_DEVICE, "SCREEN" )
#command SET DEVICE TO PRINTER               => Set( _SET_DEVICE, "PRINTER" )

#command SET MARGIN TO                       => Set( _SET_MARGIN, 0 )
#command SET MARGIN TO <n>                   => Set( _SET_MARGIN, <n> )

#command EJECT                               => __Eject()

#endif /* STD_CH */
