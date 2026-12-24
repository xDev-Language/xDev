/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev HPDF
 * File......: hpdf-api.c
 *
 */

#include "internal-hpdf.h"

// HPDF_3DAnnotExData_Set3DMeasurement( exdata, measure ) --> nStatus
FUNC( HPDF_3DANNOTEXDATA_SET3DMEASUREMENT )
{
   HPDF_ExData exdata = ( HPDF_ExData )parptr( ctx, 1 );
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_3DAnnotExData_Set3DMeasurement( exdata, measure ) );
}

// HPDF_3DC3DMeasure_SetProjectionAnotation( measure, annotation ) --> nStatus
FUNC( HPDF_3DC3DMEASURE_SETPROJECTIONANOTATION )
{
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 1 );
   HPDF_Annotation annotation = ( HPDF_Annotation )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_3DC3DMeasure_SetProjectionAnotation( measure, annotation ) );
}

// HPDF_3DC3DMeasure_SetText( measure, text, encoder ) --> nStatus
FUNC( HPDF_3DC3DMEASURE_SETTEXT )
{
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 1 );
   const char *text = hpdfString( ctx, 2 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_3DC3DMeasure_SetText( measure, text, encoder ) );
}

// HPDF_3DC3DMeasure_SetTextBoxSize( measure, x, y ) --> nStatus
FUNC( HPDF_3DC3DMEASURE_SETTEXTBOXSIZE )
{
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 1 );
   HPDF_INT32 x = ( HPDF_INT32 )parnint( ctx, 2 );
   HPDF_INT32 y = ( HPDF_INT32 )parnint( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_3DC3DMeasure_SetTextBoxSize( measure, x, y ) );
}

// HPDF_3DMeasure_SetColor( measure, color ) --> nStatus
FUNC( HPDF_3DMEASURE_SETCOLOR )
{
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 1 );
   HPDF_RGBColor color = hpdfRGBColor( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_3DMeasure_SetColor( measure, color ) );
}

// HPDF_3DMeasure_SetName( measure, name ) --> nStatus
FUNC( HPDF_3DMEASURE_SETNAME )
{
   retnint( ctx, ( int64_t )HPDF_3DMeasure_SetName( ( HPDF_3DMeasure )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_3DMeasure_SetTextSize( measure, textsize ) --> nStatus
FUNC( HPDF_3DMEASURE_SETTEXTSIZE )
{
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 1 );
   HPDF_REAL textsize = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_3DMeasure_SetTextSize( measure, textsize ) );
}

// HPDF_3DView_Add3DC3DMeasure( view, measure ) --> nStatus
FUNC( HPDF_3DVIEW_ADD3DC3DMEASURE )
{
   HPDF_Dict view = ( HPDF_Dict )parptr( ctx, 1 );
   HPDF_3DMeasure measure = ( HPDF_3DMeasure )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_3DView_Add3DC3DMeasure( view, measure ) );
}

// HPDF_AddPage( pdf ) --> pPage
FUNC( HPDF_ADDPAGE )
{
   hpdfRetHandle( ctx, HPDF_AddPage( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_AddPageLabel( pdf, page_num, style, first_page, prefix ) --> nStatus
FUNC( HPDF_ADDPAGELABEL )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_UINT pageNum = ( HPDF_UINT )parnint( ctx, 2 );
   HPDF_PageNumStyle style = ( HPDF_PageNumStyle )parnint( ctx, 3 );
   HPDF_UINT firstPage = ( HPDF_UINT )parnint( ctx, 4 );
   const char *prefix = hpdfString( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_AddPageLabel( pdf, pageNum, style, firstPage, prefix ) );
}

// HPDF_AddPDFAXmpExtension( pdf, xmp_description ) --> nStatus
FUNC( HPDF_ADDPDFAXMPEXTENSION )
{
   retnint( ctx, ( int64_t )HPDF_AddPDFAXmpExtension( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_Annotation_SetBorderStyle( annot, subtype, width, dash_on, dash_off, dash_phase ) --> nStatus
FUNC( HPDF_ANNOTATION_SETBORDERSTYLE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_BSSubtype subtype = ( HPDF_BSSubtype )parnint( ctx, 2 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_UINT16 dashOn = ( HPDF_UINT16 )parnint( ctx, 4 );
   HPDF_UINT16 dashOff = ( HPDF_UINT16 )parnint( ctx, 5 );
   HPDF_UINT16 dashPhase = ( HPDF_UINT16 )parnint( ctx, 6 );

   retnint( ctx, ( int64_t )HPDF_Annotation_SetBorderStyle( annot, subtype, width, dashOn, dashOff, dashPhase ) );
}

// HPDF_Annot_Set3DView( mmgr, annot, annot3d, view ) --> nStatus
FUNC( HPDF_ANNOT_SET3DVIEW )
{
   HPDF_MMgr mmgr = ( HPDF_MMgr )parptr( ctx, 1 );
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 2 );
   HPDF_Annotation annot3d = ( HPDF_Annotation )parptr( ctx, 3 );
   HPDF_Dict view = ( HPDF_Dict )parptr( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Annot_Set3DView( mmgr, annot, annot3d, view ) );
}

// HPDF_Annot_SetCMYKColor( annot, color ) --> nStatus
FUNC( HPDF_ANNOT_SETCMYKCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_CMYKColor color = hpdfCMYKColor( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_Annot_SetCMYKColor( annot, color ) );
}

// HPDF_Annot_SetGrayColor( annot, color ) --> nStatus
FUNC( HPDF_ANNOT_SETGRAYCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_REAL color = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Annot_SetGrayColor( annot, color ) );
}

// HPDF_Annot_SetNoColor( annot ) --> nStatus
FUNC( HPDF_ANNOT_SETNOCOLOR )
{
   retnint( ctx, ( int64_t )HPDF_Annot_SetNoColor( ( HPDF_Annotation )parptr( ctx, 1 ) ) );
}

// HPDF_Annot_SetRGBColor( annot, color ) --> nStatus
FUNC( HPDF_ANNOT_SETRGBCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_RGBColor color = hpdfRGBColor( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_Annot_SetRGBColor( annot, color ) );
}

// HPDF_AppendOutputIntents( pdf, iccname, iccdict ) --> nStatus
FUNC( HPDF_APPENDOUTPUTINTENTS )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *iccname = hpdfString( ctx, 2 );
   HPDF_Dict iccdict = ( HPDF_Dict )parptr( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_AppendOutputIntents( pdf, iccname, iccdict ) );
}

// HPDF_AttachFile( pdf, file ) --> pEmbeddedFile
FUNC( HPDF_ATTACHFILE )
{
   hpdfRetHandle( ctx, HPDF_AttachFile( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_CheckError( error ) --> nStatus
FUNC( HPDF_CHECKERROR )
{
   retnint( ctx, ( int64_t )HPDF_CheckError( ( HPDF_Error )parptr( ctx, 1 ) ) );
}

// HPDF_CreateExtGState( pdf ) --> pExtGState
FUNC( HPDF_CREATEEXTGSTATE )
{
   hpdfRetHandle( ctx, HPDF_CreateExtGState( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_CreateOutline( pdf, parent, title, encoder ) --> pOutline
FUNC( HPDF_CREATEOUTLINE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_Outline parent = ( HPDF_Outline )parptr( ctx, 2 );
   const char *title = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_CreateOutline( pdf, parent, title, encoder ) );
}

// HPDF_Destination_SetFit( dst ) --> nStatus
FUNC( HPDF_DESTINATION_SETFIT )
{
   retnint( ctx, ( int64_t )HPDF_Destination_SetFit( ( HPDF_Destination )parptr( ctx, 1 ) ) );
}

// HPDF_Destination_SetFitB( dst ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITB )
{
   retnint( ctx, ( int64_t )HPDF_Destination_SetFitB( ( HPDF_Destination )parptr( ctx, 1 ) ) );
}

// HPDF_Destination_SetFitBH( dst, top ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITBH )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetFitBH( dst, top ) );
}

// HPDF_Destination_SetFitBV( dst, left ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITBV )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetFitBV( dst, left ) );
}

// HPDF_Destination_SetFitH( dst, top ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITH )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetFitH( dst, top ) );
}

// HPDF_Destination_SetFitR( dst, left, bottom, right, top ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITR )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL bottom = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL right = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetFitR( dst, left, bottom, right, top ) );
}

// HPDF_Destination_SetFitV( dst, left ) --> nStatus
FUNC( HPDF_DESTINATION_SETFITV )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetFitV( dst, left ) );
}

// HPDF_Destination_SetXYZ( dst, left, top, zoom ) --> nStatus
FUNC( HPDF_DESTINATION_SETXYZ )
{
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 1 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL zoom = ( HPDF_REAL )parnd( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Destination_SetXYZ( dst, left, top, zoom ) );
}

// HPDF_EmbeddedFile_SetAFRelationship( emfile, relationship ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETAFRELATIONSHIP )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   HPDF_AFRelationship relationship = ( HPDF_AFRelationship )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetAFRelationship( emfile, relationship ) );
}

// HPDF_EmbeddedFile_SetCreationDate( emfile, creationDate ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETCREATIONDATE )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   HPDF_Date creationDate = hpdfDate( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetCreationDate( emfile, creationDate ) );
}

// HPDF_EmbeddedFile_SetDescription( emfile, new_description ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETDESCRIPTION )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   const char *newDescription = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetDescription( emfile, newDescription ) );
}

// HPDF_EmbeddedFile_SetLastModificationDate( emfile, lastModificationDate ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETLASTMODIFICATIONDATE )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   HPDF_Date lastModificationDate = hpdfDate( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetLastModificationDate( emfile, lastModificationDate ) );
}

// HPDF_EmbeddedFile_SetName( emfile, name ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETNAME )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   const char *name = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetName( emfile, name ) );
}

// HPDF_EmbeddedFile_SetSize( emfile, size ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETSIZE )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   HPDF_UINT64 size = ( HPDF_UINT64 )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetSize( emfile, size ) );
}

// HPDF_EmbeddedFile_SetSubtype( emfile, subtype ) --> nStatus
FUNC( HPDF_EMBEDDEDFILE_SETSUBTYPE )
{
   HPDF_EmbeddedFile emfile = ( HPDF_EmbeddedFile )parptr( ctx, 1 );
   const char *subtype = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_EmbeddedFile_SetSubtype( emfile, subtype ) );
}

