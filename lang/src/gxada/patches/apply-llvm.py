# LLVM 21.1.8 itself, and what GNAT-LLVM tells it.   apply-llvm.py LLVM LLVM_INTERFACE
#   ARM: a nested procedure's pointer to its surroundings ('nest') had a register of its own (r12) in the soft-float
#     calling convention only: with hardware floating point it took the next argument's, and a task's body, which the
#     run-time library calls without knowing how many arguments it declares, read a wrong one.  The quick code generator (-O0) ignored it in every convention.
#   ARM and 32-bit RISC-V: trampolines (a nested procedure given to C as a callback); LLVM has none for them.
#   RISC-V: without -march the CPU's name was taken for the user's: "generic-rv64" is the bare rv64i, so no floating
#     point, multiplication or atomics, and objects that do not link.  Clang's defaults now.  32-bit was not handled.
#   ARM, where the unwind tables are EHABI's (all but NetBSD): a table describes one prologue, but one that shrink-
#     wrapping had moved into two branches was written into it twice.  An exception did not get past such a function
#     (GNAT's handler of signals was one).  Prologues stay at the start there.
#   FreeBSD on AArch64 and 64-bit RISC-V: its unwinder (LLVM's, before that was mended) takes a return address that is
#     still in its register, as in a function that calls none, for 0, and stops: an exception from a signal (an access
#     to nothing) had no handler.  The tables now say from the start that the register has it.
#   NetBSD on ARM: the same, in the unwinder of its C library.
#   ARMv6 with hardware floating point (GemX's Raspberry Pis): GNAT-LLVM asked for the "generic" CPU, which has none, and
#     passed such values in the wrong registers.  Clang's choice now.
#   NetBSD on 32-bit x86: its libraries are GCC's and want the stack aligned to 16 bytes; main, and functions whose
#     address is taken (signal handlers, callbacks), are entered with less and align it themselves.
import sys
L, W = sys.argv[1:3]


def change(name, *pairs):
    s = open(name, encoding='latin-1', newline='').read()
    crlf = '\r\n' in s
    s = s.replace('\r\n', '\n')
    for a, b in pairs:
        assert s.count(a) == 1, (name, s.count(a), a)
        s = s.replace(a, b)
    open(name, 'w', encoding='latin-1', newline='').write(s.replace('\n', '\r\n') if crlf else s)


T = L + '/llvm/lib/Target/'
change(T + 'ARM/ARMCallingConv.td', ('''def CC_ARM_AAPCS_VFP : CallingConv<[
  // Handles byval parameters.
  CCIfByVal<CCPassByVal<4, 4>>,
''', '''def CC_ARM_AAPCS_VFP : CallingConv<[
  // Handles byval parameters.
  CCIfByVal<CCPassByVal<4, 4>>,

  // The 'nest' parameter, if any, is passed in R12.
  CCIfNest<CCAssignToReg<[R12]>>,
'''))
change(T + 'ARM/ARMFastISel.cpp', ('''        Arg.hasAttribute(Attribute::SwiftError) ||
        Arg.hasAttribute(Attribute::ByVal))
''', '''        Arg.hasAttribute(Attribute::SwiftError) ||
        Arg.hasAttribute(Attribute::Nest) ||
        Arg.hasAttribute(Attribute::ByVal))
'''))
change(T + 'ARM/ARMISelLowering.h', ('    SDValue LowerEH_SJLJ_SETJMP(SDValue Op, SelectionDAG &DAG) const;\n',
                                    '    SDValue LowerEH_SJLJ_SETJMP(SDValue Op, SelectionDAG &DAG) const;\n'
                                    '    SDValue LowerINIT_TRAMPOLINE(SDValue Op, SelectionDAG &DAG) const;\n'))
