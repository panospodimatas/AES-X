/*
 * AES-X
 * gxBasic: the built-in functions and constants
 */

#include "emit.inl"
#include <stdio.h>
#include <string.h>

typedef enum _bi_t
{
    BI_LEN,
    BI_LEFT,
    BI_RIGHT,
    BI_MID,
    BI_INSTR,
    BI_INSTRREV,
    BI_UCASE,
    BI_LCASE,
    BI_TRIM,
    BI_LTRIM,
    BI_RTRIM,
    BI_SPACE,
    BI_STRING,
    BI_CHR,
    BI_CHRW,
    BI_ASC,
    BI_ASCW,
    BI_REPLACE,
    BI_STRREVERSE,
    BI_STRCOMP,
    BI_HEX,
    BI_OCT,
    BI_STR,
    BI_VAL,
    BI_CSTR,
    BI_CINT,
    BI_CLNG,
    BI_CLNGLNG,
    BI_CBYTE,
    BI_CSNG,
    BI_CDBL,
    BI_CBOOL,
    BI_ABS,
    BI_SGN,
    BI_INT,
    BI_FIX,
    BI_SQR,
    BI_SIN,
    BI_COS,
    BI_TAN,
    BI_ATN,
    BI_EXP,
    BI_LOG,
    BI_ROUND,
    BI_RND,
    BI_TIMER,
    BI_LBOUND,
    BI_UBOUND,
    BI_SPLIT,
    BI_JOIN,
    BI_IIF,
    BI_COMMAND,
    BI_ENVIRON,
    BI_LOADRESSTRING,
    BI_DOEVENTS,
    BI_NOW,
    BI_DATE,
    BI_TIME,
    BI_DATES,
    BI_TIMES,
    BI_YEAR,
    BI_MONTH,
    BI_DAY,
    BI_HOUR,
    BI_MINUTE,
    BI_SECOND,
    BI_WEEKDAY,
    BI_DATESERIAL,
    BI_TIMESERIAL,
    BI_DATEVALUE,
    BI_TIMEVALUE,
    BI_DATEADD,
    BI_DATEDIFF,
    BI_DATEPART,
    BI_MONTHNAME,
    BI_WEEKDAYNAME,
    BI_ISDATE,
    BI_CDATE,
    BI_FORMAT,
    BI_ISNUMERIC,
    BI_ERROR,
    BI_ERR,
    BI_FREEFILE,
    BI_EOF,
    BI_LOF,
    BI_LOC,
    BI_SEEK,
    BI_INPUT,
    BI_FILELEN,
    BI_FILEDATETIME,
    BI_CURDIR,
    BI_DIR,
    BI_KILL,
    BI_MKDIR,
    BI_RMDIR,
    BI_CHDIR,
    BI_FILECOPY,
    BI_RESET,
    BI_ISEMPTY,
    BI_ISNULL,
    BI_ISARRAY,
    BI_ISMISSING,
    BI_ISOBJECT,
    BI_VARTYPE,
    BI_TYPENAME,
    BI_CVAR,
    BI_CCUR,
    BI_ARRAY,
    BI_MSGBOX,
    BI_INPUTBOX,
    BI_RGB,
    BI_QBCOLOR,
    BI_LOADPICTURE,
    BI_LOAD,
    BI_UNLOAD,
    BI_CHOOSE,
    BI_SWITCH,
    BI_FORMATNUMBER,
    BI_FORMATCURRENCY,
    BI_FORMATPERCENT,
    BI_FORMATDATETIME,
    BI_STRCONV,
    BI_SHELL,
    BI_BEEP,
    BI_VARPTR,
    BI_OBJPTR,
    BI_STRPTR,
    BI_LENB,
    /* (A13 V5) */
    BI_CDEC,
    BI_CVERR,
    BI_ISERROR,
    BI_FILTER,
    BI_PARTITION,
    BI_CALLBYNAME,
    BI_LEFTB,
    BI_RIGHTB,
    BI_MIDB,
    BI_ASCB,
    BI_CHRB,
    BI_INSTRB,
    BI_GETATTR,
    BI_SETATTR,
    BI_CHDRIVE,
    BI_ERL,
    BI_SENDKEYS,
    BI_APPACTIVATE,
    BI_SAVEPICTURE,
    BI_LOADRESPICTURE,
    BI_LOADRESDATA,
    BI_GETSETTING,
    BI_SAVESETTING,
    BI_DELETESETTING,
    BI_GETALLSETTINGS,
    BI_PMT,
    BI_FV,
    BI_PV,
    BI_NPER,
    BI_IPMT,
    BI_PPMT,
    BI_RATE,
    BI_NPV,
    BI_IRR,
    BI_MIRR,
    BI_SLN,
    BI_SYD,
    BI_DDB
} bi_t;

typedef struct _builtin_t Builtin;
struct _builtin_t
{
    const char *name;
    int id;
    int min;
    int max;
    int dollar; /* Left$ as well as Left */
};

static const Builtin i_BUILTINS[] = {
    {"Len", BI_LEN, 1, 1, 0},
    {"Left", BI_LEFT, 2, 2, 1},
    {"Right", BI_RIGHT, 2, 2, 1},
    {"Mid", BI_MID, 2, 3, 1},
    {"InStr", BI_INSTR, 2, 4, 0},
    {"InStrRev", BI_INSTRREV, 2, 4, 0},
    {"UCase", BI_UCASE, 1, 1, 1},
    {"LCase", BI_LCASE, 1, 1, 1},
    {"Trim", BI_TRIM, 1, 1, 1},
    {"LTrim", BI_LTRIM, 1, 1, 1},
    {"RTrim", BI_RTRIM, 1, 1, 1},
    {"Space", BI_SPACE, 1, 1, 1},
    {"String", BI_STRING, 2, 2, 1},
    {"Chr", BI_CHR, 1, 1, 1},
    {"ChrW", BI_CHRW, 1, 1, 1},
    {"Asc", BI_ASC, 1, 1, 0},
    {"AscW", BI_ASCW, 1, 1, 0},
    {"Replace", BI_REPLACE, 3, 6, 1},
    {"StrReverse", BI_STRREVERSE, 1, 1, 0},
    {"StrComp", BI_STRCOMP, 2, 3, 0},
    {"Hex", BI_HEX, 1, 1, 1},
    {"Oct", BI_OCT, 1, 1, 1},
    {"Str", BI_STR, 1, 1, 1},
    {"Val", BI_VAL, 1, 1, 0},
    {"CStr", BI_CSTR, 1, 1, 0},
    {"CInt", BI_CINT, 1, 1, 0},
    {"CLng", BI_CLNG, 1, 1, 0},
    {"CLngLng", BI_CLNGLNG, 1, 1, 0},
    {"CByte", BI_CBYTE, 1, 1, 0},
    {"CSng", BI_CSNG, 1, 1, 0},
    {"CDbl", BI_CDBL, 1, 1, 0},
    {"CBool", BI_CBOOL, 1, 1, 0},
    {"Abs", BI_ABS, 1, 1, 0},
    {"Sgn", BI_SGN, 1, 1, 0},
    {"Int", BI_INT, 1, 1, 0},
    {"Fix", BI_FIX, 1, 1, 0},
    {"Sqr", BI_SQR, 1, 1, 0},
    {"Sin", BI_SIN, 1, 1, 0},
    {"Cos", BI_COS, 1, 1, 0},
    {"Tan", BI_TAN, 1, 1, 0},
    {"Atn", BI_ATN, 1, 1, 0},
    {"Exp", BI_EXP, 1, 1, 0},
    {"Log", BI_LOG, 1, 1, 0},
    {"Round", BI_ROUND, 1, 2, 0},
    {"Rnd", BI_RND, 0, 1, 0},
    {"Timer", BI_TIMER, 0, 0, 0},
    {"LBound", BI_LBOUND, 1, 2, 0},
    {"UBound", BI_UBOUND, 1, 2, 0},
    {"Split", BI_SPLIT, 1, 4, 0},
    {"Join", BI_JOIN, 1, 2, 1},
    {"IIf", BI_IIF, 3, 3, 0},
    {"Command", BI_COMMAND, 0, 0, 1},
    {"Environ", BI_ENVIRON, 1, 1, 1},
    {"LoadResString", BI_LOADRESSTRING, 1, 1, 0},
    {"DoEvents", BI_DOEVENTS, 0, 0, 0},
    {"Now", BI_NOW, 0, 0, 0},
    {"Date", BI_DATE, 0, 0, 1},
    {"Time", BI_TIME, 0, 0, 1},
    {"Year", BI_YEAR, 1, 1, 0},
    {"Month", BI_MONTH, 1, 1, 0},
    {"Day", BI_DAY, 1, 1, 0},
    {"Hour", BI_HOUR, 1, 1, 0},
    {"Minute", BI_MINUTE, 1, 1, 0},
    {"Second", BI_SECOND, 1, 1, 0},
    {"Weekday", BI_WEEKDAY, 1, 2, 0},
    {"DateSerial", BI_DATESERIAL, 3, 3, 0},
    {"TimeSerial", BI_TIMESERIAL, 3, 3, 0},
    {"DateValue", BI_DATEVALUE, 1, 1, 0},
    {"TimeValue", BI_TIMEVALUE, 1, 1, 0},
    {"DateAdd", BI_DATEADD, 3, 3, 0},
    {"DateDiff", BI_DATEDIFF, 3, 5, 0},
    {"DatePart", BI_DATEPART, 2, 4, 0},
    {"MonthName", BI_MONTHNAME, 1, 2, 0},
    {"WeekdayName", BI_WEEKDAYNAME, 1, 3, 0},
    {"IsDate", BI_ISDATE, 1, 1, 0},
    {"CDate", BI_CDATE, 1, 1, 0},
    {"Format", BI_FORMAT, 1, 4, 1},
    {"IsNumeric", BI_ISNUMERIC, 1, 1, 0},
    {"Error", BI_ERROR, 0, 1, 1},
    {"Err", BI_ERR, 0, 0, 0},
    {"FreeFile", BI_FREEFILE, 0, 1, 0},
    {"EOF", BI_EOF, 1, 1, 0},
    {"LOF", BI_LOF, 1, 1, 0},
    {"Loc", BI_LOC, 1, 1, 0},
    {"Seek", BI_SEEK, 1, 1, 0},
    {"Input", BI_INPUT, 2, 2, 1},
    {"FileLen", BI_FILELEN, 1, 1, 0},
    {"FileDateTime", BI_FILEDATETIME, 1, 1, 0},
    {"CurDir", BI_CURDIR, 0, 1, 1},
    {"Dir", BI_DIR, 0, 2, 1},
    {"Kill", BI_KILL, 1, 1, 0},
    {"MkDir", BI_MKDIR, 1, 1, 0},
    {"RmDir", BI_RMDIR, 1, 1, 0},
    {"ChDir", BI_CHDIR, 1, 1, 0},
    {"FileCopy", BI_FILECOPY, 2, 2, 0},
    {"Reset", BI_RESET, 0, 0, 0},
    {"IsEmpty", BI_ISEMPTY, 1, 1, 0},
    {"IsNull", BI_ISNULL, 1, 1, 0},
    {"IsArray", BI_ISARRAY, 1, 1, 0},
    {"IsMissing", BI_ISMISSING, 1, 1, 0},
    {"IsObject", BI_ISOBJECT, 1, 1, 0},
    {"VarType", BI_VARTYPE, 1, 1, 0},
    {"TypeName", BI_TYPENAME, 1, 1, 0},
    {"CVar", BI_CVAR, 1, 1, 0},
    {"CCur", BI_CCUR, 1, 1, 0},
    {"Array", BI_ARRAY, 0, 255, 0},
    {"MsgBox", BI_MSGBOX, 1, 5, 0},
    {"InputBox", BI_INPUTBOX, 1, 7, 1},
    {"RGB", BI_RGB, 3, 3, 0},
    {"QBColor", BI_QBCOLOR, 1, 1, 0},
    {"LoadPicture", BI_LOADPICTURE, 0, 1, 0},
    {"Load", BI_LOAD, 1, 1, 0},
    {"Unload", BI_UNLOAD, 1, 1, 0},
    {"Choose", BI_CHOOSE, 2, 255, 0},
    {"Switch", BI_SWITCH, 2, 254, 0},
    {"FormatNumber", BI_FORMATNUMBER, 1, 5, 0},
    {"FormatCurrency", BI_FORMATCURRENCY, 1, 5, 0},
    {"FormatPercent", BI_FORMATPERCENT, 1, 5, 0},
    {"FormatDateTime", BI_FORMATDATETIME, 1, 2, 0},
    {"StrConv", BI_STRCONV, 2, 3, 0},
    {"Shell", BI_SHELL, 1, 2, 0},
    {"Beep", BI_BEEP, 0, 0, 0},
    {"VarPtr", BI_VARPTR, 1, 1, 0},
    {"ObjPtr", BI_OBJPTR, 1, 1, 0},
    {"StrPtr", BI_STRPTR, 1, 1, 0},
    {"LenB", BI_LENB, 1, 1, 0},
    {"CDec", BI_CDEC, 1, 1, 0},
    {"CVErr", BI_CVERR, 1, 1, 0},
    {"IsError", BI_ISERROR, 1, 1, 0},
    {"Filter", BI_FILTER, 2, 4, 0},
    {"Partition", BI_PARTITION, 4, 4, 0},
    {"CallByName", BI_CALLBYNAME, 3, 255, 0},
    {"LeftB", BI_LEFTB, 2, 2, 1},
    {"RightB", BI_RIGHTB, 2, 2, 1},
    {"MidB", BI_MIDB, 2, 3, 1},
    {"AscB", BI_ASCB, 1, 1, 0},
    {"ChrB", BI_CHRB, 1, 1, 1},
    {"InStrB", BI_INSTRB, 2, 4, 0},
    {"GetAttr", BI_GETATTR, 1, 1, 0},
    {"SetAttr", BI_SETATTR, 2, 2, 0},
    {"ChDrive", BI_CHDRIVE, 1, 1, 0},
    {"Erl", BI_ERL, 0, 0, 0},
    {"SendKeys", BI_SENDKEYS, 1, 2, 0},
    {"AppActivate", BI_APPACTIVATE, 1, 2, 0},
    {"SavePicture", BI_SAVEPICTURE, 2, 2, 0},
    {"LoadResPicture", BI_LOADRESPICTURE, 2, 2, 0},
    {"LoadResData", BI_LOADRESDATA, 2, 2, 0},
    {"GetSetting", BI_GETSETTING, 3, 4, 0},
    {"SaveSetting", BI_SAVESETTING, 4, 4, 0},
    {"DeleteSetting", BI_DELETESETTING, 1, 3, 0},
    {"GetAllSettings", BI_GETALLSETTINGS, 2, 2, 0},
    {"Pmt", BI_PMT, 3, 5, 0},
    {"FV", BI_FV, 3, 5, 0},
    {"PV", BI_PV, 3, 5, 0},
    {"NPer", BI_NPER, 3, 5, 0},
    {"IPmt", BI_IPMT, 4, 6, 0},
    {"PPmt", BI_PPMT, 4, 6, 0},
    {"Rate", BI_RATE, 3, 6, 0},
    {"NPV", BI_NPV, 2, 2, 0},
    {"IRR", BI_IRR, 1, 2, 0},
    {"MIRR", BI_MIRR, 3, 3, 0},
    {"SLN", BI_SLN, 3, 3, 0},
    {"SYD", BI_SYD, 4, 4, 0},
    {"DDB", BI_DDB, 4, 5, 0},
    {NULL, 0, 0, 0, 0}};

/* VB6 names gxBasic never has: there is no COM */
static const char *i_NEVER[] = {"CreateObject", "GetObject", NULL};

/*---------------------------------------------------------------------------*/