// HPDF_Encoder_GetByteType( encoder, text, index ) --> nValue
FUNC( HPDF_ENCODER_GETBYTETYPE )
{
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 1 );
   const char *text = hpdfString( ctx, 2 );
   HPDF_UINT index = ( HPDF_UINT )parnint( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Encoder_GetByteType( encoder, text, index ) );
}

// HPDF_Encoder_GetType( encoder ) --> nValue
FUNC( HPDF_ENCODER_GETTYPE )
{
   retnint( ctx, ( int64_t )HPDF_Encoder_GetType( ( HPDF_Encoder )parptr( ctx, 1 ) ) );
}

// HPDF_Encoder_GetUnicode( encoder, code ) --> nValue
FUNC( HPDF_ENCODER_GETUNICODE )
{
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 1 );
   HPDF_UINT16 code = ( HPDF_UINT16 )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Encoder_GetUnicode( encoder, code ) );
}

// HPDF_Encoder_GetWritingMode( encoder ) --> nValue
FUNC( HPDF_ENCODER_GETWRITINGMODE )
{
   retnint( ctx, ( int64_t )HPDF_Encoder_GetWritingMode( ( HPDF_Encoder )parptr( ctx, 1 ) ) );
}

// HPDF_ExtGState_SetAlphaFill( ext_gstate, value ) --> nStatus
FUNC( HPDF_EXTGSTATE_SETALPHAFILL )
{
   HPDF_ExtGState extGstate = ( HPDF_ExtGState )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_ExtGState_SetAlphaFill( extGstate, value ) );
}

// HPDF_ExtGState_SetAlphaStroke( ext_gstate, value ) --> nStatus
FUNC( HPDF_EXTGSTATE_SETALPHASTROKE )
{
   HPDF_ExtGState extGstate = ( HPDF_ExtGState )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_ExtGState_SetAlphaStroke( extGstate, value ) );
}

// HPDF_ExtGState_SetBlendMode( ext_gstate, mode ) --> nStatus
FUNC( HPDF_EXTGSTATE_SETBLENDMODE )
{
   HPDF_ExtGState extGstate = ( HPDF_ExtGState )parptr( ctx, 1 );
   HPDF_BlendMode mode = ( HPDF_BlendMode )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_ExtGState_SetBlendMode( extGstate, mode ) );
}

