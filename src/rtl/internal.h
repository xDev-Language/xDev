/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: internal.h
 *
 */

#ifndef INTERNAL_H
#define INTERNAL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* ---------------------------------------------------------------------------------------------
   Types
   --------------------------------------------------------------------------------------------- */

typedef struct ITEM ITEM;
typedef struct ARG ARG;
typedef struct BOX BOX;
typedef struct CALL_CTX CALL_CTX;
typedef struct ERROR_DEF ERROR_DEF;
typedef struct ERROR_INFO ERROR_INFO;
typedef struct GC_FUNCS GC_FUNCS;
typedef struct STRUCT_TYPE STRUCT_TYPE;

typedef struct
{
   char *data;
   size_t len;
} ITEM_TEXT;

typedef uint32_t ITEMTYPE;

/* ---------------------------------------------------------------------------------------------
   Constants
   --------------------------------------------------------------------------------------------- */

/* The types of ITEM */
enum
{
   IT_NIL = 0x00000,
   IT_ARRAY = 0x00002,
   IT_BLOCK = 0x00004,
   IT_BYREF = 0x00008,
   IT_DATE = 0x00010,
   IT_DOUBLE = 0x00040,
   IT_INTEGER = 0x00400,
   IT_LOGICAL = 0x00800,
   IT_UINT64 = 0x01000,
   IT_POINTER = 0x08000,
   IT_STRING = 0x20000,
   IT_HASH = 0x40000,
   IT_STRUCT = 0x80000,
   IT_GCFLAG = 0x100000,
   IT_GCPOINTER = IT_POINTER | IT_GCFLAG
};

/* The answer of an error handler */
typedef enum
{
   ERROR_SUBSTITUTE,
   ERROR_PROPAGATE,
   ERROR_DEFAULT
} ERROR_ACTION;

/* The flags of a hash */
enum
{
   HASH_CASEMATCH = 0x0001,
   HASH_AUTOADD = 0x0002
};

/* The modes of HMerge() and HCopy(), the same numbers as HASH_* in hash.ch */
enum
{
   HASH_UNION = 0,
   HASH_INTERSECT = 1,
   HASH_DIFFERENCE = 2,
   HASH_REMOVE = 3
};

/* The instance variables of the Error class, error.c */
enum
{
   ERR_ARGS = 1,
   ERR_CANDEFAULT,
   ERR_CANRETRY,
   ERR_CANSUBSTITUTE,
   ERR_CARGO,
   ERR_DESCRIPTION,
   ERR_FILENAME,
   ERR_GENCODE,
   ERR_OPERATION,
   ERR_OSCODE,
   ERR_SEVERITY,
   ERR_SUBCODE,
   ERR_SUBSYSTEM,
   ERR_TRIES
};

#define MATH_PI 3.14159265358979323846

/* A text as an array of character codes: the code point, or UCODE_BYTE + the byte for a broken byte */
#define UCODE_BYTE 0x110000

/* ---------------------------------------------------------------------------------------------
   Callbacks
   --------------------------------------------------------------------------------------------- */

typedef ERROR_ACTION ( *ERROR_HANDLER )( const ERROR_INFO *, ITEM *substitute );

typedef void ( *FUNCPTR )( CALL_CTX *ctx );
typedef void ( *BLOCKFUNC )( CALL_CTX *ctx, ITEM *const *env );
typedef void ( *GARBAGE_FUNC_PTR )( void *cargo );

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

/* A value of xDev */
struct ITEM
{
   ITEMTYPE type;
   union
   {
      int logical;
      int64_t integer;
      uint64_t unsignedInteger;
      double dbl;
      ITEM_TEXT string;
      void *array;
      void *block;
      void *pointer;
      void *structure;
   } u;
};

/* An argument of a call */
struct ARG
{
   const ITEM *value;
   int byReference;
};

/* A variable shared by reference or captured by a block, native fields hold a C value of a DLL call */
struct BOX
{
   ITEM item;
   size_t refs;
   ITEM *reference;
   BOX *owner;
   int nativeType;
   uint64_t nativeValue;
   void *nativeStorage;
   BOX *nativeNext;
};

/* The context of a call: the arguments, the result and the object of a method */
struct CALL_CTX
{
   const ARG *args;
   int32_t argc;
   ITEM *result;
   ITEM *self;
   const void *methodContext;
};

/* The fixed description of a runtime error */
struct ERROR_DEF
{
   int severity, genCode, subCode, canSubstitute;
   const char *subSystem, *description, *operation;
};

/* One frame of the call trace, location and line are those of the call the function makes now */
typedef struct TRACE
{
   struct TRACE *prev;
   const char *location;
   const char *function;
   int32_t line;
} TRACE;

/* The frames of the call trace an error keeps for its report */
#define ERROR_TRACE_MAX 32

/* A runtime error */
struct ERROR_INFO
{
   const ERROR_DEF *definition;
   const char *location;
   const char *function;
   const char *traceFunctions[ERROR_TRACE_MAX];
   const char *traceLocations[ERROR_TRACE_MAX];
   int traceCount;
   ITEM arguments[2];
   int argumentCount;
   int canDefault;
   int recoveryFailure, handlerFailed;
   ITEM object; /* the Error object of Throw(), NIL for an error of the runtime */
};

/* The functions of a garbage collected block */
struct GC_FUNCS
{
   GARBAGE_FUNC_PTR release;
   GARBAGE_FUNC_PTR mark;
};

/* The layout of a STRUCT type, made by the compiler: the size of the fields and the offsets of the STRING and
   ITEM fields, also of the fields of nested STRUCTs */
struct STRUCT_TYPE
{
   const char *name;
   size_t size;
   const size_t *strings;
   size_t stringCount;
   const size_t *items;
   size_t itemCount;
};

/* The statistics of xstats() */
typedef struct
{
   size_t currentBytes;
   size_t currentBlocks;
   size_t peakBytes;
   size_t peakBlocks;
   size_t totalAllocations;
   size_t totalReallocations;
} MEMORY_STATS;

/* A file put into the executable by xdev, its name is the file name without the extension */
typedef struct
{
   const char *name;
   const unsigned char *data;
   size_t size;
} RESOURCE;

/* MD5 (RFC 1321): md5Init(), md5Update() for every part of the data, then md5Final() */
typedef struct
{
   uint32_t state[4];
   uint64_t length;
   unsigned char buffer[64];
} MD5_STATE;

/* One token of a text */
typedef struct
{
   size_t start;
   size_t length;
} TOKEN_SPAN;

/* One UTF-8 character of an argument, such as a fill character */
typedef struct
{
   char bytes[4];
   size_t size;
} UTF8_CHAR;

/* ---------------------------------------------------------------------------------------------
   Calls, modules and the call trace
   --------------------------------------------------------------------------------------------- */

void traceEnter( TRACE *frame, const char *function );
void traceLeave( TRACE *frame );
void procName( CALL_CTX *ctx );
void procLine( CALL_CTX *ctx );

void callCleanup( FUNCPTR function, CALL_CTX *ctx );
void callCatch( FUNCPTR function, CALL_CTX *ctx );
void callbackEnterDll( void );
void callbackLeaveDll( void );
int callbackInvoke( FUNCPTR function, ITEM *result, int32_t argc, const ARG *args );
void callbackPutString( ITEM *item, const char *value );
void callbackRaisePending( void );
void gcCleanup( GARBAGE_FUNC_PTR function, void *cargo );
void gcCatch( GARBAGE_FUNC_PTR function, void *cargo );
void moduleRegister( FUNCPTR statics, FUNCPTR init, FUNCPTR exit, FUNCPTR clear );
void commandArgsInit( int32_t argc, const char *const *argv );
void commandArgCount( CALL_CTX *ctx );
void commandArgValue( CALL_CTX *ctx, int64_t position );
void modulesInit( int32_t argc, const ARG *args );
void modulesExit( void );
void modulesClear( void );
void moduleLoad( CALL_CTX *ctx );
void moduleCall( CALL_CTX *ctx );
void moduleUnload( CALL_CTX *ctx );
int runtimeInit( void );
void runtimeExit( void );

/* ---------------------------------------------------------------------------------------------
   System, random numbers and math
   --------------------------------------------------------------------------------------------- */