/* Constants: VB6's strings and numbers */
static const struct
{
    const char *name;
    const char *text;
    int len;
} i_STRS[] = {{"dbLangGeneral", ";LANGID=0x0409;CP=1252;COUNTRY=0", 32}, {"vbCrLf", "\r\n", 2}, {"vbNewLine", "\r\n", 2}, {"vbCr", "\r", 1}, {"vbLf", "\n", 1}, {"vbTab", "\t", 1},
            {"vbNullString", "", 0}, {"vbNullChar", "\0", 1}, {"vbBack", "\b", 1}, {"vbFormFeed", "\f", 1}, {"vbVerticalTab", "\v", 1},
            {NULL, NULL, 0}};
static const struct
{
    const char *name;
    int64_t value;
    int k;
} i_NUMS[] = {{"dbBoolean", 1, TY_LONG}, {"dbByte", 2, TY_LONG}, {"dbInteger", 3, TY_LONG}, {"dbLong", 4, TY_LONG}, {"dbCurrency", 5, TY_LONG},
          {"dbSingle", 6, TY_LONG}, {"dbDouble", 7, TY_LONG}, {"dbDate", 8, TY_LONG}, {"dbBinary", 9, TY_LONG}, {"dbText", 10, TY_LONG},
          {"dbLongBinary", 11, TY_LONG}, {"dbMemo", 12, TY_LONG}, {"dbGUID", 15, TY_LONG}, {"dbBigInt", 16, TY_LONG}, {"dbVarBinary", 17, TY_LONG},
          {"dbChar", 18, TY_LONG}, {"dbNumeric", 19, TY_LONG}, {"dbDecimal", 20, TY_LONG}, {"dbFloat", 21, TY_LONG}, {"dbTime", 22, TY_LONG},
          {"dbTimeStamp", 23, TY_LONG}, {"dbOpenTable", 1, TY_LONG}, {"dbOpenDynaset", 2, TY_LONG}, {"dbOpenSnapshot", 4, TY_LONG},
          {"dbOpenForwardOnly", 8, TY_LONG}, {"dbOpenDynamic", 16, TY_LONG}, {"dbDenyWrite", 1, TY_LONG}, {"dbDenyRead", 2, TY_LONG},
          {"dbReadOnly", 4, TY_LONG}, {"dbAppendOnly", 8, TY_LONG}, {"dbInconsistent", 16, TY_LONG}, {"dbConsistent", 32, TY_LONG},
          {"dbSQLPassThrough", 64, TY_LONG}, {"dbFailOnError", 128, TY_LONG}, {"dbForwardOnly", 256, TY_LONG}, {"dbSeeChanges", 512, TY_LONG},
          {"dbEditNone", 0, TY_LONG}, {"dbEditInProgress", 1, TY_LONG}, {"dbEditAdd", 2, TY_LONG}, {"dbPessimistic", 2, TY_LONG}, {"dbOptimistic", 3, TY_LONG},
          {"dbFixedField", 1, TY_LONG}, {"dbVariableField", 2, TY_LONG}, {"dbAutoIncrField", 16, TY_LONG}, {"dbUpdatableField", 32, TY_LONG},
          {"dbSystemField", 8192, TY_LONG}, {"dbHyperlinkField", 32768, TY_LONG}, {"dbSystemObject", -2147483646, TY_LONG}, {"dbHiddenObject", 1, TY_LONG},
          {"dbAttachedTable", 1073741824, TY_LONG}, {"dbAttachedODBC", 536870912, TY_LONG}, {"dbUseJet", 2, TY_LONG}, {"dbForceOSFlush", 1, TY_LONG},
          {"dbDescending", 1, TY_LONG}, {"dbVersion30", 32, TY_LONG}, {"dbVersion40", 64, TY_LONG}, {"dbEncrypt", 2, TY_LONG},
          {"vbEmpty", 0, TY_INTEGER}, {"vbNull", 1, TY_INTEGER}, {"vbInteger", 2, TY_INTEGER}, {"vbLong", 3, TY_INTEGER}, {"vbSingle", 4, TY_INTEGER},
            {"vbDouble", 5, TY_INTEGER}, {"vbCurrency", 6, TY_INTEGER}, {"vbDate", 7, TY_INTEGER}, {"vbString", 8, TY_INTEGER}, {"vbObject", 9, TY_INTEGER},
            {"vbError", 10, TY_INTEGER}, {"vbBoolean", 11, TY_INTEGER}, {"vbVariant", 12, TY_INTEGER}, {"vbByte", 17, TY_INTEGER},
            {"vbLongLong", 20, TY_INTEGER}, {"vbArray", 8192, TY_INTEGER}, {"vbOKOnly", 0, TY_LONG}, {"vbOKCancel", 1, TY_LONG},
            {"vbAbortRetryIgnore", 2, TY_LONG}, {"vbYesNoCancel", 3, TY_LONG}, {"vbYesNo", 4, TY_LONG}, {"vbRetryCancel", 5, TY_LONG},
            {"vbCritical", 16, TY_LONG}, {"vbQuestion", 32, TY_LONG}, {"vbExclamation", 48, TY_LONG}, {"vbInformation", 64, TY_LONG},
            {"vbDefaultButton1", 0, TY_LONG}, {"vbDefaultButton2", 256, TY_LONG}, {"vbDefaultButton3", 512, TY_LONG},
            {"vbApplicationModal", 0, TY_LONG}, {"vbSystemModal", 4096, TY_LONG}, {"vbOK", 1, TY_INTEGER}, {"vbCancel", 2, TY_INTEGER},
            {"vbAbort", 3, TY_INTEGER}, {"vbRetry", 4, TY_INTEGER}, {"vbIgnore", 5, TY_INTEGER}, {"vbYes", 6, TY_INTEGER}, {"vbNo", 7, TY_INTEGER},
            {"vbModal", 1, TY_INTEGER}, {"vbModeless", 0, TY_INTEGER}, {"vbUnchecked", 0, TY_INTEGER}, {"vbChecked", 1, TY_INTEGER},
            {"vbGrayed", 2, TY_INTEGER}, {"vbBinaryCompare", 0, TY_LONG}, {"vbTextCompare", 1, TY_LONG}, {"vbTrue", -1, TY_LONG}, {"vbFalse", 0, TY_LONG},
            {"vbObjectError", -2147221504LL, TY_LONG},
            {"vbKeyLButton", 1, TY_LONG}, {"vbKeyRButton", 2, TY_LONG}, {"vbKeyCancel", 3, TY_LONG}, {"vbKeyMButton", 4, TY_LONG},
            {"vbKeyBack", 8, TY_LONG}, {"vbKeyTab", 9, TY_LONG}, {"vbKeyClear", 12, TY_LONG}, {"vbKeyReturn", 13, TY_LONG},
            {"vbKeyShift", 16, TY_LONG}, {"vbKeyControl", 17, TY_LONG}, {"vbKeyMenu", 18, TY_LONG}, {"vbKeyPause", 19, TY_LONG},
            {"vbKeyCapital", 20, TY_LONG}, {"vbKeyEscape", 27, TY_LONG}, {"vbKeySpace", 32, TY_LONG}, {"vbKeyPageUp", 33, TY_LONG},
            {"vbKeyPageDown", 34, TY_LONG}, {"vbKeyEnd", 35, TY_LONG}, {"vbKeyHome", 36, TY_LONG}, {"vbKeyLeft", 37, TY_LONG},
            {"vbKeyUp", 38, TY_LONG}, {"vbKeyRight", 39, TY_LONG}, {"vbKeyDown", 40, TY_LONG}, {"vbKeySelect", 41, TY_LONG},
            {"vbKeyPrint", 42, TY_LONG}, {"vbKeyExecute", 43, TY_LONG}, {"vbKeySnapshot", 44, TY_LONG}, {"vbKeyInsert", 45, TY_LONG},
            {"vbKeyDelete", 46, TY_LONG}, {"vbKeyHelp", 47, TY_LONG}, {"vbKeyMultiply", 106, TY_LONG}, {"vbKeyAdd", 107, TY_LONG},
            {"vbKeySeparator", 108, TY_LONG}, {"vbKeySubtract", 109, TY_LONG}, {"vbKeyDecimal", 110, TY_LONG}, {"vbKeyDivide", 111, TY_LONG},
            {"vbKeyNumlock", 144, TY_LONG}, {"vbKeyScrollLock", 145, TY_LONG}, {"vbKeyA", 65, TY_LONG}, {"vbKeyB", 66, TY_LONG},
            {"vbKeyC", 67, TY_LONG}, {"vbKeyD", 68, TY_LONG}, {"vbKeyE", 69, TY_LONG}, {"vbKeyF", 70, TY_LONG}, {"vbKeyG", 71, TY_LONG},
            {"vbKeyH", 72, TY_LONG}, {"vbKeyI", 73, TY_LONG}, {"vbKeyJ", 74, TY_LONG}, {"vbKeyK", 75, TY_LONG}, {"vbKeyL", 76, TY_LONG},
            {"vbKeyM", 77, TY_LONG}, {"vbKeyN", 78, TY_LONG}, {"vbKeyO", 79, TY_LONG}, {"vbKeyP", 80, TY_LONG}, {"vbKeyQ", 81, TY_LONG},
            {"vbKeyR", 82, TY_LONG}, {"vbKeyS", 83, TY_LONG}, {"vbKeyT", 84, TY_LONG}, {"vbKeyU", 85, TY_LONG}, {"vbKeyV", 86, TY_LONG},
            {"vbKeyW", 87, TY_LONG}, {"vbKeyX", 88, TY_LONG}, {"vbKeyY", 89, TY_LONG}, {"vbKeyZ", 90, TY_LONG}, {"vbKey0", 48, TY_LONG},
            {"vbKeyNumpad0", 96, TY_LONG}, {"vbKey1", 49, TY_LONG}, {"vbKeyNumpad1", 97, TY_LONG}, {"vbKey2", 50, TY_LONG},
            {"vbKeyNumpad2", 98, TY_LONG}, {"vbKey3", 51, TY_LONG}, {"vbKeyNumpad3", 99, TY_LONG}, {"vbKey4", 52, TY_LONG},
            {"vbKeyNumpad4", 100, TY_LONG}, {"vbKey5", 53, TY_LONG}, {"vbKeyNumpad5", 101, TY_LONG}, {"vbKey6", 54, TY_LONG},
            {"vbKeyNumpad6", 102, TY_LONG}, {"vbKey7", 55, TY_LONG}, {"vbKeyNumpad7", 103, TY_LONG}, {"vbKey8", 56, TY_LONG},
            {"vbKeyNumpad8", 104, TY_LONG}, {"vbKey9", 57, TY_LONG}, {"vbKeyNumpad9", 105, TY_LONG}, {"vbKeyF1", 112, TY_LONG},
            {"vbKeyF2", 113, TY_LONG}, {"vbKeyF3", 114, TY_LONG}, {"vbKeyF4", 115, TY_LONG}, {"vbKeyF5", 116, TY_LONG}, {"vbKeyF6", 117, TY_LONG},
            {"vbKeyF7", 118, TY_LONG}, {"vbKeyF8", 119, TY_LONG}, {"vbKeyF9", 120, TY_LONG}, {"vbKeyF10", 121, TY_LONG}, {"vbKeyF11", 122, TY_LONG},
            {"vbKeyF12", 123, TY_LONG}, {"vbKeyF13", 124, TY_LONG}, {"vbKeyF14", 125, TY_LONG}, {"vbKeyF15", 126, TY_LONG},
            {"vbKeyF16", 127, TY_LONG}, {"vbShiftMask", 1, TY_LONG}, {"vbCtrlMask", 2, TY_LONG}, {"vbAltMask", 4, TY_LONG},
            {"vbLeftButton", 1, TY_LONG}, {"vbRightButton", 2, TY_LONG}, {"vbMiddleButton", 4, TY_LONG}, {"vbUser", 0, TY_LONG},
            {"vbTwips", 1, TY_LONG}, {"vbPoints", 2, TY_LONG}, {"vbPixels", 3, TY_LONG}, {"vbCharacters", 4, TY_LONG}, {"vbInches", 5, TY_LONG},
            {"vbMillimeters", 6, TY_LONG}, {"vbCentimeters", 7, TY_LONG}, {"vbHimetric", 8, TY_LONG}, {"vbContainerPosition", 9, TY_LONG},
            {"vbContainerSize", 10, TY_LONG}, {"vbFormControlMenu", 0, TY_LONG}, {"vbFormCode", 1, TY_LONG}, {"vbAppWindows", 2, TY_LONG},
            {"vbAppTaskManager", 3, TY_LONG}, {"vbFormMDIForm", 4, TY_LONG}, {"vbCascade", 0, TY_LONG}, {"vbTileHorizontal", 1, TY_LONG},
            {"vbTileVertical", 2, TY_LONG}, {"vbArrangeIcons", 3, TY_LONG}, {"vbFormOwner", 5, TY_LONG}, {"vbNormal", 0, TY_LONG},
            {"vbMinimized", 1, TY_LONG}, {"vbMaximized", 2, TY_LONG}, {"vbHide", 0, TY_LONG}, {"vbNormalFocus", 1, TY_LONG},
            {"vbMinimizedFocus", 2, TY_LONG}, {"vbMaximizedFocus", 3, TY_LONG}, {"vbNormalNoFocus", 4, TY_LONG}, {"vbMinimizedNoFocus", 6, TY_LONG},
            {"vbBlack", 0, TY_LONG}, {"vbRed", 255, TY_LONG}, {"vbGreen", 65280, TY_LONG}, {"vbYellow", 65535, TY_LONG},
            {"vbBlue", 16711680, TY_LONG}, {"vbMagenta", 16711935, TY_LONG}, {"vbCyan", 16776960, TY_LONG}, {"vbWhite", 16777215, TY_LONG},
            {"vbUpperCase", 1, TY_LONG}, {"vbLowerCase", 2, TY_LONG}, {"vbProperCase", 3, TY_LONG}, {"vbWide", 4, TY_LONG}, {"vbNarrow", 8, TY_LONG},
            {"vbKatakana", 16, TY_LONG}, {"vbHiragana", 32, TY_LONG}, {"vbUnicode", 64, TY_LONG}, {"vbFromUnicode", 128, TY_LONG},
            {"vbUseSystemDayOfWeek", 0, TY_LONG}, {"vbSunday", 1, TY_LONG}, {"vbMonday", 2, TY_LONG}, {"vbTuesday", 3, TY_LONG},
            {"vbWednesday", 4, TY_LONG}, {"vbThursday", 5, TY_LONG}, {"vbFriday", 6, TY_LONG}, {"vbSaturday", 7, TY_LONG},
            {"vbUseSystem", 0, TY_LONG}, {"vbFirstJan1", 1, TY_LONG}, {"vbFirstFourDays", 2, TY_LONG}, {"vbFirstFullWeek", 3, TY_LONG},
            {"vbGeneralDate", 0, TY_LONG}, {"vbLongDate", 1, TY_LONG}, {"vbShortDate", 2, TY_LONG}, {"vbLongTime", 3, TY_LONG},
            {"vbShortTime", 4, TY_LONG}, {"vbUseDefault", -2, TY_LONG}, {"vbDatabaseCompare", 2, TY_LONG}, {"vbDataObject", 13, TY_LONG},
            {"vbDecimal", 14, TY_LONG}, {"vbUserDefinedType", 36, TY_LONG}, {"vbDefaultButton4", 768, TY_LONG},
            {"vbMsgBoxHelpButton", 16384, TY_LONG}, {"vbMsgBoxSetForeground", 65536, TY_LONG}, {"vbMsgBoxRight", 524288, TY_LONG},
            {"vbMsgBoxRtlReading", 1048576, TY_LONG}, {"vbDefault", 0, TY_LONG}, {"vbArrow", 1, TY_LONG}, {"vbCrosshair", 2, TY_LONG},
            {"vbIbeam", 3, TY_LONG}, {"vbSizePointer", 5, TY_LONG}, {"vbSizeNESW", 6, TY_LONG}, {"vbSizeNS", 7, TY_LONG}, {"vbSizeNWSE", 8, TY_LONG},
            {"vbSizeWE", 9, TY_LONG}, {"vbUpArrow", 10, TY_LONG}, {"vbHourglass", 11, TY_LONG}, {"vbNoDrop", 12, TY_LONG},
            {"vbArrowHourglass", 13, TY_LONG}, {"vbArrowQuestion", 14, TY_LONG}, {"vbSizeAll", 15, TY_LONG}, {"vbCustom", 99, TY_LONG},
            {"vbLeftJustify", 0, TY_LONG}, {"vbRightJustify", 1, TY_LONG}, {"vbCenter", 2, TY_LONG}, {"vbCFText", 1, TY_LONG},
            {"vbCFBitmap", 2, TY_LONG}, {"vbCFMetafile", 3, TY_LONG}, {"vbCFDIB", 8, TY_LONG}, {"vbCFPalette", 9, TY_LONG},
            {"vbCFEMetafile", 14, TY_LONG}, {"vbCFFiles", 15, TY_LONG}, {"vbCFRTF", -16639, TY_LONG}, {"vbCFLink", -16640, TY_LONG},
            {"vbReadOnly", 1, TY_LONG}, {"vbHidden", 2, TY_LONG}, {"vbSystem", 4, TY_LONG}, {"vbVolume", 8, TY_LONG}, {"vbDirectory", 16, TY_LONG},
            {"vbArchive", 32, TY_LONG}, {"vbAlias", 64, TY_LONG}, {"vbMethod", 1, TY_LONG}, {"vbGet", 2, TY_LONG}, {"vbLet", 4, TY_LONG},
            {"vbSet", 8, TY_LONG}, {"vbScrollBars", -2147483648, TY_LONG}, {"vbDesktop", -2147483647, TY_LONG},
            {"vbActiveTitleBar", -2147483646, TY_LONG}, {"vbInactiveTitleBar", -2147483645, TY_LONG}, {"vbMenuBar", -2147483644, TY_LONG},
            {"vbWindowBackground", -2147483643, TY_LONG}, {"vbWindowFrame", -2147483642, TY_LONG}, {"vbMenuText", -2147483641, TY_LONG},
            {"vbWindowText", -2147483640, TY_LONG}, {"vbTitleBarText", -2147483639, TY_LONG}, {"vbActiveBorder", -2147483638, TY_LONG},
            {"vbInactiveBorder", -2147483637, TY_LONG}, {"vbApplicationWorkspace", -2147483636, TY_LONG}, {"vbHighlight", -2147483635, TY_LONG},
            {"vbHighlightText", -2147483634, TY_LONG}, {"vbButtonFace", -2147483633, TY_LONG}, {"vb3DFace", -2147483633, TY_LONG},
            {"vbButtonShadow", -2147483632, TY_LONG}, {"vb3DShadow", -2147483632, TY_LONG}, {"vbGrayText", -2147483631, TY_LONG},
            {"vbButtonText", -2147483630, TY_LONG}, {"vbInactiveCaptionText", -2147483629, TY_LONG}, {"vb3DHighlight", -2147483628, TY_LONG},
            {"vb3DDKShadow", -2147483627, TY_LONG}, {"vb3DLight", -2147483626, TY_LONG}, {"vbInfoText", -2147483625, TY_LONG},
            {"vbInfoBackground", -2147483624, TY_LONG},
            {"cdlOFNReadOnly", 1, TY_LONG}, {"cdlOFNOverwritePrompt", 2, TY_LONG}, {"cdlOFNHideReadOnly", 4, TY_LONG}, {"cdlOFNNoChangeDir", 8, TY_LONG},
            {"cdlOFNAllowMultiselect", 512, TY_LONG}, {"cdlOFNExtensionDifferent", 1024, TY_LONG}, {"cdlOFNPathMustExist", 2048, TY_LONG},
            {"cdlOFNFileMustExist", 4096, TY_LONG}, {"cdlOFNCreatePrompt", 8192, TY_LONG}, {"cdlOFNExplorer", 524288, TY_LONG},
            {"cdlOFNNoDereferenceLinks", 1048576, TY_LONG}, {"cdlOFNLongNames", 2097152, TY_LONG}, {"cdlCCRGBInit", 1, TY_LONG}, {"cdlCCFullOpen", 2, TY_LONG},
            {"cdlCCPreventFullOpen", 4, TY_LONG}, {"cdlPDAllPages", 0, TY_LONG}, {"cdlPDSelection", 1, TY_LONG}, {"cdlPDPageNums", 2, TY_LONG}, {"cdlPDNoSelection", 4, TY_LONG},
            {"cdlPDNoPageNums", 8, TY_LONG}, {"cdlPDCollate", 16, TY_LONG}, {"cdlPDPrintToFile", 32, TY_LONG}, {"cdlPDPrintSetup", 64, TY_LONG},
            {"cdlPDNoWarning", 128, TY_LONG}, {"cdlPDReturnDC", 256, TY_LONG}, {"cdlPDReturnIC", 512, TY_LONG}, {"cdlPDReturnDefault", 1024, TY_LONG},
            {"cdlPDHelpButton", 2048, TY_LONG}, {"cdlPDUseDevModeCopies", 262144, TY_LONG}, {"cdlPDDisablePrintToFile", 524288, TY_LONG},
            {"cdlPDHidePrintToFile", 1048576, TY_LONG}, {"cdlPortrait", 1, TY_LONG}, {"cdlLandscape", 2, TY_LONG},
            {"vbPRORPortrait", 1, TY_LONG}, {"vbPRORLandscape", 2, TY_LONG}, {"vbPRCMMonochrome", 1, TY_LONG}, {"vbPRCMColor", 2, TY_LONG},
            {"vbPRDPSimplex", 1, TY_LONG}, {"vbPRDPHorizontal", 2, TY_LONG}, {"vbPRDPVertical", 3, TY_LONG}, {"vbPRPQDraft", -1, TY_LONG},
            {"vbPRPQLow", -2, TY_LONG}, {"vbPRPQMedium", -3, TY_LONG}, {"vbPRPQHigh", -4, TY_LONG}, {"vbPRBNUpper", 1, TY_LONG},
            {"vbPRBNLower", 2, TY_LONG}, {"vbPRBNMiddle", 3, TY_LONG}, {"vbPRBNManual", 4, TY_LONG}, {"vbPRBNEnvelope", 5, TY_LONG},
            {"vbPRBNEnvManual", 6, TY_LONG}, {"vbPRBNAuto", 7, TY_LONG}, {"vbPRBNTractor", 8, TY_LONG}, {"vbPRBNSmallFmt", 9, TY_LONG},
            {"vbPRBNLargeFmt", 10, TY_LONG}, {"vbPRBNLargeCapacity", 11, TY_LONG}, {"vbPRBNCassette", 14, TY_LONG}, {"vbPRPSLetter", 1, TY_LONG},
            {"vbPRPSLetterSmall", 2, TY_LONG}, {"vbPRPSTabloid", 3, TY_LONG}, {"vbPRPSLedger", 4, TY_LONG}, {"vbPRPSLegal", 5, TY_LONG},
            {"vbPRPSStatement", 6, TY_LONG}, {"vbPRPSExecutive", 7, TY_LONG}, {"vbPRPSA3", 8, TY_LONG}, {"vbPRPSA4", 9, TY_LONG},
            {"vbPRPSA4Small", 10, TY_LONG}, {"vbPRPSA5", 11, TY_LONG}, {"vbPRPSB4", 12, TY_LONG}, {"vbPRPSB5", 13, TY_LONG},
            {"vbPRPSFolio", 14, TY_LONG}, {"vbPRPSQuarto", 15, TY_LONG}, {"vbPRPS10x14", 16, TY_LONG}, {"vbPRPS11x17", 17, TY_LONG},
            {"vbPRPSNote", 18, TY_LONG}, {"vbPRPSEnv9", 19, TY_LONG}, {"vbPRPSEnv10", 20, TY_LONG}, {"vbPRPSEnv11", 21, TY_LONG},
            {"vbPRPSEnv12", 22, TY_LONG}, {"vbPRPSEnv14", 23, TY_LONG}, {"vbPRPSCSheet", 24, TY_LONG}, {"vbPRPSDSheet", 25, TY_LONG},
            {"vbPRPSESheet", 26, TY_LONG}, {"vbPRPSEnvDL", 27, TY_LONG}, {"vbPRPSEnvC5", 28, TY_LONG}, {"vbPRPSEnvC3", 29, TY_LONG},
            {"vbPRPSEnvC4", 30, TY_LONG}, {"vbPRPSEnvC6", 31, TY_LONG}, {"vbPRPSEnvC65", 32, TY_LONG}, {"vbPRPSEnvB4", 33, TY_LONG},
            {"vbPRPSEnvB5", 34, TY_LONG}, {"vbPRPSEnvB6", 35, TY_LONG}, {"vbPRPSEnvItaly", 36, TY_LONG}, {"vbPRPSEnvMonarch", 37, TY_LONG},
            {"vbPRPSEnvPersonal", 38, TY_LONG}, {"vbPRPSFanfoldUS", 39, TY_LONG}, {"vbPRPSFanfoldStdGerman", 40, TY_LONG},
            {"vbPRPSFanfoldLglGerman", 41, TY_LONG}, {"vbPRPSUser", 256, TY_LONG},
            {"cdlCFScreenFonts", 1, TY_LONG}, {"cdlCFPrinterFonts", 2, TY_LONG}, {"cdlCFBoth", 3, TY_LONG},
            {"cdlCFEffects", 256, TY_LONG}, {"cdlCFForceFontExist", 65536, TY_LONG}, {"cdlCFFixedPitchOnly", 16384, TY_LONG}, {"cdlCFTTOnly", 262144, TY_LONG},
            {"cdlCancel", 32755, TY_LONG},
            /* (A13 V3) DrawMode, DrawStyle, FillStyle, PaintPicture's, PopupMenu's, a list view's ... */
            {"vbBlackness", 1, TY_LONG}, {"vbNotMergePen", 2, TY_LONG}, {"vbMaskNotPen", 3, TY_LONG}, {"vbNotCopyPen", 4, TY_LONG},
            {"vbMaskPenNot", 5, TY_LONG}, {"vbInvert", 6, TY_LONG}, {"vbXorPen", 7, TY_LONG}, {"vbNotMaskPen", 8, TY_LONG},
            {"vbMaskPen", 9, TY_LONG}, {"vbNotXorPen", 10, TY_LONG}, {"vbNop", 11, TY_LONG}, {"vbMergeNotPen", 12, TY_LONG},
            {"vbCopyPen", 13, TY_LONG}, {"vbMergePenNot", 14, TY_LONG}, {"vbMergePen", 15, TY_LONG}, {"vbWhiteness", 16, TY_LONG},
            {"vbSolid", 0, TY_LONG}, {"vbDash", 1, TY_LONG}, {"vbDot", 2, TY_LONG}, {"vbDashDot", 3, TY_LONG}, {"vbDashDotDot", 4, TY_LONG},
            {"vbInvisible", 5, TY_LONG}, {"vbInsideSolid", 6, TY_LONG}, {"vbFSSolid", 0, TY_LONG}, {"vbFSTransparent", 1, TY_LONG},
            {"vbHorizontalLine", 2, TY_LONG}, {"vbVerticalLine", 3, TY_LONG}, {"vbUpwardDiagonal", 4, TY_LONG}, {"vbDownwardDiagonal", 5, TY_LONG},
            {"vbCross", 6, TY_LONG}, {"vbDiagonalCross", 7, TY_LONG}, {"vbDstInvert", 5570569, TY_LONG}, {"vbMergeCopy", 12583114, TY_LONG},
            {"vbMergePaint", 12255782, TY_LONG}, {"vbNotSrcCopy", 3342344, TY_LONG}, {"vbNotSrcErase", 1114278, TY_LONG},
            {"vbPatCopy", 15728673, TY_LONG}, {"vbPatInvert", 5898313, TY_LONG}, {"vbPatPaint", 16452105, TY_LONG}, {"vbSrcAnd", 8913094, TY_LONG},
            {"vbSrcCopy", 13369376, TY_LONG}, {"vbSrcErase", 4457256, TY_LONG}, {"vbSrcInvert", 6684742, TY_LONG}, {"vbSrcPaint", 15597702, TY_LONG},
            {"vbPopupMenuLeftAlign", 0, TY_LONG}, {"vbPopupMenuCenterAlign", 4, TY_LONG}, {"vbPopupMenuRightAlign", 8, TY_LONG},
            {"vbPopupMenuLeftButton", 0, TY_LONG}, {"vbPopupMenuRightButton", 2, TY_LONG}, {"vbBringToFront", 0, TY_LONG},
            {"vbSendToBack", 1, TY_LONG}, {"vbBSNone", 0, TY_LONG}, {"vbFixedSingle", 1, TY_LONG}, {"vbSizable", 2, TY_LONG},
            {"vbFixedDouble", 3, TY_LONG}, {"vbFixedToolWindow", 4, TY_LONG}, {"vbSizableToolWindow", 5, TY_LONG}, {"vbFixedDialog", 3, TY_LONG},
            {"vbShapeRectangle", 0, TY_LONG}, {"vbShapeSquare", 1, TY_LONG}, {"vbShapeOval", 2, TY_LONG}, {"vbShapeCircle", 3, TY_LONG},
            {"vbShapeRoundedRectangle", 4, TY_LONG}, {"vbShapeRoundedSquare", 5, TY_LONG}, {"vbMultiSelectNone", 0, TY_LONG},
            {"vbMultiSelectSimple", 1, TY_LONG}, {"vbMultiSelectExtended", 2, TY_LONG}, {"vbComboDropdown", 0, TY_LONG},
            {"vbComboSimple", 1, TY_LONG}, {"vbComboDropdownList", 2, TY_LONG}, {"vbListBoxStandard", 0, TY_LONG}, {"vbListBoxCheckbox", 1, TY_LONG},
            {"lvwIcon", 0, TY_LONG}, {"lvwSmallIcon", 1, TY_LONG}, {"lvwList", 2, TY_LONG}, {"lvwReport", 3, TY_LONG}, {"lvwAscending", 0, TY_LONG},
            {"lvwDescending", 1, TY_LONG}, {"lvwColumnLeft", 0, TY_LONG}, {"lvwColumnRight", 1, TY_LONG}, {"lvwColumnCenter", 2, TY_LONG},
            {"lvwText", 0, TY_LONG}, {"lvwSubItem", 1, TY_LONG}, {"lvwTag", 2, TY_LONG}, {"lvwWholeWord", 0, TY_LONG}, {"lvwPartial", 1, TY_LONG},
            {"lvwAutomatic", 0, TY_LONG}, {"lvwManual", 1, TY_LONG},
            /* (A13 V5) App.StartLogging's and LogEvent's, LoadResPicture's */
            {"vbLogAuto", 0, TY_LONG}, {"vbLogOff", 1, TY_LONG}, {"vbLogToFile", 2, TY_LONG}, {"vbLogToNT", 3, TY_LONG},
            {"vbLogOverwrite", 16, TY_LONG}, {"vbLogThreadID", 32, TY_LONG}, {"vbLogEventTypeError", 1, TY_LONG},
            {"vbLogEventTypeWarning", 2, TY_LONG}, {"vbLogEventTypeInformation", 4, TY_LONG}, {"vbResBitmap", 0, TY_LONG},
            {"vbResIcon", 1, TY_LONG}, {"vbResCursor", 2, TY_LONG},
            /* (A13 V7) the Data control's */
            {"vbDataActionCancel", 0, TY_LONG}, {"vbDataActionMoveFirst", 1, TY_LONG}, {"vbDataActionMovePrevious", 2, TY_LONG},
            {"vbDataActionMoveNext", 3, TY_LONG}, {"vbDataActionMoveLast", 4, TY_LONG}, {"vbDataActionAddNew", 5, TY_LONG},
            {"vbDataActionUpdate", 6, TY_LONG}, {"vbDataActionDelete", 7, TY_LONG}, {"vbDataActionFind", 8, TY_LONG},
            {"vbDataActionBookmark", 9, TY_LONG}, {"vbDataActionClose", 10, TY_LONG}, {"vbDataActionUnload", 11, TY_LONG},
            {"vbDataErrContinue", 0, TY_LONG}, {"vbDataErrDisplay", 1, TY_LONG}, {"vbDataEditNone", 0, TY_LONG}, {"vbDataEditMode", 1, TY_LONG},
            {"vbDataEditAdd", 2, TY_LONG}, {"vbRSTypeTable", 0, TY_LONG}, {"vbRSTypeDynaset", 1, TY_LONG}, {"vbRSTypeSnapShot", 2, TY_LONG},
            {"vbMoveFirst", 0, TY_LONG}, {"vbBOF", 1, TY_LONG}, {"vbMoveLast", 0, TY_LONG}, {"vbEOF", 1, TY_LONG}, {"vbAddNew", 2, TY_LONG},
            /* (A13 V6) the Scripting Runtime's */
            {"ForReading", 1, TY_LONG}, {"ForWriting", 2, TY_LONG}, {"ForAppending", 8, TY_LONG}, {"TristateTrue", -1, TY_LONG},
            {"TristateFalse", 0, TY_LONG}, {"TristateMixed", -2, TY_LONG}, {"TristateUseDefault", -2, TY_LONG}, {"BinaryCompare", 0, TY_LONG},
            {"NODE_ELEMENT", 1, TY_LONG}, {"NODE_ATTRIBUTE", 2, TY_LONG}, {"NODE_TEXT", 3, TY_LONG}, {"NODE_CDATA_SECTION", 4, TY_LONG},
            {"NODE_ENTITY_REFERENCE", 5, TY_LONG}, {"NODE_ENTITY", 6, TY_LONG}, {"NODE_PROCESSING_INSTRUCTION", 7, TY_LONG}, {"NODE_COMMENT", 8, TY_LONG},
            {"NODE_DOCUMENT", 9, TY_LONG}, {"NODE_DOCUMENT_TYPE", 10, TY_LONG}, {"NODE_DOCUMENT_FRAGMENT", 11, TY_LONG}, {"NODE_NOTATION", 12, TY_LONG},
            {"HTTPREQUEST_SETCREDENTIALS_FOR_SERVER", 0, TY_LONG}, {"HTTPREQUEST_SETCREDENTIALS_FOR_PROXY", 1, TY_LONG},
            {"WinHttpRequestOption_UserAgentString", 0, TY_LONG}, {"WinHttpRequestOption_SslErrorIgnoreFlags", 4, TY_LONG}, {"WinHttpRequestOption_EnableRedirects", 6, TY_LONG},
            {"sckClosed", 0, TY_LONG}, {"sckOpen", 1, TY_LONG}, {"sckListening", 2, TY_LONG}, {"sckConnectionPending", 3, TY_LONG}, {"sckResolvingHost", 4, TY_LONG},
            {"sckHostResolved", 5, TY_LONG}, {"sckConnecting", 6, TY_LONG}, {"sckConnected", 7, TY_LONG}, {"sckClosing", 8, TY_LONG}, {"sckError", 9, TY_LONG},
            {"sckTCPProtocol", 0, TY_LONG}, {"sckUDPProtocol", 1, TY_LONG}, {"sckInvalidPropertyValue", 380, TY_LONG}, {"sckBadState", 40006, TY_LONG},
            {"sckInvalidArg", 40014, TY_LONG}, {"sckUnsupported", 40018, TY_LONG}, {"sckWouldBlock", 10035, TY_LONG}, {"sckMsgTooBig", 10040, TY_LONG},
            {"sckAddressInUse", 10048, TY_LONG}, {"sckAddressNotAvailable", 10049, TY_LONG}, {"sckNetworkSubsystemFailed", 10050, TY_LONG}, {"sckNetworkUnreachable", 10051, TY_LONG},
            {"sckNetReset", 10052, TY_LONG}, {"sckConnectAborted", 10053, TY_LONG}, {"sckConnectionReset", 10054, TY_LONG}, {"sckNoBufferSpace", 10055, TY_LONG},
            {"sckNotConnected", 10057, TY_LONG}, {"sckSocketShutdown", 10058, TY_LONG}, {"sckTimedout", 10060, TY_LONG}, {"sckConnectionRefused", 10061, TY_LONG},
            {"sckHostNotFound", 11001, TY_LONG},
            {"TextCompare", 1, TY_LONG}, {"DatabaseCompare", 2, TY_LONG}, {"WindowsFolder", 0, TY_LONG}, {"SystemFolder", 1, TY_LONG},
            {"TemporaryFolder", 2, TY_LONG}, {"StdIn", 0, TY_LONG}, {"StdOut", 1, TY_LONG}, {"StdErr", 2, TY_LONG},
            {NULL, 0, 0}},
