// Candidate-only trace of linked-list context origins for dynamic ring pointers.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class TraceRingContextOrigins extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new Exception("Expected output path");
        try (BufferedWriter out = new BufferedWriter(new FileWriter(args[0]))) {
            out.write("IMAGE="+currentProgram.getExecutablePath()+"\n");
            out.write("PROGRAM="+currentProgram.getName()+"\n");
            out.write("FUNCTION_COUNT="+currentProgram.getFunctionManager().getFunctionCount()+"\n");
            long[] entries={0xb364,0xb398,0xb1c8,0xb22c,0xb1d0,0xb2b6,0xb2c4,0x17c7c,0x17c92,0x17dbc,0xb2f4,0xcee2};
            DecompInterface d=new DecompInterface(); d.openProgram(currentProgram);
            for(long value:entries) {
                Address a=toAddr(value); Function f=getFunctionAt(a);
                if(f==null) f=getFunctionContaining(a);
                out.write(String.format("\nADDR %08x FUNCTION %s\n",value,f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()+" body="+f.getBody()));
                if(f!=null) {
                    DecompileResults r=d.decompileFunction(f,45,monitor);
                    out.write("DECOMPILE_COMPLETE="+r.decompileCompleted()+"\n");
                    if(r.getDecompiledFunction()!=null) out.write(r.getDecompiledFunction().getC()+"\n");
                    else out.write("DECOMPILE_ERROR="+r.getErrorMessage()+"\n");
                }
            }
            long[] refs={0xb088,0xb228,0xb2e8,0xb3e4,0xb3e8,0xb264,0xb2ac,0x2000755c,0x200048c0,0x17c7c,0x17c92,0xb1c8,0xb22c,0xb2c4,0xb2f4};
            for(long value:refs) {
                Address a=toAddr(value); int n=0;
                out.write(String.format("\nREFS_TO %08x\n",value));
                ReferenceIterator it=currentProgram.getReferenceManager().getReferencesTo(a);
                while(it.hasNext()) { Reference r=it.next(); n++; out.write(String.format("  from=%s type=%s operand=%d source=%s\n",r.getFromAddress(),r.getReferenceType(),r.getOperandIndex(),r.getSource())); }
                out.write("COUNT="+n+"\n");
                if(currentProgram.getMemory().contains(a)) {
                    try { out.write(String.format("WORD_AT=%08x value=%08x\n",value,Integer.toUnsignedLong(currentProgram.getMemory().getInt(a)))); }
                    catch(Exception e) { out.write("WORD_AT_READ_ERROR="+e.getMessage()+"\n"); }
                }
            }
            long[][] ranges={{0xb010,0xb180},{0xb1a0,0xb364},{0xb364,0xb3c0},{0x17c7c,0x17c98},{0x17c92,0x17cbc},{0x17dbc,0x17e12},{0xcec0,0xcf20}};
            for(long[] range:ranges) {
                out.write(String.format("\nINSTRUCTIONS [%08x,%08x)\n",range[0],range[1]));
                InstructionIterator it=currentProgram.getListing().getInstructions(toAddr(range[0]),true);
                while(it.hasNext()) {
                    Instruction ins=it.next();
                    if(ins.getAddress().getOffset()>=range[1]) break;
                    Function f=getFunctionContaining(ins.getAddress());
                    out.write(String.format("%s %s %s function=%s\n",ins.getAddress(),ins.getMnemonicString(),ins,f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()));
                }
            }
            d.dispose();
        }
    }
}
