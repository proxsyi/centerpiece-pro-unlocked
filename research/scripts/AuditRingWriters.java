// Candidate-only audit of dynamic ring-writer callsites and an unresolved pointer-word block.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class AuditRingWriters extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new Exception("Expected output path");
        try (BufferedWriter out = new BufferedWriter(new FileWriter(args[0]))) {
            out.write("IMAGE=" + currentProgram.getExecutablePath() + "\n");
            out.write("PROGRAM=" + currentProgram.getName() + "\n");
            out.write("FUNCTION_COUNT=" + currentProgram.getFunctionManager().getFunctionCount() + "\n");
            long[] addresses = {0x4aaa,0x987c,0x98aa,0xb0e4,0xb126,0xb158,0xb308,
                                0xb0ac,0xb0cc,0xb104,0xb168,0xb2f4,0x17dbc,0x17c7c,
                                0x1798a,0x17926,0x17960,0xad78,0xaed8};
            DecompInterface d = new DecompInterface();
            d.openProgram(currentProgram);
            for (long value : addresses) {
                Address a = toAddr(value);
                Function f = getFunctionAt(a);
                if (f == null) f = getFunctionContaining(a);
                out.write(String.format("\nADDR %08x FUNCTION %s\n", value,
                    f == null ? "UNRESOLVED" : f.getName()+"@"+f.getEntryPoint()+" body="+f.getBody()));
                if (f != null && (value == 0xb0e4 || value == 0xb126 || value == 0xb158 || value == 0xb308 || value == 0x17dbc || value == 0x17c7c || value == 0x1798a || value == 0x17926 || value == 0x17960 || value == 0xad78 || value == 0xaed8)) {
                    DecompileResults r = d.decompileFunction(f, 45, monitor);
                    out.write("DECOMPILE_COMPLETE="+r.decompileCompleted()+"\n");
                    if (r.getDecompiledFunction()!=null) out.write(r.getDecompiledFunction().getC()+"\n");
                    else out.write("DECOMPILE_ERROR="+r.getErrorMessage()+"\n");
                }
            }
            long[] targets = {0x20000c30,0x20000c10,0x22240,0x22250,0x22254,0x22258,0x22260,0x22268,0x22270,
                              0xb08c,0xb0ac,0xb0cc,0xb104,0xb168,0xb2f4,0x1798a,0x17926,0x17960,0x9bac};
            for (long value : targets) {
                Address a=toAddr(value); int n=0;
                out.write(String.format("\nREFS_TO %08x\n", value));
                ReferenceIterator it=currentProgram.getReferenceManager().getReferencesTo(a);
                while(it.hasNext()) { Reference r=it.next(); n++; out.write(String.format("  from=%s type=%s operand=%d source=%s\n",r.getFromAddress(),r.getReferenceType(),r.getOperandIndex(),r.getSource())); }
                out.write("COUNT="+n+"\n");
            }
            out.write("\nUnresolved pointer-word block at 0x22240..0x222a0\n");
            for(long v=0x22240;v<0x222a0;v+=4) out.write(String.format("%08x: %08x\n",v,Integer.toUnsignedLong(currentProgram.getMemory().getInt(toAddr(v)))));
            out.write("\nINSTRUCTIONS_WITH_OFFSETS_24c_OR_250\n");
            int offsetMatches=0;
            InstructionIterator instructions=currentProgram.getListing().getInstructions(true);
            while(instructions.hasNext()) {
                Instruction ins=instructions.next();
                boolean hit=false;
                for(int op=0;op<ins.getNumOperands();op++) {
                    for(Object obj:ins.getOpObjects(op)) {
                        if(obj instanceof Scalar) {
                            long value=((Scalar)obj).getUnsignedValue();
                            if(value==0x24c || value==0x250) hit=true;
                        }
                    }
                }
                if(hit) {
                    offsetMatches++;
                    Function f=getFunctionContaining(ins.getAddress());
                    out.write(String.format("%s %s %s function=%s\n",ins.getAddress(),ins.getMnemonicString(),ins, f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()));
                }
            }
            out.write("OFFSET_MATCH_COUNT="+offsetMatches+"\n");
            d.dispose();
        }
    }
}
