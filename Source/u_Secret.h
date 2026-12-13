//---------------------------------------------------------------------------
// Encryption of secrets stored in the ini file (Windows DPAPI, current user).
// The result can be decrypted only by the same Windows user on the same computer.
//---------------------------------------------------------------------------
#ifndef u_SecretH
#define u_SecretH
//---------------------------------------------------------------------------
#include <System.hpp>
//---------------------------------------------------------------------------
// Encrypts APlain and returns Base64 text; empty input -> empty result.
// Throws an exception if Windows cannot encrypt.
String ProtectString(const String &APlain);

// Decrypts text made by ProtectString. Returns an empty string if the text is
// empty, damaged or was encrypted by another user / on another computer.
String UnprotectString(const String &AProtected);
//---------------------------------------------------------------------------
#endif