/* its names that are everyday words: only where Option Explicit says that a name of no variable is no new variable */
i_PLAIN[] = {{"Normal", 0, TY_LONG}, {"ReadOnly", 1, TY_LONG}, {"Hidden", 2, TY_LONG}, {"System", 4, TY_LONG}, {"Volume", 8, TY_LONG},
             {"Directory", 16, TY_LONG}, {"Archive", 32, TY_LONG}, {"Alias", 1024, TY_LONG}, {"Compressed", 2048, TY_LONG}, {"UnknownType", 0, TY_LONG},
             {"Removable", 1, TY_LONG}, {"Fixed", 2, TY_LONG}, {"Remote", 3, TY_LONG}, {"CDRom", 4, TY_LONG}, {"RamDisk", 5, TY_LONG}, {NULL, 0, 0}};

/*---------------------------------------------------------------------------*/

static int i_const(Ctx *ctx, const char *name, X *x)
{
    int i;
    if (gx_eq(name, "Empty"))
    {
        *x = em_value(TY_VARIANT, "gx_vfromi(0, GXV_EMPTY)");
        return 1;
    }
    if (gx_eq(name, "Null"))
    {
        *x = em_value(TY_VARIANT, "gx_vnull()");
        return 1;
    }
    for (i = 0; i_STRS[i].name != NULL; ++i)
    {
        if (gx_eq(name, i_STRS[i].name))
        {
            *x = em_str(ctx, i_STRS[i].text, i_STRS[i].len);
            return 1;
        }
    }
    for (i = 0; i_NUMS[i].name != NULL; ++i)
    {
        if (gx_eq(name, i_NUMS[i].name))
        {
            *x = em_int(ctx, i_NUMS[i].value, i_NUMS[i].k);
            return 1;
        }
    }
    for (i = 0; ctx->mod->option_explicit && i_PLAIN[i].name != NULL; ++i)
    {
        if (gx_eq(name, i_PLAIN[i].name))
        {
            *x = em_int(ctx, i_PLAIN[i].value, i_PLAIN[i].k);
            return 1;
        }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

/* For completion: the functions and constants above, through add */
void gx_builtin_names(void (*add)(void *data, const char *name), void *data)
{
    int i;
    for (i = 0; i_BUILTINS[i].name != NULL; ++i)
        add(data, i_BUILTINS[i].name);
    for (i = 0; i_STRS[i].name != NULL; ++i)
        add(data, i_STRS[i].name);
    for (i = 0; i_NUMS[i].name != NULL; ++i)
        add(data, i_NUMS[i].name);
    add(data, "Empty");
    add(data, "Null");
}

/*---------------------------------------------------------------------------*/

typedef struct _args_t Args;
struct _args_t
{
    Ctx *ctx;
    Vec *args;
    int n;
    int line;
    int col;
    int ok;
    char suffix; /* Date$ */
};

/*---------------------------------------------------------------------------*/

static int i_has(Args *a, int i)
{
    return i < a->n && ((Expr *)a->args->p[i])->kind != EX_MISSING;
}

/*---------------------------------------------------------------------------*/

static X i_arg(Args *a, int i)
{
    Expr *e = a->args->p[i];
    X x = em_default(a->ctx, em_ex(a->ctx, e));
    if (!x.ok)
        a->ok = 0;
    return x;
}

/*---------------------------------------------------------------------------*/

/* Argument i as type k; missing ones take def */
static const char *i_argk(Args *a, int i, int k, const char *def)
{
    Expr *e;
    X x;
    if (!i_has(a, i))
    {
        if (def == NULL)
        {
            em_err(a->ctx, a->line, a->col, "argument %d is not optional", i + 1);
            a->ok = 0;
            return "0";
        }
        return def;
    }
    e = a->args->p[i];
    x = em_conv(a->ctx, i_arg(a, i), k, e->line, e->col);
    if (!x.ok)
        a->ok = 0;
    return x.c;
}

/*---------------------------------------------------------------------------*/

static X i_array_arg(Args *a, int i)
{
    X x = i_arg(a, i);
    if (x.ok && x.ty.k == TY_VARIANT && !x.ty.arr)
    {
        x.c = ar_printf(a->ctx->nb, "gx_varr(%s)", x.c);
        x.ty.arr = 1;
        x.ty.k = TY_STRING;
        x.lv = 0;
        x.tmp = NULL;
        return x;
    }
    if (x.ok && !x.ty.arr)
    {
        Expr *e = a->args->p[i];
        em_err(a->ctx, e->line, e->col, "an array goes here");
        a->ok = 0;
    }
    return x;
}

/*---------------------------------------------------------------------------*/

static const char *i_compare_arg(Args *a, int i)
{
    return i_argk(a, i, TY_LONG, a->ctx->mod->compare_text ? "1" : "0");
}

/*---------------------------------------------------------------------------*/

static X i_owned(Args *a, const char *fmt, ...)
{
    char text[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    if (!a->ok)
        return em_bad();
    return em_owned(a->ctx, ar_printf(a->ctx->nb, "%s", text));
}

/*---------------------------------------------------------------------------*/

static X i_val(Args *a, int k, const char *fmt, ...)
{
    char text[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    if (!a->ok)
        return em_bad();
    return em_value(k, ar_printf(a->ctx->nb, "%s", text));
}

/*---------------------------------------------------------------------------*/

/* A numeric argument; Strings and Booleans become Double and Integer */
static X i_num(Args *a, int i)
{
    Expr *e = a->args->p[i];
    X x = i_arg(a, i);
    if (!x.ok)
        return x;
    if (x.ty.k == TY_STRING)
        x = em_conv(a->ctx, x, TY_DOUBLE, e->line, e->col);
    else if (x.ty.k == TY_BOOLEAN)
        x = em_conv(a->ctx, x, TY_INTEGER, e->line, e->col);
    else if (!em_numeric(x.ty.k) || x.ty.arr)
        x = em_conv(a->ctx, x, TY_DOUBLE, e->line, e->col);
    if (!x.ok)
        a->ok = 0;
    return x;
}

/*---------------------------------------------------------------------------*/

static const char *i_math(int id)
{
    switch (id)
    {
    case BI_SQR:
        return "gx_sqr";
    case BI_SIN:
        return "sin";
    case BI_COS:
        return "cos";
    case BI_TAN:
        return "tan";
    case BI_ATN:
        return "atan";
    case BI_EXP:
        return "gx_exp";
    default:
        return "gx_log";
    }
}

/*---------------------------------------------------------------------------*/

/* The bytes of a value of type t in a record of a file (Len of a Type): VB6's, without padding */
static int64_t i_reclen(Ctx *ctx, const Ty *t, int line, int col)
{
    int64_t n = 0;
    int i, j;
    if (t->k == TY_UDT && t->udt != NULL)
    {
        for (i = 0; i < t->udt->members.n; ++i)
        {
            const Decl *d = t->udt->members.p[i];
            int64_t one, count = 1;
            Ty et = d->ty;
            et.arr = 0;
            one = i_reclen(ctx, &et, line, col);
            if (d->ndims == 0 || (d->ty.arr && d->ndims < 0))
            {
                n += 4;
                continue;
            }
            for (j = 0; j < d->ndims; ++j)
            {
                X lo = d->bounds[j].lo != NULL ? em_conv(ctx, em_ex(ctx, d->bounds[j].lo), TY_LONG, line, col) : em_int(ctx, t->udt->mod->option_base, TY_LONG);
                X hi = em_conv(ctx, em_ex(ctx, d->bounds[j].hi), TY_LONG, line, col);
                if (lo.ok && hi.ok && lo.isconst && hi.isconst)
                    count *= hi.cv.i - lo.cv.i + 1;
            }
            n += one * count;
        }
        return n;
    }
    switch (t->k)
    {
    case TY_BYTE:
        return 1;
    case TY_INTEGER:
    case TY_BOOLEAN:
        return 2;
    case TY_LONG:
    case TY_SINGLE:
    case TY_OBJECT:
        return 4;
    case TY_STRING:
        return t->fixlen > 0 ? t->fixlen : 4;
    case TY_VARIANT:
        return 16;
    default:
        return 8;
    }
}

/*---------------------------------------------------------------------------*/

/* Choose's and Switch's values, as Variants: "v, v, ..." */
static const char *i_variants(Args *a, int from)
{
    Buf items = {NULL, 0, 0};
    const char *r;
    int k;
    for (k = from; k < a->n; ++k)
    {
        Expr *e = a->args->p[k];
        X v = em_conv(a->ctx, i_arg(a, k), TY_VARIANT, e->line, e->col);
        if (!v.ok)
            a->ok = 0;
        buf_printf(&items, "%s%s", k > from ? ", " : "", v.ok ? v.c : "");
    }
    r = ar_printf(a->ctx->nb, "%s", items.p != NULL ? items.p : "");
    buf_free(&items);
    return r;
}

/*---------------------------------------------------------------------------*/

/* An argument that is any object, NULL when it is none (said) */
static const char *i_object_arg(Args *a, int i)
{
    Expr *e = a->args->p[i];
    Ty any;
    X x = i_arg(a, i);
    if (!x.ok)
        return "NULL";
    memset(&any, 0, sizeof(any));
    any.k = TY_OBJECT;
    x = em_objconv(a->ctx, x, any, e->line, e->col);
    if (!x.ok)
        a->ok = 0;
    return x.c;
}

/*---------------------------------------------------------------------------*/

/* A new object only the program's own members by name know */
static X i_object(Args *a, const char *c)
{
    Ty t;
    if (!a->ok)
        return em_bad();
    memset(&t, 0, sizeof(t));
    t.k = TY_OBJECT;
    return em_oowned(a->ctx, c, t);
}

/*---------------------------------------------------------------------------*/

/* What a function takes and nothing uses: a help file and its topic */
static void i_help_args(Args *a, int i)
{
    if (i_has(a, i))
        (void)i_argk(a, i, TY_STRING, NULL);
    if (i_has(a, i + 1))
        (void)i_argk(a, i + 1, TY_LONG, NULL);
}

/*---------------------------------------------------------------------------*/

/* (A13 V5) the rest of VB6's functions */
static X i_call5(Args *a, int id)
{
    Ctx *ctx = a->ctx;
    static const char NOSTR[] = "((GxStr)NULL)";
    switch (id)
    {
    case BI_CDEC:
    {
        const char *v = i_argk(a, 0, TY_VARIANT, NULL);
        return i_val(a, TY_VARIANT, "gx_vdec(%s)", v);
    }
    case BI_CVERR:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_val(a, TY_VARIANT, "gx_cverr(%s)", n);
    }
    case BI_ISERROR:
    {
        X x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k != TY_VARIANT || x.ty.arr)
            return em_int(ctx, 0, TY_BOOLEAN);
        return i_val(a, TY_BOOLEAN, "gx_iserror(%s)", x.c);
    }
    case BI_FILTER:
    {
        X arr = i_array_arg(a, 0), x;
        const char *m = i_argk(a, 1, TY_STRING, NULL), *inc = i_argk(a, 2, TY_BOOLEAN, "-1"), *cmp = i_compare_arg(a, 3), *t;
        if (a->ok && arr.ty.k != TY_STRING && arr.ty.k != TY_VARIANT)
        {
            em_err(ctx, a->line, a->col, "Filter takes an array of String");
            return em_bad();
        }
        if (!a->ok)
            return em_bad();
        t = em_atemp(ctx);
        x = em_value(TY_STRING, ar_printf(ctx->nb, "(%s = gx_filter(%s, %s, %s, %s))", t, arr.c, m, inc, cmp));
        x.ty.arr = 1;
        x.tmp = t;
        return x;
    }
    case BI_PARTITION:
    {
        const char *n = i_argk(a, 0, TY_VARIANT, NULL), *from = i_argk(a, 1, TY_VARIANT, NULL), *to = i_argk(a, 2, TY_VARIANT, NULL),
                   *step = i_argk(a, 3, TY_VARIANT, NULL);
        if (!a->ok)
            return em_bad();
        return em_vowned(ctx, ar_printf(ctx->nb, "gx_partition(%s, %s, %s, %s)", n, from, to, step));
    }
    case BI_CALLBYNAME:
    {
        const char *o = i_argk(a, 0, TY_VARIANT, NULL), *name = i_argk(a, 1, TY_STRING, NULL), *kind = i_argk(a, 2, TY_LONG, NULL), *v = i_variants(a, 3);
        if (!a->ok)
            return em_bad();
        if (a->n == 3)
            return em_vowned(ctx, ar_printf(ctx->nb, "gx_callbyname(%s, %s, %s, 0, NULL)", o, name, kind));
        return em_vowned(ctx, ar_printf(ctx->nb, "gx_callbyname(%s, %s, %s, %d, (GxVar[]){%s})", o, name, kind, a->n - 3, v));
    }
    case BI_LEFTB:
    case BI_RIGHTB:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *n = i_argk(a, 1, TY_LONG, NULL);
        return i_owned(a, "%s(%s, %s)", id == BI_LEFTB ? "gx_leftb" : "gx_rightb", s, n);
    }
    case BI_MIDB:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *st = i_argk(a, 1, TY_LONG, NULL), *n = i_argk(a, 2, TY_LONG, "2147483647");
        return i_owned(a, "gx_midb(%s, %s, %s)", s, st, n);
    }
    case BI_ASCB:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_INTEGER, "gx_ascb(%s)", s);
    }
    case BI_CHRB:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_owned(a, "gx_chrb(%s)", n);
    }
    case BI_INSTRB:
    {
        int k = a->n > 2;
        const char *st = k ? i_argk(a, 0, TY_LONG, NULL) : "1", *s = i_argk(a, k, TY_STRING, NULL), *w = i_argk(a, k + 1, TY_STRING, NULL);
        const char *cmp = i_compare_arg(a, 3);
        return i_val(a, TY_LONG, "gx_instrb(%s, %s, %s, %s)", st, s, w, cmp);
    }
    case BI_GETATTR:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_INTEGER, "gx_getattr(%s)", p);
    }
    case BI_SETATTR:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *n = i_argk(a, 1, TY_LONG, NULL);
        return i_val(a, TY_NONE, "gx_setattr(%s, %s)", p, n);
    }
    case BI_CHDRIVE:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_NONE, "gx_chdrive(%s)", p);
    }
    case BI_ERL:
        return em_value(TY_LONG, "gx_erl()");
    case BI_SENDKEYS:
    {
        const char *k = i_argk(a, 0, TY_STRING, NULL), *w = i_argk(a, 1, TY_BOOLEAN, "0");
        return i_val(a, TY_NONE, "gx_sendkeys(%s, %s)", k, w);
    }
    case BI_APPACTIVATE:
    {
        const char *t = i_argk(a, 0, TY_VARIANT, NULL);
        if (i_has(a, 1))
            (void)i_argk(a, 1, TY_BOOLEAN, NULL);
        return i_val(a, TY_NONE, "gx_appactivate(%s)", t);
    }
    case BI_SAVEPICTURE:
    {
        const char *p = i_object_arg(a, 0), *t = i_argk(a, 1, TY_STRING, NULL);
        return i_val(a, TY_NONE, "gx_savepicture((GxObj *)(%s), %s)", p, t);
    }
    case BI_LOADRESPICTURE:
    {
        const char *i = i_argk(a, 0, TY_VARIANT, NULL), *k = i_argk(a, 1, TY_LONG, NULL);
        return i_object(a, ar_printf(ctx->nb, "gx_loadrespicture(%s, %s)", i, k));
    }
    case BI_LOADRESDATA:
    {
        const char *i = i_argk(a, 0, TY_VARIANT, NULL), *k = i_argk(a, 1, TY_VARIANT, NULL);
        return a->ok ? em_vowned(ctx, ar_printf(ctx->nb, "gx_loadresdata(%s, %s)", i, k)) : em_bad();
    }
    case BI_GETSETTING:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *s = i_argk(a, 1, TY_STRING, NULL), *k = i_argk(a, 2, TY_STRING, NULL), *d = i_argk(a, 3, TY_STRING, NOSTR);
        return i_owned(a, "gx_getsetting(%s, %s, %s, %s)", p, s, k, d);
    }
    case BI_SAVESETTING:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *s = i_argk(a, 1, TY_STRING, NULL), *k = i_argk(a, 2, TY_STRING, NULL), *v = i_argk(a, 3, TY_STRING, NULL);
        return i_val(a, TY_NONE, "gx_savesetting(%s, %s, %s, %s)", p, s, k, v);
    }
    case BI_DELETESETTING:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *s = i_argk(a, 1, TY_STRING, NOSTR), *k = i_argk(a, 2, TY_STRING, NOSTR);
        return i_val(a, TY_NONE, "gx_deletesetting(%s, %s, %s, %d)", p, s, k, (i_has(a, 1) ? 1 : 0) | (i_has(a, 2) ? 2 : 0));
    }
    case BI_GETALLSETTINGS:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *s = i_argk(a, 1, TY_STRING, NULL);
        return a->ok ? em_vowned(ctx, ar_printf(ctx->nb, "gx_getallsettings(%s, %s)", p, s)) : em_bad();
    }
    case BI_PMT:
    case BI_FV:
    case BI_PV:
    case BI_NPER:
    case BI_RATE:
    {
        static const char *fns[] = {"gx_pmt", "gx_fv", "gx_pv", "gx_nper"};
        const char *x = i_argk(a, 0, TY_DOUBLE, NULL), *y = i_argk(a, 1, TY_DOUBLE, NULL), *z = i_argk(a, 2, TY_DOUBLE, NULL), *v = i_argk(a, 3, TY_DOUBLE, "0"),
                   *due = i_argk(a, 4, TY_DOUBLE, "0");
        if (id == BI_RATE)
        {
            const char *g = i_argk(a, 5, TY_DOUBLE, "0.1");
            return i_val(a, TY_DOUBLE, "gx_rate(%s, %s, %s, %s, %s, %s)", x, y, z, v, due, g);
        }
        return i_val(a, TY_DOUBLE, "%s(%s, %s, %s, %s, %s)", fns[id - BI_PMT], x, y, z, v, due);
    }
    case BI_IPMT:
    case BI_PPMT:
    {
        const char *r = i_argk(a, 0, TY_DOUBLE, NULL), *p = i_argk(a, 1, TY_DOUBLE, NULL), *n = i_argk(a, 2, TY_DOUBLE, NULL), *v = i_argk(a, 3, TY_DOUBLE, NULL),
                   *w = i_argk(a, 4, TY_DOUBLE, "0"), *due = i_argk(a, 5, TY_DOUBLE, "0");
        return i_val(a, TY_DOUBLE, "%s(%s, %s, %s, %s, %s, %s)", id == BI_IPMT ? "gx_ipmt" : "gx_ppmt", r, p, n, v, w, due);
    }
    case BI_NPV:
    {
        const char *r = i_argk(a, 0, TY_DOUBLE, NULL);
        X v = i_array_arg(a, 1);
        return i_val(a, TY_DOUBLE, "gx_npv(%s, %s)", r, v.c);
    }
    case BI_IRR:
    {
        X v = i_array_arg(a, 0);
        const char *g = i_argk(a, 1, TY_DOUBLE, "0.1");
        return i_val(a, TY_DOUBLE, "gx_irr(%s, %s)", v.c, g);
    }
    case BI_MIRR:
    {
        X v = i_array_arg(a, 0);
        const char *f = i_argk(a, 1, TY_DOUBLE, NULL), *r = i_argk(a, 2, TY_DOUBLE, NULL);
        return i_val(a, TY_DOUBLE, "gx_mirr(%s, %s, %s)", v.c, f, r);
    }
    case BI_SLN:
    {
        const char *c = i_argk(a, 0, TY_DOUBLE, NULL), *s = i_argk(a, 1, TY_DOUBLE, NULL), *l = i_argk(a, 2, TY_DOUBLE, NULL);
        return i_val(a, TY_DOUBLE, "gx_sln(%s, %s, %s)", c, s, l);
    }
    case BI_SYD:
    case BI_DDB:
    {
        const char *c = i_argk(a, 0, TY_DOUBLE, NULL), *s = i_argk(a, 1, TY_DOUBLE, NULL), *l = i_argk(a, 2, TY_DOUBLE, NULL), *p = i_argk(a, 3, TY_DOUBLE, NULL);
        if (id == BI_DDB)
        {
            const char *f = i_argk(a, 4, TY_DOUBLE, "2");
            return i_val(a, TY_DOUBLE, "gx_ddb(%s, %s, %s, %s, %s)", c, s, l, p, f);
        }
        return i_val(a, TY_DOUBLE, "gx_syd(%s, %s, %s, %s)", c, s, l, p);
    }
    default:
        return em_bad();
    }
}

