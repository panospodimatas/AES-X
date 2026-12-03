"""mkbinary.py - the binary .dfm of tests\\pascal\\delphi\\contacts (Forms\\About.dfm), as Delphi 7 saved forms.

    py -3 tests\\pascal\\delphi\\mkbinary.py

TWriter's format: a resource header (FF, type 10, the name, flags, size), then
"TPF0", the form: its class and name as short strings, its properties (a name,
a value type byte, the value) up to an empty name, its components, a zero byte.
The test reads the file this writes, which is kept in the tree; run it again
only to change the form.
"""
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))


def short(s):
    b = s.encode('ascii')
    return bytes([len(b)]) + b


def integer(n):
    if -128 <= n <= 127:
        return b'\x02' + struct.pack('<b', n)
    if -32768 <= n <= 32767:
        return b'\x03' + struct.pack('<h', n)
    return b'\x04' + struct.pack('<i', n)


def string(s):
    """vaString: Delphi 7's ANSI (ASCII here)"""
    return b'\x06' + short(s)


def wstring(s):
    """vaWString: UTF-16, as a character past the code page's"""
    u = s.encode('utf-16-le')
    return b'\x12' + struct.pack('<I', len(u) // 2) + u


def ident(s):
    return b'\x07' + short(s)


def boolean(v):
    return b'\x09' if v else b'\x08'


def aset(items):
    return b'\x0b' + b''.join(short(i) for i in items) + b'\x00'


def binary(data):
    return b'\x0a' + struct.pack('<I', len(data)) + data


def component(cls, name, props, kids=()):
    b = short(cls) + short(name)
    for key, value in props:
        b += short(key) + value
    b += b'\x00'
    for k in kids:
        b += k
    return b + b'\x00'


form = component('TAboutBox', 'AboutBox', [
    ('Left', integer(200)), ('Top', integer(108)), ('BorderStyle', ident('bsDialog')),
    ('Caption', string('About Contacts')), ('ClientHeight', integer(213)), ('ClientWidth', integer(298)),
    ('Color', ident('clBtnFace')), ('Font.Charset', ident('DEFAULT_CHARSET')), ('Font.Color', ident('clBlack')),
    ('Font.Height', integer(-11)), ('Font.Name', string('MS Sans Serif')), ('Font.Style', aset([])),
    ('OldCreateOrder', boolean(True)), ('Position', ident('poScreenCenter')), ('PixelsPerInch', integer(96)),
    ('TextHeight', integer(13))], [
    component('TImage', 'ProgramIcon', [
        ('Left', integer(16)), ('Top', integer(16)), ('Width', integer(65)), ('Height', integer(57)),
        ('Picture.Data', binary(b'\x07TBitmap' + bytes(16))), ('Stretch', boolean(True))]),
    component('TLabel', 'ProductName', [
        ('Left', integer(96)), ('Top', integer(16)), ('Width', integer(68)), ('Height', integer(13)),
        ('Caption', string('Contacts')), ('Font.Charset', ident('DEFAULT_CHARSET')), ('Font.Color', ident('clWindowText')),
        ('Font.Height', integer(-16)), ('Font.Name', string('MS Sans Serif')), ('Font.Style', aset(['fsBold'])),
        ('ParentFont', boolean(False))]),
    component('TLabel', 'Version', [
        ('Left', integer(96)), ('Top', integer(40)), ('Width', integer(53)), ('Height', integer(13)),
        ('Caption', wstring('Έκδοση 1.0'))]),
    component('TBevel', 'Bevel1', [
        ('Left', integer(8)), ('Top', integer(160)), ('Width', integer(281)), ('Height', integer(2)),
        ('Shape', ident('bsTopLine'))]),
    component('TButton', 'OKButton', [
        ('Left', integer(111)), ('Top', integer(176)), ('Width', integer(75)), ('Height', integer(25)),
        ('Caption', string('OK')), ('Default', boolean(True)), ('ModalResult', integer(1)),
        ('TabOrder', integer(0)), ('OnClick', ident('OKButtonClick'))]),
])

body = b'TPF0' + form
header = b'\xff\x0a\x00' + b'TABOUTBOX\x00' + struct.pack('<H', 0x1030) + struct.pack('<I', len(body))
with open(os.path.join(HERE, 'contacts', 'Forms', 'About.dfm'), 'wb') as f:
    f.write(header + body)
print('About.dfm: %d bytes' % len(header + body))