change(T + 'ARM/ARMISelLowering.cpp',
       ('  setOperationAction(ISD::EH_SJLJ_SETJMP, MVT::i32, Custom);\n',
        '  setOperationAction(ISD::EH_SJLJ_SETJMP, MVT::i32, Custom);\n'
        '  setOperationAction(ISD::INIT_TRAMPOLINE, MVT::Other, Custom);\n'
        '  setOperationAction(ISD::ADJUST_TRAMPOLINE, MVT::Other, Custom);\n'),
       ('  case ISD::EH_SJLJ_SETJMP: return LowerEH_SJLJ_SETJMP(Op, DAG);\n',
        '  case ISD::EH_SJLJ_SETJMP: return LowerEH_SJLJ_SETJMP(Op, DAG);\n'
        '  case ISD::INIT_TRAMPOLINE: return LowerINIT_TRAMPOLINE(Op, DAG);\n'
        '  case ISD::ADJUST_TRAMPOLINE: return Op.getOperand(0);\n'),
       ('''SDValue
ARMTargetLowering::LowerEH_SJLJ_SETJMP(SDValue Op, SelectionDAG &DAG) const {
''', '''// A trampoline: 16 bytes of ARM code, aligned to 4; loading pc also changes to
// Thumb where the function's address says so.
//    0: ldr r12, [pc]    the 'nest' parameter's value, at 8
//    4: ldr pc, [pc]     the function's address, at 12
SDValue ARMTargetLowering::LowerINIT_TRAMPOLINE(SDValue Op,
                                                SelectionDAG &DAG) const {
  if (!Subtarget->hasARMOps())
    report_fatal_error("trampolines need a processor with ARM instructions");
  SDLoc dl(Op);
  SDValue Chain = Op.getOperand(0), Trmp = Op.getOperand(1);
  const Value *TrmpAddr = cast<SrcValueSDNode>(Op.getOperand(4))->getValue();
  SDValue Words[] = {DAG.getConstant(0xe59fc000u, dl, MVT::i32),
                     DAG.getConstant(0xe59ff000u, dl, MVT::i32),
                     Op.getOperand(3), Op.getOperand(2)};
  SDValue Stores[4], End;
  for (unsigned I = 0; I < 4; ++I)
    Stores[I] = DAG.getStore(
        Chain, dl, Words[I],
        DAG.getNode(ISD::ADD, dl, MVT::i32, Trmp,
                    DAG.getConstant(I * 4, dl, MVT::i32)),
        MachinePointerInfo(TrmpAddr, I * 4));
  End = DAG.getNode(ISD::ADD, dl, MVT::i32, Trmp,
                    DAG.getConstant(16, dl, MVT::i32));
  return DAG.getNode(ISD::CLEAR_CACHE, dl, MVT::Other,
                     DAG.getNode(ISD::TokenFactor, dl, MVT::Other, Stores),
                     Trmp, End);
}

SDValue
ARMTargetLowering::LowerEH_SJLJ_SETJMP(SDValue Op, SelectionDAG &DAG) const {
'''))
change(T + 'RISCV/RISCVISelLowering.cpp',
       ('''  if (Subtarget.is64Bit()) {
    setOperationAction(ISD::INIT_TRAMPOLINE, MVT::Other, Custom);
    setOperationAction(ISD::ADJUST_TRAMPOLINE, MVT::Other, Custom);
  }
''', '''  setOperationAction(ISD::INIT_TRAMPOLINE, MVT::Other, Custom);
  setOperationAction(ISD::ADJUST_TRAMPOLINE, MVT::Other, Custom);
'''),
       ('''SDValue RISCVTargetLowering::lowerINIT_TRAMPOLINE(SDValue Op,
                                                  SelectionDAG &DAG) const {
  if (!Subtarget.is64Bit())
    llvm::report_fatal_error("Trampolines only implemented for RV64");
''', '''SDValue RISCVTargetLowering::lowerINIT_TRAMPOLINE(SDValue Op,
                                                  SelectionDAG &DAG) const {
  if (!Subtarget.is64Bit()) {
    //    0: auipc t2, 0
    //    4: lw    t0, 20(t2)     the function's address
    //    8: lw    t2, 16(t2)     the 'nest' parameter's value
    //   12: jr    t0
    SDLoc dl(Op);
    SDValue Chain = Op.getOperand(0), Trmp = Op.getOperand(1);
    const Value *TrmpAddr = cast<SrcValueSDNode>(Op.getOperand(4))->getValue();
    SDValue Words[] = {DAG.getConstant(0x00000397u, dl, MVT::i32),
                       DAG.getConstant(0x0143a283u, dl, MVT::i32),
                       DAG.getConstant(0x0103a383u, dl, MVT::i32),
                       DAG.getConstant(0x00028067u, dl, MVT::i32),
                       Op.getOperand(3), Op.getOperand(2)};
    SDValue Stores[6], End;
    for (unsigned I = 0; I < 6; ++I)
      Stores[I] = DAG.getStore(
          Chain, dl, Words[I],
          DAG.getNode(ISD::ADD, dl, MVT::i32, Trmp,
                      DAG.getConstant(I * 4, dl, MVT::i32)),
          MachinePointerInfo(TrmpAddr, I * 4));
    End = DAG.getNode(ISD::ADD, dl, MVT::i32, Trmp,
                      DAG.getConstant(16, dl, MVT::i32));
    return DAG.getNode(ISD::CLEAR_CACHE, dl, MVT::Other,
                       DAG.getNode(ISD::TokenFactor, dl, MVT::Other, Stores),
                       Trmp, End);
  }
'''),
       ('''SDValue RISCVTargetLowering::lowerADJUST_TRAMPOLINE(SDValue Op,
                                                    SelectionDAG &DAG) const {
  if (!Subtarget.is64Bit())
    llvm::report_fatal_error("Trampolines only implemented for RV64");
''', '''SDValue RISCVTargetLowering::lowerADJUST_TRAMPOLINE(SDValue Op,
                                                    SelectionDAG &DAG) const {
'''))
change(W + '/llvm_wrapper.cc',
       ('''  if (StringRef ArchFromCPU = RISCV::getMArchFromMcpu(CPU);
      !ArchFromCPU.empty())
''', '''  // (The "generic" ones are Get_Target_Default_CPU's, not the user's choice.)
  if (StringRef ArchFromCPU = RISCV::getMArchFromMcpu(CPU);
      !ArchFromCPU.empty() && !CPU.starts_with("generic-rv"))
'''),
       ('''  return (T.getOS() == Triple::UnknownOS) ? "rv64imac" : "rv64imafdc";
''', '''  if (T.isRISCV32())
    return (T.getOS() == Triple::UnknownOS) ? "rv32imac" : "rv32imafdc";
  return (T.getOS() == Triple::UnknownOS) ? "rv64imac" : "rv64imafdc";
'''),
       ('''  case Triple::riscv64: {
    // This part is based on''', '''  case Triple::riscv32:
  case Triple::riscv64: {
    // This part is based on'''))
