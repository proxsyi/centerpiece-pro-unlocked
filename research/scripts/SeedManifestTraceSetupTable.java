// Static-only second-pass seed from the repository's manually curated manifest.
// Run on an isolated copy of the hash-pinned raw-image project.
// Args: absolute path to MANIFEST.csv.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.BufferedReader;
import java.io.FileReader;
import java.util.TreeSet;

public class SeedManifestTraceSetupTable extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) throw new Exception("Expected MANIFEST.csv path");
        int rows = 0, existed = 0, created = 0, unresolved = 0;
        try (BufferedReader br = new BufferedReader(new FileReader(args[0]))) {
            br.readLine();
            String line;
            while ((line = br.readLine()) != null) {
                String[] c = line.split(",", 4);
                if (c.length < 4 || !"ok".equals(c[3].trim())) continue;
                long start = Long.decode(c[0].trim());
                String name = c[1].trim();
                rows++;
                Address a = toAddr(start);
                if (getFunctionAt(a) != null) { existed++; continue; }
                try {
                    disassemble(a);
                    Function f = getFunctionAt(a);
                    if (f == null && currentProgram.getListing().getInstructionAt(a) != null) {
                        f = createFunction(a, name);
                    }
                    if (f != null) created++;
                    else {
                        unresolved++;
                        Function owner = getFunctionContaining(a);
                        println("SEED_UNRESOLVED address=" + a + " name=" + name +
                            " containing=" + (owner == null ? "none" : owner.getEntryPoint()));
                    }
                } catch (Exception e) {
                    unresolved++;
                    println("SEED_ERROR address=" + a + " name=" + name + " error=" +
                        e.getClass().getSimpleName() + ":" + e.getMessage());
                }
            }
        }
        println("MANIFEST_ROWS=" + rows + " EXISTING_FUNCTIONS=" + existed +
            " NEW_FUNCTIONS=" + created + " UNRESOLVED=" + unresolved);
        println("FUNCTION_COUNT_AFTER_SEED=" + currentProgram.getFunctionManager().getFunctionCount());
        for (int i = 0; i < 16; i++) {
            Address row = toAddr(0x1e100 + i * 8);
            long first = Integer.toUnsignedLong(currentProgram.getMemory().getInt(row));
            long second = Integer.toUnsignedLong(currentProgram.getMemory().getInt(row.add(4)));
            println(String.format("TABLE_ROW index=%02d address=%s first=%08x second=%08x",
                i, row, first, second));
        }
        var rm = currentProgram.getReferenceManager();
        TreeSet<String> tableRefs = new TreeSet<String>();
        for (long target = 0x1e100; target < 0x1e180; target++) {
            Address a = toAddr(target);
            ReferenceIterator it = rm.getReferencesTo(a);
            while (it.hasNext()) {
                Reference r = it.next();
                tableRefs.add(String.format("TABLE_XREF target=%s from=%s type=%s operand=%d source=%s",
                    a, r.getFromAddress(), r.getReferenceType(), r.getOperandIndex(), r.getSource()));
            }
        }
        for (String row : tableRefs) println(row);
        println("TABLE_XREF_COUNT=" + tableRefs.size());
        for (long target : new long[] {0x14ef0, 0x14ef1, 0x1e150}) {
            Address a = toAddr(target);
            ReferenceIterator it = rm.getReferencesTo(a);
            int n = 0;
            while (it.hasNext()) {
                Reference r = it.next(); n++;
                println(String.format("TARGET_XREF target=%s from=%s type=%s operand=%d source=%s",
                    a, r.getFromAddress(), r.getReferenceType(), r.getOperandIndex(), r.getSource()));
            }
            println("TARGET " + a + " XREF_COUNT=" + n);
        }
    }
}
