// Candidate-only reference census for handler-pointer and registry data blocks.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class TraceRingCallbackTableRefs extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length!=1) throw new Exception("Expected output path");
        long[] targets={
            0x1e000,0x1e004,0x1e008,0x1e00c,0x1e010,0x1e014,0x1e018,0x1e01c,
            0x1e020,0x1e024,0x1e028,0x1e02c,0x1e030,0x1e034,0x1e038,0x1e03c,
            0x1e040,0x1e044,0x1e260,0x1e264,0x1e268,0x1e26c,
            0x22240,0x22250,0x22254,0x22258,0x22260,0x22268,0x2226c,0x22270,0x2227c,
            0x226bc,0x226c0,0x226c4,0x226c8,0x226cc,0x226d0,
            0xb08c,0xb0ac,0xb0cc,0xb104,0xb168,0xb2ac,0x17dbc
        };
        long[][] ranges={{0x1e000,0x1e060},{0x1e200,0x1e2c0},{0x22240,0x222a0},{0x226bc,0x226e0}};
        try(BufferedWriter out=new BufferedWriter(new FileWriter(args[0]))) {
            out.write("IMAGE="+currentProgram.getExecutablePath()+"\nPROGRAM="+currentProgram.getName()+"\n");
            out.write("FUNCTION_COUNT="+currentProgram.getFunctionManager().getFunctionCount()+"\n");
            for(long value:targets) {
                Address a=toAddr(value); int n=0;
                out.write(String.format("\nREFS_TO %08x\n",value));
                ReferenceIterator it=currentProgram.getReferenceManager().getReferencesTo(a);
                while(it.hasNext()) { Reference r=it.next(); n++; out.write(String.format("  from=%s type=%s operand=%d source=%s\n",r.getFromAddress(),r.getReferenceType(),r.getOperandIndex(),r.getSource())); }
                out.write("COUNT="+n+"\n");
            }
            for(long[] range:ranges) {
                out.write(String.format("\nWORDS [%08x,%08x)\n",range[0],range[1]));
                for(long at=range[0];at+4<=range[1];at+=4) {
                    Address a=toAddr(at);
                    if(currentProgram.getMemory().contains(a)) out.write(String.format("%08x %08x\n",at,Integer.toUnsignedLong(currentProgram.getMemory().getInt(a))));
                }
            }
        }
    }
}