/*---------------------------------------------------------------------------*/

static X i_call(Args *a, int id)
{
    Ctx *ctx = a->ctx;
    switch (id)
    {
    case BI_LEN:
    {
        X x = i_arg(a, 0);
        if (!x.ok)
            return em_bad();
        if (x.ty.k == TY_STRING && !x.ty.arr)
            return i_val(a, TY_LONG, "gx_len(%s)", x.c);
        if (x.ty.k == TY_VARIANT && !x.ty.arr)
            return i_val(a, TY_LONG, "gx_len(%s)", em_owned(ctx, ar_printf(ctx->nb, "gx_v2s(%s)", x.c)).c);
        if (em_numeric(x.ty.k) && !x.ty.arr)
            return em_int(ctx, (int64_t)(x.ty.k == TY_BYTE ? 1 : (x.ty.k == TY_INTEGER || x.ty.k == TY_BOOLEAN ? 2 : (x.ty.k == TY_LONG || x.ty.k == TY_SINGLE ? 4 : 8))), TY_LONG);
        if (x.ty.k == TY_UDT && !x.ty.arr)
            return em_int(ctx, i_reclen(ctx, &x.ty, a->line, a->col), TY_LONG);
        em_err(ctx, a->line, a->col, "Len takes a string or a variable");
        return em_bad();
    }
    case BI_LENB:
    {
        /* VB6's strings are UTF-16: two bytes a character; a Type, the size of what a DLL gets (cbSize = LenB(x)) */
        X x = i_arg(a, 0);
        if (!x.ok)
            return em_bad();
        if (x.ty.k == TY_STRING && !x.ty.arr)
            return i_val(a, TY_LONG, "(gx_len(%s) * 2)", x.c);
        if (x.ty.k == TY_UDT && !x.ty.arr)
            return i_val(a, TY_LONG, "((int32_t)sizeof(%s%s%s))", x.ty.udt->dll ? "struct " : "", x.ty.udt->cname, x.ty.udt->dll ? "__dll" : "");
        if (em_numeric(x.ty.k) && !x.ty.arr)
            return i_val(a, TY_LONG, "((int32_t)sizeof(%s))", em_ctype(x.ty.k));
        em_err(ctx, a->line, a->col, "LenB takes a string, a number or a Type");
        return em_bad();
    }
    case BI_VARPTR:
    case BI_OBJPTR:
    {
        X x = i_arg(a, 0), r;
        if (!x.ok)
            return em_bad();
        if (id == BI_OBJPTR)
        {
            if (x.ty.k != TY_OBJECT || x.ty.arr)
            {
                em_err(ctx, a->line, a->col, "ObjPtr takes an object");
                return em_bad();
            }
            r = i_val(a, TY_LONGLONG, "((int64_t)(intptr_t)(%s))", x.c);
        }
        else
        {
            if (!x.lv)
            {
                em_err(ctx, a->line, a->col, "VarPtr takes a variable or an element of an array");
                return em_bad();
            }
            r = i_val(a, TY_LONGLONG, "((int64_t)(intptr_t)&%s)", x.c);
        }
        r.ty.ptr = 1;
        return r;
    }
    case BI_STRPTR:
        em_err(ctx, a->line, a->col, "StrPtr points at VB6's UTF-16 characters: gxBasic's strings are UTF-8 (pass the String ByVal to an A function, or use a Byte array)");
        return em_bad();
    case BI_CHOOSE:
    {
        const char *i = i_argk(a, 0, TY_DOUBLE, NULL), *v = i_variants(a, 1);
        if (!a->ok)
            return em_bad();
        return em_vowned(ctx, ar_printf(ctx->nb, "gx_vchoose(%s, %d, (const GxVar[]){%s})", i, a->n - 1, v));
    }
    case BI_SWITCH:
    {
        const char *v;
        if (a->n % 2 != 0)
        {
            em_err(ctx, a->line, a->col, "Switch takes pairs: a condition, its value");
            return em_bad();
        }
        v = i_variants(a, 0);
        if (!a->ok)
            return em_bad();
        return em_vowned(ctx, ar_printf(ctx->nb, "gx_vswitch(%d, (const GxVar[]){%s})", a->n, v));
    }
    case BI_FORMATNUMBER:
    case BI_FORMATCURRENCY:
    case BI_FORMATPERCENT:
    {
        const char *x = i_argk(a, 0, TY_DOUBLE, NULL), *d = i_argk(a, 1, TY_LONG, "-1"), *l = i_argk(a, 2, TY_LONG, "-2"), *p = i_argk(a, 3, TY_LONG, "-2"),
                   *g = i_argk(a, 4, TY_LONG, "-2");
        return i_owned(a, "gx_formatnum(%s, %s, %s, %s, %s, %d)", x, d, l, p, g, id - BI_FORMATNUMBER);
    }
    case BI_FORMATDATETIME:
    {
        const char *d = i_argk(a, 0, TY_DATE, NULL), *n = i_argk(a, 1, TY_LONG, "0");
        return i_owned(a, "gx_formatdt(%s, %s)", d, n);
    }
    case BI_STRCONV:
    {
        const char *s;
        Expr *ce = a->args->p[1];
        X c = em_conv(ctx, i_arg(a, 1), TY_LONG, ce->line, ce->col), x;
        if (!a->ok || !c.ok)
            return em_bad();
        if (c.isconst && c.cv.i == 64)
        {
            /* A Byte array of ANSI text to a String */
            x = i_arg(a, 0);
            if (x.ok && (!x.ty.arr || x.ty.k != TY_BYTE))
            {
                em_err(ctx, a->line, a->col, "StrConv(b, vbUnicode) takes a Byte array of ANSI text: gxBasic's strings are UTF-8 already");
                return em_bad();
            }
            return i_owned(a, "gx_ansi2s(%s)", x.c);
        }
        if (c.isconst && c.cv.i == 128)
        {
            /* A String's ANSI bytes, for a Byte array */
            const char *t;
            s = i_argk(a, 0, TY_STRING, NULL);
            if (!a->ok)
                return em_bad();
            t = em_atemp(ctx);
            x = em_value(TY_BYTE, ar_printf(ctx->nb, "(%s = gx_s2ansi(%s))", t, s));
            x.ty.arr = 1;
            x.tmp = t;
            return x;
        }
        s = i_argk(a, 0, TY_STRING, NULL);
        if (c.isconst && (c.cv.i & (64 | 128)))
        {
            em_err(ctx, ce->line, ce->col, "StrConv's vbUnicode and vbFromUnicode go alone: a Byte array of ANSI text to a String, a String to one");
            return em_bad();
        }
        if (i_has(a, 2))
            (void)i_argk(a, 2, TY_LONG, NULL);
        return i_owned(a, "gx_strconv(%s, %s)", s, c.c);
    }
    case BI_SHELL:
    {
        /* VB6's default window: minimized, with the focus */
        const char *p = i_argk(a, 0, TY_STRING, NULL), *w = i_argk(a, 1, TY_LONG, "2");
        return i_val(a, TY_DOUBLE, "gx_shell(%s, %s)", p, w);
    }
    case BI_BEEP:
        return em_value(TY_NONE, "gx_beep()");
    case BI_LEFT:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *n = i_argk(a, 1, TY_LONG, NULL);
        return i_owned(a, "gx_left(%s, %s)", s, n);
    }
    case BI_RIGHT:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *n = i_argk(a, 1, TY_LONG, NULL);
        return i_owned(a, "gx_right(%s, %s)", s, n);
    }
    case BI_MID:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *st = i_argk(a, 1, TY_LONG, NULL);
        if (i_has(a, 2))
        {
            const char *n = i_argk(a, 2, TY_LONG, NULL);
            return i_owned(a, "gx_mid(%s, %s, %s)", s, st, n);
        }
        return i_owned(a, "gx_mid2(%s, %s)", s, st);
    }
    case BI_INSTR:
    {
        if (a->n == 2)
        {
            const char *s = i_argk(a, 0, TY_STRING, NULL), *f = i_argk(a, 1, TY_STRING, NULL);
            return i_val(a, TY_LONG, "gx_instr(1, %s, %s, %d)", s, f, ctx->mod->compare_text);
        }
        else
        {
            const char *st = i_argk(a, 0, TY_LONG, NULL), *s = i_argk(a, 1, TY_STRING, NULL), *f = i_argk(a, 2, TY_STRING, NULL);
            const char *cmp = i_compare_arg(a, 3);
            return i_val(a, TY_LONG, "gx_instr(%s, %s, %s, %s)", st, s, f, cmp);
        }
    }
    case BI_INSTRREV:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *f = i_argk(a, 1, TY_STRING, NULL), *st = i_argk(a, 2, TY_LONG, "-1");
        const char *cmp = i_compare_arg(a, 3);
        return i_val(a, TY_LONG, "gx_instrrev(%s, %s, %s, %s)", s, f, st, cmp);
    }
    case BI_UCASE:
    case BI_LCASE:
    case BI_TRIM:
    case BI_LTRIM:
    case BI_RTRIM:
    case BI_STRREVERSE:
    {
        static const char *fns[] = {"gx_ucase", "gx_lcase", "gx_trim", "gx_ltrim", "gx_rtrim"};
        const char *s = i_argk(a, 0, TY_STRING, NULL);
        return i_owned(a, "%s(%s)", id == BI_STRREVERSE ? "gx_strrev" : fns[id - BI_UCASE], s);
    }
    case BI_SPACE:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_owned(a, "gx_space(%s)", n);
    }
    case BI_STRING:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        X c = i_arg(a, 1);
        if (!a->ok)
            return em_bad();
        if (c.ty.k == TY_STRING)
            return i_owned(a, "gx_strings(%s, %s)", n, c.c);
        c = em_conv(ctx, c, TY_LONG, a->line, a->col);
        if (!c.ok)
            return em_bad();
        return i_owned(a, "gx_string(%s, %s)", n, c.c);
    }
    case BI_CHR:
    case BI_CHRW:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_owned(a, "%s(%s)", id == BI_CHR ? "gx_chr" : "gx_chrw", n);
    }
    case BI_ASC:
    case BI_ASCW:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, id == BI_ASC ? TY_INTEGER : TY_LONG, "%s(%s)", id == BI_ASC ? "gx_asc" : "gx_ascw", s);
    }
    case BI_REPLACE:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *f = i_argk(a, 1, TY_STRING, NULL), *w = i_argk(a, 2, TY_STRING, NULL);
        const char *st = i_argk(a, 3, TY_LONG, "1"), *n = i_argk(a, 4, TY_LONG, "-1"), *cmp = i_compare_arg(a, 5);
        return i_owned(a, "gx_replace(%s, %s, %s, %s, %s, %s)", s, f, w, st, n, cmp);
    }
    case BI_STRCOMP:
    {
        const char *x = i_argk(a, 0, TY_STRING, NULL), *y = i_argk(a, 1, TY_STRING, NULL), *cmp = i_compare_arg(a, 2);
        return i_val(a, TY_INTEGER, "gx_strcomp(%s, %s, %s)", x, y, cmp);
    }
    case BI_HEX:
    case BI_OCT:
    {
        X x = i_num(a, 0);
        int bits;
        if (!a->ok)
            return em_bad();
        if (!em_integer(x.ty.k))
            x = em_conv(ctx, x, TY_LONG, a->line, a->col);
        bits = x.ty.k == TY_BYTE ? 8 : (x.ty.k == TY_INTEGER ? 16 : (x.ty.k == TY_LONG ? 32 : 64));
        return i_owned(a, "%s((int64_t)%s, %d)", id == BI_HEX ? "gx_hex" : "gx_oct", x.c, bits);
    }
    case BI_STR:
    {
        X x = i_num(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k == TY_SINGLE)
            return i_owned(a, "gx_str_f(%s)", x.c);
        if (x.ty.k == TY_DOUBLE)
            return i_owned(a, "gx_str_d(%s)", x.c);
        return i_owned(a, "gx_str_i((int64_t)%s)", x.c);
    }
    case BI_VAL:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_DOUBLE, "gx_val(%s)", s);
    }
    case BI_CSTR:
    case BI_CINT:
    case BI_CLNG:
    case BI_CLNGLNG:
    case BI_CBYTE:
    case BI_CSNG:
    case BI_CDBL:
    case BI_CBOOL:
    {
        static const int ks[] = {TY_STRING, TY_INTEGER, TY_LONG, TY_LONGLONG, TY_BYTE, TY_SINGLE, TY_DOUBLE, TY_BOOLEAN};
        Expr *e = a->args->p[0];
        X x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        x = em_conv(ctx, x, ks[id - BI_CSTR], e->line, e->col);
        x.lv = 0;
        return x;
    }
    case BI_ABS:
    {
        X x = i_num(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k == TY_SINGLE)
            return i_val(a, TY_SINGLE, "fabsf(%s)", x.c);
        if (x.ty.k == TY_DOUBLE)
            return i_val(a, TY_DOUBLE, "fabs(%s)", x.c);
        if (x.ty.k == TY_LONGLONG)
            return i_val(a, TY_LONGLONG, "gx_absll(%s)", x.c);
        if (x.ty.k == TY_BYTE)
            return x;
        return i_val(a, x.ty.k, "gx_ll2%s(gx_absll(%s))", x.ty.k == TY_INTEGER ? "i" : "l", x.c);
    }
    case BI_SGN:
    {
        X x = i_num(a, 0);
        return i_val(a, TY_INTEGER, "gx_sgn((double)%s)", x.c);
    }
    case BI_INT:
    case BI_FIX:
    {
        X x = i_num(a, 0);
        if (!a->ok)
            return em_bad();
        if (em_integer(x.ty.k))
            return x;
        if (x.ty.k == TY_SINGLE)
            return i_val(a, TY_SINGLE, "((float)%s(%s))", id == BI_INT ? "gx_int" : "gx_fix", x.c);
        return i_val(a, TY_DOUBLE, "%s(%s)", id == BI_INT ? "gx_int" : "gx_fix", x.c);
    }
    case BI_SQR:
    case BI_SIN:
    case BI_COS:
    case BI_TAN:
    case BI_ATN:
    case BI_EXP:
    case BI_LOG:
    {
        const char *x = i_argk(a, 0, TY_DOUBLE, NULL);
        return i_val(a, TY_DOUBLE, "%s(%s)", i_math(id), x);
    }
    case BI_ROUND:
    {
        const char *x = i_argk(a, 0, TY_DOUBLE, NULL), *n = i_argk(a, 1, TY_LONG, "0");
        return i_val(a, TY_DOUBLE, "gx_round(%s, %s)", x, n);
    }
    case BI_RND:
        if (i_has(a, 0))
        {
            const char *n = i_argk(a, 0, TY_SINGLE, NULL);
            return i_val(a, TY_SINGLE, "gx_rnd(%s)", n);
        }
        return em_value(TY_SINGLE, "gx_rnd0()");
    case BI_TIMER:
        return em_value(TY_SINGLE, "gx_timer()");
    case BI_LBOUND:
    case BI_UBOUND:
    {
        X arr = i_array_arg(a, 0);
        const char *d = i_argk(a, 1, TY_LONG, "1");
        return i_val(a, TY_LONG, "%s(%s, %s)", id == BI_LBOUND ? "gx_lbound" : "gx_ubound", arr.c, d);
    }
    case BI_SPLIT:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL), *d = i_argk(a, 1, TY_STRING, em_str(ctx, " ", 1).c);
        const char *n = i_argk(a, 2, TY_LONG, "-1"), *cmp = i_compare_arg(a, 3);
        const char *t;
        X x;
        if (!a->ok)
            return em_bad();
        t = em_atemp(ctx);
        x = em_value(TY_STRING, ar_printf(ctx->nb, "(%s = gx_split(%s, %s, %s, %s))", t, s, d, n, cmp));
        x.ty.arr = 1;
        x.tmp = t;
        return x;
    }
    case BI_JOIN:
    {
        X arr = i_array_arg(a, 0);
        const char *d = i_argk(a, 1, TY_STRING, em_str(ctx, " ", 1).c);
        if (a->ok && arr.ty.k != TY_STRING && arr.ty.k != TY_VARIANT)
        {
            em_err(ctx, a->line, a->col, "Join takes an array of String");
            return em_bad();
        }
        return i_owned(a, "gx_join(%s, %s)", arr.c, d);
    }
    case BI_IIF:
    {
        Expr *ce = a->args->p[0];
        X c = em_conv(ctx, i_arg(a, 0), TY_BOOLEAN, ce->line, ce->col);
        X x = i_arg(a, 1), y = i_arg(a, 2);
        int k;
        if (!a->ok || !c.ok)
            return em_bad();
        if (x.ty.k == TY_STRING && y.ty.k == TY_STRING)
            k = TY_STRING;
        else if (em_numeric(x.ty.k) && em_numeric(y.ty.k))
            k = x.ty.k == y.ty.k ? x.ty.k : (em_integer(x.ty.k) && em_integer(y.ty.k) ? (x.ty.k > y.ty.k ? x.ty.k : y.ty.k) : TY_DOUBLE);
        else
            k = TY_VARIANT;
        x = em_conv(ctx, x, k, a->line, a->col);
        y = em_conv(ctx, y, k, a->line, a->col);
        if (!x.ok || !y.ok)
            return em_bad();
        return i_val(a, k, "((%s) != 0 ? %s : %s)", c.c, x.c, y.c);
    }
    case BI_COMMAND:
        return i_owned(a, "gx_command()");
    case BI_ENVIRON:
    {
        const char *s = i_argk(a, 0, TY_STRING, NULL);
        return i_owned(a, "gx_environ(%s)", s);
    }
    case BI_LOADRESSTRING:                  /* (A6d: a word by its id, a name or a number, in the language) */
    {
        const char *s = i_argk(a, 0, TY_VARIANT, NULL);
        return i_owned(a, "gx_loadresstring(%s)", s);
    }
    case BI_DOEVENTS:
        return em_value(TY_INTEGER, "gx_doevents()");
    case BI_NOW:
        return em_value(TY_DATE, "gx_now()");
    case BI_DATE:
        if (a->suffix == '$')
            return i_owned(a, "gx_format_date(gx_today(), (&(gxstr_t)GX_LIT(\"mm-dd-yyyy\", 10, 10)))");
        return em_value(TY_DATE, "gx_today()");
    case BI_TIME:
        if (a->suffix == '$')
            return i_owned(a, "gx_format_date(gx_time(), (&(gxstr_t)GX_LIT(\"hh:nn:ss\", 8, 8)))");
        return em_value(TY_DATE, "gx_time()");
    case BI_YEAR:
    case BI_MONTH:
    case BI_DAY:
    case BI_HOUR:
    case BI_MINUTE:
    case BI_SECOND:
    {
        static const char *fns[] = {"gx_year", "gx_month", "gx_day", "gx_hour", "gx_minute", "gx_second"};
        const char *d = i_argk(a, 0, TY_DATE, NULL);
        return i_val(a, TY_INTEGER, "%s(%s)", fns[id - BI_YEAR], d);
    }
    case BI_WEEKDAY:
    {
        const char *d = i_argk(a, 0, TY_DATE, NULL), *f = i_argk(a, 1, TY_LONG, "1");
        return i_val(a, TY_INTEGER, "gx_weekday(%s, %s)", d, f);
    }
    case BI_DATESERIAL:
    case BI_TIMESERIAL:
    {
        const char *x = i_argk(a, 0, TY_LONG, NULL), *y = i_argk(a, 1, TY_LONG, NULL), *z = i_argk(a, 2, TY_LONG, NULL);
        return i_val(a, TY_DATE, "%s(%s, %s, %s)", id == BI_DATESERIAL ? "gx_dateserial" : "gx_timeserial", x, y, z);
    }
    case BI_DATEVALUE:
    case BI_TIMEVALUE:
    {
        X x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k == TY_STRING)
            return i_val(a, TY_DATE, "%s(%s)", id == BI_DATEVALUE ? "gx_datevalue" : "gx_timevalue", x.c);
        x = em_conv(ctx, x, TY_DATE, a->line, a->col);
        if (!x.ok)
            return em_bad();
        return i_val(a, TY_DATE, id == BI_DATEVALUE ? "trunc(%s)" : "fabs(%s - trunc(%s))", x.c, x.c);
    }
    case BI_DATEADD:
    {
        const char *i = i_argk(a, 0, TY_STRING, NULL), *n = i_argk(a, 1, TY_DOUBLE, NULL), *d = i_argk(a, 2, TY_DATE, NULL);
        return i_val(a, TY_DATE, "gx_dateadd(%s, %s, %s)", i, n, d);
    }
    case BI_DATEDIFF:
    {
        const char *i = i_argk(a, 0, TY_STRING, NULL), *d1 = i_argk(a, 1, TY_DATE, NULL), *d2 = i_argk(a, 2, TY_DATE, NULL);
        const char *f = i_argk(a, 3, TY_LONG, "1"), *w = i_argk(a, 4, TY_LONG, "1");
        return i_val(a, TY_LONGLONG, "gx_datediff(%s, %s, %s, %s, %s)", i, d1, d2, f, w);
    }
    case BI_DATEPART:
    {
        const char *i = i_argk(a, 0, TY_STRING, NULL), *d = i_argk(a, 1, TY_DATE, NULL), *f = i_argk(a, 2, TY_LONG, "1"), *w = i_argk(a, 3, TY_LONG, "1");
        return i_val(a, TY_LONG, "gx_datepart(%s, %s, %s, %s)", i, d, f, w);
    }
    case BI_MONTHNAME:
    {
        const char *m = i_argk(a, 0, TY_LONG, NULL), *ab = i_argk(a, 1, TY_BOOLEAN, "0");
        return i_owned(a, "gx_monthname(%s, %s)", m, ab);
    }
    case BI_WEEKDAYNAME:
    {
        const char *w = i_argk(a, 0, TY_LONG, NULL), *ab = i_argk(a, 1, TY_BOOLEAN, "0"), *f = i_argk(a, 2, TY_LONG, "1");
        return i_owned(a, "gx_weekdayname(%s, %s, %s)", w, ab, f);
    }
    case BI_ISDATE:
    {
        X x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k == TY_DATE && !x.ty.arr)
            return em_int(ctx, -1, TY_BOOLEAN);
        if (x.ty.k == TY_VARIANT && !x.ty.arr)
            return i_val(a, TY_BOOLEAN, "gx_visdate(%s)", x.c);
        if (x.ty.k != TY_STRING || x.ty.arr)
            return em_int(ctx, 0, TY_BOOLEAN);
        return i_val(a, TY_BOOLEAN, "gx_isdate(%s)", x.c);
    }
    case BI_CDATE:
    {
        Expr *e = a->args->p[0];
        X x = em_conv(ctx, i_arg(a, 0), TY_DATE, e->line, e->col);
        x.lv = 0;
        return x;
    }
    case BI_FORMAT:
    {
        X x = i_arg(a, 0);
        const char *f = i_argk(a, 1, TY_STRING, "((GxStr)NULL)");
        if (!a->ok)
            return em_bad();
        if ((i_has(a, 2) || i_has(a, 3)) && !x.ty.arr && x.ty.k != TY_NONE && x.ty.k != TY_UDT)
        {
            /* (A13 V5) the first day of the week, the first week of the year: w and ww */
            X v = em_conv(ctx, x, TY_VARIANT, a->line, a->col);
            const char *d = i_argk(a, 2, TY_LONG, "1"), *w = i_argk(a, 3, TY_LONG, "1");
            return v.ok ? i_owned(a, "gx_format_w(%s, %s, %s, %s)", v.c, f, d, w) : em_bad();
        }
        if (x.ty.arr || x.ty.k == TY_NONE || x.ty.k == TY_UDT)
        {
            em_conv(ctx, x, TY_STRING, a->line, a->col);
            return em_bad();
        }
        if (x.ty.k == TY_STRING)
            return i_owned(a, "gx_format_s(%s, %s)", x.c, f);
        if (x.ty.k == TY_VARIANT)
            return i_owned(a, "gx_format_v(%s, %s)", x.c, f);
        if (x.ty.k == TY_CURRENCY)
            return i_owned(a, "gx_format_n((double)(%s) / 10000.0, %s)", x.c, f);
        if (x.ty.k == TY_DATE)
            return i_owned(a, "gx_format_date(%s, %s)", x.c, f);
        if (x.ty.k == TY_BOOLEAN)
            return i_owned(a, "gx_format_b(%s, %s)", x.c, f);
        return i_owned(a, "gx_format_n((double)(%s), %s)", x.c, f);
    }
    case BI_ISNUMERIC:
    {
        X x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        if (x.ty.k == TY_STRING && !x.ty.arr)
            return i_val(a, TY_BOOLEAN, "gx_isnumeric(%s)", x.c);
        if (x.ty.k == TY_VARIANT && !x.ty.arr)
            return i_val(a, TY_BOOLEAN, "gx_visnumeric(%s)", x.c);
        return em_int(ctx, em_numeric(x.ty.k) && !x.ty.arr ? -1 : 0, TY_BOOLEAN);
    }
    case BI_ERROR:
        if (i_has(a, 0))
        {
            const char *n = i_argk(a, 0, TY_LONG, NULL);
            return i_owned(a, "gx_error_s(%s)", n);
        }
        return i_owned(a, "gx_errdesc()");
    case BI_ERR:
        return em_value(TY_LONG, "gx_errnum()");
    case BI_FREEFILE:
        return em_value(TY_INTEGER, "gx_freefile()");
    case BI_EOF:
    case BI_LOF:
    case BI_LOC:
    case BI_SEEK:
    {
        static const char *fns[] = {"gx_eof", "gx_lof", "gx_loc", "gx_seekpos"};
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_val(a, id == BI_EOF ? TY_BOOLEAN : TY_LONG, "%s(%s)", fns[id - BI_EOF], n);
    }
    case BI_INPUT:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL), *f = i_argk(a, 1, TY_LONG, NULL);
        return i_owned(a, "gx_inputn(%s, %s)", n, f);
    }
    case BI_FILELEN:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_LONG, "gx_filelen(%s)", p);
    }
    case BI_FILEDATETIME:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_DATE, "gx_filedatetime(%s)", p);
    }
    case BI_CURDIR:
        if (i_has(a, 0))
            (void)i_argk(a, 0, TY_STRING, NULL);
        return i_owned(a, "gx_curdir()");
    case BI_DIR:
        if (i_has(a, 0))
        {
            const char *p = i_argk(a, 0, TY_STRING, NULL), *at = i_argk(a, 1, TY_LONG, "0");
            return i_owned(a, "gx_dir(%s, %s)", p, at);
        }
        return i_owned(a, "gx_dir0()");
    case BI_KILL:
    case BI_MKDIR:
    case BI_RMDIR:
    case BI_CHDIR:
    {
        static const char *fns[] = {"gx_kill", "gx_mkdir", "gx_rmdir", "gx_chdir"};
        const char *p = i_argk(a, 0, TY_STRING, NULL);
        return i_val(a, TY_NONE, "%s(%s)", fns[id - BI_KILL], p);
    }
    case BI_FILECOPY:
    {
        const char *f = i_argk(a, 0, TY_STRING, NULL), *t = i_argk(a, 1, TY_STRING, NULL);
        return i_val(a, TY_NONE, "gx_filecopy(%s, %s)", f, t);
    }
    case BI_RESET:
        return em_value(TY_NONE, "gx_closeall()");
    case BI_ISEMPTY:
    case BI_ISNULL:
    case BI_ISARRAY:
    case BI_ISMISSING:
    case BI_ISOBJECT:
    case BI_VARTYPE:
    case BI_TYPENAME:
    {
        static const char *fns[] = {"gx_isempty", "gx_isnull", "gx_isarray", "gx_ismissing", NULL, "gx_vartype", "gx_typename"};
        static const int vts[] = {0, 17, 2, 3, 20, 4, 5, 6, 7, 8, 11, 12, 9};
        static const char *names[] = {"", "Byte", "Integer", "Long", "LongLong", "Single", "Double", "Currency", "Date", "String", "Boolean", "Variant", "Object"};
        X x = id == BI_ISOBJECT || id == BI_TYPENAME ? em_objectx(ctx, a->args->p[0]) : id == BI_VARTYPE ? em_ex(ctx, a->args->p[0]) : i_arg(a, 0);
        if (!a->ok || !x.ok)
            return em_bad();
        if (x.ty.k == TY_VARIANT && !x.ty.arr && id == BI_ISOBJECT)
            return i_val(a, TY_BOOLEAN, "GX_B(gx_vartype(%s) == GXV_OBJECT)", x.c);
        if (x.ty.k == TY_OBJECT && !x.ty.arr)
        {
            /* Objects: Object, its class's name, or Nothing */
            if (id == BI_ISOBJECT)
                return em_int(ctx, -1, TY_BOOLEAN);
            if (id == BI_VARTYPE)
                return em_int(ctx, 9, TY_INTEGER);
            if (id == BI_TYPENAME)
            {
                X v = em_conv(ctx, x, TY_VARIANT, a->line, a->col);
                return i_owned(a, "gx_typename(%s)", v.c);
            }
            return em_int(ctx, 0, TY_BOOLEAN);
        }
        if (x.ty.k == TY_VARIANT && !x.ty.arr && id != BI_ISOBJECT)
        {
            if (id == BI_TYPENAME)
                return i_owned(a, "gx_typename(%s)", x.c);
            return i_val(a, id == BI_VARTYPE ? TY_INTEGER : TY_BOOLEAN, "%s(%s)", fns[id - BI_ISEMPTY], x.c);
        }
        /* Typed values: known now */
        switch (id)
        {
        case BI_ISARRAY:
            return em_int(ctx, x.ty.arr ? -1 : 0, TY_BOOLEAN);
        case BI_VARTYPE:
            return em_int(ctx, (x.ty.arr ? 8192 : 0) + (x.ty.k <= TY_OBJECT ? vts[x.ty.k] : 36), TY_INTEGER);
        case BI_TYPENAME:
        {
            const char *n = x.ty.k == TY_UDT ? x.ty.udt->name : (x.ty.k <= TY_OBJECT ? names[x.ty.k] : "?");
            const char *t = ar_printf(ctx->nb, "%s%s", n, x.ty.arr ? "()" : "");
            return em_str(ctx, t, (int)strlen(t));
        }
        default:
            return em_int(ctx, 0, TY_BOOLEAN);
        }
    }
    case BI_MSGBOX:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *b = i_argk(a, 1, TY_LONG, "0"), *t = i_argk(a, 2, TY_STRING, "((GxStr)NULL)");
        i_help_args(a, 3);
        return i_val(a, TY_INTEGER, "gx_msgbox(%s, %s, %s)", p, b, t);
    }
    case BI_INPUTBOX:
    {
        const char *p = i_argk(a, 0, TY_STRING, NULL), *t = i_argk(a, 1, TY_STRING, "((GxStr)NULL)"), *d = i_argk(a, 2, TY_STRING, "((GxStr)NULL)");
        i_help_args(a, 5);
        if (i_has(a, 3) || i_has(a, 4))
        {
            const char *x = i_argk(a, 3, TY_LONG, "GX_NOPOS"), *y = i_argk(a, 4, TY_LONG, "GX_NOPOS");
            return i_owned(a, "gx_inputboxat(%s, %s, %s, %s, %s)", p, t, d, x, y);
        }
        return i_owned(a, "gx_inputbox(%s, %s, %s)", p, t, d);
    }
    case BI_RGB:
    {
        const char *r = i_argk(a, 0, TY_LONG, NULL), *g = i_argk(a, 1, TY_LONG, NULL), *b = i_argk(a, 2, TY_LONG, NULL);
        return i_val(a, TY_LONG, "gx_rgb(%s, %s, %s)", r, g, b);
    }
    case BI_QBCOLOR:
    {
        const char *n = i_argk(a, 0, TY_LONG, NULL);
        return i_val(a, TY_LONG, "gx_qbcolor(%s)", n);
    }
    case BI_LOADPICTURE:
    {
        /* nbgui's Picture object: its members by name */
        const char *p = i_argk(a, 0, TY_STRING, "((GxStr)NULL)");
        Ty t;
        if (!a->ok)
            return em_bad();
        memset(&t, 0, sizeof(t));
        t.k = TY_OBJECT;
        return em_oowned(ctx, ar_printf(ctx->nb, "gx_loadpicture(%s)", p), t);
    }
    case BI_LOAD:
    case BI_UNLOAD:
    {
        X x;
        int k, forms = 0;
        Ty any;
        if (id == BI_LOAD && em_loadctl(ctx, a->args->p[0], &x))
            return x;                       /* (A13 V4: Load cmd(3)) */
        x = i_arg(a, 0);
        if (!a->ok)
            return em_bad();
        for (k = 0; k < ctx->nb->modules.n; ++k)
            forms |= ((Module *)ctx->nb->modules.p[k])->is_form;
        /* a form, or an object that may be one, or a control (known as the program runs) */
        if (!forms || x.ty.arr || (x.ty.k != TY_OBJECT && x.ty.k != TY_VARIANT) || (x.ty.k == TY_OBJECT && x.ty.cls != NULL && !x.ty.cls->is_form))
        {
            em_err(ctx, a->line, a->col, "%s takes a form or a control array's element", id == BI_LOAD ? "Load" : "Unload");
            return em_bad();
        }
        if (id == BI_LOAD && x.ty.cls != NULL && x.ty.cls->mdi != 1 && !x.ty.cls->uc)
            return i_val(a, TY_NONE, "(void)(%s)", x.c);
        memset(&any, 0, sizeof(any));
        any.k = TY_OBJECT;
        x = em_objconv(ctx, x, any, a->line, a->col);
        if (!x.ok)
            return x;
        return i_val(a, TY_NONE, id == BI_LOAD ? "gx_form_load((GxObj *)(%s))" : "gx_form_unload((GxObj *)(%s))", x.c);
    }
    case BI_CVAR:
    {
        Expr *e = a->args->p[0];
        X x = em_conv(ctx, i_arg(a, 0), TY_VARIANT, e->line, e->col);
        x.lv = 0;
        return x;
    }
    case BI_CCUR:
    {
        Expr *e = a->args->p[0];
        X x = em_conv(ctx, i_arg(a, 0), TY_CURRENCY, e->line, e->col);
        x.lv = 0;
        return x;
    }
    case BI_ARRAY:
    {
        Buf items = {NULL, 0, 0};
        X x;
        int k;
        for (k = 0; k < a->n; ++k)
        {
            Expr *e = a->args->p[k];
            X v = em_conv(ctx, i_arg(a, k), TY_VARIANT, e->line, e->col);
            if (!v.ok)
            {
                buf_free(&items);
                return em_bad();
            }
            buf_printf(&items, "%s%s", k > 0 ? ", " : "", v.c);
        }
        {
            const char *t = em_atemp(ctx);
            if (a->n > 0)
                x = em_vowned(ctx, ar_printf(ctx->nb, "((%s = gx_varray(%d, (const GxVar[]){%s})), gx_vfroma(%s))", t, a->n, items.p, t));
            else
                x = em_vowned(ctx, ar_printf(ctx->nb, "((%s = gx_varray(0, NULL)), gx_vfroma(%s))", t, t));
        }
        buf_free(&items);
        return x;
    }
    default:
        return i_call5(a, id);
    }
}

