# A test's outcome from its output (ACATS's report lines)
import re
MARKS = (('**** ', 'FAILED'), ('!!!! ', 'TENTATIVE'), ('++++ ', 'NOT-APPLICABLE'), ('==== ', 'PASSED'))


def grade(name, t, crash='CRASH'):
    t = t.replace('\r', '')
    banners = [g for l in t.splitlines() for k, g in MARKS if l.startswith(k) and 'SEE \'!\'' not in l]
    # Two tests check ACATS's own reporting: they fail on purpose, in just this way (their PASS/FAIL CRITERIA)
    if name == 'cz1101a' and banners == ['FAILED', 'PASSED', 'FAILED', 'FAILED', 'NOT-APPLICABLE', 'FAILED', 'NOT-APPLICABLE', 'FAILED', 'TENTATIVE']:
        return 'PASSED'
    if name == 'cz1103a' and banners == ['FAILED', 'TENTATIVE'] and re.findall(r'^   \* CZ1103A FROM CHECK_FILE: (.{12})', t, re.M) == [
            'END OF LINE ', 'END_OF_PAGE ', 'END_OF_FILE ', 'FILE DOES NO']:
        return 'PASSED'
    return next((g for _, g in MARKS if g in banners), crash)