/* System: the operating system behind Tone(), Memory(), NetName() and IsPrinter() */
void sysTone( double frequency, double ticks );
void sysSleep( double seconds );
double sysCpuTime( int which );
uint64_t sysMemoryAvail( void );
char *sysNetName( void );
char *sysUserName( void );
int sysPrinterReady( const char *port );

/* Random numbers: Random(), RandomInt() and RandomSeed(), seeded from the clock on first use */
void randomSeed( uint64_t seed );
void randomSeedTime( void );
uint64_t randomEntropy( void );
double randomDouble( void );
int64_t randomInt( int64_t min, int64_t max );

/* Math: the shared part of Cos(), Floor(), DToR(), BitRotate() and the other numeric functions */
void mathRetnd( CALL_CTX *ctx, double value, const char *operation );
uint64_t mathRotateLeft( uint64_t value, int bits, int64_t count );
uint64_t mathMirror( uint64_t value, int bits );
double mathRoundTo( double value, int decimals );
int mathDisplayLength( const ITEM *value );

/* Math: the bodies of Abs(), Str(), Val() and the other numeric functions of the API */
void mathAbs( CALL_CTX *ctx );
void mathBitShift( CALL_CTX *ctx );
void mathInt( CALL_CTX *ctx );
void mathMax( CALL_CTX *ctx );
void mathMin( CALL_CTX *ctx );
void mathMod( CALL_CTX *ctx );
void mathRandomInt( CALL_CTX *ctx );
void mathRound( CALL_CTX *ctx );
void mathStr( CALL_CTX *ctx );
void mathStrZero( CALL_CTX *ctx );
void mathVal( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Memory
   --------------------------------------------------------------------------------------------- */

/* xalloc() returns NULL on failure, xgrab() and its variants abort on failure.
   Zero-length allocations return a valid releasable block. Array variants reject
   multiplication overflow. Only pointers from this family may be resized or released. */
void *xalloc( size_t bytes );
void *xallocArray( size_t count, size_t itemSize );
void xfree( void *area );
void *xgrab( size_t bytes );
void *xgrabArray( size_t count, size_t itemSize );
void *xgrabz( size_t bytes );
void *xgrabzArray( size_t count, size_t itemSize );
void *xmemdup( const void *source, size_t bytes );

/* A zero size releases area and returns NULL, a NULL area allocates a new block. */
void *xrealloc( void *area, size_t bytes );
void *xreallocArray( void *area, size_t count, size_t itemSize );
void *xreallocz( void *area, size_t bytes );

/* Shared blocks: xretain() adds an owner, xrelease() drops one and frees the block with
   the last owner. A shared block cannot be resized or released by xfree(). */
size_t xrefs( const void *area );
void xrelease( void *area );
void *xretain( void *area );
size_t xsize( const void *area );
void xstats( MEMORY_STATS *stats );

/* Garbage collector */
void *gcAllocate( size_t size, const GC_FUNCS *functions );
void gcFree( void *cargo );
void *gcLock( void *cargo );
void *gcUnlock( void *cargo );
void gcCollect( void );
void gcSuspend( void );
void gcResume( void );
void gcCollectClasses( void );
int gcIsDeadBlock( const ITEM *item );
int gcIsBusy( void );
int gcHasObjects( void );
void gcMark( void *cargo );
void gcMarkItem( const ITEM *item );
void gcDummyMark( void *cargo );
int gcBeginDestructor( const ITEM *object );
void gcEndDestructor( const ITEM *object );

/* ---------------------------------------------------------------------------------------------
   Files
   --------------------------------------------------------------------------------------------- */

/* The bodies of the file functions of the API */
void fsADirCall( CALL_CTX *ctx );
void fsBase64DecodeFileCall( CALL_CTX *ctx );
void fsBase64EncodeFileCall( CALL_CTX *ctx );
void fsCurDirCall( CALL_CTX *ctx );
void fsCurDriveCall( CALL_CTX *ctx );
void fsCwdCall( CALL_CTX *ctx );
void fsDefPathCall( CALL_CTX *ctx );
void fsDirExistsCall( CALL_CTX *ctx );
void fsDiskChangeCall( CALL_CTX *ctx );
void fsDiskNameCall( CALL_CTX *ctx );
void fsDiskSpaceCall( CALL_CTX *ctx );
void fsDiskUsedCall( CALL_CTX *ctx );
void fileConfigCall( CALL_CTX *ctx );
void fileCopyExCall( CALL_CTX *ctx );
void fileExistsCall( CALL_CTX *ctx );
void fileIsLocalCall( CALL_CTX *ctx );
void fileLinkReadCall( CALL_CTX *ctx );
void fileLoadCall( CALL_CTX *ctx );
void fileNameExistsCall( CALL_CTX *ctx );
void fileOpenCall( CALL_CTX *ctx );
void fileReadCall( CALL_CTX *ctx );
void fileReadAtCall( CALL_CTX *ctx );
void fileReadLenCall( CALL_CTX *ctx );
void fileTempCall( CALL_CTX *ctx );
void fileTimeGetCall( CALL_CTX *ctx );
void fileWriteCall( CALL_CTX *ctx );
void fileWriteAtCall( CALL_CTX *ctx );
void fsFNameSplitCall( CALL_CTX *ctx );
void fsFReadCall( CALL_CTX *ctx );
void fsFReadStrCall( CALL_CTX *ctx );
void fsFWriteCall( CALL_CTX *ctx );
void fsIsDiskCall( CALL_CTX *ctx );
void fsMD5FileCall( CALL_CTX *ctx );
void fsMemoReadCall( CALL_CTX *ctx );
void fsMemoWritCall( CALL_CTX *ctx );
void fsCopyCommandCall( CALL_CTX *ctx );
void fsTypeCommandCall( CALL_CTX *ctx );
void fsCommitCall( CALL_CTX *ctx );
void fsTempCreateCall( CALL_CTX *ctx );
void fsNameMergeCall( CALL_CTX *ctx );
void fsReadLineCall( CALL_CTX *ctx );
void fsCountCall( CALL_CTX *ctx, int mode );
void fsParseLineCall( CALL_CTX *ctx );
void fsStatsCall( CALL_CTX *ctx );
void fsUuCall( CALL_CTX *ctx, int decode );
void ArrayReverseScanCall( CALL_CTX *ctx );
void strDelete( CALL_CTX *ctx );
uint32_t textCheckSum( const char *text, size_t length, int crc );
char *uuEncode( const char *data, size_t length, size_t *resultLength );
char *uuDecode( const char *data, size_t length, size_t *resultLength );
void uuResult( CALL_CTX *ctx, int decode );
void fileAreasExit( void );
void fileTextCall( CALL_CTX *ctx, int operation );
void fileHandleEofCall( CALL_CTX *ctx );
void fileParseCall( CALL_CTX *ctx );
void fileReadIniCall( CALL_CTX *ctx );
void fileWriteIniCall( CALL_CTX *ctx );
void fileIniCommentsCall( CALL_CTX *ctx );
void textReadLineCall( CALL_CTX *ctx );

/* Operating system files and directories */
int64_t fsOpen( const char *path, int mode );
int64_t fsCreate( const char *path, int attr );
int fsClose( int64_t handle );
int fsCurDrv( void );
int fsChDrv( int drive );
int64_t fsDiskSpace( int drive );
int fsError( void );
void fsSetError( int error );
size_t fsRead( int64_t handle, void *buffer, size_t count );
size_t fsWrite( int64_t handle, const void *buffer, size_t count );
int64_t fsSeek( int64_t handle, int64_t offset, int mode );
int fsDelete( const char *path );
char *fsCurDir( int drive );
int fsDirChange( const char *path );
int fsDirMake( const char *path );
int fsDirBuild( const char *path );
int fsDirUnbuild( const char *path );
int fsDirRemove( const char *path );
int64_t fsDirSpace( const char *path, int type );
int fsRename( const char *source, const char *target );
int fsLink( const char *source, const char *target );
int fsLinkSym( const char *target, const char *name, int isDir );
int fsExists( const char *path, int *isFile, int *isDir );

/* File objects of FileOpen() */
extern const GC_FUNCS fileGC;

void *fileOpen( const char *path, int mode );
void *fileCreate( const char *path, int attr );
int fileClose( const ITEM *item );
int64_t fileRead( const ITEM *item, void *buffer, size_t count, int64_t timeout );
int64_t fileReadAt( const ITEM *item, void *buffer, size_t count, int64_t offset );
int64_t fileWrite( const ITEM *item, const void *buffer, size_t count, int64_t timeout );
int64_t fileWriteAt( const ITEM *item, const void *buffer, size_t count, int64_t offset );
int64_t fileSeek( const ITEM *item, int64_t offset, int mode );
int64_t fileHandle( const ITEM *item );
int fileTrunc( const ITEM *item, int64_t offset );
int64_t fileSize( const ITEM *item, int dirEntry );
int fileEof( const ITEM *item );
int fileCommit( const ITEM *item );
int fileLock( const ITEM *item, int64_t start, int64_t length, int type, int unlock );
char *fileLoad( const char *path, size_t limit, size_t *length );

/* Files put into the executable */
void resourcesRegister( const RESOURCE *resources );
const unsigned char *resourceFind( const char *name, size_t *length );

/* Files: FileStr(), StrFile(), FileDate(), SetFDaTi(), FileDelete(), FileValid(), TrueName()... */
int fileSave( const char *path, const char *buffer, size_t length );
int fileRename( const char *source, const char *target );
int fileCopy( const char *source, const char *target );
int fileCopyEx( CALL_CTX *ctx, const char *source, const char *target, size_t size, int keepTime,
                const ITEM *block );
int fileMove( const char *source, const char *target );
char *fsLinkRead( const char *path );
int64_t fileLockTest( const ITEM *item, int64_t start, int64_t length, int type );
void *fileTemp( char **name, const char *dir, const char *prefix, const char *ext, int attr );
void fileDirectory( ITEM *result, const char *spec, const char *attr );
void fileDirectoryRecurse( ITEM *result, const char *spec, const char *attr );
int fsDirRemoveAll( const char *path );
void fsNameSplit( const char *text, size_t length, size_t *pathLength, size_t *nameLength );
int fsTimeGet( const char *path, int64_t *timeMs );
int fsTimeSet( const char *path, int64_t timeMs );
int fsAttrGet( const char *path, uint32_t *attr );
int fsErrorCode( void );
char *fsReadPart( const char *path, int64_t offset, int64_t count, size_t *length );
int64_t fsWritePart( const char *path, const char *data, size_t length, int useExisting, int64_t offset,
                     int truncate );
int fsTimeLocal( int64_t timeMs, long *julian, int *seconds );
int fsTimeText( int64_t timeMs, char *buffer, size_t size );
int fsTimeLocalGet( const char *path, long *julian, int *seconds );
int fsTimeLocalSet( const char *path, long julian, int seconds );
char *fsTrueName( const char *path );
char *fsExeName( void );
char *fsCurDirFull( int drive );
const char *fsDiskPath( const char *text, char drive[4] );
int fsAttrSet( const char *path, uint32_t attr );

/* ---------------------------------------------------------------------------------------------
   Strings
   --------------------------------------------------------------------------------------------- */

const char *eol( void );
const char *eolDetect( const char *text, size_t length );
uint16_t u16Ctrl( uint16_t character );
size_t utf8CharSize( uint32_t codepoint );
size_t utf8Encode( char *destination, uint32_t codepoint );

/* Decode one scalar and advance offset. Invalid input produces U+FFFD and returns zero. */
int utf8Decode( const char *source, size_t length, size_t *offset, uint32_t *codepoint );
int utf8Validate( const char *source, size_t length );
uint32_t transformUpper( uint32_t codepoint );
uint32_t utf8LowerChar( uint32_t codepoint );
size_t utf8Case( char *destination, const char *source, size_t length, int upper );
int utf8IsAlpha( const char *text, size_t length );
int utf8IsAlnum( const char *text, size_t length );
int utf8IsUpper( const char *text, size_t length );
int utf8IsLower( const char *text, size_t length );
void utf8Asc( CALL_CTX *ctx, const char *text, size_t length );
void utf8Peek( CALL_CTX *ctx, const char *text, size_t length, double position );
void utf8Poke( CALL_CTX *ctx, const char *text, size_t length, double position, double number );
size_t utf8Length( const char *source, size_t length );
size_t utf8Offset( const char *source, size_t length, size_t count );
void utf8SubStr( CALL_CTX *ctx, const char *text, size_t length, int64_t start, int hasCount, int64_t count );
void utf8Left( CALL_CTX *ctx, const char *text, size_t length, int64_t count );
void utf8Right( CALL_CTX *ctx, const char *text, size_t length, int64_t count );
void utf8Pad( CALL_CTX *ctx, const char *text, size_t length, int64_t width, const char *fill, size_t fillLength,
              int leftPad, int rightPad, const char *operation );
int64_t utf8At( const char *search, size_t searchLength, const char *text, size_t length, int64_t start,
                int hasStart, int64_t end, int hasEnd );
void utf8RAt( CALL_CTX *ctx, const char *search, size_t searchLength, const char *text, size_t length,
              int64_t start, int hasStart, int64_t end, int hasEnd );
void utf8Stuff( CALL_CTX *ctx, const char *text, size_t length, int64_t start, int64_t remove,
                const char *insert, size_t insertLength );
uint32_t binUInt32( const char *text, size_t length );
double binFloat32( const char *text, size_t length );
double binFloat64( const char *text, size_t length );
void binRetUInt16( CALL_CTX *ctx, uint16_t value );
void binRetUInt32( CALL_CTX *ctx, uint32_t value );
void binRetFloat32( CALL_CTX *ctx, double value );
void binRetFloat64( CALL_CTX *ctx, double value );

/* Convert to terminal cells, non-BMP scalars become U+FFFD. */
size_t utf8ToU16( const char *source, size_t length, uint16_t *destination, size_t capacity );

/* Hex and Base64, the results are allocated by xgrab() and end with a zero byte. */
char *hexEncode( const char *data, size_t length, const char *separator, size_t separatorLength,
                 size_t *resultLength );
char *hexDecode( const char *text, size_t length, size_t *resultLength );
void hexToNum( CALL_CTX *ctx );
int hexNumber( const char *text, size_t length, uint64_t *result );
void numBit( CALL_CTX *ctx, int set );
void numByte( CALL_CTX *ctx, int high );
void numIsBit( CALL_CTX *ctx );
void numLogic( CALL_CTX *ctx, char operation );
void numMirror( CALL_CTX *ctx, int argument, int bits, int64_t maximum );
void numNot( CALL_CTX *ctx );
void numRol( CALL_CTX *ctx );
void numSigned( CALL_CTX *ctx );
void numUnsigned( CALL_CTX *ctx );
void stringByte( CALL_CTX *ctx, int write );
char *numToHex( uint64_t value, int width, size_t *resultLength );
char *valToCStr( const ITEM *item, size_t *length );
char *valToPrgExp( const ITEM *item, size_t *length );
char *base64Encode( const char *data, size_t length, size_t *resultLength );
char *base64Decode( const char *text, size_t length, size_t *resultLength );

/* MD5 */
void md5Init( MD5_STATE *md5 );
void md5Update( MD5_STATE *md5, const void *data, size_t length );
void md5Final( MD5_STATE *md5, char hex[33] );

/* CharSort(), RangeRem() and RangeRepl() */
void charSort( uint32_t *result, const uint32_t *text, size_t skip, size_t count, size_t element, size_t compare,
               size_t offset, int descending );
uint32_t rangeBound( CALL_CTX *ctx, int n );
int rangeHas( uint32_t first, uint32_t last, uint32_t c );

/* ---------------------------------------------------------------------------------------------
   Tokens: Token() and its family, and the incremental tokenizer of TokenInit() and TokenNext()
   --------------------------------------------------------------------------------------------- */

void tokenDelimiters( const char *list, size_t length, unsigned char isDelimiter[256] );
size_t tokenScan( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                  TOKEN_SPAN *tokens );
TOKEN_SPAN *tokenList( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                       size_t *count );
void tokenCase( char *text, size_t length, const unsigned char isDelimiter[256], size_t skip, int64_t count,
                int upper );
void tokenSepFind( const char *text, size_t length, const unsigned char isDelimiter[256],
                   const TOKEN_SPAN *token );
size_t tokenSep( int after, const char **separator );
char *tokenEnvBuild( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                     size_t *envLength );
int tokenEnvValid( const char *env, size_t length );
char *tokenEnvLoad( CALL_CTX *ctx, int n, size_t *length, int *owned );
void tokenEnvSave( CALL_CTX *ctx, int n, char *env, size_t length, int owned );
void tokenEnvRelease( char *env, int owned );
const char *tokenEnvGlobal( size_t *length );
void tokenEnvSetGlobal( char *env, size_t length );
uint64_t tokenEnvCount( const char *env );
uint64_t tokenEnvNext( const char *env );
void tokenEnvSetNext( char *env, uint64_t next );
const char *tokenEnvToken( const char *env, uint64_t index, size_t *start, size_t *length );

/* ---------------------------------------------------------------------------------------------
   UTF-16 and C strings
   --------------------------------------------------------------------------------------------- */

/* A NULL destination or zero capacity measures the complete converted result. */
size_t utf8ToUtf16( const char *source, size_t length, uint16_t *destination, size_t capacity );
size_t utf16ToUtf8( const uint16_t *source, size_t length, char *destination, size_t capacity );
uint16_t *utf8ToUtf16Alloc( const char *source, size_t length, size_t *resultLength );
char *utf16ToUtf8Alloc( const uint16_t *source, size_t length, size_t *resultLength );
size_t inkeyKeyText( int key, char *text );
int inkeyStartsWith( int key, const char *text, size_t length );
size_t memoNext( const char *text, size_t len, size_t *pos, size_t width, size_t tab, int wrap, char *buffer,
                 size_t *used );
int xstricmp( const char *s1, const char *s2 );
int xstrnicmp( const char *s1, const char *s2, size_t length );
char *xstrupr( char *text );
char *xstrlow( char *text );
char *xstrdup( const char *text );
char *xstrndup( const char *text, size_t length );
char *strduptrim( const char *text );
size_t strlentrim( const char *text );
size_t xstrnlen( const char *text, size_t length );
int strEmpty( const char *text, size_t length );
size_t strAt( const char *sub, size_t subLen, const char *text, size_t textLen );
size_t strRAt( const char *sub, size_t subLen, const char *text, size_t textLen );
size_t strAtI( const char *sub, size_t subLen, const char *text, size_t textLen );
char *xstrncpy( char *dest, const char *source, size_t length );
char *xstrncat( char *dest, const char *source, size_t length );
char *strncpyTrim( char *dest, const char *source, size_t length );
char *strncpyLower( char *dest, const char *source, size_t length );
char *strncpyUpper( char *dest, const char *source, size_t length );
char *strncpyUpperTrim( char *dest, const char *source, size_t length );
const char *strLTrim( const char *text, size_t *length );
size_t strRTrimLen( const char *text, size_t length, int anySpace );

/* ---------------------------------------------------------------------------------------------
   Dates and SET values
   --------------------------------------------------------------------------------------------- */

void dateToday( int *year, int *month, int *day );
long dateEncode( int year, int month, int day );
void dateDecode( long julian, int *year, int *month, int *day );
int dateDOW( int year, int month, int day );
int dateJulianDOW( long julian );
const char *dateCMonth( int month );
const char *dateCDOW( int day );

extern int setExact;
extern int setFixed;
extern int setExclusive;
extern int setDeleted;
extern int setSoftSeek;
extern int setUnique;
extern int setCancel;
extern int setInsert;
extern int setExit;
extern int setConfirm;
extern int setEscape;
extern int setDecimals;
extern int setEpoch;
extern int prnRow;
extern int prnCol;
extern int dispOutAtSetPos;

const char *setPath( const char *path );
int fileFind( const char *spec );
const char *setDefault( const char *path );
char *fileDefName( const char *name );
const char *setDateFormat( const char *format );
int setCentury( int century );
void dateFormat( const char *date, char *buffer, const char *format );
long dateUnformat( const char *text, const char *format );
char *dateToString( long julian, char *date );

/* ---------------------------------------------------------------------------------------------
   Items
   --------------------------------------------------------------------------------------------- */

/* Lifetime and assignment. */
void ItemClear( ITEM *item );
void ItemCopy( ITEM *destination, const ITEM *source );
int ItemAssign( CALL_CTX *ctx, ITEM *destination, const ITEM *source );
ITEM *ItemNew( const ITEM *source );
void ItemRelease( ITEM *item );
void ItemReturn( CALL_CTX *ctx, const ITEM *item );
ITEM *stackSelfItem( CALL_CTX *ctx );

/* Typed scalar values. Put functions allocate an item when item is NULL. */
ITEM *ItemPutL( ITEM *item, int value );
ITEM *ItemPutNI( ITEM *item, int value );
ITEM *ItemPutNInt( ITEM *item, int64_t value );
ITEM *ItemPutND( ITEM *item, double value );
int ItemGetL( const ITEM *item );
int ItemGetNI( const ITEM *item );
int64_t ItemGetNInt( const ITEM *item );
double ItemGetND( const ITEM *item );

/* UTF-8 strings. PutC/PutCL copy, PutCPtr/PutCLPtr take ownership of an xgrab buffer. */
ITEM *ItemPutC( ITEM *item, const char *value );
ITEM *ItemPutCL( ITEM *item, const char *value, size_t length );
ITEM *ItemPutCPtr( ITEM *item, char *value );
ITEM *ItemPutCLPtr( ITEM *item, char *value, size_t length );
ITEM *ItemPutStrUTF8( ITEM *item, const char *value );
const char *ItemGetCPtr( const ITEM *item );
size_t ItemGetCLen( const ITEM *item );
const char *itemGetStrUTF8( const ITEM *item, void **handle, size_t *length );
void xstrfree( void *handle );
void ItemPutStringBuffer( ITEM *item, char *value, size_t length );

/* Raw pointers are non-owning, GC pointers retain managed cargo. */
ITEM *ItemPutPtr( ITEM *item, void *value );
ITEM *ItemPutPtrGC( ITEM *item, void *cargo );
void *ItemGetPtr( const ITEM *item );
void *ItemGetPtrGC( const ITEM *item, const GC_FUNCS *functions );

size_t ItemStringLength( const ITEM *item );
void transform( ITEM *result, const ITEM *value, const char *pic, size_t picLen );
int ItemLogical( const ITEM *value, int *result );

/* ---------------------------------------------------------------------------------------------
   Boxes and blocks
   --------------------------------------------------------------------------------------------- */

BOX *boxNew( void );
void boxRetain( BOX *box );
void boxRelease( BOX *box );
BOX *boxCapture( const ITEM *item );
ITEM *boxItem( BOX *box );
void boxBind( BOX *box, const ITEM *value, int byReference );
void boxLeave( BOX *box );
BOX *boxNativeNew( int type );
void *boxNativeData( BOX *box );
void boxNativeStore( BOX *box, uint64_t value );
void boxNativeBind( BOX *box, const ITEM *value, int byReference );
void boxNativeStorage( BOX *box, void *storage );
void stringStore( ITEM_TEXT *storage, const char *data, size_t length );
int structTextStore( char *field, size_t size, const char *data, size_t length );
size_t structTextLength( const char *field, size_t size );
int stringAppend( ITEM_TEXT *storage, const char *data, size_t length );
void boxNativeStringStore( BOX *box, const char *data, size_t length );
void ItemBlockInto( CALL_CTX *ctx, ITEM *destination, BLOCKFUNC function, ITEM *const *env, int envLen );
void ItemClosureInto( CALL_CTX *ctx, ITEM *destination, BLOCKFUNC function, ITEM *const *env,
                      int envLen );
void evalBlock( CALL_CTX *ctx, ITEM *result, const ITEM *block, int32_t argc, const ARG *args );

/* ---------------------------------------------------------------------------------------------
   Parameters
   --------------------------------------------------------------------------------------------- */

int pcount( CALL_CTX *ctx );

ITEMTYPE parinfo( CALL_CTX *ctx, int n );
size_t parinfa( CALL_CTX *ctx, int n, size_t index );

const ITEM *param( CALL_CTX *ctx, int n, ITEMTYPE type );
const ITEM *paramError( CALL_CTX *ctx, int n );

int extIsInt64( CALL_CTX *ctx, int n );
int extIsNil( CALL_CTX *ctx, int n );
int extIsObject( CALL_CTX *ctx, int n );

const ITEM *paritem( CALL_CTX *ctx, int n );

const char *parc( CALL_CTX *ctx, int n );
const char *parcx( CALL_CTX *ctx, int n );
size_t parclen( CALL_CTX *ctx, int n );
size_t parcsiz( CALL_CTX *ctx, int n );

const char *pards( CALL_CTX *ctx, int n );
char *pardsbuff( CALL_CTX *ctx, char *date, int n );
long pardl( CALL_CTX *ctx, int n );

int parl( CALL_CTX *ctx, int n );
int parldef( CALL_CTX *ctx, int n, int defValue );

double parnd( CALL_CTX *ctx, int n );

int parni( CALL_CTX *ctx, int n );
int parnidef( CALL_CTX *ctx, int n, int defValue );

long parnl( CALL_CTX *ctx, int n );
long parnldef( CALL_CTX *ctx, int n, long defValue );

long long parnll( CALL_CTX *ctx, int n );

ptrdiff_t parns( CALL_CTX *ctx, int n );
ptrdiff_t parnsdef( CALL_CTX *ctx, int n, ptrdiff_t defValue );

int64_t parnint( CALL_CTX *ctx, int n );
uint64_t paruint64( CALL_CTX *ctx, int n );
int64_t parnintdef( CALL_CTX *ctx, int n, int64_t defValue );

void *parptr( CALL_CTX *ctx, int n );

/* ---------------------------------------------------------------------------------------------
   Return values
   --------------------------------------------------------------------------------------------- */

void consoleOut( CALL_CTX *ctx, int newLine, int stream );
void consolePrint( CALL_CTX *ctx );
int printerDevice( void );
void printerPosCall( CALL_CTX *ctx );
void printerOutCall( CALL_CTX *ctx, const char *pic, size_t picLen, const char *name );
void printerEjectCall( CALL_CTX *ctx );
void ret( CALL_CTX *ctx );

void retc( CALL_CTX *ctx, const char *value );
void retc_null( CALL_CTX *ctx );
void retc_buffer( CALL_CTX *ctx, char *value );

void retclen( CALL_CTX *ctx, const char *value, size_t length );
void retclen_buffer( CALL_CTX *ctx, char *value, size_t length );

void retds( CALL_CTX *ctx, const char *date );
void retd( CALL_CTX *ctx, int year, int month, int day );
void retdl( CALL_CTX *ctx, long julian );

void retl( CALL_CTX *ctx, int value );

void retnd( CALL_CTX *ctx, double value );
void retni( CALL_CTX *ctx, int value );
void retnl( CALL_CTX *ctx, long value );
void retnll( CALL_CTX *ctx, long long value );
void retns( CALL_CTX *ctx, ptrdiff_t value );
void retnint( CALL_CTX *ctx, int64_t value );
void retuint64( CALL_CTX *ctx, uint64_t value );

void reta( CALL_CTX *ctx, size_t length );

void retptr( CALL_CTX *ctx, void *ptr );
void retptrGC( CALL_CTX *ctx, void *ptr );

/* ---------------------------------------------------------------------------------------------
   Store API (write to a call parameter, including @/IT_BYREF)
   --------------------------------------------------------------------------------------------- */

int stor( CALL_CTX *ctx, int n );
int storitem( CALL_CTX *ctx, const ITEM *value, int n );
int storc( CALL_CTX *ctx, const char *value, int n );
int storclen( CALL_CTX *ctx, const char *value, size_t length, int n );
int storclen_buffer( CALL_CTX *ctx, char *value, size_t length, int n );
int stords( CALL_CTX *ctx, const char *date, int n );
int stordl( CALL_CTX *ctx, long julian, int n );
int storl( CALL_CTX *ctx, int value, int n );
int storni( CALL_CTX *ctx, int value, int n );
int stornl( CALL_CTX *ctx, long value, int n );
int stornll( CALL_CTX *ctx, long long value, int n );
int storns( CALL_CTX *ctx, ptrdiff_t value, int n );
int stornd( CALL_CTX *ctx, double value, int n );
int stornint( CALL_CTX *ctx, int64_t value, int n );
int storuint64( CALL_CTX *ctx, uint64_t value, int n );
int storptr( CALL_CTX *ctx, void *ptr, int n );
int storptrGC( CALL_CTX *ctx, void *ptr, int n );

/* ---------------------------------------------------------------------------------------------
   Arrays
   --------------------------------------------------------------------------------------------- */

int ArrayNew( ITEM *dest, int64_t length );
ITEM *ItemArrayNew( size_t length );
int64_t ArrayLen( const ITEM *array );
int ArrayIsObject( const ITEM *array );
uint32_t ArrayClass( const ITEM *array );
int ArraySetClass( ITEM *array, uint32_t classHandle );
void *ArrayId( const ITEM *array );
void ArrayBlock( CALL_CTX *ctx, const ITEM *array, const ITEM *index );
void ArrayParams( ITEM *result, int32_t argc, const ARG *args );
void ArrayClone( ITEM *result, const ITEM *source );
void ArrayEval( CALL_CTX *ctx, const ITEM *array, const ITEM *block, int64_t start, int64_t count );
int64_t ArrayScan( CALL_CTX *ctx, const ITEM *array, const ITEM *value, int64_t start, int64_t count,
                   int exact );
void ArraySort( CALL_CTX *ctx, const ITEM *array, const ITEM *block, int64_t start, int64_t count );
size_t ArrayRefs( const ITEM *array );
int ArrayAdd( ITEM *array, const ITEM *value );
int ArrayIns( ITEM *array, size_t index );
int ArrayDel( ITEM *array, size_t index );
int ArraySize( ITEM *array, size_t length );
int ArrayLast( const ITEM *array, ITEM *result );
ITEM *ArrayGetItemPtr( const ITEM *array, size_t index );
int ArrayGet( const ITEM *array, size_t index, ITEM *result );
ITEMTYPE ArrayGetType( const ITEM *array, size_t index );
char *ArrayGetC( const ITEM *array, size_t index );
const char *ArrayGetCPtr( const ITEM *array, size_t index );
size_t ArrayGetCLen( const ITEM *array, size_t index );
const char *arrayGetStrUTF8( const ITEM *array, size_t index, void **handle, size_t *length );
int ArrayGetL( const ITEM *array, size_t index );
int ArrayGetNI( const ITEM *array, size_t index );
long ArrayGetNL( const ITEM *array, size_t index );
long long ArrayGetNLL( const ITEM *array, size_t index );
ptrdiff_t ArrayGetNS( const ITEM *array, size_t index );
int64_t ArrayGetNInt( const ITEM *array, size_t index );
double ArrayGetND( const ITEM *array, size_t index );
void *ArrayGetPtr( const ITEM *array, size_t index );
int ArraySet( ITEM *array, size_t index, const ITEM *value );
int ArraySetL( ITEM *array, size_t index, int value );
int ArraySetNI( ITEM *array, size_t index, int value );
int ArraySetNL( ITEM *array, size_t index, long value );
int ArraySetNLL( ITEM *array, size_t index, long long value );
int ArraySetNS( ITEM *array, size_t index, ptrdiff_t value );
int ArraySetNInt( ITEM *array, size_t index, int64_t value );
int ArraySetND( ITEM *array, size_t index, double value );
int ArraySetC( ITEM *array, size_t index, const char *value );
int ArraySetCL( ITEM *array, size_t index, const char *value, size_t length );
int arraySetStrUTF8( ITEM *array, size_t index, const char *value );
int ArraySetPtr( ITEM *array, size_t index, void *ptr );
int ItemArrayGet( CALL_CTX *ctx, ITEM *result, const ITEM *array, const ITEM *index );
int ItemArraySet( CALL_CTX *ctx, ITEM *result, const ITEM *array, const ITEM *index,
                  const ITEM *value );

/* The bodies of ACopy(), Array(), ASort() and the other array functions of the API */
void ArrayACopy( CALL_CTX *ctx );
void ArrayADel( CALL_CTX *ctx );
void ArrayAEval( CALL_CTX *ctx );
void ArrayAFill( CALL_CTX *ctx );
void ArrayAIns( CALL_CTX *ctx );
void ArrayArray( CALL_CTX *ctx );
void ArrayASort( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Hashes
   --------------------------------------------------------------------------------------------- */

int hashNew( ITEM *dest );
size_t hashLen( const ITEM *hashItem );
int hashIsKey( const ITEM *key );
ITEM *hashGetItemPtr( const ITEM *hashItem, const ITEM *key );
size_t hashPos( const ITEM *hashItem, const ITEM *key );
int hashAdd( ITEM *hashItem, const ITEM *keyItem, const ITEM *valueItem );
int hashDel( ITEM *hashItem, const ITEM *key );
int hashDelAt( ITEM *hashItem, size_t pos );
void hashClear( ITEM *hashItem );
ITEM *hashKeyAt( const ITEM *hashItem, size_t pos );
ITEM *hashValueAt( const ITEM *hashItem, size_t pos );
uint32_t hashFlags( const ITEM *hashItem );
void hashSetFlags( ITEM *hashItem, uint32_t flags, int on );
ITEM *hashDefault( const ITEM *hashItem );
void hashSetDefault( ITEM *hashItem, const ITEM *value );
void *hashId( const ITEM *hashItem );
void hashClone( ITEM *result, const ITEM *source );
void hashEval( CALL_CTX *ctx, const ITEM *source, const ITEM *code, size_t start, int64_t count );
size_t hashScan( CALL_CTX *ctx, const ITEM *source, const ITEM *search, size_t start, int64_t count,
                 int exact );
void hashMerge( CALL_CTX *ctx, ITEM *target, const ITEM *source, size_t start, int64_t count, int mode,
                const ITEM *code );

/* The bodies of Hash(), HGet(), HEval() and the other hash functions of the API */
void hashHash( CALL_CTX *ctx );
void hashHClone( CALL_CTX *ctx );
void hashHEval( CALL_CTX *ctx );
void hashHGet( CALL_CTX *ctx );
void hashHGetKeyAt( CALL_CTX *ctx );
void hashHGetList( CALL_CTX *ctx, int values );
void hashHGetPairAt( CALL_CTX *ctx );
void hashHGetVaaPos( CALL_CTX *ctx );
void hashHGetValueAt( CALL_CTX *ctx );
void hashHSetValueAt( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

void *structNew( const STRUCT_TYPE *type );
void structRetain( void *structure );
void structRelease( void *structure );
void ItemPutStruct( ITEM *item, const STRUCT_TYPE *type );
void *structFields( const ITEM *item );
int structIs( const ITEM *item, const char *name );
void structCopy( ITEM *result, const STRUCT_TYPE *type, const void *fields );

/* The body of SClone() */
void structSClone( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Helpers of the public API in xdev-api.c
   --------------------------------------------------------------------------------------------- */

/* The color and the character of ClearWin(), ClWin(), ClearEol(), ClEol(), Cls() and SetClearA/B(), in the
   core of the screen (xdev-terminal.c). clearColorSet is 1 after SetClearA() with a color */
extern int clearColor;
extern int clearColorSet;
extern int clearChar;

/* screen.c */
int achoiceSelectable( CALL_CTX *ctx, const ITEM *selectable, int64_t index );
int64_t achoiceFind( CALL_CTX *ctx, const ITEM *selectable, int64_t count, int64_t index, int step );
void achoiceDraw( CALL_CTX *ctx, const ITEM *items, const ITEM *selectable, int64_t count, int64_t first,
                  int64_t current, const unsigned short rect[4] );
int achoiceUser( CALL_CTX *ctx, const ITEM *userBlock, int mode, int64_t current, int64_t first );
int colorArg( CALL_CTX *ctx, int n, int def );
void screenRange( CALL_CTX *ctx, unsigned short rect[4], int ordered, int fromCursor );
int cellChar( CALL_CTX *ctx, int n, int def );
void screenFill( int top, int left, int bottom, int right, int color, int character );
void screenShadow( int top, int left, int bottom, int right, int color );
void dispOut( CALL_CTX *ctx, int valueArg, const char *pic, size_t picLen, int colorArg );
int trueColorCheck( CALL_CTX *ctx, const char *name );
int rgbArg( CALL_CTX *ctx, int argument, const char *name, uint32_t *rgb );
void dispOutExt( CALL_CTX *ctx, const char *pic, size_t picLen, int foregroundArg, int backgroundArg,
                 const char *name );
void devOutExt( CALL_CTX *ctx, const char *pic, size_t picLen, int foregroundArg, int backgroundArg,
                const char *name );
int colorPair( const char *text, size_t length, int64_t n, size_t *start, size_t *pairLength );
int colorInvert( int color );

/* screen.c: the bodies of AChoice(), DispBox(), SetKey() and the other screen functions of the API */
void screenAccept( CALL_CTX *ctx );
void screenAChoice( CALL_CTX *ctx );
void screenAlert( CALL_CTX *ctx );
void screenClrArea( CALL_CTX *ctx );
void screenCls( CALL_CTX *ctx );
void screenColorIndex( CALL_CTX *ctx );
void screenColorRepl( CALL_CTX *ctx );
void screenColorWin( CALL_CTX *ctx );
void screenDispBox( CALL_CTX *ctx );
void screenDispBoxExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background );
void screenDispOutAt( CALL_CTX *ctx );
void screenDispOutAtExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background );
void screenGtSetBlock( CALL_CTX *ctx, int type );
void screenKeyboard( CALL_CTX *ctx );
void screenKeyPut( CALL_CTX *ctx );
void screenRestScreen( CALL_CTX *ctx );
void screenRestSetKey( CALL_CTX *ctx );
void screenSaveScreen( CALL_CTX *ctx );
void screenScroll( CALL_CTX *ctx );
void screenSetClrPair( CALL_CTX *ctx );
void screenSetColorExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background );
void screenSetKey( CALL_CTX *ctx );
void screenSetKeyArray( CALL_CTX *ctx );
void screenSetKeyCheck( CALL_CTX *ctx );
void screenSetKeyGet( CALL_CTX *ctx );
void screenSetKeySave( CALL_CTX *ctx, int replace );
void screenSetPosBS( CALL_CTX *ctx );
void screenWait( CALL_CTX *ctx );

/* file.c */
void fsDirSepToOS( CALL_CTX *ctx );

/* internal.c: the bodies of Empty(), ErrorBlock(), Run(), Set(), ValType() and Version() */
void ItemEmpty( CALL_CTX *ctx );
void errorErrorBlock( CALL_CTX *ctx );
void sysRun( CALL_CTX *ctx );
void sysRunCapture( CALL_CTX *ctx );
void setSet( CALL_CTX *ctx );
void ItemValType( CALL_CTX *ctx );
void sysBuildDate( CALL_CTX *ctx );
void sysDefault( CALL_CTX *ctx );
void sysNationAnswer( CALL_CTX *ctx, int negative );
void sysNationMsg( CALL_CTX *ctx );
void sysVersion( CALL_CTX *ctx );
void sysVersionOf( CALL_CTX *ctx, int64_t selector );

/* date.c */
long dateParam( CALL_CTX *ctx, int n );
int64_t dateMilliSeconds( void );
int dateIsLeap( int year );
int dateMonthDays( int month, int leap );
int dateIsoDow( long julian );
double timeToSeconds( const char *text, size_t length );
void timeReturn( CALL_CTX *ctx, double seconds, int hundredths );
void timeAmPm( CALL_CTX *ctx );
void dateSetCentury( CALL_CTX *ctx );
void dateSToD( CALL_CTX *ctx );

/* text.c */
size_t atNumFind( const char *search, size_t searchLength, const char *text, size_t textLength,
                  int64_t occurrence, int64_t ignored );
size_t atSkipStrings( const char *search, size_t searchLength, const char *text, size_t length );
int wildMatch( const char *pattern, size_t patternLength, const char *text, size_t length, int full );
void charFilter( CALL_CTX *ctx, const char *chars, size_t charsLength, const char *text, size_t length,
                 int keep );

void ucharArg( CALL_CTX *ctx, int n, UTF8_CHAR *c );
int ucharAt( const char *text, size_t length, size_t pos, const UTF8_CHAR *c );
size_t ucharRun( const char *text, size_t length, const UTF8_CHAR *c, int fromRight );
char *ucharFill( char *destination, const UTF8_CHAR *c, size_t count );

uint32_t *ucodes( const char *text, size_t length, size_t *count );
char *ucodesString( const uint32_t *codes, size_t count, size_t *length );
void ucodesReturn( CALL_CTX *ctx, uint32_t *codes, size_t count );
uint32_t ucodeArg( CALL_CTX *ctx, int n, uint32_t def );
int ucodeListed( const uint32_t *list, size_t count, uint32_t code );
int64_t posFind( const char *text, size_t length, int64_t ignored, int ( *test )( const char *, size_t ),
                 int negate );

/* text.c: the bodies of Char*(), Pos*() and Range*() */

/* text.c: the bodies of At(), SubStr(), StrTran() and the other text functions of the API */
void textAnsiToHtml( CALL_CTX *ctx );
void textAt( CALL_CTX *ctx );
void textATokens( CALL_CTX *ctx );
void textChr( CALL_CTX *ctx );
void textDescend( CALL_CTX *ctx );
void textHardCR( CALL_CTX *ctx );
void textLeft( CALL_CTX *ctx );
void textLen( CALL_CTX *ctx );
void textMemoLine( CALL_CTX *ctx );
void textMemoTran( CALL_CTX *ctx );
void textMLCount( CALL_CTX *ctx );
void textMLCToPos( CALL_CTX *ctx );
void textMLPos( CALL_CTX *ctx );
void textMPosToLC( CALL_CTX *ctx );
void textOccurs( CALL_CTX *ctx );
void textRAt( CALL_CTX *ctx );
void textReplicate( CALL_CTX *ctx );
void textRight( CALL_CTX *ctx );
void textSoundEx( CALL_CTX *ctx );
void textStrTran( CALL_CTX *ctx );
void textStuff( CALL_CTX *ctx );
void textSubStr( CALL_CTX *ctx );
void textUChars( CALL_CTX *ctx );

double mathDegToRad( double degrees );
double mathRadToDeg( double radians );
double mathRate( double loan, double payment, double periods );
void mathCounter( CALL_CTX *ctx );
int mathPrecision( void );
void mathSetPrecision( int decimals );
void mathBitToC( CALL_CTX *ctx );
void mathCToBit( CALL_CTX *ctx );
void mathCToN( CALL_CTX *ctx );
void mathFact( CALL_CTX *ctx );
void mathNToC( CALL_CTX *ctx );
void mathPeriods( CALL_CTX *ctx );
void mathRandom( CALL_CTX *ctx );
void mathSign( CALL_CTX *ctx );
void fsDeleteFileCall( CALL_CTX *ctx );
void fsDirNameCall( CALL_CTX *ctx );
void fsDiskFreeCall( CALL_CTX *ctx );
void fsDiskTotalCall( CALL_CTX *ctx );
void fsExeNameCall( CALL_CTX *ctx );
void fileAppendCall( CALL_CTX *ctx );
void fileAttrCall( CALL_CTX *ctx );
void fileDateCall( CALL_CTX *ctx );
void fileStrCall( CALL_CTX *ctx );
void fileTimeCall( CALL_CTX *ctx );
void fsSetFAttrCall( CALL_CTX *ctx );
void fsSetFDaTiCall( CALL_CTX *ctx );
void fsStrFileCall( CALL_CTX *ctx );
void fsTrueNameCall( CALL_CTX *ctx );
size_t textLines( const char *text, size_t length, size_t width, int longest );
int64_t fsDeleteMask( const char *mask, int attr );
int fsNameValid( const char *name, size_t length, int64_t maxName, int64_t maxExt, int noExt, int spaces );
void textXToC( CALL_CTX *ctx );
void tokenAtToken( CALL_CTX *ctx );
void tokenRestToken( CALL_CTX *ctx );
void tokenToken( CALL_CTX *ctx );
void tokenTokenAt( CALL_CTX *ctx );
void tokenTokenEnd( CALL_CTX *ctx );
void tokenTokenInit( CALL_CTX *ctx );
void tokenTokenLower( CALL_CTX *ctx );
void tokenTokenNext( CALL_CTX *ctx );
void tokenTokenUpper( CALL_CTX *ctx );
void screenCharWin( CALL_CTX *ctx );
void screenClearEol( CALL_CTX *ctx );
void screenClearSlow( CALL_CTX *ctx );
void screenClearWin( CALL_CTX *ctx );
void screenCSetCurs( CALL_CTX *ctx );
void screenInvertWin( CALL_CTX *ctx );
void screenKbdStat( CALL_CTX *ctx );
void screenKSet( CALL_CTX *ctx, int flag );
void screenNToColor( CALL_CTX *ctx );
void screenRestCursor( CALL_CTX *ctx );
void screenSaveCursor( CALL_CTX *ctx );
void screenSayDown( CALL_CTX *ctx );
void screenSayMoveIn( CALL_CTX *ctx );
void screenSayScreen( CALL_CTX *ctx );
void screenSaySpread( CALL_CTX *ctx );
void screenScreenMark( CALL_CTX *ctx );
int dateNameNumber( const char *text, size_t length, const char *( *nameOf )( int ), int count );
void dateAddMonth( CALL_CTX *ctx );
void dateDaysToMonth( CALL_CTX *ctx );
void dateDMY( CALL_CTX *ctx );
void dateEnd( CALL_CTX *ctx, int quarter );
void dateLastDayOM( CALL_CTX *ctx );
void dateMDY( CALL_CTX *ctx );
void timeSecToTime( CALL_CTX *ctx );
void dateSetDate( CALL_CTX *ctx );
void dateSetTime( CALL_CTX *ctx );
void dateWaitPeriod( CALL_CTX *ctx );
void dateWeek( CALL_CTX *ctx );
void dateWoM( CALL_CTX *ctx );
void atAdjust( CALL_CTX *ctx );
void atReplace( CALL_CTX *ctx );
void charCombine( CALL_CTX *ctx, char operation );
void charBits( CALL_CTX *ctx, int rotate, int left );
void charRemove( CALL_CTX *ctx, int left, int right );
void charReplaceSides( CALL_CTX *ctx, int left, int right );
void textCenter( CALL_CTX *ctx );
void textCharHist( CALL_CTX *ctx );
void textCharList( CALL_CTX *ctx );
void textCharMirr( CALL_CTX *ctx );
void textCharMix( CALL_CTX *ctx );
void textCharNoList( CALL_CTX *ctx );
void textCharOne( CALL_CTX *ctx );
void textCharPack( CALL_CTX *ctx );
void textCharRela( CALL_CTX *ctx );
void textCharRelRep( CALL_CTX *ctx );
void textCharRepl( CALL_CTX *ctx );
void textCharSList( CALL_CTX *ctx );
void textCharSort( CALL_CTX *ctx );
void textCharSpread( CALL_CTX *ctx );
void textCharUnpack( CALL_CTX *ctx );
void textPosChar( CALL_CTX *ctx );
void textPosDel( CALL_CTX *ctx );
void textPosDiff( CALL_CTX *ctx );
void textPosEqual( CALL_CTX *ctx );
void textPosIns( CALL_CTX *ctx );
void textPosRange( CALL_CTX *ctx );
void textPosRepl( CALL_CTX *ctx );
void textRangeRem( CALL_CTX *ctx );
void textRangeRepl( CALL_CTX *ctx );
void textAddASCII( CALL_CTX *ctx );
void textAfterAtNum( CALL_CTX *ctx );
void textASCIISum( CALL_CTX *ctx );
void textBlank( CALL_CTX *ctx );
void textComplement( CALL_CTX *ctx );
void textExpand( CALL_CTX *ctx );
void textJustLeft( CALL_CTX *ctx );
void textJustRight( CALL_CTX *ctx );
void textNumAt( CALL_CTX *ctx );
void textPadLeft( CALL_CTX *ctx );
void textStrDiff( CALL_CTX *ctx );
void textStrSwap( CALL_CTX *ctx );
void textTabExpand( CALL_CTX *ctx );
void textTabPack( CALL_CTX *ctx );

int enumLength( const ITEM *base, int64_t *length );
void enumGet( const ITEM *base, int64_t pos, ITEM *dest );
void enumPut( CALL_CTX *ctx, int64_t pos, const ITEM *value );

/* ---------------------------------------------------------------------------------------------
   Errors
   --------------------------------------------------------------------------------------------- */

ERROR_HANDLER errorSetHandler( ERROR_HANDLER handler );
const ERROR_INFO *errorPeek( void );
int errorCaught( void );
void breakRaise( const ITEM *value ) __attribute__( ( noreturn ) );
void breakPut( ITEM *value );
void errorPut( ERROR_INFO *error );
ERROR_INFO *errorClone( const ERROR_INFO *error );
void errorFree( ERROR_INFO *error );
void errorThrow( ERROR_INFO *error ) __attribute__( ( noreturn ) );
void recoverBreak( void *except, ITEM *value );
void catchBreak( void *except );
void catchError( void *except );
void quitRaise( void ) __attribute__( ( noreturn ) );
void catchQuit( void *except );
void exceptionResume( void *except ) __attribute__( ( noreturn ) );
void errorBlockGet( CALL_CTX *ctx, ITEM *result );
void errorBlockSet( CALL_CTX *ctx, ITEM *result, const ITEM *block );
void errorBlockClear( void );
int errorLevelGet( void );
void errorLevelSet( int level );
int errorNew( CALL_CTX *ctx, ITEM *result );
int errorObject( CALL_CTX *ctx, ITEM *result, const ERROR_INFO *error );
void errorClear( void );
void errorReport( void );
int errorRaise( ITEM *result, int subCode, const ITEM *a, const ITEM *b );
int errorRaiseNamed( ITEM *result, int subCode, const char *operation );
int errorRaiseDefinition( ITEM *result, const ERROR_DEF *definition, const ITEM *a, const ITEM *b );
int errorRaiseDefaultDefinition( ITEM *result, const ERROR_DEF *definition, const ITEM *a,
                                 const ITEM *b );
int errorRaiseObject( ITEM *result, const ITEM *object );
int errorCondition( const ITEM *value );

/* ---------------------------------------------------------------------------------------------
   Macros
   --------------------------------------------------------------------------------------------- */

/* Shared argument validation uses the same error across all API functions */
#define ARGCHECK( ctx, condition, name ) \
   if( !( condition ) ) \
   { \
      errorRaiseNamed( ( ctx )->result, 1102, ( name ) ); \
      return; \
   }

/* Like ARGCHECK for optional argument n: omission is allowed, but a supplied argument must satisfy
   the type condition */
#define ARGCHECK_OPT( ctx, n, condition, name ) ARGCHECK( ctx, pcount( ctx ) < ( n ) || ( condition ), ( name ) )

#define IT_ANY 0xFFFFFFFFu
#define IT_INTEGRAL ( IT_INTEGER | IT_UINT64 )
#define IT_NUMERIC ( IT_INTEGRAL | IT_DOUBLE )

#define ITEM_TYPERAW( p ) ( ( p )->type )
#define ITEM_TYPE( p ) ( ITEM_TYPERAW( p ) & ~IT_GCFLAG )

/* The type of an item */
#define IS_ARRAY( p ) ( ( ITEM_TYPERAW( p ) & IT_ARRAY ) != 0 )
#define IS_BLOCK( p ) ( ( ITEM_TYPERAW( p ) & IT_BLOCK ) != 0 )
#define IS_BYREF( p ) ( ( ITEM_TYPERAW( p ) & IT_BYREF ) != 0 )
#define IS_DATE( p ) ( ( ITEM_TYPERAW( p ) & IT_DATE ) != 0 )
#define IS_DOUBLE( p ) ( ( ITEM_TYPERAW( p ) & IT_DOUBLE ) != 0 )
#define IS_HASH( p ) ( ITEM_TYPERAW( p ) == IT_HASH )
#define IS_INTEGER( p ) ( ( ITEM_TYPERAW( p ) & IT_INTEGRAL ) != 0 )
#define IS_UINT64( p ) ( ITEM_TYPERAW( p ) == IT_UINT64 )
#define IS_LOGICAL( p ) ( ( ITEM_TYPERAW( p ) & IT_LOGICAL ) != 0 )
#define IS_NIL( p ) ( ITEM_TYPE( p ) == IT_NIL )
#define IS_NUMBER( p ) IS_NUMERIC( p )
#define IS_NUMERIC( p ) ( ( ITEM_TYPERAW( p ) & IT_NUMERIC ) != 0 )
#define IS_OBJECT( p ) ArrayIsObject( p )
#define IS_POINTER( p ) ( ( ITEM_TYPERAW( p ) & IT_POINTER ) != 0 )
#define IS_STRING( p ) ( ( ITEM_TYPERAW( p ) & IT_STRING ) != 0 )
#define IS_STRUCT( p ) ( ITEM_TYPERAW( p ) == IT_STRUCT )

/* The type of argument n */
#define ARG_ISARRAY( ctx, n ) ( param( ctx, n, IT_ARRAY ) != NULL )
#define ARG_ISBLOCK( ctx, n ) ( param( ctx, n, IT_BLOCK ) != NULL )
#define ARG_ISHASH( ctx, n ) ( param( ctx, n, IT_HASH ) != NULL )
#define ARG_ISBYREF( ctx, n ) ( ( parinfo( ctx, n ) & IT_BYREF ) != 0 )
#define ARG_ISCHAR( ctx, n ) ( param( ctx, n, IT_STRING ) != NULL )
#define ARG_ISDATE( ctx, n ) ( param( ctx, n, IT_DATE ) != NULL )
#define ARG_ISINT64( ctx, n ) ( extIsInt64( ctx, n ) )
#define ARG_ISLOG( ctx, n ) ( param( ctx, n, IT_LOGICAL ) != NULL )
#define ARG_ISNIL( ctx, n ) ( extIsNil( ctx, n ) )
#define ARG_ISNUM( ctx, n ) ( param( ctx, n, IT_NUMERIC ) != NULL )
#define ARG_ISOBJECT( ctx, n ) ( extIsObject( ctx, n ) )
#define ARG_ISPOINTER( ctx, n ) ( param( ctx, n, IT_POINTER ) != NULL )
#define ARG_ISSTRUCT( ctx, n ) ( param( ctx, n, IT_STRUCT ) != NULL )

#define ITEM_NIL_INIT { IT_NIL, { 0 } }
#define GARBAGE_FUNC( NAME ) void NAME( void *Cargo )

/* Functions of the API, RTL_DEFAULT_API makes them weak, so a library can replace them */
#if defined( RTL_DEFAULT_API )
#define FUNC_ATTRIBUTES __attribute__( ( weak ) )
#else
#define FUNC_ATTRIBUTES
#endif

#define FUNCNAME( NAME ) NAME
#define FUNC( NAME ) FUNC_IMPL( FUNC_ATTRIBUTES, NAME )
#define FUNC_STATIC( NAME ) FUNC_IMPL( static, NAME )
#define FUNC_ALIAS( NAME, SYMBOL ) \
   void SYMBOL( CALL_CTX *ctx ) __asm__( #NAME ); \
   FUNC_IMPL( FUNC_ATTRIBUTES, SYMBOL )

#define FUNC_IMPL( STORAGE, NAME ) STORAGE void NAME( CALL_CTX *ctx __attribute__( ( unused ) ) )

#define METHODPTR( NAME ) FUNCNAME( NAME )

#define METHOD( NAME ) \
   static void methodBody_##NAME( CALL_CTX *ctx, ITEM *self ); \
   static void NAME( CALL_CTX *ctx ) \
   { \
      methodBody_##NAME( ctx, ctx->self ); \
   } \
   static void methodBody_##NAME( CALL_CTX *ctx __attribute__( ( unused ) ), ITEM *self )

#define UNUSED( n ) ( ( void )( n ) )
#define IIF( condition, trueValue, falseValue ) ( ( condition ) ? ( trueValue ) : ( falseValue ) )

#ifdef __cplusplus
}
#endif

#endif /* INTERNAL_H */