/*---------------------------------------------------------------------------*/

/*
 * VB6's App, Clipboard and Screen: obj.member, args NULL for a property's value;
 * with rhs (args NULL) the property is set. *found 0 when obj is none of them.
 */
X em_vbobj(Ctx *ctx, const char *obj, const char *member, Vec *args, Expr *rhs, int line, int col)
{
    static const char *strs[] = {"CompanyName", "ProductName", "FileDescription", "Comments", "LegalCopyright", "LegalTrademarks", NULL};
    Args a;
    int i;
    a.ctx = ctx;
    a.args = args;
    a.n = args != NULL ? args->n : 0;
    a.line = line;
    a.col = col;
    a.ok = 1;
    a.suffix = 0;
    if (gx_eq(obj, "App"))
    {
        if (rhs != NULL && gx_eq(member, "Language"))     /* (A6d: the language; "" the system's) */
        {
            X v = em_conv(ctx, em_ex(ctx, rhs), TY_STRING, rhs->line, rhs->col);
            return v.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_app_setlanguage(%s)", v.c)) : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "LoadLanguagePack") && a.n == 1)
        {
            const char *d = i_argk(&a, 0, TY_STRING, NULL);
            return a.ok ? em_value(TY_LONG, ar_printf(ctx->nb, "gx_app_langpack(%s)", d)) : em_bad();
        }
        if (rhs != NULL && gx_eq(member, "Title"))
        {
            X v = em_conv(ctx, em_ex(ctx, rhs), TY_STRING, rhs->line, rhs->col);
            return v.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_app_settitle(%s)", v.c)) : em_bad();
        }
        if (rhs != NULL && gx_eq(member, "HelpFile"))
        {
            X v = em_conv(ctx, em_ex(ctx, rhs), TY_STRING, rhs->line, rhs->col);
            return v.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_app_sethelpfile(%s)", v.c)) : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "LogEvent") && a.n >= 1 && a.n <= 2)
        {
            const char *s = i_argk(&a, 0, TY_STRING, NULL), *t = i_argk(&a, 1, TY_LONG, "4");
            return a.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_app_logevent(%s, %s)", s, t)) : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "StartLogging") && a.n == 2)
        {
            const char *s = i_argk(&a, 0, TY_STRING, NULL), *m = i_argk(&a, 1, TY_LONG, NULL);
            return a.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_app_startlogging(%s, %s)", s, m)) : em_bad();
        }
        if (rhs == NULL && a.n == 0)
        {
            if (gx_eq(member, "HelpFile"))
                return em_owned(ctx, "gx_app_helpfile()");
            if (gx_eq(member, "LogPath"))
                return em_owned(ctx, "gx_app_logpath()");
            if (gx_eq(member, "LogMode"))
                return em_value(TY_LONG, "gx_app_logmode()");
            if (gx_eq(member, "Path"))
                return em_owned(ctx, "gx_app_path()");
            if (gx_eq(member, "EXEName"))
                return em_owned(ctx, "gx_app_exename()");
            if (gx_eq(member, "Title"))
                return em_owned(ctx, "gx_app_title()");
            if (gx_eq(member, "Language"))
                return em_owned(ctx, "gx_app_language()");
            if (gx_eq(member, "hInstance"))
            {
                X x = em_value(TY_LONGLONG, "gx_app_hinstance()");
                x.ty.ptr = 1;
                return x;
            }
            if (gx_eq(member, "ThreadID"))
                return em_value(TY_LONG, "gx_app_threadid()");
            if (gx_eq(member, "PrevInstance"))
                return em_value(TY_BOOLEAN, "gx_app_previnstance()");
            if (gx_eq(member, "Major"))
                return em_int(ctx, 1, TY_INTEGER);
            if (gx_eq(member, "Minor") || gx_eq(member, "Revision"))
                return em_int(ctx, 0, TY_INTEGER);
            if (gx_eq(member, "TaskVisible"))
                return em_int(ctx, -1, TY_BOOLEAN);
            for (i = 0; strs[i] != NULL; ++i)
            {
                if (gx_eq(member, strs[i]))
                    return em_str(ctx, "", 0);
            }
        }
        em_err(ctx, line, col, "App has Path, EXEName, Title, hInstance, ThreadID, PrevInstance, Major, Minor, Revision, HelpFile, StartLogging, LogEvent, LogMode, LogPath (not App.%s)", member);
        return em_bad();
    }
    if (gx_eq(obj, "Clipboard"))
    {
        if (rhs == NULL && gx_eq(member, "GetText") && a.n <= 1)
        {
            if (i_has(&a, 0))
                (void)i_argk(&a, 0, TY_LONG, NULL);
            return a.ok ? em_owned(ctx, "gx_clip_gettext()") : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "SetText") && a.n >= 1 && a.n <= 2)
        {
            const char *s = i_argk(&a, 0, TY_STRING, NULL);
            if (i_has(&a, 1))
                (void)i_argk(&a, 1, TY_LONG, NULL);
            return a.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_clip_settext(%s)", s)) : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "Clear") && a.n == 0)
            return em_value(TY_NONE, "gx_clip_clear()");
        if (rhs == NULL && gx_eq(member, "GetFormat") && a.n == 1)
        {
            const char *f = i_argk(&a, 0, TY_LONG, NULL);
            return a.ok ? em_value(TY_BOOLEAN, ar_printf(ctx->nb, "gx_clip_hastext(%s)", f)) : em_bad();
        }
        /* a Picture onto the clipboard, and back (A6c) */
        if (rhs == NULL && gx_eq(member, "SetData") && a.n >= 1 && a.n <= 2)
        {
            const char *p = i_argk(&a, 0, TY_VARIANT, NULL);   /* (a Picture: Image1.Picture is late bound) */
            const char *f = i_has(&a, 1) ? i_argk(&a, 1, TY_LONG, NULL) : "2";
            return a.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_clip_setdata(%s, %s)", p, f)) : em_bad();
        }
        if (rhs == NULL && gx_eq(member, "GetData") && a.n <= 1)
        {
            const char *f = i_has(&a, 0) ? i_argk(&a, 0, TY_LONG, NULL) : "2";
            Ty t;
            if (!a.ok)
                return em_bad();
            memset(&t, 0, sizeof(t));
            t.k = TY_OBJECT;
            return em_oowned(ctx, ar_printf(ctx->nb, "gx_clip_getdata(%s)", f), t);
        }
        em_err(ctx, line, col, "Clipboard has GetText, SetText, GetData, SetData, Clear and GetFormat (not Clipboard.%s)", member);
        return em_bad();
    }
    if (rhs != NULL && gx_eq(member, "MousePointer"))
    {
        X v = em_conv(ctx, em_ex(ctx, rhs), TY_LONG, rhs->line, rhs->col);
        return v.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_screen_setpointer(%s)", v.c)) : em_bad();
    }
    if (rhs == NULL && a.n == 0)
    {
        if (gx_eq(member, "Width") || gx_eq(member, "Height"))
            return em_value(TY_SINGLE, ar_printf(ctx->nb, "gx_screen_size(%d)", gx_eq(member, "Height")));
        if (gx_eq(member, "TwipsPerPixelX") || gx_eq(member, "TwipsPerPixelY"))
            return em_value(TY_SINGLE, "((float)gx_screen_tpp())");
        if (gx_eq(member, "MousePointer"))
            return em_value(TY_INTEGER, "((int16_t)gx_screen_pointer())");
        if (gx_eq(member, "FontCount"))
            return em_value(TY_INTEGER, "gx_screen_fontcount()");
        if (gx_eq(member, "ActiveForm"))
            return i_object(&a, "gx_screen_activeform()");
        if (gx_eq(member, "ActiveControl"))
            return i_object(&a, "gx_screen_activecontrol()");
    }
    if (rhs == NULL && a.n == 1 && gx_eq(member, "Fonts"))
    {
        const char *n = i_argk(&a, 0, TY_LONG, NULL);
        return a.ok ? em_owned(ctx, ar_printf(ctx->nb, "gx_screen_fonts(%s)", n)) : em_bad();
    }
    em_err(ctx, line, col, "Screen has Width, Height, TwipsPerPixelX, TwipsPerPixelY, MousePointer, ActiveForm, ActiveControl, FontCount and Fonts (not Screen.%s)",
           member);
    return em_bad();
}

/*---------------------------------------------------------------------------*/

static const char i_ERR_HAS[] = "Err has Number, Description, Source, HelpFile, HelpContext, LastDllError, Raise and Clear (not Err.%s)";

/* (A13 V5) Err.Number = n and the others: nothing is raised */
X em_errset(Ctx *ctx, const char *member, Expr *rhs, int line, int col)
{
    static const struct
    {
        const char *name;
        const char *fn;
        int k;
    } SETS[] = {{"Number", "gx_errsetnum", TY_LONG},
                {"Description", "gx_errsetdesc", TY_STRING},
                {"Source", "gx_errsetsrc", TY_STRING},
                {"HelpFile", "gx_errsethelp", TY_STRING},
                {"HelpContext", "gx_errsetcontext", TY_LONG}};
    size_t i;
    if (gx_eq(member, "LastDllError"))
    {
        em_err(ctx, line, col, "Err.LastDllError is read-only");
        return em_bad();
    }
    for (i = 0; i < sizeof(SETS) / sizeof(SETS[0]); ++i)
    {
        if (gx_eq(member, SETS[i].name))
        {
            X v = em_conv(ctx, em_ex(ctx, rhs), SETS[i].k, rhs->line, rhs->col);
            return v.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "%s(%s)", SETS[i].fn, v.c)) : em_bad();
        }
    }
    em_err(ctx, line, col, i_ERR_HAS, member);
    return em_bad();
}

/*---------------------------------------------------------------------------*/

X em_errobj(Ctx *ctx, const char *member, Vec *args, int line, int col)
{
    Args a;
    a.ctx = ctx;
    a.args = args;
    a.n = args != NULL ? args->n : 0;
    a.line = line;
    a.col = col;
    a.ok = 1;
    a.suffix = 0;
    if (args == NULL)
    {
        if (gx_eq(member, "Number"))
            return em_value(TY_LONG, "gx_errnum()");
        if (gx_eq(member, "Description"))
            return em_owned(ctx, "gx_errdesc()");
        if (gx_eq(member, "Source"))
            return em_owned(ctx, "gx_errsrc()");
        if (gx_eq(member, "LastDllError"))
            return em_value(TY_LONG, "gx_lastdllerr()");
        if (gx_eq(member, "HelpFile"))
            return em_owned(ctx, "gx_errhelp()");
        if (gx_eq(member, "HelpContext"))
            return em_value(TY_LONG, "gx_errcontext()");
    }
    else
    {
        if (gx_eq(member, "Clear") && a.n == 0)
            return em_value(TY_NONE, "gx_errclear()");
        if (gx_eq(member, "Raise") && a.n >= 1 && a.n <= 5)
        {
            const char *n = i_argk(&a, 0, TY_LONG, NULL), *src = i_argk(&a, 1, TY_STRING, "((GxStr)NULL)"), *d = i_argk(&a, 2, TY_STRING, "((GxStr)NULL)");
            if (i_has(&a, 3) || i_has(&a, 4))
            {
                const char *h = i_argk(&a, 3, TY_STRING, "((GxStr)NULL)"), *c = i_argk(&a, 4, TY_LONG, "0");
                return a.ok ? em_value(TY_NONE, ar_printf(ctx->nb, "gx_raisex(%s, %s, %s, %s, %s)", n, src, d, h, c)) : em_bad();
            }
            if (!a.ok)
                return em_bad();
            return em_value(TY_NONE, ar_printf(ctx->nb, "gx_raise(%s, %s, %s)", n, src, d));
        }
    }
    em_err(ctx, line, col, i_ERR_HAS, member);
    return em_bad();
}

/*---------------------------------------------------------------------------*/

X em_builtin(Ctx *ctx, const char *name, char suffix, Vec *args, int line, int col, int *found)
{
    int i;
    *found = 0;
    if (suffix == 0 || suffix == '$')
    {
        for (i = 0; i_BUILTINS[i].name != NULL; ++i)
        {
            const Builtin *b = &i_BUILTINS[i];
            Args a;
            if (!gx_eq(name, b->name))
                continue;
            if (suffix == '$' && !b->dollar)
                break;
            *found = 1;
            a.ctx = ctx;
            a.args = args;
            a.n = args != NULL ? args->n : 0;
            a.line = line;
            a.col = col;
            a.ok = 1;
            a.suffix = suffix;
            if (a.n < b->min || a.n > b->max)
            {
                if (b->min == b->max)
                    em_err(ctx, line, col, "%s takes %d argument%s", b->name, b->min, b->min == 1 ? "" : "s");
                else
                    em_err(ctx, line, col, "%s takes %d to %d arguments", b->name, b->min, b->max);
                return em_bad();
            }
            return i_call(&a, b->id);
        }
    }

    if (suffix == 0)
    {
        X x;
        if (i_const(ctx, name, &x))
        {
            *found = 1;
            if (args != NULL)
            {
                em_err(ctx, line, col, "'%s' is a constant", name);
                return em_bad();
            }
            return x;
        }
    }

    if (suffix == 0 && gx_eq(name, "Forms"))
    {
        /* VB6's Forms: the forms shown, as a Collection */
        Ty t;
        X x;
        int k, forms = 0;
        for (k = 0; k < ctx->nb->modules.n; ++k)
            forms |= ((Module *)ctx->nb->modules.p[k])->is_form;
        *found = 1;
        if (!forms)
        {
            em_err(ctx, line, col, "Forms are the program's forms: it has none");
            return em_bad();
        }
        memset(&t, 0, sizeof(t));
        t.k = TY_OBJECT;
        x = em_oowned(ctx, "gx_forms()", t);
        if (args != NULL)
            return em_objcall(ctx, x, "Item", args, 3, 1, line, col);
        return x;
    }

    if (suffix == 0 && args == NULL && gx_eq(name, "JSON"))
    {
        /* The class's one object: JSON.Parse(...) without a New */
        Ty t;
        *found = 1;
        memset(&t, 0, sizeof(t));
        t.k = TY_OBJECT;
        t.tname = "JSON";
        return em_oowned(ctx, "gx_oref(gx_json())", t);
    }

    if (suffix == 0 && (gx_eq(name, "Printer") || gx_eq(name, "Printers")))
    {
        /* (A13 V6) VB6's: a printer's page; the system's printers */
        Ty t;
        X x;
        int all = gx_eq(name, "Printers");
        *found = 1;
        memset(&t, 0, sizeof(t));
        t.k = TY_OBJECT;
        t.tname = all ? "Printers" : "Printer";
        x = em_oowned(ctx, all ? "gx_oref(gx_printers())" : "gx_oref(gx_printer())", t);
        return args != NULL && args->n > 0 ? em_objcall(ctx, x, "Item", args, 3, 1, line, col) : x;
    }

    {
        /* (A13 V6) DBEngine, and its members that go without its name */
        static const char *dao[] = {"OpenDatabase", "CreateDatabase", "BeginTrans", "CommitTrans", "Rollback", "Workspaces", NULL};
        for (i = 0; dao[i] != NULL && !gx_eq(name, dao[i]); ++i)
            ;
        if (suffix == 0 && (dao[i] != NULL || gx_eq(name, "DBEngine")))
        {
            Ty t;
            X x;
            *found = 1;
            memset(&t, 0, sizeof(t));
            t.k = TY_OBJECT;
            t.tname = "DBEngine";
            x = em_oowned(ctx, "gx_oref(gx_dbengine())", t);
            if (dao[i] != NULL)
                return em_objcall(ctx, x, dao[i], args, 3, 1, line, col);
            return args != NULL ? em_objcall(ctx, x, "Item", args, 3, 1, line, col) : x;
        }
    }

    for (i = 0; i_NEVER[i] != NULL; ++i)
    {
        if (gx_eq(name, i_NEVER[i]))
        {
            /* (gxBasic's own classes of the same names) */
            static const char *own[] = {"Scripting.Dictionary", "Dictionary", "Scripting.FileSystemObject", "FileSystemObject", "VBScript.RegExp", "RegExp",
                                        "MSXML2.DOMDocument", "DOMDocument", "MSXML2.DOMDocument.3.0", "DOMDocument", "MSXML2.DOMDocument.6.0", "DOMDocument", "Microsoft.XMLDOM", "DOMDocument",
                                        "MSXML2.XMLHTTP", "XMLHTTP", "MSXML2.XMLHTTP.3.0", "XMLHTTP", "MSXML2.XMLHTTP.6.0", "XMLHTTP", "Microsoft.XMLHTTP", "XMLHTTP",
                                        "MSXML2.ServerXMLHTTP", "ServerXMLHTTP", "MSXML2.ServerXMLHTTP.6.0", "ServerXMLHTTP", "WinHttp.WinHttpRequest.5.1", "WinHttpRequest",
                                        "MSWinsock.Winsock", "Winsock", "MSWinsock.Winsock.1", "Winsock",
                                        "DAO.DBEngine", "DBEngine", "DAO.DBEngine.35", "DBEngine", "DAO.DBEngine.36", "DBEngine", "DAO.DBEngine.120", "DBEngine", NULL};
            const Expr *id = args != NULL && args->n > 0 ? args->p[0] : NULL;
            int k;
            *found = 1;
            for (k = 0; own[k] != NULL && id != NULL && id->kind == EX_STR; k += 2)
            {
                if (gx_eq(id->s, own[k]))
                {
                    em_err(ctx, line, col, "%s makes COM objects, which gxBasic has not: use New %s, a class of its own", i_NEVER[i], own[k + 1]);
                    return em_bad();
                }
            }
            em_err(ctx, line, col, "%s makes COM objects, which gxBasic has not: use a class (New), or a Declare", i_NEVER[i]);
            return em_bad();
        }
    }
    return em_bad();
}
