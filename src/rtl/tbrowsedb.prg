/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: tbrowsedb.prg
 *
 */

// Create a TBrowse for the current work area, without columns
// TBrowseDB( [nTop], [nLeft], [nBottom], [nRight] ) --> oTBrowse
FUNCTION TBrowseDB( nTop, nLeft, nBottom, nRight )

   LOCAL oBrowse := TBrowseNew( nTop, nLeft, nBottom, nRight )

   oBrowse:skipBlock     := {| nRows | SkipRecords( nRows ) }
   oBrowse:goTopBlock    := {|| dbGoTop() }
   oBrowse:goBottomBlock := {|| dbGoBottom() }

   RETURN oBrowse

// Skip up to nRows records and return how many were skipped
STATIC FUNCTION SkipRecords( nRows )

   LOCAL nDone := 0

   IF nRows == 0 .OR. LastRec() == 0
      dbSkip( 0 )
   ELSEIF nRows > 0
      DO WHILE nDone < nRows .AND. ! Eof()
         dbSkip( 1 )
         IF Eof()
            dbSkip( -1 )
            EXIT
         ENDIF

         nDone++
      ENDDO
   ELSE
      DO WHILE nDone > nRows
         dbSkip( -1 )
         IF Bof()
            EXIT
         ENDIF

         nDone--
      ENDDO
   ENDIF

   RETURN nDone
