import java.io.File;
import java.io.PrintWriter;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceManager;

public class InventoryRange extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 3) {
            throw new IllegalArgumentException("Usage: InventoryRange.java <start-hex> <end-hex> <output-path>");
        }
        Address start = toAddr(Long.decode(args[0]));
        Address end = toAddr(Long.decode(args[1]));
        if (start.compareTo(end) > 0 || !currentProgram.getMemory().contains(start) || !currentProgram.getMemory().contains(end)) {
            throw new IllegalArgumentException("Invalid range for current program: " + start + ".." + end);
        }
        File f = new File(args[2]);
        if (f.getParentFile() != null) f.getParentFile().mkdirs();
        Listing listing = currentProgram.getListing();
        ReferenceManager rm = currentProgram.getReferenceManager();
        int insnCount = 0, insnBytes = 0, dataCount = 0, strings = 0, funcCount = 0;
        try (PrintWriter out = new PrintWriter(f, "UTF-8")) {
            out.println("image=" + currentProgram.getName() + " min=" + currentProgram.getMinAddress() + " max=" + currentProgram.getMaxAddress());
            out.println("range=" + start + ".." + end);
            for (Instruction i : listing.getInstructions(start, true)) {
                if (i.getAddress().compareTo(end) > 0) break;
                insnCount++;
                insnBytes += i.getLength();
            }
            for (Data d : listing.getDefinedData(start, true)) {
                if (d.getAddress().compareTo(end) > 0) break;
                dataCount++;
                if (d.getDataType().getName().toLowerCase().contains("string")) {
                    strings++;
                    out.println("\nSTRING " + d.getAddress() + " type=" + d.getDataType().getName() + " value=" + d.getValue());
                    for (Reference r : rm.getReferencesTo(d.getAddress())) {
                        Function src = currentProgram.getFunctionManager().getFunctionContaining(r.getFromAddress());
                        out.println("  REF " + r.getFromAddress() + " from=" + (src == null ? "<no function>" : src.getName() + "@" + src.getEntryPoint()));
                    }
                }
            }
            for (Function fn : currentProgram.getFunctionManager().getFunctions(start, true)) {
                if (fn.getEntryPoint().compareTo(end) > 0) break;
                funcCount++;
                out.println("\nFUNCTION " + fn.getEntryPoint() + " " + fn.getName() + " bytes=" + fn.getBody().getNumAddresses());
            }
            out.println("\nSUMMARY functions=" + funcCount + " instructions=" + insnCount + " instructionBytes=" + insnBytes + " definedDataItems=" + dataCount + " strings=" + strings);
            out.println("\nINSTRUCTION SAMPLE:");
            int printed = 0;
            for (Instruction i : listing.getInstructions(start, true)) {
                if (i.getAddress().compareTo(end) > 0 || printed >= 80) break;
                out.println(i.getAddress() + " " + i);
                printed++;
            }
        }
        println("Wrote inventory to " + f + "; functions=" + funcCount + " instructions=" + insnCount + " strings=" + strings);
    }
}
