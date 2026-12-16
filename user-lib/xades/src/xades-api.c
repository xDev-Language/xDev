/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev XAdES
 * File......: xades-api.c
 *
 */

#include "internal-xades.h"

/* ---------------------------------------------------------------------------------------------
   XAdES
   --------------------------------------------------------------------------------------------- */

// Exclusive canonical form (exc-c14n, without comments) of a UTF-8 XML document; NIL on error (see XadesError())
// XmlCanonical( cXml ) --> cXml | NIL
FUNC( XMLCANONICAL )
{
   XML_BUF buf = { NULL, 0, 0 };

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "XMLCANONICAL" );

   if( xadesCanonicalText( &buf, parc( ctx, 1 ), parclen( ctx, 1 ) ) )
      retclen_buffer( ctx, buf.data, buf.len );
   else
      xmlBufFree( &buf );
}

// Sign a UTF-8 XML document with an enveloped XAdES-BES signature (exc-c14n, SHA-256);
// the key (EC or RSA) and the certificate in PEM or DER, the key may be encrypted with cPassword;
// NIL on error (see XadesError())
// XadesSign( cXml, cPrivateKey, cCertificate, [cPassword] ) --> cSignedXml | NIL
FUNC( XADESSIGN )
{
   XML_BUF buf = { NULL, 0, 0 };
   const char *key;
   size_t keyLen;
   const char *cert;
   size_t certLen;
   const char *password;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "XADESSIGN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISCHAR( ctx, 4 ) || ARG_ISNIL( ctx, 4 ), "XADESSIGN" );

   key = parc( ctx, 2 );
   keyLen = parclen( ctx, 2 );
   cert = parc( ctx, 3 );
   certLen = parclen( ctx, 3 );
   password = IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), NULL );

   if( xadesSign( &buf, parc( ctx, 1 ), parclen( ctx, 1 ), key, keyLen, cert, certLen, password ) )
      retclen_buffer( ctx, buf.data, buf.len );
   else
      xmlBufFree( &buf );
}

// Check a document signed by XadesSign(): the digests of all references and the signature
// made with the certificate from KeyInfo (the certificate itself is not checked). One reference
// must cover the whole document
// XadesVerify( cSignedXml ) --> lValid
FUNC( XADESVERIFY )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "XADESVERIFY" );

   retl( ctx, xadesVerify( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Description of the last error, empty when none
// XadesError( ) --> cMessage
FUNC( XADESERROR )
{
   retc( ctx, xadesError() );
}