change(W + '/llvm_wrapper.cc', ('''  return TargetTriple.isOSWindows() || TargetTriple.isOSLinux();
''', '''  return TargetTriple.isOSWindows() || TargetTriple.isOSLinux() ||
         TargetTriple.isOSFreeBSD() || TargetTriple.isOSNetBSD();
'''))

for name, triple, reg in (('AArch64/MCTargetDesc/AArch64MCTargetDesc.cpp', 'TheTriple', 'AArch64::LR'),
                          ('RISCV/MCTargetDesc/RISCVMCTargetDesc.cpp', 'TT', 'RISCV::X1')):
    change(T + name, ('''  MAI->addInitialFrameState(Inst);
''', f'''  MAI->addInitialFrameState(Inst);
  if ({triple}.isOSFreeBSD()) {{
    // Its unwinder does not look into the return address's register by itself.
    unsigned RA = MRI.getDwarfRegNum({reg}, true);
    MAI->addInitialFrameState(MCCFIInstruction::createRegister(nullptr, RA, RA));
  }}
'''))
change(W + '/llvm_wrapper.cc', ('''  Triple TargetTriple(M->getTargetTriple());
  OptimizationLevel Level =''', '''  Triple TargetTriple(M->getTargetTriple());

  // NetBSD's start-up code, its kernel (for signals) and libraries built with
  // the i386 ABI's 4-byte stack alignment enter functions so: as GCC does in
  // main, the stack is aligned there.
  if (TargetTriple.isOSNetBSD() && TargetTriple.getArch() == Triple::x86)
    for (Function &F : *M)
      if (!F.isDeclaration() && (F.getName() == "main" || F.hasAddressTaken()))
        F.addFnAttr("stackrealign");

  OptimizationLevel Level ='''))
change(W + '/llvm_wrapper.cc', ('''#include "llvm/TargetParser/AArch64TargetParser.h"
''', '''#include "llvm/TargetParser/AArch64TargetParser.h"
#include "llvm/TargetParser/ARMTargetParser.h"
'''),
       ('''  switch (T.getArch()) {
  default:
    return "generic";
  case Triple::riscv32:
    return "generic-rv32";
''', '''  switch (T.getArch()) {
  default:
    return "generic";
  case Triple::arm:
    // The generic one has no floating point before ARMv7, and hard-float
    // triples would then pass such values as soft-float ones do.
    if (ARM::parseArchVersion(T.getArchName()) == 6)
      return ARM::getARMCPUForArch(T).data();
    return "generic";
  case Triple::riscv32:
    return "generic-rv32";
'''))
# NetBSD's libraries are GCC's, which keeps the stack aligned to 16 bytes on every 32-bit x86 system
change(T + 'X86/X86Subtarget.cpp', ('''           isTargetNaCl() || Is64Bit)
''', '''           isTargetNaCl() || TargetTriple.isOSNetBSD() || Is64Bit)
'''))
change(T + 'ARM/MCTargetDesc/ARMMCTargetDesc.cpp', ('''  MAI->addInitialFrameState(MCCFIInstruction::cfiDefCfa(nullptr, Reg, 0));
''', '''  MAI->addInitialFrameState(MCCFIInstruction::cfiDefCfa(nullptr, Reg, 0));
  if (TheTriple.isOSNetBSD()) {
    // Its unwinder does not look into the return address's register by itself.
    unsigned RA = MRI.getDwarfRegNum(ARM::LR, true);
    MAI->addInitialFrameState(MCCFIInstruction::createRegister(nullptr, RA, RA));
  }
'''))
change(T + 'ARM/ARMFrameLowering.cpp', ('''          true /* SpillsLR */))
    return false;

  return true;
''', '''          true /* SpillsLR */))
    return false;

  // EHABI's tables describe one prologue, at the start of the function.
  if (MF.getTarget().getMCAsmInfo()->getExceptionHandlingType() ==
      ExceptionHandling::ARM)
    return false;

  return true;
'''))
