"""gxAda's types in LLDB: the text of an Unbounded_String and of what an "access String" (another access to an array
whose bounds come with it) designates.  In LLDB: command script import SDK/lldb/gxada_lldb.py
(Variables of type String need nothing: the compiler describes them as LLDB shows them.)"""
from decimal import Decimal
from fractions import Fraction
import lldb

LIMIT = 1000                                # characters shown


def text(value, address, length, size=1):
    if length <= 0:
        return '""'
    if address in (0, lldb.LLDB_INVALID_ADDRESS):
        return None
    error = lldb.SBError()
    data = value.GetProcess().ReadMemory(address, min(length, LIMIT) * size, error)
    if error.Fail():
        return None
    if size == 1:                           # Latin-1 by the language, UTF-8 in most programs
        try:
            s = data.decode('utf-8')
        except UnicodeDecodeError:
            s = data.decode('latin-1')
    else:
        s = data.decode('utf-16-le' if size == 2 else 'utf-32-le', 'replace')
    return '"' + s.replace('"', '""') + '"' + ('...' if length > LIMIT else '')


def unbounded(value, _):
    """Reference: access to (Max_Length, Counter, Last, Data (1 .. Max_Length)): a record of no fixed size, which LLDB
    does not open, so its parts are read where they are"""
    shared = value.GetNonSyntheticValue().GetChildMemberWithName('reference').GetValueAsUnsigned()
    if not shared:
        return None
    error = lldb.SBError()
    last = value.GetProcess().ReadUnsignedFromMemory(shared + 8, 4, error)
    if error.Fail():
        return None
    name = value.GetType().GetUnqualifiedType().GetName() or ''
    size = 4 if 'wide_wide' in name else 2 if 'wide' in name else 1
    return text(value, shared + 12, last, size)


def access_array(value, _):
    """A fat pointer: P_ARRAY, and P_BOUNDS to (LB0, UB0, LB1 ...)"""
    value = value.GetNonSyntheticValue()
    address = value.GetChildMemberWithName('P_ARRAY').GetValueAsUnsigned()
    if not address:
        return 'null'
    bounds = value.GetChildMemberWithName('P_BOUNDS').Dereference()
    pairs = []
    for i in range(0, bounds.GetNumChildren(), 2):
        pairs.append((bounds.GetChildAtIndex(i).GetValueAsSigned(), bounds.GetChildAtIndex(i + 1).GetValueAsSigned()))
    item = value.GetChildMemberWithName('P_ARRAY').GetType().GetPointeeType().GetArrayElementType()
    kind = item.GetCanonicalType().GetBasicType()
    chars = (lldb.eBasicTypeChar, lldb.eBasicTypeSignedChar, lldb.eBasicTypeUnsignedChar, lldb.eBasicTypeWChar, lldb.eBasicTypeChar16, lldb.eBasicTypeChar32)
    if len(pairs) == 1 and kind in chars:
        return text(value, address, pairs[0][1] - pairs[0][0] + 1, item.GetByteSize())
    return '(' + ', '.join(f'{a} .. {b}' for a, b in pairs) + ')'


def fixed(value, _):
    """A fixed point type: an integer in units of XF_num_den"""
    kind = value.GetType()
    for _ in range(20):
        name = (kind.GetName() or '').split('_')
        if name[0] == 'XF':
            unit = Fraction(int(name[1]), int(name[2]))
            exact = value.GetValueAsSigned() * unit
            places = 0
            while places < 18 and (unit * 10 ** places).denominator != 1:
                places += 1
            return f'{"-" if exact < 0 else ""}{abs(Decimal(exact.numerator) / Decimal(exact.denominator)):.{places}f}'
        kind = kind.GetTypedefedType()
    return None


def __lldb_init_module(debugger, _):
    for pattern, function in (('^(ada__strings__(wide_)*unbounded__)?unbounded_(wide_)*string$', 'unbounded'),
                              ('___XUP$', 'access_array'), ('^XF_[0-9]+_[0-9]+$', 'fixed')):
        debugger.HandleCommand(f'type summary add -x "{pattern}" -e -w gxada -F {__name__}.{function}')
    for name, form in (('signed char', 'decimal'), ('unsigned char', 'unsigned decimal')):      # 8-bit integers
        debugger.HandleCommand(f'type format add -w gxada -f "{form}" "{name}"')
    debugger.HandleCommand('type category enable gxada')
