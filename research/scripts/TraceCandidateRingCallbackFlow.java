import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import java.io.BufferedWriter;
import java.io.FileWriter;

public class TraceCandidateRingCallbackFlow extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length!=1) throw new Exception("Expected output path");
        long[] targets={0x1d508,0x1d542,0x1d584,0x1ded6,0x17d02,0x17d03,0xb168,0xb169,0xb2ac,0xb2f4,0x14134};
        long[][] ranges={{0xb168,0xb1c4},{0xb2ac,0xb2f4},{0xb2f4,0xb35a},{0x17d02,0x17d0c},{0x1d508,0x1d51a},{0x1d51a,0x1d564},{0x1d584,0x1d59c},{0x18f8,0x1988}};
        long[] dataWords={0xb2e8,0xb2ec,0xb2f0,0xb35c,0xb360,0xb3e4};
        try(BufferedWriter out=new BufferedWriter(new FileWriter(args[0]))) {
            out.write("PROGRAM="+currentProgram.getName()+" FUNCTION_COUNT="+currentProgram.getFunctionManager().getFunctionCount()+"\n");
            for(long address:dataWords) {
                Address a=toAddr(address); byte[] bytes=new byte[4]; currentProgram.getMemory().getBytes(a,bytes);
                Function f=getFunctionContaining(a);
                out.write(String.format("DATA %s raw=%02x%02x%02x%02x word=%08x function=%s\n",a,bytes[0]&255,bytes[1]&255,bytes[2]&255,bytes[3]&255,currentProgram.getMemory().getInt(a),f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()));
            }
            for(long target:targets) {
                Address a=toAddr(target); Function f=getFunctionContaining(a);
                out.write(String.format("\nREFERENCES TO %s function=%s\n",a,f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()));
                Reference[] refs=getReferencesTo(a);
                if(refs.length==0) out.write("NONE\n");
                for(Reference ref:refs) {
                    Address from=ref.getFromAddress(); Instruction ins=currentProgram.getListing().getInstructionAt(from);
                    out.write(String.format("%s type=%s instruction=%s\n",from,ref.getReferenceType(),ins==null?"DATA_OR_UNDECODED":ins.toString()));
                }
            }
            for(long[] range:ranges) {
                out.write(String.format("\nINSTRUCTIONS [%08x,%08x)\n",range[0],range[1]));
                InstructionIterator it=currentProgram.getListing().getInstructions(toAddr(range[0]),true);
                while(it.hasNext()) {
                    Instruction ins=it.next(); if(ins.getAddress().getOffset()>=range[1]) break;
                    Function f=getFunctionContaining(ins.getAddress());
                    out.write(String.format("%s %s function=%s\n",ins.getAddress(),ins,f==null?"UNRESOLVED":f.getName()+"@"+f.getEntryPoint()));
                }
            }
        }
    }
}