// HPDF_Font_GetAscent( font ) --> nValue
FUNC( HPDF_FONT_GETASCENT )
{
   retnint( ctx, ( int64_t )HPDF_Font_GetAscent( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetBBox( font ) --> aRect
FUNC( HPDF_FONT_GETBBOX )
{
   hpdfRetRect( ctx, HPDF_Font_GetBBox( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetCapHeight( font ) --> nValue
FUNC( HPDF_FONT_GETCAPHEIGHT )
{
   retnint( ctx, ( int64_t )HPDF_Font_GetCapHeight( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetDescent( font ) --> nValue
FUNC( HPDF_FONT_GETDESCENT )
{
   retnint( ctx, ( int64_t )HPDF_Font_GetDescent( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetEncodingName( font ) --> cValue
FUNC( HPDF_FONT_GETENCODINGNAME )
{
   hpdfRetString( ctx, HPDF_Font_GetEncodingName( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetFontName( font ) --> cValue
FUNC( HPDF_FONT_GETFONTNAME )
{
   hpdfRetString( ctx, HPDF_Font_GetFontName( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// HPDF_Font_GetUnicodeWidth( font, code ) --> nValue
FUNC( HPDF_FONT_GETUNICODEWIDTH )
{
   HPDF_Font font = ( HPDF_Font )parptr( ctx, 1 );
   HPDF_UNICODE code = ( HPDF_UNICODE )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Font_GetUnicodeWidth( font, code ) );
}

// HPDF_Font_GetXHeight( font ) --> nValue
FUNC( HPDF_FONT_GETXHEIGHT )
{
   retnint( ctx, ( int64_t )HPDF_Font_GetXHeight( ( HPDF_Font )parptr( ctx, 1 ) ) );
}

// Number of bytes of the text that fit into nWidth; nRealWidth gets their width
// HPDF_Font_MeasureText( pFont, cText, nLen, nWidth, nFontSize, nCharSpace, nWordSpace, lWordWrap,
//                        @nRealWidth ) --> nBytes
FUNC( HPDF_FONT_MEASURETEXT )
{
   HPDF_Font font = ( HPDF_Font )parptr( ctx, 1 );
   const HPDF_BYTE *text = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT len = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL fontSize = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL charSpace = ( HPDF_REAL )parnd( ctx, 6 );
   HPDF_REAL wordSpace = ( HPDF_REAL )parnd( ctx, 7 );
   HPDF_BOOL wordWrap = hpdfBool( ctx, 8 );
   HPDF_REAL realWidth = 0;
   HPDF_UINT count;

   count = HPDF_Font_MeasureText( font, text, len, width, fontSize, charSpace, wordSpace, wordWrap, &realWidth );
   stornd( ctx, ( double )realWidth, 9 );
   retnint( ctx, ( int64_t )count );
}

// HPDF_Font_TextWidth( font, text, len ) --> aTextWidth
FUNC( HPDF_FONT_TEXTWIDTH )
{
   HPDF_Font font = ( HPDF_Font )parptr( ctx, 1 );
   const HPDF_BYTE *text = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT len = ( HPDF_UINT )parnint( ctx, 3 );

   hpdfRetTextWidth( ctx, HPDF_Font_TextWidth( font, text, len ) );
}

// HPDF_Free( pdf ) --> NIL
FUNC( HPDF_FREE )
{
   HPDF_Free( ( HPDF_Doc )parptr( ctx, 1 ) );
}

// HPDF_FreeDoc( pdf ) --> NIL
FUNC( HPDF_FREEDOC )
{
   HPDF_FreeDoc( ( HPDF_Doc )parptr( ctx, 1 ) );
}

// HPDF_FreeDocAll( pdf ) --> NIL
FUNC( HPDF_FREEDOCALL )
{
   HPDF_FreeDocAll( ( HPDF_Doc )parptr( ctx, 1 ) );
}

// HPDF_FreeTextAnnot_Set2PointCalloutLine( annot, startPoint, endPoint ) --> nStatus
FUNC( HPDF_FREETEXTANNOT_SET2POINTCALLOUTLINE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Point startPoint = hpdfPoint( paritem( ctx, 2 ) );
   HPDF_Point endPoint = hpdfPoint( paritem( ctx, 3 ) );

   retnint( ctx, ( int64_t )HPDF_FreeTextAnnot_Set2PointCalloutLine( annot, startPoint, endPoint ) );
}

// HPDF_FreeTextAnnot_Set3PointCalloutLine( annot, startPoint, kneePoint, endPoint ) --> nStatus
FUNC( HPDF_FREETEXTANNOT_SET3POINTCALLOUTLINE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Point startPoint = hpdfPoint( paritem( ctx, 2 ) );
   HPDF_Point kneePoint = hpdfPoint( paritem( ctx, 3 ) );
   HPDF_Point endPoint = hpdfPoint( paritem( ctx, 4 ) );

   retnint( ctx, ( int64_t )HPDF_FreeTextAnnot_Set3PointCalloutLine( annot, startPoint, kneePoint, endPoint ) );
}

// HPDF_FreeTextAnnot_SetDefaultStyle( annot, style ) --> nStatus
FUNC( HPDF_FREETEXTANNOT_SETDEFAULTSTYLE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   const char *style = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_FreeTextAnnot_SetDefaultStyle( annot, style ) );
}

// HPDF_FreeTextAnnot_SetLineEndingStyle( annot, startStyle, endStyle ) --> nStatus
FUNC( HPDF_FREETEXTANNOT_SETLINEENDINGSTYLE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_LineAnnotEndingStyle startStyle = ( HPDF_LineAnnotEndingStyle )parnint( ctx, 2 );
   HPDF_LineAnnotEndingStyle endStyle = ( HPDF_LineAnnotEndingStyle )parnint( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_FreeTextAnnot_SetLineEndingStyle( annot, startStyle, endStyle ) );
}

// Whole PDF file in memory
// HPDF_GetContents( pDoc, @cBuffer ) --> nStatus
FUNC( HPDF_GETCONTENTS )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_UINT32 size = 0;
   HPDF_STATUS status;
   HPDF_BYTE *buffer;

   status = HPDF_SaveToStream( pdf );
   if( status == HPDF_OK )
      size = HPDF_GetStreamSize( pdf );

   buffer = ( HPDF_BYTE * )xgrab( ( size_t )size + 1 );
   if( status == HPDF_OK )
      status = HPDF_GetContents( pdf, buffer, &size );

   if( status != HPDF_OK )
      size = 0;

   buffer[size] = '\0';
   storclen_buffer( ctx, ( char * )buffer, size, 2 );
   retnint( ctx, ( int64_t )status );
}

// HPDF_GetCurrentEncoder( pdf ) --> pEncoder
FUNC( HPDF_GETCURRENTENCODER )
{
   hpdfRetHandle( ctx, HPDF_GetCurrentEncoder( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetCurrentPage( pdf ) --> pPage
FUNC( HPDF_GETCURRENTPAGE )
{
   hpdfRetHandle( ctx, HPDF_GetCurrentPage( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetDocMMgr( doc ) --> pMMgr
FUNC( HPDF_GETDOCMMGR )
{
   hpdfRetHandle( ctx, HPDF_GetDocMMgr( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetEncoder( pdf, encoding_name ) --> pEncoder
FUNC( HPDF_GETENCODER )
{
   hpdfRetHandle( ctx, HPDF_GetEncoder( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_GetError( pdf ) --> nStatus
FUNC( HPDF_GETERROR )
{
   retnint( ctx, ( int64_t )HPDF_GetError( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetErrorDetail( pdf ) --> nStatus
FUNC( HPDF_GETERRORDETAIL )
{
   retnint( ctx, ( int64_t )HPDF_GetErrorDetail( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetFont( pdf, font_name, encoding_name ) --> pFont
FUNC( HPDF_GETFONT )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *fontName = hpdfString( ctx, 2 );
   const char *encodingName = hpdfString( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_GetFont( pdf, fontName, encodingName ) );
}

// HPDF_GetInfoAttr( pdf, type ) --> cValue
FUNC( HPDF_GETINFOATTR )
{
   hpdfRetString( ctx, HPDF_GetInfoAttr( ( HPDF_Doc )parptr( ctx, 1 ), ( HPDF_InfoType )parnint( ctx, 2 ) ) );
}

// HPDF_GetPageByIndex( pdf, index ) --> pPage
FUNC( HPDF_GETPAGEBYINDEX )
{
   hpdfRetHandle( ctx, HPDF_GetPageByIndex( ( HPDF_Doc )parptr( ctx, 1 ), ( HPDF_UINT )parnint( ctx, 2 ) ) );
}

// HPDF_GetPageLayout( pdf ) --> nValue
FUNC( HPDF_GETPAGELAYOUT )
{
   retnint( ctx, ( int64_t )HPDF_GetPageLayout( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetPageMMgr( page ) --> pMMgr
FUNC( HPDF_GETPAGEMMGR )
{
   hpdfRetHandle( ctx, HPDF_GetPageMMgr( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_GetPageMode( pdf ) --> nValue
FUNC( HPDF_GETPAGEMODE )
{
   retnint( ctx, ( int64_t )HPDF_GetPageMode( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetStreamSize( pdf ) --> nValue
FUNC( HPDF_GETSTREAMSIZE )
{
   retnint( ctx, ( int64_t )HPDF_GetStreamSize( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_GetTTFontDefFromFile( pdf, file_name, embedding ) --> pFontDef
FUNC( HPDF_GETTTFONTDEFFROMFILE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *fileName = hpdfString( ctx, 2 );
   HPDF_BOOL embedding = hpdfBool( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_GetTTFontDefFromFile( pdf, fileName, embedding ) );
}

// HPDF_GetVersion() --> cValue
FUNC( HPDF_GETVERSION )
{
   hpdfRetString( ctx, HPDF_GetVersion() );
}

// HPDF_GetViewerPreference( pdf ) --> nValue
FUNC( HPDF_GETVIEWERPREFERENCE )
{
   retnint( ctx, ( int64_t )HPDF_GetViewerPreference( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_HasDoc( pdf ) --> lValue
FUNC( HPDF_HASDOC )
{
   retl( ctx, HPDF_HasDoc( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_ICC_LoadIccFromMem( pdf, mmgr, iccdata, xref, numcomponent ) --> pOutputIntent
FUNC( HPDF_ICC_LOADICCFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_MMgr mmgr = ( HPDF_MMgr )parptr( ctx, 2 );
   HPDF_Stream iccdata = ( HPDF_Stream )parptr( ctx, 3 );
   HPDF_Xref xref = ( HPDF_Xref )parptr( ctx, 4 );
   int numcomponent = ( int )parnint( ctx, 5 );

   hpdfRetHandle( ctx, HPDF_ICC_LoadIccFromMem( pdf, mmgr, iccdata, xref, numcomponent ) );
}

// HPDF_Image_AddSMask( image, smask ) --> nStatus
FUNC( HPDF_IMAGE_ADDSMASK )
{
   HPDF_Image image = ( HPDF_Image )parptr( ctx, 1 );
   HPDF_Image smask = ( HPDF_Image )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Image_AddSMask( image, smask ) );
}

// HPDF_Image_GetBitsPerComponent( image ) --> nValue
FUNC( HPDF_IMAGE_GETBITSPERCOMPONENT )
{
   retnint( ctx, ( int64_t )HPDF_Image_GetBitsPerComponent( ( HPDF_Image )parptr( ctx, 1 ) ) );
}

// HPDF_Image_GetColorSpace( image ) --> cValue
FUNC( HPDF_IMAGE_GETCOLORSPACE )
{
   hpdfRetString( ctx, HPDF_Image_GetColorSpace( ( HPDF_Image )parptr( ctx, 1 ) ) );
}

// HPDF_Image_GetHeight( image ) --> nValue
FUNC( HPDF_IMAGE_GETHEIGHT )
{
   retnint( ctx, ( int64_t )HPDF_Image_GetHeight( ( HPDF_Image )parptr( ctx, 1 ) ) );
}

// HPDF_Image_GetSize( image ) --> aPoint
FUNC( HPDF_IMAGE_GETSIZE )
{
   hpdfRetPoint( ctx, HPDF_Image_GetSize( ( HPDF_Image )parptr( ctx, 1 ) ) );
}

// Size of an image as { nWidth, nHeight }
// HPDF_Image_GetSize2( pImage, @aSize ) --> nStatus
FUNC( HPDF_IMAGE_GETSIZE2 )
{
   HPDF_Point size = { 0, 0 };
   HPDF_STATUS status = HPDF_Image_GetSize2( ( HPDF_Image )parptr( ctx, 1 ), &size );

   hpdfStorePoint( ctx, 2, size );
   retnint( ctx, ( int64_t )status );
}

// HPDF_Image_GetWidth( image ) --> nValue
FUNC( HPDF_IMAGE_GETWIDTH )
{
   retnint( ctx, ( int64_t )HPDF_Image_GetWidth( ( HPDF_Image )parptr( ctx, 1 ) ) );
}

// HPDF_Image_LoadRaw1BitImageFromMem( pdf, buf, width, height, line_width, black_is1, top_is_first ) --> pImage
FUNC( HPDF_IMAGE_LOADRAW1BITIMAGEFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buf = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT width = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_UINT height = ( HPDF_UINT )parnint( ctx, 4 );
   HPDF_UINT lineWidth = ( HPDF_UINT )parnint( ctx, 5 );
   HPDF_BOOL blackIs1 = hpdfBool( ctx, 6 );
   HPDF_BOOL topIsFirst = hpdfBool( ctx, 7 );
   HPDF_Image image;

   image = HPDF_Image_LoadRaw1BitImageFromMem( pdf, buf, width, height, lineWidth, blackIs1, topIsFirst );
   hpdfRetHandle( ctx, image );
}

// HPDF_Image_SetColorMask( image, rmin, rmax, gmin, gmax, bmin, bmax ) --> nStatus
FUNC( HPDF_IMAGE_SETCOLORMASK )
{
   HPDF_Image image = ( HPDF_Image )parptr( ctx, 1 );
   HPDF_UINT rmin = ( HPDF_UINT )parnint( ctx, 2 );
   HPDF_UINT rmax = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_UINT gmin = ( HPDF_UINT )parnint( ctx, 4 );
   HPDF_UINT gmax = ( HPDF_UINT )parnint( ctx, 5 );
   HPDF_UINT bmin = ( HPDF_UINT )parnint( ctx, 6 );
   HPDF_UINT bmax = ( HPDF_UINT )parnint( ctx, 7 );

   retnint( ctx, ( int64_t )HPDF_Image_SetColorMask( image, rmin, rmax, gmin, gmax, bmin, bmax ) );
}

// HPDF_Image_SetMaskImage( image, mask_image ) --> nStatus
FUNC( HPDF_IMAGE_SETMASKIMAGE )
{
   HPDF_Image image = ( HPDF_Image )parptr( ctx, 1 );
   HPDF_Image maskImage = ( HPDF_Image )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Image_SetMaskImage( image, maskImage ) );
}

// HPDF_InsertPage( pdf, page ) --> pPage
FUNC( HPDF_INSERTPAGE )
{
   hpdfRetHandle( ctx, HPDF_InsertPage( ( HPDF_Doc )parptr( ctx, 1 ), ( HPDF_Page )parptr( ctx, 2 ) ) );
}

// HPDF_LineAnnot_SetCaption( annot, showCaption, position, horzOffset, vertOffset ) --> nStatus
FUNC( HPDF_LINEANNOT_SETCAPTION )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_BOOL showCaption = hpdfBool( ctx, 2 );
   HPDF_LineAnnotCapPosition position = ( HPDF_LineAnnotCapPosition )parnint( ctx, 3 );
   HPDF_INT horzOffset = ( HPDF_INT )parnint( ctx, 4 );
   HPDF_INT vertOffset = ( HPDF_INT )parnint( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_LineAnnot_SetCaption( annot, showCaption, position, horzOffset, vertOffset ) );
}

// HPDF_LineAnnot_SetLeader( annot, leaderLen, leaderExtLen, leaderOffsetLen ) --> nStatus
FUNC( HPDF_LINEANNOT_SETLEADER )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_INT leaderLen = ( HPDF_INT )parnint( ctx, 2 );
   HPDF_INT leaderExtLen = ( HPDF_INT )parnint( ctx, 3 );
   HPDF_INT leaderOffsetLen = ( HPDF_INT )parnint( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_LineAnnot_SetLeader( annot, leaderLen, leaderExtLen, leaderOffsetLen ) );
}

// HPDF_LineAnnot_SetPosition( annot, startPoint, startStyle, endPoint, endStyle ) --> nStatus
FUNC( HPDF_LINEANNOT_SETPOSITION )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Point startPoint = hpdfPoint( paritem( ctx, 2 ) );
   HPDF_LineAnnotEndingStyle startStyle = ( HPDF_LineAnnotEndingStyle )parnint( ctx, 3 );
   HPDF_Point endPoint = hpdfPoint( paritem( ctx, 4 ) );
   HPDF_LineAnnotEndingStyle endStyle = ( HPDF_LineAnnotEndingStyle )parnint( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_LineAnnot_SetPosition( annot, startPoint, startStyle, endPoint, endStyle ) );
}

// HPDF_LinkAnnot_SetBorderStyle( annot, width, dash_on, dash_off ) --> nStatus
FUNC( HPDF_LINKANNOT_SETBORDERSTYLE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_UINT16 dashOn = ( HPDF_UINT16 )parnint( ctx, 3 );
   HPDF_UINT16 dashOff = ( HPDF_UINT16 )parnint( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_LinkAnnot_SetBorderStyle( annot, width, dashOn, dashOff ) );
}

// HPDF_LinkAnnot_SetHighlightMode( annot, mode ) --> nStatus
FUNC( HPDF_LINKANNOT_SETHIGHLIGHTMODE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_AnnotHighlightMode mode = ( HPDF_AnnotHighlightMode )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_LinkAnnot_SetHighlightMode( annot, mode ) );
}

// HPDF_LinkAnnot_SetJavaScript( annot, javascript ) --> nStatus
FUNC( HPDF_LINKANNOT_SETJAVASCRIPT )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_JavaScript javascript = ( HPDF_JavaScript )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_LinkAnnot_SetJavaScript( annot, javascript ) );
}

// HPDF_LoadIccProfileFromFile( pdf, icc_file_name, numcomponent ) --> pOutputIntent
FUNC( HPDF_LOADICCPROFILEFROMFILE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *iccFileName = hpdfString( ctx, 2 );
   int numcomponent = ( int )parnint( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_LoadIccProfileFromFile( pdf, iccFileName, numcomponent ) );
}

// HPDF_LoadJpegImageFromFile( pdf, filename ) --> pImage
FUNC( HPDF_LOADJPEGIMAGEFROMFILE )
{
   hpdfRetHandle( ctx, HPDF_LoadJpegImageFromFile( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_LoadJpegImageFromMem( pdf, buffer, size ) --> pImage
FUNC( HPDF_LOADJPEGIMAGEFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buffer = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT size = ( HPDF_UINT )parnint( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_LoadJpegImageFromMem( pdf, buffer, size ) );
}

// HPDF_LoadPngImageFromFile( pdf, filename ) --> pImage
FUNC( HPDF_LOADPNGIMAGEFROMFILE )
{
   hpdfRetHandle( ctx, HPDF_LoadPngImageFromFile( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_LoadPngImageFromFile2( pdf, filename ) --> pImage
FUNC( HPDF_LOADPNGIMAGEFROMFILE2 )
{
   hpdfRetHandle( ctx, HPDF_LoadPngImageFromFile2( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_LoadPngImageFromMem( pdf, buffer, size ) --> pImage
FUNC( HPDF_LOADPNGIMAGEFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buffer = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT size = ( HPDF_UINT )parnint( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_LoadPngImageFromMem( pdf, buffer, size ) );
}

// HPDF_LoadRawImageFromFile( pdf, filename, width, height, color_space ) --> pImage
FUNC( HPDF_LOADRAWIMAGEFROMFILE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *filename = hpdfString( ctx, 2 );
   HPDF_UINT width = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_UINT height = ( HPDF_UINT )parnint( ctx, 4 );
   HPDF_ColorSpace colorSpace = ( HPDF_ColorSpace )parnint( ctx, 5 );

   hpdfRetHandle( ctx, HPDF_LoadRawImageFromFile( pdf, filename, width, height, colorSpace ) );
}

// HPDF_LoadRawImageFromMem( pdf, buf, width, height, color_space, bits_per_component ) --> pImage
FUNC( HPDF_LOADRAWIMAGEFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buf = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT width = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_UINT height = ( HPDF_UINT )parnint( ctx, 4 );
   HPDF_ColorSpace colorSpace = ( HPDF_ColorSpace )parnint( ctx, 5 );
   HPDF_UINT bitsPerComponent = ( HPDF_UINT )parnint( ctx, 6 );

   hpdfRetHandle( ctx, HPDF_LoadRawImageFromMem( pdf, buf, width, height, colorSpace, bitsPerComponent ) );
}

// HPDF_LoadTTFontFromFile( pdf, file_name, embedding ) --> cValue
FUNC( HPDF_LOADTTFONTFROMFILE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *fileName = hpdfString( ctx, 2 );
   HPDF_BOOL embedding = hpdfBool( ctx, 3 );

   hpdfRetString( ctx, HPDF_LoadTTFontFromFile( pdf, fileName, embedding ) );
}

// HPDF_LoadTTFontFromFile2( pdf, file_name, index, embedding ) --> cValue
FUNC( HPDF_LOADTTFONTFROMFILE2 )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *fileName = hpdfString( ctx, 2 );
   HPDF_UINT index = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_BOOL embedding = hpdfBool( ctx, 4 );

   hpdfRetString( ctx, HPDF_LoadTTFontFromFile2( pdf, fileName, index, embedding ) );
}

// HPDF_LoadTTFontFromMemory( pdf, buffer, size, embedding ) --> cValue
FUNC( HPDF_LOADTTFONTFROMMEMORY )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buffer = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT size = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_BOOL embedding = hpdfBool( ctx, 4 );

   hpdfRetString( ctx, HPDF_LoadTTFontFromMemory( pdf, buffer, size, embedding ) );
}

// HPDF_LoadType1FontFromFile( pdf, afm_file_name, data_file_name ) --> cValue
FUNC( HPDF_LOADTYPE1FONTFROMFILE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *afmFileName = hpdfString( ctx, 2 );
   const char *dataFileName = hpdfString( ctx, 3 );

   hpdfRetString( ctx, HPDF_LoadType1FontFromFile( pdf, afmFileName, dataFileName ) );
}

// HPDF_LoadU3DFromFile( pdf, filename ) --> pImage
FUNC( HPDF_LOADU3DFROMFILE )
{
   hpdfRetHandle( ctx, HPDF_LoadU3DFromFile( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_LoadU3DFromMem( pdf, buffer, size ) --> pImage
FUNC( HPDF_LOADU3DFROMMEM )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const HPDF_BYTE *buffer = ( const HPDF_BYTE * )hpdfString( ctx, 2 );
   HPDF_UINT size = ( HPDF_UINT )parnint( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_LoadU3DFromMem( pdf, buffer, size ) );
}

// HPDF_MarkupAnnot_SetCloudEffect( annot, cloudIntensity ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETCLOUDEFFECT )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_INT cloudIntensity = ( HPDF_INT )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetCloudEffect( annot, cloudIntensity ) );
}

// HPDF_MarkupAnnot_SetCreationDate( annot, value ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETCREATIONDATE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Date value = hpdfDate( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetCreationDate( annot, value ) );
}

// HPDF_MarkupAnnot_SetIntent( annot, intent ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETINTENT )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_AnnotIntent intent = ( HPDF_AnnotIntent )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetIntent( annot, intent ) );
}

// HPDF_MarkupAnnot_SetInteriorCMYKColor( annot, color ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETINTERIORCMYKCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_CMYKColor color = hpdfCMYKColor( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetInteriorCMYKColor( annot, color ) );
}

// HPDF_MarkupAnnot_SetInteriorGrayColor( annot, color ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETINTERIORGRAYCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_REAL color = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetInteriorGrayColor( annot, color ) );
}

// HPDF_MarkupAnnot_SetInteriorRGBColor( annot, color ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETINTERIORRGBCOLOR )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_RGBColor color = hpdfRGBColor( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetInteriorRGBColor( annot, color ) );
}

// HPDF_MarkupAnnot_SetInteriorTransparent( annot ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETINTERIORTRANSPARENT )
{
   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetInteriorTransparent( ( HPDF_Annotation )parptr( ctx, 1 ) ) );
}

// HPDF_MarkupAnnot_SetPopup( annot, popup ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETPOPUP )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Annotation popup = ( HPDF_Annotation )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetPopup( annot, popup ) );
}

// HPDF_MarkupAnnot_SetRectDiff( annot, rect ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETRECTDIFF )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetRectDiff( annot, rect ) );
}

// HPDF_MarkupAnnot_SetSubject( annot, name ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETSUBJECT )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   const char *name = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetSubject( annot, name ) );
}

// HPDF_MarkupAnnot_SetTitle( annot, name ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETTITLE )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   const char *name = hpdfString( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetTitle( annot, name ) );
}

// HPDF_MarkupAnnot_SetTransparency( annot, value ) --> nStatus
FUNC( HPDF_MARKUPANNOT_SETTRANSPARENCY )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_MarkupAnnot_SetTransparency( annot, value ) );
}

// Create a document; errors are read with HPDF_GetError() and HPDF_GetErrorDetail(), a C error handler
// cannot be given
// HPDF_New() --> pDoc | NIL
FUNC( HPDF_NEW )
{
   hpdfRetHandle( ctx, HPDF_New( NULL, NULL ) );
}

// HPDF_NewDoc( pdf ) --> nStatus
FUNC( HPDF_NEWDOC )
{
   retnint( ctx, ( int64_t )HPDF_NewDoc( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// Create a document with a memory pool of nMemPoolBufSize bytes; the handlers must be NIL
// HPDF_NewEx( NIL, NIL, NIL, nMemPoolBufSize, NIL ) --> pDoc | NIL
FUNC( HPDF_NEWEX )
{
   hpdfRetHandle( ctx, HPDF_NewEx( NULL, NULL, NULL, ( HPDF_UINT )parnint( ctx, 4 ), NULL ) );
}

// HPDF_Outline_SetDestination( outline, dst ) --> nStatus
FUNC( HPDF_OUTLINE_SETDESTINATION )
{
   HPDF_Outline outline = ( HPDF_Outline )parptr( ctx, 1 );
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Outline_SetDestination( outline, dst ) );
}

// HPDF_Outline_SetOpened( outline, opened ) --> nStatus
FUNC( HPDF_OUTLINE_SETOPENED )
{
   retnint( ctx, ( int64_t )HPDF_Outline_SetOpened( ( HPDF_Outline )parptr( ctx, 1 ), hpdfBool( ctx, 2 ) ) );
}

// HPDF_Page_Arc( page, x, y, ray, ang1, ang2 ) --> nStatus
FUNC( HPDF_PAGE_ARC )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL ray = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL ang1 = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL ang2 = ( HPDF_REAL )parnd( ctx, 6 );

   retnint( ctx, ( int64_t )HPDF_Page_Arc( page, x, y, ray, ang1, ang2 ) );
}

// HPDF_Page_BeginText( page ) --> nStatus
FUNC( HPDF_PAGE_BEGINTEXT )
{
   retnint( ctx, ( int64_t )HPDF_Page_BeginText( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Circle( page, x, y, ray ) --> nStatus
FUNC( HPDF_PAGE_CIRCLE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL ray = ( HPDF_REAL )parnd( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_Circle( page, x, y, ray ) );
}

// HPDF_Page_Clip( page ) --> nStatus
FUNC( HPDF_PAGE_CLIP )
{
   retnint( ctx, ( int64_t )HPDF_Page_Clip( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_ClosePath( page ) --> nStatus
FUNC( HPDF_PAGE_CLOSEPATH )
{
   retnint( ctx, ( int64_t )HPDF_Page_ClosePath( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_ClosePathEofillStroke( page ) --> nStatus
FUNC( HPDF_PAGE_CLOSEPATHEOFILLSTROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_ClosePathEofillStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_ClosePathFillStroke( page ) --> nStatus
FUNC( HPDF_PAGE_CLOSEPATHFILLSTROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_ClosePathFillStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_ClosePathStroke( page ) --> nStatus
FUNC( HPDF_PAGE_CLOSEPATHSTROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_ClosePathStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Concat( page, a, b, c, d, x, y ) --> nStatus
FUNC( HPDF_PAGE_CONCAT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL a = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL b = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL c = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL d = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 6 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 7 );

   retnint( ctx, ( int64_t )HPDF_Page_Concat( page, a, b, c, d, x, y ) );
}

// HPDF_Page_Create3DAnnot( page, rect, tb, np, u3d, ap ) --> pAnnotation
FUNC( HPDF_PAGE_CREATE3DANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   HPDF_BOOL tb = hpdfBool( ctx, 3 );
   HPDF_BOOL np = hpdfBool( ctx, 4 );
   HPDF_U3D u3d = ( HPDF_U3D )parptr( ctx, 5 );
   HPDF_Image ap = ( HPDF_Image )parptr( ctx, 6 );

   hpdfRetHandle( ctx, HPDF_Page_Create3DAnnot( page, rect, tb, np, u3d, ap ) );
}

// HPDF_Page_Create3DAnnotExData( page ) --> pExData
FUNC( HPDF_PAGE_CREATE3DANNOTEXDATA )
{
   hpdfRetHandle( ctx, HPDF_Page_Create3DAnnotExData( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Create3DC3DMeasure( page, firstanchorpoint, textanchorpoint ) --> p3DMeasure
FUNC( HPDF_PAGE_CREATE3DC3DMEASURE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Point3D firstanchorpoint = hpdfPoint3D( paritem( ctx, 2 ) );
   HPDF_Point3D textanchorpoint = hpdfPoint3D( paritem( ctx, 3 ) );

   hpdfRetHandle( ctx, HPDF_Page_Create3DC3DMeasure( page, firstanchorpoint, textanchorpoint ) );
}

// HPDF_Page_Create3DView( page, u3d, annot3d, name ) --> pDict
FUNC( HPDF_PAGE_CREATE3DVIEW )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_U3D u3d = ( HPDF_U3D )parptr( ctx, 2 );
   HPDF_Annotation annot3d = ( HPDF_Annotation )parptr( ctx, 3 );
   const char *name = hpdfString( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_Create3DView( page, u3d, annot3d, name ) );
}

// HPDF_Page_CreateCircleAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATECIRCLEANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateCircleAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateDestination( page ) --> pDestination
FUNC( HPDF_PAGE_CREATEDESTINATION )
{
   hpdfRetHandle( ctx, HPDF_Page_CreateDestination( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_CreateFreeTextAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEFREETEXTANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateFreeTextAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateHighlightAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEHIGHLIGHTANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateHighlightAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateLineAnnot( page, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATELINEANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   const char *text = hpdfString( ctx, 2 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_Page_CreateLineAnnot( page, text, encoder ) );
}

// HPDF_Page_CreateLinkAnnot( page, rect, dst ) --> pAnnotation
FUNC( HPDF_PAGE_CREATELINKANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   HPDF_Destination dst = ( HPDF_Destination )parptr( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_Page_CreateLinkAnnot( page, rect, dst ) );
}

// HPDF_Page_CreatePD33DMeasure( page, annotationPlaneNormal, firstAnchorPoint, secondAnchorPoint,
//                               leaderLinesDirection, measurementValuePoint, textYDirection, value,
//                               unitsString ) --> p3DMeasure
FUNC( HPDF_PAGE_CREATEPD33DMEASURE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Point3D normal = hpdfPoint3D( paritem( ctx, 2 ) );
   HPDF_Point3D first = hpdfPoint3D( paritem( ctx, 3 ) );
   HPDF_Point3D second = hpdfPoint3D( paritem( ctx, 4 ) );
   HPDF_Point3D leader = hpdfPoint3D( paritem( ctx, 5 ) );
   HPDF_Point3D valuePoint = hpdfPoint3D( paritem( ctx, 6 ) );
   HPDF_Point3D textY = hpdfPoint3D( paritem( ctx, 7 ) );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 8 );
   const char *units = hpdfString( ctx, 9 );
   HPDF_3DMeasure measure;

   measure = HPDF_Page_CreatePD33DMeasure( page, normal, first, second, leader, valuePoint, textY, value, units );
   hpdfRetHandle( ctx, measure );
}

// HPDF_Page_CreatePopupAnnot( page, rect, parent ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEPOPUPANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   HPDF_Annotation parent = ( HPDF_Annotation )parptr( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_Page_CreatePopupAnnot( page, rect, parent ) );
}

// HPDF_Page_CreateProjectionAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEPROJECTIONANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateProjectionAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateSquareAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATESQUAREANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateSquareAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateSquigglyAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATESQUIGGLYANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateSquigglyAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateStampAnnot( page, rect, name, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATESTAMPANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   HPDF_StampAnnotName name = ( HPDF_StampAnnotName )parnint( ctx, 3 );
   const char *text = hpdfString( ctx, 4 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 5 );

   hpdfRetHandle( ctx, HPDF_Page_CreateStampAnnot( page, rect, name, text, encoder ) );
}

// HPDF_Page_CreateStrikeOutAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATESTRIKEOUTANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateStrikeOutAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateTextAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATETEXTANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateTextAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateUnderlineAnnot( page, rect, text, encoder ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEUNDERLINEANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *text = hpdfString( ctx, 3 );
   HPDF_Encoder encoder = ( HPDF_Encoder )parptr( ctx, 4 );

   hpdfRetHandle( ctx, HPDF_Page_CreateUnderlineAnnot( page, rect, text, encoder ) );
}

// HPDF_Page_CreateURILinkAnnot( page, rect, uri ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEURILINKANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );
   const char *uri = hpdfString( ctx, 3 );

   hpdfRetHandle( ctx, HPDF_Page_CreateURILinkAnnot( page, rect, uri ) );
}

// HPDF_Page_CreateWidgetAnnot( page, rect ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEWIDGETANNOT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 2 ) );

   hpdfRetHandle( ctx, HPDF_Page_CreateWidgetAnnot( page, rect ) );
}

// HPDF_Page_CreateWidgetAnnot_WhiteOnlyWhilePrint( pdf, page, rect ) --> pAnnotation
FUNC( HPDF_PAGE_CREATEWIDGETANNOT_WHITEONLYWHILEPRINT )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 2 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 3 ) );

   hpdfRetHandle( ctx, HPDF_Page_CreateWidgetAnnot_WhiteOnlyWhilePrint( pdf, page, rect ) );
}

// HPDF_Page_CreateXObjectAsWhiteRect( pdf, page, rect ) --> pXObject
FUNC( HPDF_PAGE_CREATEXOBJECTASWHITERECT )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 2 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 3 ) );

   hpdfRetHandle( ctx, HPDF_Page_CreateXObjectAsWhiteRect( pdf, page, rect ) );
}

// HPDF_Page_CreateXObjectFromImage( pdf, page, rect, image, zoom ) --> pXObject
FUNC( HPDF_PAGE_CREATEXOBJECTFROMIMAGE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 2 );
   HPDF_Rect rect = hpdfRect( paritem( ctx, 3 ) );
   HPDF_Image image = ( HPDF_Image )parptr( ctx, 4 );
   HPDF_BOOL zoom = hpdfBool( ctx, 5 );

   hpdfRetHandle( ctx, HPDF_Page_CreateXObjectFromImage( pdf, page, rect, image, zoom ) );
}

// HPDF_Page_CurveTo( page, x1, y1, x2, y2, x3, y3 ) --> nStatus
FUNC( HPDF_PAGE_CURVETO )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x1 = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y1 = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL x2 = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL y2 = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL x3 = ( HPDF_REAL )parnd( ctx, 6 );
   HPDF_REAL y3 = ( HPDF_REAL )parnd( ctx, 7 );

   retnint( ctx, ( int64_t )HPDF_Page_CurveTo( page, x1, y1, x2, y2, x3, y3 ) );
}

// HPDF_Page_CurveTo2( page, x2, y2, x3, y3 ) --> nStatus
FUNC( HPDF_PAGE_CURVETO2 )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x2 = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y2 = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL x3 = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL y3 = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_CurveTo2( page, x2, y2, x3, y3 ) );
}

// HPDF_Page_CurveTo3( page, x1, y1, x3, y3 ) --> nStatus
FUNC( HPDF_PAGE_CURVETO3 )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x1 = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y1 = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL x3 = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL y3 = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_CurveTo3( page, x1, y1, x3, y3 ) );
}

// HPDF_Page_DrawImage( page, image, x, y, width, height ) --> nStatus
FUNC( HPDF_PAGE_DRAWIMAGE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Image image = ( HPDF_Image )parptr( ctx, 2 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL height = ( HPDF_REAL )parnd( ctx, 6 );

   retnint( ctx, ( int64_t )HPDF_Page_DrawImage( page, image, x, y, width, height ) );
}

// HPDF_Page_Ellipse( page, x, y, xray, yray ) --> nStatus
FUNC( HPDF_PAGE_ELLIPSE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL xray = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL yray = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_Ellipse( page, x, y, xray, yray ) );
}

// HPDF_Page_EndPath( page ) --> nStatus
FUNC( HPDF_PAGE_ENDPATH )
{
   retnint( ctx, ( int64_t )HPDF_Page_EndPath( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_EndText( page ) --> nStatus
FUNC( HPDF_PAGE_ENDTEXT )
{
   retnint( ctx, ( int64_t )HPDF_Page_EndText( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Eoclip( page ) --> nStatus
FUNC( HPDF_PAGE_EOCLIP )
{
   retnint( ctx, ( int64_t )HPDF_Page_Eoclip( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Eofill( page ) --> nStatus
FUNC( HPDF_PAGE_EOFILL )
{
   retnint( ctx, ( int64_t )HPDF_Page_Eofill( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_EofillStroke( page ) --> nStatus
FUNC( HPDF_PAGE_EOFILLSTROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_EofillStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_ExecuteXObject( page, obj ) --> nStatus
FUNC( HPDF_PAGE_EXECUTEXOBJECT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_XObject obj = ( HPDF_XObject )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_ExecuteXObject( page, obj ) );
}

// HPDF_Page_Fill( page ) --> nStatus
FUNC( HPDF_PAGE_FILL )
{
   retnint( ctx, ( int64_t )HPDF_Page_Fill( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_FillStroke( page ) --> nStatus
FUNC( HPDF_PAGE_FILLSTROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_FillStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCharSpace( page ) --> nValue
FUNC( HPDF_PAGE_GETCHARSPACE )
{
   retnd( ctx, ( double )HPDF_Page_GetCharSpace( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCMYKFill( page ) --> aCMYKColor
FUNC( HPDF_PAGE_GETCMYKFILL )
{
   hpdfRetCMYKColor( ctx, HPDF_Page_GetCMYKFill( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCMYKStroke( page ) --> aCMYKColor
FUNC( HPDF_PAGE_GETCMYKSTROKE )
{
   hpdfRetCMYKColor( ctx, HPDF_Page_GetCMYKStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCurrentFont( page ) --> pFont
FUNC( HPDF_PAGE_GETCURRENTFONT )
{
   hpdfRetHandle( ctx, HPDF_Page_GetCurrentFont( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCurrentFontSize( page ) --> nValue
FUNC( HPDF_PAGE_GETCURRENTFONTSIZE )
{
   retnd( ctx, ( double )HPDF_Page_GetCurrentFontSize( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetCurrentPos( page ) --> aPoint
FUNC( HPDF_PAGE_GETCURRENTPOS )
{
   hpdfRetPoint( ctx, HPDF_Page_GetCurrentPos( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// Current position of the path as { nX, nY }
// HPDF_Page_GetCurrentPos2( pPage, @aPos ) --> nStatus
FUNC( HPDF_PAGE_GETCURRENTPOS2 )
{
   HPDF_Point pos = { 0, 0 };
   HPDF_STATUS status = HPDF_Page_GetCurrentPos2( ( HPDF_Page )parptr( ctx, 1 ), &pos );

   hpdfStorePoint( ctx, 2, pos );
   retnint( ctx, ( int64_t )status );
}

// HPDF_Page_GetCurrentTextPos( page ) --> aPoint
FUNC( HPDF_PAGE_GETCURRENTTEXTPOS )
{
   hpdfRetPoint( ctx, HPDF_Page_GetCurrentTextPos( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// Current position of the text as { nX, nY }
// HPDF_Page_GetCurrentTextPos2( pPage, @aPos ) --> nStatus
FUNC( HPDF_PAGE_GETCURRENTTEXTPOS2 )
{
   HPDF_Point pos = { 0, 0 };
   HPDF_STATUS status = HPDF_Page_GetCurrentTextPos2( ( HPDF_Page )parptr( ctx, 1 ), &pos );

   hpdfStorePoint( ctx, 2, pos );
   retnint( ctx, ( int64_t )status );
}

// HPDF_Page_GetDash( page ) --> aDashMode
FUNC( HPDF_PAGE_GETDASH )
{
   hpdfRetDashMode( ctx, HPDF_Page_GetDash( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetFillingColorSpace( page ) --> nValue
FUNC( HPDF_PAGE_GETFILLINGCOLORSPACE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetFillingColorSpace( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetFlat( page ) --> nValue
FUNC( HPDF_PAGE_GETFLAT )
{
   retnd( ctx, ( double )HPDF_Page_GetFlat( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetGMode( page ) --> nValue
FUNC( HPDF_PAGE_GETGMODE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetGMode( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetGrayFill( page ) --> nValue
FUNC( HPDF_PAGE_GETGRAYFILL )
{
   retnd( ctx, ( double )HPDF_Page_GetGrayFill( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetGrayStroke( page ) --> nValue
FUNC( HPDF_PAGE_GETGRAYSTROKE )
{
   retnd( ctx, ( double )HPDF_Page_GetGrayStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetGStateDepth( page ) --> nValue
FUNC( HPDF_PAGE_GETGSTATEDEPTH )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetGStateDepth( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetHeight( page ) --> nValue
FUNC( HPDF_PAGE_GETHEIGHT )
{
   retnd( ctx, ( double )HPDF_Page_GetHeight( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetHorizontalScalling( page ) --> nValue
FUNC( HPDF_PAGE_GETHORIZONTALSCALLING )
{
   retnd( ctx, ( double )HPDF_Page_GetHorizontalScalling( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetLineCap( page ) --> nValue
FUNC( HPDF_PAGE_GETLINECAP )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetLineCap( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetLineJoin( page ) --> nValue
FUNC( HPDF_PAGE_GETLINEJOIN )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetLineJoin( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetLineWidth( page ) --> nValue
FUNC( HPDF_PAGE_GETLINEWIDTH )
{
   retnd( ctx, ( double )HPDF_Page_GetLineWidth( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetMiterLimit( page ) --> nValue
FUNC( HPDF_PAGE_GETMITERLIMIT )
{
   retnd( ctx, ( double )HPDF_Page_GetMiterLimit( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetRGBFill( page ) --> aRGBColor
FUNC( HPDF_PAGE_GETRGBFILL )
{
   hpdfRetRGBColor( ctx, HPDF_Page_GetRGBFill( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetRGBStroke( page ) --> aRGBColor
FUNC( HPDF_PAGE_GETRGBSTROKE )
{
   hpdfRetRGBColor( ctx, HPDF_Page_GetRGBStroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetStrokingColorSpace( page ) --> nValue
FUNC( HPDF_PAGE_GETSTROKINGCOLORSPACE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetStrokingColorSpace( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTextLeading( page ) --> nValue
FUNC( HPDF_PAGE_GETTEXTLEADING )
{
   retnd( ctx, ( double )HPDF_Page_GetTextLeading( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTextMatrix( page ) --> aTransMatrix
FUNC( HPDF_PAGE_GETTEXTMATRIX )
{
   hpdfRetTransMatrix( ctx, HPDF_Page_GetTextMatrix( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTextRaise( page ) --> nValue
FUNC( HPDF_PAGE_GETTEXTRAISE )
{
   retnd( ctx, ( double )HPDF_Page_GetTextRaise( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTextRenderingMode( page ) --> nValue
FUNC( HPDF_PAGE_GETTEXTRENDERINGMODE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GetTextRenderingMode( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTextRise( page ) --> nValue
FUNC( HPDF_PAGE_GETTEXTRISE )
{
   retnd( ctx, ( double )HPDF_Page_GetTextRise( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetTransMatrix( page ) --> aTransMatrix
FUNC( HPDF_PAGE_GETTRANSMATRIX )
{
   hpdfRetTransMatrix( ctx, HPDF_Page_GetTransMatrix( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetWidth( page ) --> nValue
FUNC( HPDF_PAGE_GETWIDTH )
{
   retnd( ctx, ( double )HPDF_Page_GetWidth( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GetWordSpace( page ) --> nValue
FUNC( HPDF_PAGE_GETWORDSPACE )
{
   retnd( ctx, ( double )HPDF_Page_GetWordSpace( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GRestore( page ) --> nStatus
FUNC( HPDF_PAGE_GRESTORE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GRestore( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_GSave( page ) --> nStatus
FUNC( HPDF_PAGE_GSAVE )
{
   retnint( ctx, ( int64_t )HPDF_Page_GSave( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_Insert_Shared_Content_Stream( page, shared_stream ) --> nStatus
FUNC( HPDF_PAGE_INSERT_SHARED_CONTENT_STREAM )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Dict sharedStream = ( HPDF_Dict )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_Insert_Shared_Content_Stream( page, sharedStream ) );
}

// HPDF_Page_LineTo( page, x, y ) --> nStatus
FUNC( HPDF_PAGE_LINETO )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_LineTo( page, x, y ) );
}

// Number of bytes of the text that fit into nWidth with the font of the page; nRealWidth gets their width
// HPDF_Page_MeasureText( pPage, cText, nWidth, lWordWrap, @nRealWidth ) --> nBytes
FUNC( HPDF_PAGE_MEASURETEXT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   const char *text = hpdfString( ctx, 2 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_BOOL wordWrap = hpdfBool( ctx, 4 );
   HPDF_REAL realWidth = 0;
   HPDF_UINT count;

   count = HPDF_Page_MeasureText( page, text, width, wordWrap, &realWidth );
   stornd( ctx, ( double )realWidth, 5 );
   retnint( ctx, ( int64_t )count );
}

// HPDF_Page_MoveTextPos( page, x, y ) --> nStatus
FUNC( HPDF_PAGE_MOVETEXTPOS )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_MoveTextPos( page, x, y ) );
}

// HPDF_Page_MoveTextPos2( page, x, y ) --> nStatus
FUNC( HPDF_PAGE_MOVETEXTPOS2 )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_MoveTextPos2( page, x, y ) );
}

// HPDF_Page_MoveTo( page, x, y ) --> nStatus
FUNC( HPDF_PAGE_MOVETO )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_MoveTo( page, x, y ) );
}

// HPDF_Page_MoveToNextLine( page ) --> nStatus
FUNC( HPDF_PAGE_MOVETONEXTLINE )
{
   retnint( ctx, ( int64_t )HPDF_Page_MoveToNextLine( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// Start a new content stream of the page; pStream gets it
// HPDF_Page_New_Content_Stream( pPage, @pStream ) --> nStatus
FUNC( HPDF_PAGE_NEW_CONTENT_STREAM )
{
   HPDF_Dict stream = NULL;
   HPDF_STATUS status = HPDF_Page_New_Content_Stream( ( HPDF_Page )parptr( ctx, 1 ), &stream );

   storptr( ctx, stream, 2 );
   retnint( ctx, ( int64_t )status );
}

// HPDF_Page_Rectangle( page, x, y, width, height ) --> nStatus
FUNC( HPDF_PAGE_RECTANGLE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL width = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL height = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_Rectangle( page, x, y, width, height ) );
}

// HPDF_Page_SetBoundary( page, boundary, left, bottom, right, top ) --> nStatus
FUNC( HPDF_PAGE_SETBOUNDARY )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_PageBoundary boundary = ( HPDF_PageBoundary )parnint( ctx, 2 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL bottom = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL right = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 6 );

   retnint( ctx, ( int64_t )HPDF_Page_SetBoundary( page, boundary, left, bottom, right, top ) );
}

// HPDF_Page_SetCharSpace( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETCHARSPACE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetCharSpace( page, value ) );
}

// HPDF_Page_SetCMYKFill( page, c, m, y, k ) --> nStatus
FUNC( HPDF_PAGE_SETCMYKFILL )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL c = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL m = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL k = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_SetCMYKFill( page, c, m, y, k ) );
}

// HPDF_Page_SetCMYKStroke( page, c, m, y, k ) --> nStatus
FUNC( HPDF_PAGE_SETCMYKSTROKE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL c = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL m = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL k = ( HPDF_REAL )parnd( ctx, 5 );

   retnint( ctx, ( int64_t )HPDF_Page_SetCMYKStroke( page, c, m, y, k ) );
}

// HPDF_Page_SetDash( page, dash_ptn, num_param, phase ) --> nStatus
FUNC( HPDF_PAGE_SETDASH )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL *dashPtn = hpdfReals( paritem( ctx, 2 ) );
   HPDF_UINT numParam = ( HPDF_UINT )parnint( ctx, 3 );
   HPDF_REAL phase = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_STATUS result = HPDF_Page_SetDash( page, dashPtn, numParam, phase );

   xfree( dashPtn );
   retnint( ctx, ( int64_t )result );
}

// HPDF_Page_SetExtGState( page, ext_gstate ) --> nStatus
FUNC( HPDF_PAGE_SETEXTGSTATE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_ExtGState extGstate = ( HPDF_ExtGState )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetExtGState( page, extGstate ) );
}

// HPDF_Page_SetFlat( page, flatness ) --> nStatus
FUNC( HPDF_PAGE_SETFLAT )
{
   retnint( ctx, ( int64_t )HPDF_Page_SetFlat( ( HPDF_Page )parptr( ctx, 1 ), ( HPDF_REAL )parnd( ctx, 2 ) ) );
}

// HPDF_Page_SetFontAndSize( page, font, size ) --> nStatus
FUNC( HPDF_PAGE_SETFONTANDSIZE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Font font = ( HPDF_Font )parptr( ctx, 2 );
   HPDF_REAL size = ( HPDF_REAL )parnd( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_SetFontAndSize( page, font, size ) );
}

// HPDF_Page_SetGrayFill( page, gray ) --> nStatus
FUNC( HPDF_PAGE_SETGRAYFILL )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL gray = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetGrayFill( page, gray ) );
}

// HPDF_Page_SetGrayStroke( page, gray ) --> nStatus
FUNC( HPDF_PAGE_SETGRAYSTROKE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL gray = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetGrayStroke( page, gray ) );
}

// HPDF_Page_SetHeight( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETHEIGHT )
{
   retnint( ctx, ( int64_t )HPDF_Page_SetHeight( ( HPDF_Page )parptr( ctx, 1 ), ( HPDF_REAL )parnd( ctx, 2 ) ) );
}

// HPDF_Page_SetHorizontalScalling( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETHORIZONTALSCALLING )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetHorizontalScalling( page, value ) );
}

// HPDF_Page_SetLineCap( page, line_cap ) --> nStatus
FUNC( HPDF_PAGE_SETLINECAP )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_LineCap lineCap = ( HPDF_LineCap )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetLineCap( page, lineCap ) );
}

// HPDF_Page_SetLineJoin( page, line_join ) --> nStatus
FUNC( HPDF_PAGE_SETLINEJOIN )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_LineJoin lineJoin = ( HPDF_LineJoin )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetLineJoin( page, lineJoin ) );
}

// HPDF_Page_SetLineWidth( page, line_width ) --> nStatus
FUNC( HPDF_PAGE_SETLINEWIDTH )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL lineWidth = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetLineWidth( page, lineWidth ) );
}

// HPDF_Page_SetMiterLimit( page, miter_limit ) --> nStatus
FUNC( HPDF_PAGE_SETMITERLIMIT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL miterLimit = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetMiterLimit( page, miterLimit ) );
}

// HPDF_Page_SetRGBFill( page, r, g, b ) --> nStatus
FUNC( HPDF_PAGE_SETRGBFILL )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL r = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL g = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL b = ( HPDF_REAL )parnd( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_SetRGBFill( page, r, g, b ) );
}

// HPDF_Page_SetRGBStroke( page, r, g, b ) --> nStatus
FUNC( HPDF_PAGE_SETRGBSTROKE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL r = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL g = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL b = ( HPDF_REAL )parnd( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_SetRGBStroke( page, r, g, b ) );
}

// HPDF_Page_SetRotate( page, angle ) --> nStatus
FUNC( HPDF_PAGE_SETROTATE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_UINT16 angle = ( HPDF_UINT16 )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetRotate( page, angle ) );
}

// HPDF_Page_SetShading( page, shading ) --> nStatus
FUNC( HPDF_PAGE_SETSHADING )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_Shading shading = ( HPDF_Shading )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetShading( page, shading ) );
}

// HPDF_Page_SetSize( page, size, direction ) --> nStatus
FUNC( HPDF_PAGE_SETSIZE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_PageSizes size = ( HPDF_PageSizes )parnint( ctx, 2 );
   HPDF_PageDirection direction = ( HPDF_PageDirection )parnint( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_Page_SetSize( page, size, direction ) );
}

// HPDF_Page_SetSlideShow( page, type, disp_time, trans_time ) --> nStatus
FUNC( HPDF_PAGE_SETSLIDESHOW )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_TransitionStyle type = ( HPDF_TransitionStyle )parnint( ctx, 2 );
   HPDF_REAL dispTime = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL transTime = ( HPDF_REAL )parnd( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_SetSlideShow( page, type, dispTime, transTime ) );
}

// HPDF_Page_SetTextLeading( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETTEXTLEADING )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetTextLeading( page, value ) );
}

// HPDF_Page_SetTextMatrix( page, a, b, c, d, x, y ) --> nStatus
FUNC( HPDF_PAGE_SETTEXTMATRIX )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL a = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL b = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL c = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL d = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 6 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 7 );

   retnint( ctx, ( int64_t )HPDF_Page_SetTextMatrix( page, a, b, c, d, x, y ) );
}

// HPDF_Page_SetTextRaise( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETTEXTRAISE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetTextRaise( page, value ) );
}

// HPDF_Page_SetTextRenderingMode( page, mode ) --> nStatus
FUNC( HPDF_PAGE_SETTEXTRENDERINGMODE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_TextRenderingMode mode = ( HPDF_TextRenderingMode )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetTextRenderingMode( page, mode ) );
}

// HPDF_Page_SetTextRise( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETTEXTRISE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetTextRise( page, value ) );
}

// HPDF_Page_SetWidth( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETWIDTH )
{
   retnint( ctx, ( int64_t )HPDF_Page_SetWidth( ( HPDF_Page )parptr( ctx, 1 ), ( HPDF_REAL )parnd( ctx, 2 ) ) );
}

// HPDF_Page_SetWordSpace( page, value ) --> nStatus
FUNC( HPDF_PAGE_SETWORDSPACE )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL value = ( HPDF_REAL )parnd( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_Page_SetWordSpace( page, value ) );
}

// HPDF_Page_SetZoom( page, zoom ) --> nStatus
FUNC( HPDF_PAGE_SETZOOM )
{
   retnint( ctx, ( int64_t )HPDF_Page_SetZoom( ( HPDF_Page )parptr( ctx, 1 ), ( HPDF_REAL )parnd( ctx, 2 ) ) );
}

// HPDF_Page_ShowText( page, text ) --> nStatus
FUNC( HPDF_PAGE_SHOWTEXT )
{
   retnint( ctx, ( int64_t )HPDF_Page_ShowText( ( HPDF_Page )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_Page_ShowTextNextLine( page, text ) --> nStatus
FUNC( HPDF_PAGE_SHOWTEXTNEXTLINE )
{
   retnint( ctx, ( int64_t )HPDF_Page_ShowTextNextLine( ( HPDF_Page )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_Page_ShowTextNextLineEx( page, word_space, char_space, text ) --> nStatus
FUNC( HPDF_PAGE_SHOWTEXTNEXTLINEEX )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL wordSpace = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL charSpace = ( HPDF_REAL )parnd( ctx, 3 );
   const char *text = hpdfString( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_ShowTextNextLineEx( page, wordSpace, charSpace, text ) );
}

// HPDF_Page_Stroke( page ) --> nStatus
FUNC( HPDF_PAGE_STROKE )
{
   retnint( ctx, ( int64_t )HPDF_Page_Stroke( ( HPDF_Page )parptr( ctx, 1 ) ) );
}

// HPDF_Page_TextOut( page, xpos, ypos, text ) --> nStatus
FUNC( HPDF_PAGE_TEXTOUT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL xpos = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL ypos = ( HPDF_REAL )parnd( ctx, 3 );
   const char *text = hpdfString( ctx, 4 );

   retnint( ctx, ( int64_t )HPDF_Page_TextOut( page, xpos, ypos, text ) );
}

// Write text into a rectangle with line breaks; nAlign is HPDF_TALIGN_*, nLen gets the number of bytes
// written (the rest did not fit)
// HPDF_Page_TextRect( pPage, nLeft, nTop, nRight, nBottom, cText, nAlign, @nLen ) --> nStatus
FUNC( HPDF_PAGE_TEXTRECT )
{
   HPDF_Page page = ( HPDF_Page )parptr( ctx, 1 );
   HPDF_REAL left = ( HPDF_REAL )parnd( ctx, 2 );
   HPDF_REAL top = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL right = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL bottom = ( HPDF_REAL )parnd( ctx, 5 );
   const char *text = hpdfString( ctx, 6 );
   HPDF_TextAlignment align = ( HPDF_TextAlignment )parnint( ctx, 7 );
   HPDF_UINT len = 0;
   HPDF_STATUS status;

   status = HPDF_Page_TextRect( page, left, top, right, bottom, text, align, &len );
   stornll( ctx, ( long long )len, 8 );
   retnint( ctx, ( int64_t )status );
}

// HPDF_Page_TextWidth( page, text ) --> nValue
FUNC( HPDF_PAGE_TEXTWIDTH )
{
   retnd( ctx, ( double )HPDF_Page_TextWidth( ( HPDF_Page )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_PopupAnnot_SetOpened( annot, opened ) --> nStatus
FUNC( HPDF_POPUPANNOT_SETOPENED )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_BOOL opened = hpdfBool( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_PopupAnnot_SetOpened( annot, opened ) );
}

// HPDF_ProjectionAnnot_SetExData( annot, exdata ) --> nStatus
FUNC( HPDF_PROJECTIONANNOT_SETEXDATA )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_ExData exdata = ( HPDF_ExData )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_ProjectionAnnot_SetExData( annot, exdata ) );
}

// Read the next nSize bytes of the stream made by HPDF_SaveToStream(); nSize gets the count read,
// HPDF_STREAM_EOF ends the stream
// HPDF_ReadFromStream( pDoc, @cBuffer, @nSize ) --> nStatus
FUNC( HPDF_READFROMSTREAM )
{
   HPDF_UINT32 size = ( HPDF_UINT32 )IIF( parnint( ctx, 3 ) > 0, parnint( ctx, 3 ), 4096 );
   HPDF_BYTE *buffer = ( HPDF_BYTE * )xgrab( ( size_t )size + 1 );
   HPDF_STATUS status = HPDF_ReadFromStream( ( HPDF_Doc )parptr( ctx, 1 ), buffer, &size );

   buffer[size] = '\0';
   storclen_buffer( ctx, ( char * )buffer, size, 2 );
   stornll( ctx, ( long long )size, 3 );
   retnint( ctx, ( int64_t )status );
}

// HPDF_ResetError( pdf ) --> NIL
FUNC( HPDF_RESETERROR )
{
   HPDF_ResetError( ( HPDF_Doc )parptr( ctx, 1 ) );
}

// HPDF_ResetStream( pdf ) --> nStatus
FUNC( HPDF_RESETSTREAM )
{
   retnint( ctx, ( int64_t )HPDF_ResetStream( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_SaveToFile( pdf, file_name ) --> nStatus
FUNC( HPDF_SAVETOFILE )
{
   retnint( ctx, ( int64_t )HPDF_SaveToFile( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_SaveToStream( pdf ) --> nStatus
FUNC( HPDF_SAVETOSTREAM )
{
   retnint( ctx, ( int64_t )HPDF_SaveToStream( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_SetCompressionMode( pdf, mode ) --> nStatus
FUNC( HPDF_SETCOMPRESSIONMODE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_UINT mode = ( HPDF_UINT )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetCompressionMode( pdf, mode ) );
}

// HPDF_SetCurrentEncoder( pdf, encoding_name ) --> nStatus
FUNC( HPDF_SETCURRENTENCODER )
{
   retnint( ctx, ( int64_t )HPDF_SetCurrentEncoder( ( HPDF_Doc )parptr( ctx, 1 ), hpdfString( ctx, 2 ) ) );
}

// HPDF_SetEncryptionMode( pdf, mode, key_len ) --> nStatus
FUNC( HPDF_SETENCRYPTIONMODE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_EncryptMode mode = ( HPDF_EncryptMode )parnint( ctx, 2 );
   HPDF_UINT keyLen = ( HPDF_UINT )parnint( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_SetEncryptionMode( pdf, mode, keyLen ) );
}

// Only removes the error handler: errors are read with HPDF_GetError() and HPDF_GetErrorDetail()
// HPDF_SetErrorHandler( pDoc, NIL ) --> nStatus
FUNC( HPDF_SETERRORHANDLER )
{
   retnint( ctx, ( int64_t )HPDF_SetErrorHandler( ( HPDF_Doc )parptr( ctx, 1 ), NULL ) );
}

// HPDF_SetInfoAttr( pdf, type, value ) --> nStatus
FUNC( HPDF_SETINFOATTR )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_InfoType type = ( HPDF_InfoType )parnint( ctx, 2 );
   const char *value = hpdfString( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_SetInfoAttr( pdf, type, value ) );
}

// HPDF_SetInfoDateAttr( pdf, type, value ) --> nStatus
FUNC( HPDF_SETINFODATEATTR )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_InfoType type = ( HPDF_InfoType )parnint( ctx, 2 );
   HPDF_Date value = hpdfDate( paritem( ctx, 3 ) );

   retnint( ctx, ( int64_t )HPDF_SetInfoDateAttr( pdf, type, value ) );
}

// HPDF_SetOpenAction( pdf, open_action ) --> nStatus
FUNC( HPDF_SETOPENACTION )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_Destination openAction = ( HPDF_Destination )parptr( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetOpenAction( pdf, openAction ) );
}

// HPDF_SetPageLayout( pdf, layout ) --> nStatus
FUNC( HPDF_SETPAGELAYOUT )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_PageLayout layout = ( HPDF_PageLayout )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetPageLayout( pdf, layout ) );
}

// HPDF_SetPageMode( pdf, mode ) --> nStatus
FUNC( HPDF_SETPAGEMODE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_PageMode mode = ( HPDF_PageMode )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetPageMode( pdf, mode ) );
}

// HPDF_SetPagesConfiguration( pdf, page_per_pages ) --> nStatus
FUNC( HPDF_SETPAGESCONFIGURATION )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_UINT pagePerPages = ( HPDF_UINT )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetPagesConfiguration( pdf, pagePerPages ) );
}

// HPDF_SetPassword( pdf, owner_passwd, user_passwd ) --> nStatus
FUNC( HPDF_SETPASSWORD )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   const char *ownerPasswd = hpdfString( ctx, 2 );
   const char *userPasswd = hpdfString( ctx, 3 );

   retnint( ctx, ( int64_t )HPDF_SetPassword( pdf, ownerPasswd, userPasswd ) );
}

// HPDF_SetPDFAConformance( pdf, pdfa_type ) --> nStatus
FUNC( HPDF_SETPDFACONFORMANCE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_PDFAType pdfaType = ( HPDF_PDFAType )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetPDFAConformance( pdf, pdfaType ) );
}

// HPDF_SetPermission( pdf, permission ) --> nStatus
FUNC( HPDF_SETPERMISSION )
{
   retnint( ctx, ( int64_t )HPDF_SetPermission( ( HPDF_Doc )parptr( ctx, 1 ), ( HPDF_UINT )parnint( ctx, 2 ) ) );
}

// HPDF_SetViewerPreference( pdf, value ) --> nStatus
FUNC( HPDF_SETVIEWERPREFERENCE )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_UINT value = ( HPDF_UINT )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_SetViewerPreference( pdf, value ) );
}

// HPDF_Shading_AddVertexRGB( shading, edgeFlag, x, y, r, g, b ) --> nStatus
FUNC( HPDF_SHADING_ADDVERTEXRGB )
{
   HPDF_Shading shading = ( HPDF_Shading )parptr( ctx, 1 );
   int flag = ( int )parnint( ctx, 2 );
   HPDF_Shading_FreeFormTriangleMeshEdgeFlag edgeFlag = ( HPDF_Shading_FreeFormTriangleMeshEdgeFlag )flag;
   HPDF_REAL x = ( HPDF_REAL )parnd( ctx, 3 );
   HPDF_REAL y = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_UINT8 r = ( HPDF_UINT8 )parnint( ctx, 5 );
   HPDF_UINT8 g = ( HPDF_UINT8 )parnint( ctx, 6 );
   HPDF_UINT8 b = ( HPDF_UINT8 )parnint( ctx, 7 );

   retnint( ctx, ( int64_t )HPDF_Shading_AddVertexRGB( shading, edgeFlag, x, y, r, g, b ) );
}

// HPDF_Shading_New( pdf, type, colorSpace, xMin, xMax, yMin, yMax ) --> pShading
FUNC( HPDF_SHADING_NEW )
{
   HPDF_Doc pdf = ( HPDF_Doc )parptr( ctx, 1 );
   HPDF_ShadingType type = ( HPDF_ShadingType )parnint( ctx, 2 );
   HPDF_ColorSpace colorSpace = ( HPDF_ColorSpace )parnint( ctx, 3 );
   HPDF_REAL xMin = ( HPDF_REAL )parnd( ctx, 4 );
   HPDF_REAL xMax = ( HPDF_REAL )parnd( ctx, 5 );
   HPDF_REAL yMin = ( HPDF_REAL )parnd( ctx, 6 );
   HPDF_REAL yMax = ( HPDF_REAL )parnd( ctx, 7 );

   hpdfRetHandle( ctx, HPDF_Shading_New( pdf, type, colorSpace, xMin, xMax, yMin, yMax ) );
}

// HPDF_TextAnnot_SetIcon( annot, icon ) --> nStatus
FUNC( HPDF_TEXTANNOT_SETICON )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_AnnotIcon icon = ( HPDF_AnnotIcon )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )HPDF_TextAnnot_SetIcon( annot, icon ) );
}

// HPDF_TextAnnot_SetOpened( annot, opened ) --> nStatus
FUNC( HPDF_TEXTANNOT_SETOPENED )
{
   retnint( ctx, ( int64_t )HPDF_TextAnnot_SetOpened( ( HPDF_Annotation )parptr( ctx, 1 ), hpdfBool( ctx, 2 ) ) );
}

// HPDF_TextMarkupAnnot_SetQuadPoints( annot, lb, rb, rt, lt ) --> nStatus
FUNC( HPDF_TEXTMARKUPANNOT_SETQUADPOINTS )
{
   HPDF_Annotation annot = ( HPDF_Annotation )parptr( ctx, 1 );
   HPDF_Point lb = hpdfPoint( paritem( ctx, 2 ) );
   HPDF_Point rb = hpdfPoint( paritem( ctx, 3 ) );
   HPDF_Point rt = hpdfPoint( paritem( ctx, 4 ) );
   HPDF_Point lt = hpdfPoint( paritem( ctx, 5 ) );

   retnint( ctx, ( int64_t )HPDF_TextMarkupAnnot_SetQuadPoints( annot, lb, rb, rt, lt ) );
}

// HPDF_UseCNSEncodings( pdf ) --> nStatus
FUNC( HPDF_USECNSENCODINGS )
{
   retnint( ctx, ( int64_t )HPDF_UseCNSEncodings( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseCNSFonts( pdf ) --> nStatus
FUNC( HPDF_USECNSFONTS )
{
   retnint( ctx, ( int64_t )HPDF_UseCNSFonts( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseCNTEncodings( pdf ) --> nStatus
FUNC( HPDF_USECNTENCODINGS )
{
   retnint( ctx, ( int64_t )HPDF_UseCNTEncodings( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseCNTFonts( pdf ) --> nStatus
FUNC( HPDF_USECNTFONTS )
{
   retnint( ctx, ( int64_t )HPDF_UseCNTFonts( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseJPEncodings( pdf ) --> nStatus
FUNC( HPDF_USEJPENCODINGS )
{
   retnint( ctx, ( int64_t )HPDF_UseJPEncodings( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseJPFonts( pdf ) --> nStatus
FUNC( HPDF_USEJPFONTS )
{
   retnint( ctx, ( int64_t )HPDF_UseJPFonts( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseKREncodings( pdf ) --> nStatus
FUNC( HPDF_USEKRENCODINGS )
{
   retnint( ctx, ( int64_t )HPDF_UseKREncodings( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseKRFonts( pdf ) --> nStatus
FUNC( HPDF_USEKRFONTS )
{
   retnint( ctx, ( int64_t )HPDF_UseKRFonts( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}

// HPDF_UseUTFEncodings( pdf ) --> nStatus
FUNC( HPDF_USEUTFENCODINGS )
{
   retnint( ctx, ( int64_t )HPDF_UseUTFEncodings( ( HPDF_Doc )parptr( ctx, 1 ) ) );
}
