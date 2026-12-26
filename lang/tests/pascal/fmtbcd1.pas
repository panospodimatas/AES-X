program fmtbcd1;
{ The FmtBCD and MaskUtils units: numbers as decimal digits, and texts by a mask }
{$mode objfpc}{$H+}
uses SysUtils, Variants, FmtBCD, MaskUtils;
var a,b,c: TBCD; v: Variant; cu: Currency; i: Integer;
procedure P(const s: string; const x: TBCD);
begin
  writeln(s,' ',BCDToStr(x),' p',BCDPrecision(x),' s',BCDScale(x),' ',IsBCDNegative(x));
end;
procedure D(const s1,s2: string);
begin
  a:=StrToBCD(s1); b:=StrToBCD(s2);
  BCDAdd(a,b,c); P('add',c); BCDSubtract(a,b,c); P('sub',c); BCDMultiply(a,b,c); P('mul',c);
  try BCDDivide(a,b,c); P('div',c); except on e: Exception do writeln(e.ClassName,' ',e.Message); end;
  writeln(BCDCompare(a,b),' ',a=b,' ',a<b,' ',a>=b);
end;
procedure F(const fm,n: string);
begin
  writeln(fm,' | ',n,' | ',FormatBCD(fm,StrToBCD(n)));
end;
procedure M(const mk,s: string);
begin
  writeln(mk,' [',s,'] [',FormatMaskText(mk,s),'] [',FormatMaskInput(mk),']');
end;
begin
  DefaultFormatSettings.DecimalSeparator:='.'; DefaultFormatSettings.ThousandSeparator:=',';
  DefaultFormatSettings.CurrencyString:='$'; DefaultFormatSettings.CurrencyFormat:=0; DefaultFormatSettings.NegCurrFormat:=1;
  DefaultFormatSettings.DateSeparator:='/'; DefaultFormatSettings.TimeSeparator:=':';
  D('12.5','3'); D('-0.001','1000'); D('1','3'); D('2','3'); D('100','-8'); D('0','5'); D('5','0');
  D('99999999999999999999.99','0.01'); D('1234567890123456789012345678901234567890','9876543210.123456789');
  D('1e10','2.5E-3');
  P('int',IntegerToBCD(-9223372036854775807)); P('dbl',DoubleToBCD(0.1)); P('dbl',DoubleToBCD(1234.5678)); P('dbl',DoubleToBCD(1e-7));
  P('dbl',DoubleToBCD(-3.0e20));
  CurrToBCD(12.3456,a); P('cur',a); CurrToBCD(-0.05,a); P('cur',a); writeln(CurrToBCD(12.3456,a,32,2)); P('cur2',a);
  writeln(BCDToCurr(StrToBCD('123.45678'),cu),' ',CurrToStr(cu)); writeln(BCDToCurr(StrToBCD('-1.00005'),cu),' ',CurrToStr(cu));
  writeln(BCDToInteger(StrToBCD('2.5')),' ',BCDToInteger(StrToBCD('-2.5')),' ',BCDToInteger(StrToBCD('2.9'),True));
  writeln(BCDToDouble(StrToBCD('-12.25')):0:4);
  writeln(TryStrToBCD('abc',a),' ',TryStrToBCD('1,234.5',a),' ',BCDToStr(a),' ',TryStrToBCD('',a),' ',TryStrToBCD('1.2.3',a),' ',TryStrToBCD(' 7 ',a));
  a:=StrToBCD('-1234567.891');
  for i:=0 to 4 do
    writeln(BCDToStrF(a,ffGeneral,10,i),' ',BCDToStrF(a,ffFixed,10,i),' ',BCDToStrF(a,ffNumber,10,i),' ',BCDToStrF(a,ffCurrency,10,i),' ',BCDToStrF(a,ffExponent,5,i));
  writeln(BCDToStrF(StrToBCD('0.00123'),ffExponent,3,2),' ',BCDToStrF(StrToBCD('12'),ffCurrency,3,2),' ',BCDToStrF(StrToBCD('0.999'),ffFixed,3,2));
  F('0.00','1.5'); F('#,##0.00','1234567.891'); F('#.##','0.5'); F('#.##','1.999'); F('0.00;(0.00);zero','-3.456'); F('0.00;(0.00);zero','0'); F('0.00;(0.00)','0');
  F('000.000','-1.5'); F('abc0.0"x"','12.34'); F('#,##0','999.5'); F('','12.340'); F('$#,##0.0#','-1234.5'); F('#','0'); F('0','0.4'); F('#.#','12'); F('0.','5');
  v:=VarFmtBCDCreate(StrToBCD('12.75')); writeln(VarIsFmtBCD(v),' ',string(v),' ',Double(v):0:2,' ',VarToStr(v)); P('var',VarToBCD(v)); P('var',VarToBCD('3.25')); P('var',VarToBCD(7)); P('var',VarToBCD(2.5));
  a:=5; b:=2.5; c:=a*b+1; P('op',c); c:=-c; P('op',c); i:=c; writeln(i);
  b:='17.5'; P('op',b/a);
  writeln(NormalizeBCD(StrToBCD('1.23456'),a,10,3)); P('norm',a); writeln(NormalizeBCD(StrToBCD('1.2'),a,10,3)); P('norm',a);
  writeln(SizeOf(TBCD));
  M('00/00/0000;1;_','12/31/2020'); M('00/00/0000;1;_','1/3/2020'); M('!99/99/00;1;_','1/3/2009'); M('99;1;_','1'); M('!99;1;_','1');
  M('cc-cc;1;_','1-2'); M('!cc-cc;1;_','1-2'); M('cc-cc@cc','123-456@789'); M('(000) 000-0000;0;_','5551234567'); M('>LLL<LLL;0;*','abc'); M('99:99:99;0; ','1234'); M('!(999) 999;0;_','1234'); M('\0-00;1','0-12');
  try writeln('[',MaskDoFormatText('00/00;1;_','12/34','_'),']'); except on e: Exception do writeln(e.Message); end;
  try writeln('[',MaskDoFormatText('00/00;1;_','1/3','_'),']'); except on e: Exception do writeln(e.Message); end;
end.
