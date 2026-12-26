/*---------------------------------------------------------------------------*/
/* npacp.c -- the Windows unit's programs have UTF-8 as their ANSI code page:
 * strings are UTF-8 here, so the A functions (MessageBoxA ...) take and give
 * them whole.  Windows 10 1903 and later read it from the program's manifest;
 * older ones keep their own code page.
 *
 * The manifest is a resource written by hand, language 0: the linker drops it
 * when the program has a manifest of its own (which then says for itself what
 * its code page is), as it does with mingw's default one. */
/*---------------------------------------------------------------------------*/

#include "nprt.h"

#ifdef _WIN32

/* the resource's tree: type 24 (RT_MANIFEST), name 1, language 0 */
__asm__(
    ".section .rsrc$01,\"dr\"\n"
    ".balign 4\n"
    "np_acp_rsrc:\n"
    ".long 0, 0, 0\n .short 0, 1\n"
    ".long 24, 0x80000000 + (np_acp_type - np_acp_rsrc)\n"
    "np_acp_type:\n"
    ".long 0, 0, 0\n .short 0, 1\n"
    ".long 1, 0x80000000 + (np_acp_name - np_acp_rsrc)\n"
    "np_acp_name:\n"
    ".long 0, 0, 0\n .short 0, 1\n"
    ".long 0, np_acp_data - np_acp_rsrc\n"
    "np_acp_data:\n"
    ".rva np_acp_xml\n"
    ".long np_acp_end - np_acp_xml, 0, 0\n"
    ".section .rsrc$02,\"dr\"\n"
    ".balign 8\n"
    "np_acp_xml:\n"
    ".ascii \"<?xml version='1.0' encoding='UTF-8' standalone='yes'?>\\n\"\n"
    ".ascii \"<assembly xmlns='urn:schemas-microsoft-com:asm.v1' manifestVersion='1.0'>\\n\"\n"
    ".ascii \"<trustInfo xmlns='urn:schemas-microsoft-com:asm.v3'><security><requestedPrivileges>\"\n"
    ".ascii \"<requestedExecutionLevel level='asInvoker' uiAccess='false'/>\"\n"
    ".ascii \"</requestedPrivileges></security></trustInfo>\\n\"\n"
    ".ascii \"<compatibility xmlns='urn:schemas-microsoft-com:compatibility.v1'><application>\"\n"
    ".ascii \"<supportedOS Id='{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}'/>\"\n"
    ".ascii \"</application></compatibility>\\n\"\n"
    ".ascii \"<application xmlns='urn:schemas-microsoft-com:asm.v3'><windowsSettings>\"\n"
    ".ascii \"<activeCodePage xmlns='http://schemas.microsoft.com/SMI/2019/WindowsSettings'>UTF-8</activeCodePage>\"\n"
    ".ascii \"</windowsSettings></application>\\n\"\n"
    ".ascii \"</assembly>\\n\"\n"
    "np_acp_end:\n"
    ".balign 8\n"
    ".text\n");

#endif

/*---------------------------------------------------------------------------*/

/* called by the Windows unit, so that the linker takes this file */
void np_utf8acp(void)
{
}
